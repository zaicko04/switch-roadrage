// Vita implementation of port/platform.h (built with the toolchain's default ABI, like the
// other backend files). Controllers are in input_vita.c, the renderer in gfx_gxm.c.
#include "port/platform.h"
#include "vita.h"

#include <malloc.h>
#include <pthread.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <psp2/audioout.h>
#include <psp2/io/fcntl.h>
#include <psp2/io/stat.h>
#include <psp2/kernel/processmgr.h>
#include <psp2/kernel/threadmgr.h>
#include <psp2/kernel/threadmgr/lw_cond.h>
#include <psp2/kernel/threadmgr/lw_mutex.h>
#include <psp2/rtc.h>

// --- Diagnostics -------------------------------------------------------------------------------
// ux0:data/roadrage/log.txt. Lines are queued and a low-priority thread writes them and syncs the
// file every half second, so FTP sees a running game's log grow: card writes and syncs take
// milliseconds (now and then hundreds), which the frame loop must not wait for. vita_log_sync
// (crashes, exits) writes what is queued from the calling thread.
#define LOG_QUEUE (64 * 1024)
static SceUID s_logFd = -1;
static pthread_mutex_t s_logLock = PTHREAD_MUTEX_INITIALIZER;
static pthread_mutex_t s_logIoLock = PTHREAD_MUTEX_INITIALIZER; // file writes, in queue order
static char s_logQueue[LOG_QUEUE];
static int s_logQueued;
static SceUID s_logSema = -1;
static uint64_t s_lastSync;
uint64_t vita_log_us, vita_log_max_us; // time the frame loop spent logging (the frame-time log)

// Writes the queued text; with `sync`, also pushes it to the card.
static void LogDrain(int sync) {
    static char chunk[LOG_QUEUE];
    pthread_mutex_lock(&s_logIoLock);
    pthread_mutex_lock(&s_logLock);
    int n = s_logQueued;
    memcpy(chunk, s_logQueue, (size_t)n);
    s_logQueued = 0;
    pthread_mutex_unlock(&s_logLock);
    if (s_logFd >= 0) {
        if (n > 0) {
            sceIoWrite(s_logFd, chunk, n);
        }
        uint64_t now = port_time_us();
        if (sync || (n > 0 && now - s_lastSync > 500000)) {
            s_lastSync = now;
            sceIoSyncByFd(s_logFd, 0);
        }
    }
    pthread_mutex_unlock(&s_logIoLock);
}

static int LogThread(SceSize args, void* argp) {
    (void)args;
    (void)argp;
    for (;;) {
        SceUInt timeout = 500000;
        sceKernelWaitSema(s_logSema, 1, &timeout);
        LogDrain(0);
    }
    return 0;
}

void vita_log_open(void) {
    s_logFd = sceIoOpen(VITA_DIR "/log.txt", SCE_O_WRONLY | SCE_O_CREAT | SCE_O_TRUNC, 0666);
    s_logSema = sceKernelCreateSema("log", 0, 0, 1 << 20, NULL);
    // Below the game's threads (the default user priority is 160 of 64-191).
    SceUID t = sceKernelCreateThread("log", LogThread, 0x10000100 + 16, 0x4000, 0, 0, NULL);
    int r = t >= 0 ? sceKernelStartThread(t, 0, NULL) : t;
    if (s_logSema < 0 || r < 0) {
        port_log("[port] log writer thread failed (%08x %08x): writing the log from the caller",
                 (unsigned)s_logSema, (unsigned)r);
        s_logSema = -1; // write straight through
    }
}

void vita_log_sync(void) {
    LogDrain(1);
}

static void LogWrite(const char* text, int len) {
    uint64_t t0 = port_time_us();
    int direct = s_logSema < 0;
    pthread_mutex_lock(&s_logLock);
    if (!direct && s_logQueued + len <= LOG_QUEUE) {
        memcpy(s_logQueue + s_logQueued, text, (size_t)len);
        s_logQueued += len;
    } else {
        direct = 1;
    }
    pthread_mutex_unlock(&s_logLock);
    if (direct) { // no writer thread, or the queue is full: in order, from here
        LogDrain(0);
        pthread_mutex_lock(&s_logIoLock);
        if (s_logFd >= 0) {
            sceIoWrite(s_logFd, text, len);
        }
        pthread_mutex_unlock(&s_logIoLock);
    } else {
        sceKernelSignalSema(s_logSema, 1);
    }
    uint64_t t = port_time_us() - t0;
    vita_log_us += t;
    if (t > vita_log_max_us) {
        vita_log_max_us = t;
    }
}

void port_log(const char* fmt, ...) {
    char buf[2048];
    va_list args;
    va_start(args, fmt);
    int n = vsnprintf(buf, sizeof(buf) - 1, fmt, args);
    va_end(args);
    if (n < 0) {
        return;
    }
    if (n > (int)sizeof(buf) - 2) {
        n = (int)sizeof(buf) - 2;
    }
    buf[n++] = '\n';
    LogWrite(buf, n);
}

void port_fatal(const char* fmt, ...) {
    char buf[1024];
    va_list args;
    va_start(args, fmt);
    vsnprintf(buf, sizeof(buf), fmt, args);
    va_end(args);
    port_log("[port] fatal: %s", buf);
    port_log("[exit] fatal");
    vita_log_sync();
    sceKernelExitProcess(1);
    for (;;) {
        sceKernelDelayThread(1000000);
    }
}

// --- Time --------------------------------------------------------------------------------------
uint64_t port_time_us(void) {
    return sceKernelGetProcessTimeWide();
}

int64_t port_unix_time_us(void) {
    SceRtcTick tick; // microseconds since 0001-01-01 UTC
    if (sceRtcGetCurrentTick(&tick) < 0) {
        return 0;
    }
    return (int64_t)tick.tick - 62135596800000000LL;
}

void port_sleep_us(uint32_t us) {
    sceKernelDelayThread(us);
}

void port_yield(void) {
    // (a zero delay may not give way to lower-priority threads, which a spin on another thread's
    // progress needs)
    sceKernelDelayThread(100);
}

// --- Threads -----------------------------------------------------------------------------------
struct PortThread {
    pthread_t thread;
    void* (*fn)(void*);
    void* arg;
    const char* name;
};

// The port's helper threads (disc, memory card, the game's own threads, audio) on cores 0-1 only,
// and the submission thread on core 1 (gfx_gxm.c), so core 2 is left to the main thread (which is
// not pinned itself: pinning it deadlocks the loader's mutex hand-off). Entertainment District's
// race start: the worst seconds' main-thread time 16.4-17.6 -> 15.8-16.2 ms. PORT_AUXCORES=0: the
// old masks (helpers anywhere, submission thread on cores 1-2).
int vita_aux_cores(void) {
    static int s_aux = -1;
    if (s_aux < 0) {
        const char* e = getenv("PORT_AUXCORES");
        s_aux = !(e && *e == '0');
    }
    return s_aux;
}

static void* ThreadStart(void* p) {
    PortThread* t = (PortThread*)p;
    vita_watch_thread(t->name);
    if (vita_aux_cores()) {
        sceKernelChangeThreadCpuAffinityMask(0, SCE_KERNEL_CPU_MASK_USER_0 | SCE_KERNEL_CPU_MASK_USER_1);
    }
    if (strcmp(t->name, "dvd") == 0) {
        // Below the game's threads (default 160): the disc reader must not take a core from the
        // main thread in a race (the music streams a few hundred KB every ~4 s).
        sceKernelChangeThreadPriority(0, 0x10000100 + 8);
    }
    return t->fn(t->arg);
}

PortThread* port_thread_create(void* (*fn)(void*), void* arg, size_t stack_size, const char* name) {
    (void)stack_size; // the game asks for 64 KB; the port's code is less frugal (see the PC backend)
    PortThread* t = (PortThread*)calloc(1, sizeof(PortThread));
    t->fn = fn;
    t->arg = arg;
    t->name = name ? name : "?";
    pthread_attr_t attr;
    pthread_attr_init(&attr);
    pthread_attr_setstacksize(&attr, 1024 * 1024);
    pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_DETACHED);
    int e = pthread_create(&t->thread, &attr, ThreadStart, t);
    pthread_attr_destroy(&attr);
    if (e) {
        port_fatal("pthread_create (%s) failed: %d", name ? name : "?", e);
    }
    return t;
}

// port_split2's helper: a thread kept on core 0 (the main thread runs on core 2; core 1 has the
// game and disc threads), woken through a semaphore; the caller spins for it to finish.
static SceUID s_splitSema = -1;
static void (*volatile s_splitFn)(void*, int);
static void* volatile s_splitArg;
static volatile int s_splitDone;
static int s_splitState; // 0 not started, 1 running, -1 unavailable
static int s_splitBusy;  // a caller is using the helper (the movie decoder and the skinning may overlap)

static int SplitThread(SceSize args, void* argp) {
    (void)args;
    (void)argp;
    vita_watch_thread("split");
    for (;;) {
        if (sceKernelWaitSema(s_splitSema, 1, NULL) < 0) {
            return 0;
        }
        s_splitFn(s_splitArg, 1);
        __atomic_store_n(&s_splitDone, 1, __ATOMIC_RELEASE);
    }
}

void port_split2(void (*fn)(void*, int), void* arg) {
    if (s_splitState == 0) {
        s_splitState = -1;
        s_splitSema = sceKernelCreateSema("split", 0, 0, 1, NULL);
        // above the default priority (160): the caller is spinning for it
        SceUID t = s_splitSema >= 0 ? sceKernelCreateThread("split", SplitThread, 0x10000100 - 20, 0x4000, 0,
                                                            SCE_KERNEL_CPU_MASK_USER_0, NULL)
                                    : -1;
        if (t >= 0 && sceKernelStartThread(t, 0, NULL) >= 0) {
            s_splitState = 1;
        }
        port_log("[port] split helper thread %s", s_splitState > 0 ? "up" : "failed: one core only");
    }
    if (s_splitState < 0 || __atomic_exchange_n(&s_splitBusy, 1, __ATOMIC_ACQUIRE)) {
        fn(arg, 0);
        fn(arg, 1);
        return;
    }
    s_splitFn = fn;
    s_splitArg = arg;
    __atomic_store_n(&s_splitDone, 0, __ATOMIC_RELEASE);
    sceKernelSignalSema(s_splitSema, 1);
    fn(arg, 0);
    while (!__atomic_load_n(&s_splitDone, __ATOMIC_ACQUIRE)) {
    }
    __atomic_store_n(&s_splitBusy, 0, __ATOMIC_RELEASE);
}

uintptr_t port_thread_id(void) {
    return (uintptr_t)sceKernelGetThreadId();
}

// Native lightweight mutexes and condition variables. The newlib pthread layer's
// pthread_cond_wait is a cancellable wait that polls every ~100 us: each idle thread blocked in
// one (the card, disc and game threads) woke ~10000 times a second and took ~40 ms of CPU a
// second, preempting the main thread's core. A condition is bound to the mutex it is first
// waited with (each port condition is only ever used with one mutex; waits and broadcasts all
// happen with that mutex held, so the binding cannot race a broadcast).
// PORT_PTHREAD_SYNC=1: the old pthread objects (for comparisons); decided at the first object.
typedef struct VitaMutex {
    SceKernelLwMutexWork work;
    pthread_mutex_t pm;
} VitaMutex;

typedef struct VitaCond {
    SceKernelLwCondWork work;
    VitaMutex* bound;
    pthread_cond_t pc;
} VitaCond;

static int UsePthreadSync(void) {
    static int s_use = -1;
    if (s_use < 0) {
        const char* e = getenv("PORT_PTHREAD_SYNC");
        s_use = e && *e == '1';
    }
    return s_use;
}

PortMutex* port_mutex_create(void) {
    VitaMutex* m = (VitaMutex*)memalign(16, sizeof(VitaMutex));
    memset(m, 0, sizeof(*m));
    if (UsePthreadSync()) {
        pthread_mutexattr_t attr;
        pthread_mutexattr_init(&attr);
        pthread_mutexattr_settype(&attr, PTHREAD_MUTEX_RECURSIVE);
        pthread_mutex_init(&m->pm, &attr);
        pthread_mutexattr_destroy(&attr);
        return (PortMutex*)m;
    }
    int r = sceKernelCreateLwMutex(&m->work, "portmutex", SCE_KERNEL_MUTEX_ATTR_RECURSIVE, 0, NULL);
    if (r < 0) {
        port_fatal("sceKernelCreateLwMutex failed: 0x%08X", (unsigned)r);
    }
    return (PortMutex*)m;
}

void port_mutex_lock(PortMutex* m) {
    if (UsePthreadSync()) {
        pthread_mutex_lock(&((VitaMutex*)m)->pm);
        return;
    }
    sceKernelLockLwMutex(&((VitaMutex*)m)->work, 1, NULL);
}

void port_mutex_unlock(PortMutex* m) {
    if (UsePthreadSync()) {
        pthread_mutex_unlock(&((VitaMutex*)m)->pm);
        return;
    }
    sceKernelUnlockLwMutex(&((VitaMutex*)m)->work, 1);
}

PortCond* port_cond_create(void) {
    VitaCond* c = (VitaCond*)memalign(16, sizeof(VitaCond));
    memset(c, 0, sizeof(*c));
    if (UsePthreadSync()) {
        pthread_cond_init(&c->pc, NULL);
    }
    return (PortCond*)c;
}

void port_cond_wait(PortCond* cond, PortMutex* m) {
    VitaCond* c = (VitaCond*)cond;
    if (UsePthreadSync()) {
        pthread_cond_wait(&c->pc, &((VitaMutex*)m)->pm);
        return;
    }
    if (!c->bound) {
        int r = sceKernelCreateLwCond(&c->work, "portcond", 0, &((VitaMutex*)m)->work, NULL);
        if (r < 0) {
            port_fatal("sceKernelCreateLwCond failed: 0x%08X", (unsigned)r);
        }
        c->bound = (VitaMutex*)m;
    } else if (c->bound != (VitaMutex*)m) {
        port_fatal("port_cond_wait: one condition used with two mutexes");
    }
    sceKernelWaitLwCond(&c->work, NULL);
}

void port_cond_broadcast(PortCond* cond) {
    VitaCond* c = (VitaCond*)cond;
    if (UsePthreadSync()) {
        pthread_cond_broadcast(&c->pc);
        return;
    }
    if (c->bound) {
        sceKernelSignalLwCondAll(&c->work);
    }
}

// --- Memory ------------------------------------------------------------------------------------
void* port_arena_alloc(size_t size) {
    void* p = memalign(32, size);
    if (!p) {
        port_fatal("could not allocate the %u MB game arena", (unsigned)(size >> 20));
    }
    return p;
}

// --- Audio -------------------------------------------------------------------------------------
// The BGM output port takes 32 kHz as is (the main port only 48 kHz). One thread fills a grain
// and hands it over; sceAudioOutOutput blocks until the previous one is playing.
#define AUDIO_GRAIN 256

static PortAudioFill s_audioFill;
static void* s_audioUser;
static int s_audioPort = -1;

static void* AudioThread(void* arg) {
    vita_watch_thread("audio");
    if (vita_aux_cores()) {
        sceKernelChangeThreadCpuAffinityMask(0, SCE_KERNEL_CPU_MASK_USER_0 | SCE_KERNEL_CPU_MASK_USER_1);
    }
    (void)arg;
    static int16_t buffers[2][AUDIO_GRAIN * 2];
    int which = 0;
    for (;;) {
        s_audioFill(buffers[which], AUDIO_GRAIN, s_audioUser);
        sceAudioOutOutput(s_audioPort, buffers[which]);
        which ^= 1;
    }
    return NULL;
}

int port_audio_open(int rate, PortAudioFill fill, void* user) {
    s_audioFill = fill;
    s_audioUser = user;
    s_audioPort = sceAudioOutOpenPort(SCE_AUDIO_OUT_PORT_TYPE_BGM, AUDIO_GRAIN, rate,
                                      SCE_AUDIO_OUT_MODE_STEREO);
    if (s_audioPort < 0) {
        port_log("[audio] sceAudioOutOpenPort failed: 0x%08X; running silent", (unsigned)s_audioPort);
        return 0;
    }
    int vol[2] = {SCE_AUDIO_VOLUME_0DB, SCE_AUDIO_VOLUME_0DB};
    sceAudioOutSetVolume(s_audioPort, SCE_AUDIO_VOLUME_FLAG_L_CH | SCE_AUDIO_VOLUME_FLAG_R_CH, vol);
    pthread_t t;
    pthread_attr_t attr;
    pthread_attr_init(&attr);
    pthread_attr_setstacksize(&attr, 256 * 1024);
    pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_DETACHED);
    pthread_create(&t, &attr, AudioThread, NULL);
    pthread_attr_destroy(&attr);
    port_log("[audio] %d Hz stereo, %d-frame grain", rate, AUDIO_GRAIN);
    return 1;
}

// --- Files -------------------------------------------------------------------------------------
const char* port_data_dir(void) {
    static int logged;
    if (!logged) {
        logged = 1;
        port_log("[port] data folder: %s", VITA_DIR "/data");
    }
    return VITA_DIR "/data";
}

const char* port_save_dir(void) {
    static int made;
    if (!made) {
        made = 1;
        sceIoMkdir(VITA_DIR "/save", 0777);
        port_log("[port] save folder: %s", VITA_DIR "/save");
    }
    return VITA_DIR "/save";
}
