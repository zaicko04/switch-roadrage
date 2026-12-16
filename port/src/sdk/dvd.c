// Dolphin DVD for the port: the disc's file tree is a folder on the host (port_data_dir).
//
// Reads run on a reader thread, in order. A read without a callback (radGcnDVDDrive's, which
// polls the command block for DVD_STATE_END) reports DVD_STATE_BUSY until it is done; the caller
// waits a little for it first if it should finish in that time (by the measured throughput), so
// short reads (loading) still finish inside DVDReadAsyncPrio, while a slow one (the card takes
// ~12 ms per 56 KB: the music streams 392 KB every ~4.5 s in races) does not hold up the frame.
// Reads with a callback complete before DVDReadAsyncPrio returns, the callback on the calling
// thread. The drive is always ready.
#include "port/platform.h"
#include "sdk/dvd.h"
#include "sdk/os.h"

#include <stdio.h>
#include <string.h>

#define DVD_STATE_END 0
#define DVD_STATE_BUSY 1
#define READ_WAIT_US 2000 // how long DVDReadAsyncPrio waits for a polled read

// The port's state inside the SDK's 0x30-byte command block.
typedef struct PortCommandBlock {
    FILE* file;
    s32 state; // written by the reader thread
    s32 transferred;
} PortCommandBlock;

static PortCommandBlock* Block(DVDFileInfo* fileInfo) {
    return (PortCommandBlock*)fileInfo->cb.m_opaque;
}

// --- Reader thread ---
typedef struct Read {
    PortCommandBlock* cb;
    void* addr;
    s32 length, offset;
} Read;

#define QUEUE 64
static Read s_queue[QUEUE];
static int s_head, s_count; // guarded by s_lock
static long long s_queuedBytes; // bytes in the queue, read included (guarded by s_lock)
static double s_usPerByte;      // reader throughput estimate (reader thread only writes it)
static PortMutex* s_lock;
static PortCond* s_cond; // a read queued / finished
static int s_started;
// Time the reads took and bytes read (the frame-time log); max = the longest single read.
unsigned long long port_dvd_us, port_dvd_max_us, port_dvd_bytes;
unsigned long long port_dvd_wait_us, port_dvd_reads; // callers' waits in DVDReadAsyncPrio

static void DoRead(const Read* r) {
    unsigned long long t0 = port_time_us();
    fseek(r->cb->file, r->offset, SEEK_SET);
    size_t n = fread(r->addr, 1, (size_t)r->length, r->cb->file);
    // Reads are rounded up to 32 bytes and may run past the end of the file; the disc returns
    // whatever follows, the port zeros.
    if (n < (size_t)r->length) {
        memset((char*)r->addr + n, 0, (size_t)r->length - n);
    }
    unsigned long long t = port_time_us() - t0;
    if (r->length >= 4096) { // a running average of the time per byte (DVDReadAsyncPrio)
        double k = (double)t / (double)r->length;
        s_usPerByte = s_usPerByte > 0 ? s_usPerByte * 0.75 + k * 0.25 : k;
    }
    port_dvd_us += t;
    port_dvd_bytes += (unsigned long long)r->length;
    if (t > port_dvd_max_us) {
        port_dvd_max_us = t;
    }
}

static void* ReaderThread(void* arg) {
    (void)arg;
    port_mutex_lock(s_lock);
    for (;;) {
        while (s_count == 0) {
            port_cond_wait(s_cond, s_lock);
        }
        Read r = s_queue[s_head];
        port_mutex_unlock(s_lock);
        DoRead(&r);
        port_mutex_lock(s_lock);
        r.cb->transferred = r.length;
        __atomic_store_n(&r.cb->state, DVD_STATE_END, __ATOMIC_RELEASE);
        s_head = (s_head + 1) % QUEUE;
        s_count--;
        s_queuedBytes -= r.length;
        port_cond_broadcast(s_cond);
    }
    return 0;
}

static int Done(PortCommandBlock* cb) {
    return __atomic_load_n(&cb->state, __ATOMIC_ACQUIRE) != DVD_STATE_BUSY;
}

// Waits for the block's read, `us` microseconds at most (< 0: for good).
static void Wait(PortCommandBlock* cb, long us) {
    if (us < 0) {
        port_mutex_lock(s_lock);
        while (!Done(cb)) {
            port_cond_wait(s_cond, s_lock);
        }
        port_mutex_unlock(s_lock);
        return;
    }
    unsigned long long end = port_time_us() + (unsigned long long)us;
    while (!Done(cb) && port_time_us() < end) {
        port_sleep_us(100);
    }
}

void fn_800D68F8(void) { // DVDInit
    port_data_dir();
    if (!s_started) {
        s_lock = port_mutex_create();
        s_cond = port_cond_create();
        s_started = port_thread_create(ReaderThread, 0, 64 * 1024, "dvd") != 0;
        if (!s_started) {
            port_log("[port] DVD reader thread failed: reading on the calling thread");
        }
    }
}

int fn_800D64F8(const char* fileName, DVDFileInfo* fileInfo) { // DVDOpen
    char path[1200];
    snprintf(path, sizeof(path), "%s%s%s", port_data_dir(), fileName[0] == '/' ? "" : "/", fileName);
    unsigned long long t0 = port_time_us();
    FILE* f = fopen(path, "rb");
    if (!f) {
        port_log("[port] DVDOpen: %s not found", path);
        return 0;
    }
    memset(fileInfo, 0, sizeof(*fileInfo));
    fseek(f, 0, SEEK_END);
    fileInfo->length = (u32)ftell(f);
    unsigned long long t = port_time_us() - t0;
    if (t > 3000) {
        port_log("[dvd] DVDOpen %s took %.1f ms", fileName, t / 1000.0);
    }
    fileInfo->startAddr = 0;
    // Unbuffered: a read becomes one seek and one read call. Buffered, newlib (the Vita) fills
    // its 1 KB buffer once per KB, ~50 system calls for a 56 KB music-stream read (20 ms of the
    // reader thread's time, which slowed the main thread down in races).
    setvbuf(f, NULL, _IONBF, 0);
    Block(fileInfo)->file = f;
    Block(fileInfo)->state = DVD_STATE_END;
    return 1;
}

int fn_800D65C0(DVDFileInfo* fileInfo) { // DVDClose
    if (s_started) {
        Wait(Block(fileInfo), -1);
    }
    if (Block(fileInfo)->file) {
        fclose(Block(fileInfo)->file);
        Block(fileInfo)->file = 0;
    }
    return 1;
}

int fn_800D6808(DVDFileInfo* fileInfo, void* addr, s32 length, s32 offset, DVDCallback callback,
                s32 prio) { // DVDReadAsyncPrio
    (void)prio;
    PortCommandBlock* cb = Block(fileInfo);
    if (!cb->file) {
        return 0;
    }
    Read r = {cb, addr, length, offset};
    if (!s_started) {
        DoRead(&r);
        cb->transferred = length;
        cb->state = DVD_STATE_END;
    } else {
        unsigned long long w0 = port_time_us();
        Wait(cb, -1); // one read per block at a time
        port_mutex_lock(s_lock);
        while (s_count == QUEUE) {
            port_cond_wait(s_cond, s_lock);
        }
        cb->state = DVD_STATE_BUSY;
        s_queue[(s_head + s_count) % QUEUE] = r;
        s_count++;
        s_queuedBytes += length;
        // A polled read is waited for only if it can finish within READ_WAIT_US (the queue
        // ahead of it included); waiting for one that cannot only costs the caller's frame.
        long long expected = (long long)(s_queuedBytes * s_usPerByte);
        port_cond_broadcast(s_cond);
        port_mutex_unlock(s_lock);
        if (callback) {
            Wait(cb, -1);
        } else if (expected <= READ_WAIT_US) {
            Wait(cb, READ_WAIT_US);
        }
        port_dvd_wait_us += port_time_us() - w0;
        port_dvd_reads++;
    }
    if (callback) {
        int level = OSDisableInterrupts(); // completions come from the DVD interrupt
        callback(length, fileInfo);
        OSRestoreInterrupts(level);
    }
    return 1;
}

s32 fn_800D865C(DVDFileInfo* fileInfo) { // DVDGetCommandBlockStatus
    return __atomic_load_n(&Block(fileInfo)->state, __ATOMIC_ACQUIRE);
}

s32 fn_800D86A8(void) { // DVDGetDriveStatus
    return DVD_STATE_END; // DVD_STATE_END == ready
}

typedef struct DVDDiskID {
    char gameName[4];
    char company[2];
    u8 diskNumber;
    u8 gameVersion;
    u8 streaming;
    u8 streamingBufSize;
    u8 padding[22];
} DVDDiskID;

DVDDiskID* fn_800D8AA4(void) { // DVDGetCurrentDiskID
    static DVDDiskID id = {{'G', 'S', 'P', 'P'}, {'6', '9'}, 0, 0, 0, 0, {0}};
    return &id;
}
