// Dolphin CARD (memory card) for the port: slot A holds an emulated 251-block card kept as files
// in port_save_dir(); slot B is empty.
//
// The card is a directory of up to 127 entries (cardA.dir) plus one file per entry
// (cardA_NNN.bin). Each change rewrites the affected file and then the directory, through a
// temporary file and a rename, so a crash leaves the previous state. Save data is written as the
// game hands it over (host byte order): the files are the port's own, not GameCube card images.
//
// Asynchronous calls do their work at once and report it the way the hardware does: the callback
// runs later, on the port's "EXI" thread with interrupts disabled. radGcnMemcardDrive's state
// machines expect that ordering (the call returns before its callback runs).
#include "port/platform.h"
#include "sdk/card.h"
#include "sdk/os.h"

#include <stdio.h>
#include <string.h>

// The start of the disc ID (port/src/sdk/dvd.c has the whole struct).
typedef struct DVDDiskID {
    char gameName[4];
    char company[2];
} DVDDiskID;
DVDDiskID* fn_800D8AA4(void); // DVDGetCurrentDiskID

#define SECTOR_SIZE 0x2000
#define MEM_SIZE_MBITS 16                                   // a 251-block card
#define USER_BLOCKS (MEM_SIZE_MBITS * 1024 * 1024 / 8 / SECTOR_SIZE - 5)
#define NAME_LEN 32
#define DIR_MAGIC 0x52524344 // "RRCD"
#define DIR_VERSION 1

// One directory entry, as the port stores it.
typedef struct Entry {
    u8 used;
    u8 bannerFormat;
    u16 iconFormat;
    u16 iconSpeed;
    u8 gameName[4];
    u8 company[2];
    char fileName[NAME_LEN];
    u32 length;      // bytes, a multiple of SECTOR_SIZE
    u32 time;        // seconds since 2000-01-01
    u32 iconAddr;
    u32 commentAddr;
} Entry;

typedef struct DirFile {
    u32 magic;
    u32 version;
    Entry entries[CARD_MAX_FILE];
} DirFile;

static DirFile s_dir;
static int s_loaded;
static int s_mounted;

// --- Storage -----------------------------------------------------------------------------------
static void DirPath(char* out, size_t size) {
    snprintf(out, size, "%s/cardA.dir", port_save_dir());
}

static void DataPath(char* out, size_t size, s32 fileNo) {
    snprintf(out, size, "%s/cardA_%03d.bin", port_save_dir(), (int)fileNo);
}

// Writes `size` bytes to `path` through a temporary file, replacing it only once it is complete.
static int WriteWhole(const char* path, const void* data, size_t size) {
    char tmp[1200];
    snprintf(tmp, sizeof(tmp), "%s.tmp", path);
    FILE* f = fopen(tmp, "wb");
    if (!f) {
        return 0;
    }
    int ok = fwrite(data, 1, size, f) == size;
    ok &= fclose(f) == 0;
    if (!ok) {
        remove(tmp);
        return 0;
    }
    remove(path); // rename does not replace on Windows
    return rename(tmp, path) == 0;
}

static void LoadDir(void) {
    if (s_loaded) {
        return;
    }
    s_loaded = 1;
    memset(&s_dir, 0, sizeof(s_dir));
    char path[1200];
    DirPath(path, sizeof(path));
    FILE* f = fopen(path, "rb");
    if (f) {
        DirFile d;
        if (fread(&d, 1, sizeof(d), f) == sizeof(d) && d.magic == DIR_MAGIC &&
            d.version == DIR_VERSION) {
            s_dir = d;
        } else {
            port_log("[card] %s is not a port card directory; starting with an empty card", path);
        }
        fclose(f);
    }
    s_dir.magic = DIR_MAGIC;
    s_dir.version = DIR_VERSION;
}

static s32 SaveDir(void) {
    char path[1200];
    DirPath(path, sizeof(path));
    return WriteWhole(path, &s_dir, sizeof(s_dir)) ? CARD_RESULT_READY : CARD_RESULT_IOERROR;
}

static u32 Now(void) {
    int64_t s = port_unix_time_us() / 1000000 - 946684800; // 1970 -> 2000
    return s > 0 ? (u32)s : 0;
}

static u32 UsedBlocks(void) {
    u32 blocks = 0;
    for (int i = 0; i < CARD_MAX_FILE; i++) {
        if (s_dir.entries[i].used) {
            blocks += s_dir.entries[i].length / SECTOR_SIZE;
        }
    }
    return blocks;
}

static int SameGame(const Entry* e) {
    DVDDiskID* id = fn_800D8AA4();
    return memcmp(e->gameName, id->gameName, 4) == 0 && memcmp(e->company, id->company, 2) == 0;
}

// The entry of this game named `name`, or -1.
static s32 Find(const char* name) {
    for (s32 i = 0; i < CARD_MAX_FILE; i++) {
        const Entry* e = &s_dir.entries[i];
        if (e->used && strncmp(e->fileName, name, NAME_LEN) == 0 && SameGame(e)) {
            return i;
        }
    }
    return -1;
}

static s32 CheckChannel(s32 chan) {
    if (chan != 0) {
        return CARD_RESULT_NOCARD;
    }
    return s_mounted ? CARD_RESULT_READY : CARD_RESULT_NOCARD;
}

static s32 CheckFileNo(s32 chan, s32 fileNo) {
    s32 r = CheckChannel(chan);
    if (r < 0) {
        return r;
    }
    if (fileNo < 0 || fileNo >= CARD_MAX_FILE) {
        return CARD_RESULT_FATAL_ERROR;
    }
    return s_dir.entries[fileNo].used ? CARD_RESULT_READY : CARD_RESULT_NOFILE;
}

// --- Deferred callbacks ------------------------------------------------------------------------
#define QUEUE_SIZE 32

typedef struct Pending {
    CARDCallback callback;
    s32 chan;
    s32 result;
} Pending;

static Pending s_queue[QUEUE_SIZE];
static int s_head, s_count;
static PortMutex* s_queueLock;
static PortCond* s_queueCond;

static void* ExiThread(void* arg) {
    (void)arg;
    for (;;) {
        port_mutex_lock(s_queueLock);
        while (s_count == 0) {
            port_cond_wait(s_queueCond, s_queueLock);
        }
        Pending p = s_queue[s_head];
        s_head = (s_head + 1) % QUEUE_SIZE;
        s_count--;
        port_mutex_unlock(s_queueLock);
        int level = OSDisableInterrupts();
        p.callback(p.chan, p.result);
        OSRestoreInterrupts(level);
    }
    return 0;
}

// Finishes an asynchronous call: `result` goes to `callback` later, and the call itself returns
// READY (the SDK reports only failures to start synchronously).
static s32 Complete(CARDCallback callback, s32 chan, s32 result) {
    if (!callback) {
        return result;
    }
    port_mutex_lock(s_queueLock);
    if (s_count == QUEUE_SIZE) {
        port_fatal("[card] callback queue full");
    }
    s_queue[(s_head + s_count) % QUEUE_SIZE] = (Pending){callback, chan, result};
    s_count++;
    port_cond_broadcast(s_queueCond);
    port_mutex_unlock(s_queueLock);
    return CARD_RESULT_READY;
}

// --- The API -----------------------------------------------------------------------------------
void fn_800DFB44(void) { // CARDInit
    if (s_queueLock) {
        return;
    }
    s_queueLock = port_mutex_create();
    s_queueCond = port_cond_create();
    port_thread_create(ExiThread, 0, 0x4000, "card");
}

s32 fn_800E2990(s32 chan, s32* memSize, s32* sectorSize) { // CARDProbeEx
    if (chan != 0) {
        return CARD_RESULT_NOCARD;
    }
    if (memSize) {
        *memSize = MEM_SIZE_MBITS;
    }
    if (sectorSize) {
        *sectorSize = SECTOR_SIZE;
    }
    return CARD_RESULT_READY;
}

s32 fn_800E30D8(s32 chan, void* workArea, CARDCallback detachCallback,
                CARDCallback attachCallback) { // CARDMountAsync
    (void)workArea;
    (void)detachCallback; // the card is never pulled out
    if (chan != 0) {
        return CARD_RESULT_NOCARD;
    }
    LoadDir();
    s_mounted = 1;
    return Complete(attachCallback, chan, CARD_RESULT_READY);
}

s32 fn_800E3314(s32 chan) { // CARDUnmount
    if (chan != 0) {
        return CARD_RESULT_NOCARD;
    }
    s_mounted = 0;
    return CARD_RESULT_READY;
}

s32 fn_800E2968(s32 chan, CARDCallback callback) { // CARDCheckAsync
    return Complete(callback, chan, CheckChannel(chan));
}

s32 fn_800E3B5C(s32 chan, CARDCallback callback) { // CARDFormatAsync
    s32 r = CheckChannel(chan);
    if (r < 0) {
        return r;
    }
    for (s32 i = 0; i < CARD_MAX_FILE; i++) {
        if (s_dir.entries[i].used) {
            char path[1200];
            DataPath(path, sizeof(path), i);
            remove(path);
        }
    }
    memset(s_dir.entries, 0, sizeof(s_dir.entries));
    return Complete(callback, chan, SaveDir());
}

s32 fn_800DFD34(s32 chan, s32* bytesNotUsed, s32* filesNotUsed) { // CARDFreeBlocks
    s32 r = CheckChannel(chan);
    if (r < 0) {
        return r;
    }
    s32 files = 0;
    for (int i = 0; i < CARD_MAX_FILE; i++) {
        files += !s_dir.entries[i].used;
    }
    if (bytesNotUsed) {
        *bytesNotUsed = (s32)(USER_BLOCKS - UsedBlocks()) * SECTOR_SIZE;
    }
    if (filesNotUsed) {
        *filesNotUsed = files;
    }
    return CARD_RESULT_READY;
}

s32 fn_800DFE84(s32 chan, u32* sectorSize) { // CARDGetSectorSize
    s32 r = CheckChannel(chan);
    if (r < 0) {
        return r;
    }
    *sectorSize = SECTOR_SIZE;
    return CARD_RESULT_READY;
}

static void FillInfo(CARDFileInfo* info, s32 chan, s32 fileNo) {
    info->chan = chan;
    info->fileNo = fileNo;
    info->offset = 0;
    info->length = (s32)s_dir.entries[fileNo].length;
    info->iBlock = 5; // first user block; unused by the port
}

s32 fn_800E3E24(s32 chan, const char* fileName, CARDFileInfo* fileInfo) { // CARDOpen
    s32 r = CheckChannel(chan);
    if (r < 0) {
        return r;
    }
    s32 i = Find(fileName);
    if (i < 0) {
        return CARD_RESULT_NOFILE;
    }
    FillInfo(fileInfo, chan, i);
    return CARD_RESULT_READY;
}

s32 fn_800E3F9C(CARDFileInfo* fileInfo) { // CARDClose
    fileInfo->chan = -1;
    return CARD_RESULT_READY;
}

s32 fn_800E4128(s32 chan, const char* fileName, u32 size, CARDFileInfo* fileInfo,
                CARDCallback callback) { // CARDCreateAsync
    s32 r = CheckChannel(chan);
    if (r < 0) {
        return r;
    }
    if (strlen(fileName) > NAME_LEN) {
        return CARD_RESULT_NAMETOOLONG;
    }
    if (size == 0 || size % SECTOR_SIZE) {
        return CARD_RESULT_FATAL_ERROR;
    }
    if (Find(fileName) >= 0) {
        return CARD_RESULT_EXIST;
    }
    s32 fileNo = -1;
    for (s32 i = 0; i < CARD_MAX_FILE && fileNo < 0; i++) {
        if (!s_dir.entries[i].used) {
            fileNo = i;
        }
    }
    if (fileNo < 0) {
        return CARD_RESULT_NOENT;
    }
    if (UsedBlocks() + size / SECTOR_SIZE > USER_BLOCKS) {
        return CARD_RESULT_INSSPACE;
    }
    static u8 zero[SECTOR_SIZE];
    char path[1200];
    DataPath(path, sizeof(path), fileNo);
    FILE* f = fopen(path, "wb");
    int ok = f != 0;
    for (u32 done = 0; ok && done < size; done += SECTOR_SIZE) {
        ok = fwrite(zero, 1, SECTOR_SIZE, f) == SECTOR_SIZE;
    }
    if (f) {
        ok &= fclose(f) == 0;
    }
    if (!ok) {
        remove(path);
        return CARD_RESULT_IOERROR;
    }
    Entry* e = &s_dir.entries[fileNo];
    DVDDiskID* id = fn_800D8AA4();
    memset(e, 0, sizeof(*e));
    e->used = 1;
    memcpy(e->gameName, id->gameName, 4);
    memcpy(e->company, id->company, 2);
    strncpy(e->fileName, fileName, NAME_LEN);
    e->length = size;
    e->time = Now();
    e->iconAddr = 0xFFFFFFFF;
    e->commentAddr = 0xFFFFFFFF;
    r = SaveDir();
    if (r < 0) {
        e->used = 0;
        remove(path);
        return r;
    }
    FillInfo(fileInfo, chan, fileNo);
    port_log("[card] created %s (%u bytes) as file %d", fileName, (unsigned)size, (int)fileNo);
    return Complete(callback, chan, CARD_RESULT_READY);
}

// Reads or writes `length` bytes at `offset` of the file `fileInfo` is open on.
static s32 Transfer(CARDFileInfo* fileInfo, void* buf, s32 length, s32 offset, int write) {
    s32 r = CheckFileNo(fileInfo->chan, fileInfo->fileNo);
    if (r < 0) {
        return r;
    }
    Entry* e = &s_dir.entries[fileInfo->fileNo];
    if (offset < 0 || length < 0 || (u32)offset + (u32)length > e->length) {
        return CARD_RESULT_LIMIT;
    }
    char path[1200];
    DataPath(path, sizeof(path), fileInfo->fileNo);
    FILE* f = fopen(path, write ? "r+b" : "rb");
    if (!f) {
        return CARD_RESULT_BROKEN;
    }
    int ok = fseek(f, offset, SEEK_SET) == 0;
    if (ok && write) {
        ok = fwrite(buf, 1, (size_t)length, f) == (size_t)length;
    } else if (ok) {
        ok = fread(buf, 1, (size_t)length, f) == (size_t)length;
    }
    ok &= fclose(f) == 0;
    if (!ok) {
        return CARD_RESULT_IOERROR;
    }
    fileInfo->offset = offset + length;
    if (write) {
        e->time = Now();
        return SaveDir();
    }
    return CARD_RESULT_READY;
}

s32 fn_800E4630(CARDFileInfo* fileInfo, void* buf, s32 length, s32 offset,
                CARDCallback callback) { // CARDReadAsync
    s32 r = Transfer(fileInfo, buf, length, offset, 0);
    port_log("[card] read file %d: %d bytes at %d -> %d", (int)fileInfo->fileNo, (int)length, (int)offset, (int)r);
    return r < 0 ? r : Complete(callback, fileInfo->chan, r);
}

s32 fn_800E4998(CARDFileInfo* fileInfo, const void* buf, s32 length, s32 offset,
                CARDCallback callback) { // CARDWriteAsync
    if (length % SECTOR_SIZE || offset % SECTOR_SIZE) {
        port_log("[card] write file %d: %d bytes at %d rejected (not whole blocks)", (int)fileInfo->fileNo,
                 (int)length, (int)offset);
        return CARD_RESULT_FATAL_ERROR;
    }
    s32 r = Transfer(fileInfo, (void*)buf, length, offset, 1);
    port_log("[card] write file %d: %d bytes at %d -> %d", (int)fileInfo->fileNo, (int)length, (int)offset, (int)r);
    return r < 0 ? r : Complete(callback, fileInfo->chan, r);
}

static s32 Delete(s32 chan, s32 fileNo) {
    char path[1200];
    DataPath(path, sizeof(path), fileNo);
    s_dir.entries[fileNo].used = 0;
    s32 r = SaveDir();
    if (r < 0) {
        s_dir.entries[fileNo].used = 1;
        return r;
    }
    remove(path);
    (void)chan;
    return CARD_RESULT_READY;
}

s32 fn_800E4B50(s32 chan, s32 fileNo, CARDCallback callback) { // CARDFastDeleteAsync
    s32 r = CheckFileNo(chan, fileNo);
    if (r < 0) {
        return r;
    }
    if (!SameGame(&s_dir.entries[fileNo])) {
        return CARD_RESULT_NOPERM;
    }
    r = Delete(chan, fileNo);
    return r < 0 ? r : Complete(callback, chan, r);
}

s32 fn_800E4C7C(s32 chan, const char* fileName, CARDCallback callback) { // CARDDeleteAsync
    s32 r = CheckChannel(chan);
    if (r < 0) {
        return r;
    }
    s32 i = Find(fileName);
    if (i < 0) {
        return CARD_RESULT_NOFILE;
    }
    r = Delete(chan, i);
    port_log("[card] deleted %s -> %d", fileName, (int)r);
    return r < 0 ? r : Complete(callback, chan, r);
}

// The SDK's __CARDUpdateIconOffsets: where the banner, icons and data sit in the file.
static void IconOffsets(const Entry* e, CARDStat* stat) {
    u32 offset = e->iconAddr;
    if (offset == 0xFFFFFFFF) {
        stat->bannerFormat = 0;
        stat->iconFormat = 0;
        stat->iconSpeed = 0;
        offset = 0;
    }
    switch (stat->bannerFormat & CARD_STAT_ICON_MASK) {
    case CARD_STAT_ICON_C8:
        stat->offsetBanner = offset;
        offset += 96 * 32;
        stat->offsetBannerTlut = offset;
        offset += 2 * 256;
        break;
    case CARD_STAT_BANNER_RGB5A3:
        stat->offsetBanner = offset;
        offset += 2 * 96 * 32;
        stat->offsetBannerTlut = 0xFFFFFFFF;
        break;
    default:
        stat->offsetBanner = 0xFFFFFFFF;
        stat->offsetBannerTlut = 0xFFFFFFFF;
        break;
    }
    int tlut = 0;
    for (int i = 0; i < 8; i++) {
        switch ((stat->iconFormat >> (2 * i)) & CARD_STAT_ICON_MASK) {
        case CARD_STAT_ICON_C8:
            stat->offsetIcon[i] = offset;
            offset += 32 * 32;
            tlut = 1;
            break;
        case CARD_STAT_ICON_RGB5A3:
            stat->offsetIcon[i] = offset;
            offset += 2 * 32 * 32;
            break;
        default:
            stat->offsetIcon[i] = 0xFFFFFFFF;
            break;
        }
    }
    if (tlut) {
        stat->offsetIconTlut = offset;
        offset += 2 * 256;
    } else {
        stat->offsetIconTlut = 0xFFFFFFFF;
    }
    stat->offsetData = offset;
}

s32 fn_800E4F84(s32 chan, s32 fileNo, CARDStat* stat) { // CARDGetStatus
    s32 r = CheckFileNo(chan, fileNo);
    if (r < 0) {
        return r;
    }
    const Entry* e = &s_dir.entries[fileNo];
    memset(stat, 0, sizeof(*stat));
    memcpy(stat->fileName, e->fileName, NAME_LEN);
    stat->length = e->length;
    stat->time = e->time;
    memcpy(stat->gameName, e->gameName, 4);
    memcpy(stat->company, e->company, 2);
    stat->bannerFormat = e->bannerFormat;
    stat->iconAddr = e->iconAddr;
    stat->iconFormat = e->iconFormat;
    stat->iconSpeed = e->iconSpeed;
    stat->commentAddr = e->commentAddr;
    IconOffsets(e, stat);
    return CARD_RESULT_READY;
}

s32 fn_800E50B0(s32 chan, s32 fileNo, CARDStat* stat, CARDCallback callback) { // CARDSetStatusAsync
    s32 r = CheckFileNo(chan, fileNo);
    if (r < 0) {
        return r;
    }
    Entry* e = &s_dir.entries[fileNo];
    if (!SameGame(e)) {
        return CARD_RESULT_NOPERM;
    }
    if ((stat->iconAddr != 0xFFFFFFFF && stat->iconAddr >= 512) ||
        (stat->commentAddr != 0xFFFFFFFF && stat->commentAddr % SECTOR_SIZE > SECTOR_SIZE - 64)) {
        return CARD_RESULT_FATAL_ERROR;
    }
    e->bannerFormat = stat->bannerFormat;
    e->iconAddr = stat->iconAddr;
    e->iconFormat = stat->iconFormat;
    e->iconSpeed = stat->iconSpeed;
    e->commentAddr = stat->commentAddr;
    e->time = Now();
    port_log("[card] status of file %d set", (int)fileNo);
    return Complete(callback, chan, SaveDir());
}

s32 fn_800E5224(s32 chan, const char* oldName, const char* newName,
                CARDCallback callback) { // CARDRenameAsync
    s32 r = CheckChannel(chan);
    if (r < 0) {
        return r;
    }
    if (strlen(newName) > NAME_LEN) {
        return CARD_RESULT_NAMETOOLONG;
    }
    s32 i = Find(oldName);
    if (i < 0) {
        return CARD_RESULT_NOFILE;
    }
    if (Find(newName) >= 0) {
        return CARD_RESULT_EXIST;
    }
    Entry* e = &s_dir.entries[i];
    char old[NAME_LEN];
    memcpy(old, e->fileName, NAME_LEN);
    memset(e->fileName, 0, NAME_LEN);
    strncpy(e->fileName, newName, NAME_LEN);
    e->time = Now();
    r = SaveDir();
    if (r < 0) {
        memcpy(e->fileName, old, NAME_LEN);
        return r;
    }
    port_log("[card] renamed %s to %s", oldName, newName);
    return Complete(callback, chan, r);
}
