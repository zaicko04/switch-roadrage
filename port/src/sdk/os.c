// Dolphin OS for the port: clocks, arena, interrupts, mutexes, threads, stopwatches, reset.
//
// Threads run on host threads, but the game expects GameCube scheduling: one core, and code
// that holds a mutex or has interrupts disabled is never interleaved with other game code.
// - OSDisableInterrupts is a recursive global lock. Host-side "interrupt" work (audio frames, DVD
//   completions) takes the same lock before calling back into the game.
// - OSMutex is a fair (FIFO ticket) recursive lock. tPlatform keeps the main thread holding one
//   and only lets other threads run in Unlock / OSYieldThread / Lock; FIFO order makes the waiting
//   thread go first, as the GameCube scheduler would.
#include "port/platform.h"
#include "sdk/os.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

u32 __OSBusClock = 162000000; // the GameCube bus clock; the OS timer ticks at a quarter of it

#define ARENA_SIZE (48u << 20)

static PortMutex* s_kernel;       // guards mutex and thread state below
static PortCond* s_kernelChanged; // signalled when a mutex is released
static PortMutex* s_interrupts;   // held while "interrupts are disabled"
static volatile uintptr_t s_interruptOwner;
static char* s_arenaLo;
static char* s_arenaHi;

static void OSPortInit(void) {
    if (s_kernel) {
        return;
    }
    s_kernel = port_mutex_create();
    s_kernelChanged = port_cond_create();
    s_interrupts = port_mutex_create();
}

// --- Init / arena ------------------------------------------------------------------------------
void OSInit(void) {
    OSPortInit();
    if (!s_arenaLo) {
        s_arenaLo = (char*)port_arena_alloc(ARENA_SIZE);
        s_arenaHi = s_arenaLo + ARENA_SIZE;
    }
}

void* OSGetArenaLo(void) {
    OSInit();
    return s_arenaLo;
}

void* OSGetArenaHi(void) {
    OSInit();
    return s_arenaHi;
}

void OSSetArenaLo(void* addr) { s_arenaLo = (char*)addr; }
void OSSetArenaHi(void* addr) { s_arenaHi = (char*)addr; }

// --- Clocks ------------------------------------------------------------------------------------
// OSTime counts timer ticks (40.5 MHz) since 2000-01-01 00:00 local time, like the console clock.
#define TICKS_PER_SECOND 40500000LL
#define UNIX_2000 946684800LL

static long long LocalOffsetSeconds(void) {
    time_t now = time(NULL);
    struct tm local = *localtime(&now);
    struct tm utc = *gmtime(&now);
    local.tm_isdst = 0;
    utc.tm_isdst = 0;
    return (long long)difftime(mktime(&local), mktime(&utc));
}

long long g_portOSTimeCalls; // PORT_SECT log (gcDisplay.cpp)
volatile unsigned char g_portMark; // PORT_MARKS probe (port/mark.h)

// Port-side work that stalls a frame but is not game time (the prewarm drain on a race's first
// frame, gcDisplay.cpp) is taken out of the game's clock, so the next frame's step is a normal
// one. A 1.2 s first step on the Vita dropped the Evergreen start car through the road and onto
// its roof.
static long long s_hiddenUs;
void port_hide_time_us(long long us) {
    __atomic_fetch_add(&s_hiddenUs, us, __ATOMIC_RELAXED);
}

OSTime OSGetTime(void) {
    g_portOSTimeCalls++;
    static long long offset = -1;
    static long long base; // the wall clock minus the (cheaper, monotonic) process clock
    if (offset == -1) {
        offset = LocalOffsetSeconds();
        base = port_unix_time_us() - (long long)port_time_us();
    }
    // The game asks ~50 times a frame; the wall clock costs ~2.3 us a call on the Vita, the
    // process clock ~0.8 us.
    long long us = (long long)port_time_us() - __atomic_load_n(&s_hiddenUs, __ATOMIC_RELAXED) + base +
                   (offset - UNIX_2000) * 1000000LL;
    return us * 81 / 2; // 40.5 ticks per microsecond
}

OSTick OSGetTick(void) {
    return (OSTick)OSGetTime();
}

typedef struct OSCalendarTime {
    int sec, min, hour, mday, mon, year, wday, yday, msec, usec;
} OSCalendarTime;

void fn_800D24D4(OSTime ticks, OSCalendarTime* td) { // OSTicksToCalendarTime
    long long us = ticks * 2 / 81;
    long long secs = us / 1000000;
    time_t t = (time_t)(secs + UNIX_2000);
    struct tm tm = *gmtime(&t); // OSTime is already local time
    td->sec = tm.tm_sec;
    td->min = tm.tm_min;
    td->hour = tm.tm_hour;
    td->mday = tm.tm_mday;
    td->mon = tm.tm_mon;
    td->year = tm.tm_year + 1900;
    td->wday = tm.tm_wday;
    td->yday = tm.tm_yday;
    td->msec = (int)(us / 1000 % 1000);
    td->usec = (int)(us % 1000);
}

// --- Stopwatch ---------------------------------------------------------------------------------
void fn_800D10A4(OSStopwatch* sw, char* name) { // OSInitStopwatch
    sw->name = name;
    sw->total = 0;
    sw->hits = 0;
    sw->min = 0x00000000FFFFFFFFLL;
    sw->max = 0;
    sw->running = 0;
}

void fn_800D10D0(OSStopwatch* sw) { // OSStartStopwatch
    sw->running = 1;
    sw->last = OSGetTime();
}

static void StopStopwatch(OSStopwatch* sw) {
    if (sw->running) {
        OSTime interval = OSGetTime() - sw->last;
        sw->total += interval;
        sw->running = 0;
        sw->hits++;
        if (sw->max < interval) {
            sw->max = interval;
        }
        if (interval < sw->min) {
            sw->min = interval;
        }
    }
}

OSTime fn_800D110C(OSStopwatch* sw) { // OSCheckStopwatch
    OSTime total = sw->total;
    if (sw->running) {
        total += OSGetTime() - sw->last;
    }
    return total;
}

void fn_800D117C(OSStopwatch* sw) { // OSResetStopwatch
    StopStopwatch(sw);
    fn_800D10A4(sw, sw->name);
}

// --- Interrupts and caches ---------------------------------------------------------------------
int OSDisableInterrupts(void) {
    OSPortInit();
    uintptr_t me = port_thread_id();
    if (s_interruptOwner == me) {
        return 0; // already disabled by this thread
    }
    port_mutex_lock(s_interrupts);
    s_interruptOwner = me;
    return 1;
}

int OSEnableInterrupts(void) {
    if (s_interruptOwner == port_thread_id()) {
        s_interruptOwner = 0;
        port_mutex_unlock(s_interrupts);
        return 0;
    }
    return 1;
}

int OSRestoreInterrupts(int level) {
    if (level) {
        return OSEnableInterrupts();
    }
    return s_interruptOwner != port_thread_id();
}

void DCFlushRange(void* addr, u32 nBytes) { (void)addr; (void)nBytes; }
void fn_800CDF2C(void* addr, u32 nBytes) { (void)addr; (void)nBytes; } // DCStoreRange
void DCFlushRangeNoSync(void* addr, u32 nBytes) { (void)addr; (void)nBytes; }
void DCInvalidateRange(void* addr, u32 nBytes) { (void)addr; (void)nBytes; }

// --- Mutexes -----------------------------------------------------------------------------------
// The SDK's OSMutex is 0x18 bytes of kernel state; the port keeps its own state in it.
typedef struct PortOSMutex {
    uintptr_t owner;      // host thread id, 0 when free
    int count;            // recursion depth
    unsigned int next;    // next ticket to hand out
    unsigned int serving; // ticket allowed to take the mutex
    unsigned int unused[2];
} PortOSMutex;

void fn_800CFAE8(PortOSMutex* m) { // OSInitMutex
    OSPortInit();
    memset(m, 0, sizeof(*m));
}

void fn_800CFB20(PortOSMutex* m) { // OSLockMutex
    uintptr_t me = port_thread_id();
    port_mutex_lock(s_kernel);
    if (m->owner == me) {
        m->count++;
    } else {
        unsigned int ticket = m->next++;
        while (m->owner != 0 || m->serving != ticket) {
            port_cond_wait(s_kernelChanged, s_kernel);
        }
        m->owner = me;
        m->count = 1;
    }
    port_mutex_unlock(s_kernel);
}

void fn_800CFBFC(PortOSMutex* m) { // OSUnlockMutex
    uintptr_t me = port_thread_id();
    port_mutex_lock(s_kernel);
    if (m->owner == me && --m->count == 0) {
        m->owner = 0;
        m->serving++;
        port_cond_broadcast(s_kernelChanged);
    }
    port_mutex_unlock(s_kernel);
}

// --- Threads -----------------------------------------------------------------------------------
// The game owns the OSThread storage (0x310 bytes); the port only maps it to a host thread.
typedef struct OSThread OSThread;
typedef struct ThreadSlot {
    OSThread* os;
    uintptr_t host; // host thread id once running
    void* (*func)(void*);
    void* param;
    int suspend;
} ThreadSlot;

#define MAX_THREADS 32
static ThreadSlot s_threads[MAX_THREADS];
static unsigned long long s_mainThread[0x62]; // the boot thread's OSThread

static void* ThreadEntry(void* arg) {
    ThreadSlot* slot = (ThreadSlot*)arg;
    port_mutex_lock(s_kernel);
    slot->host = port_thread_id();
    port_mutex_unlock(s_kernel);
    void* result = slot->func(slot->param);
    port_mutex_lock(s_kernel);
    slot->os = 0;
    slot->host = 0;
    port_mutex_unlock(s_kernel);
    return result;
}

int fn_800D190C(OSThread* thread, void* (*func)(void*), void* param, void* stack, u32 stackSize,
                int priority, unsigned short attr) { // OSCreateThread
    (void)stack;
    (void)priority;
    (void)attr;
    OSPortInit();
    port_mutex_lock(s_kernel);
    ThreadSlot* slot = 0;
    for (int i = 0; i < MAX_THREADS; i++) {
        if (!s_threads[i].os) {
            slot = &s_threads[i];
            break;
        }
    }
    if (!slot) {
        port_fatal("OSCreateThread: more than %d threads", MAX_THREADS);
    }
    slot->os = thread;
    slot->host = 0;
    slot->func = func;
    slot->param = param;
    slot->suspend = 1; // created suspended
    port_mutex_unlock(s_kernel);
    (void)stackSize;
    return 1;
}

int fn_800D1CCC(OSThread* thread) { // OSResumeThread
    int previous = 0;
    ThreadSlot* start = 0;
    port_mutex_lock(s_kernel);
    for (int i = 0; i < MAX_THREADS; i++) {
        if (s_threads[i].os == thread) {
            previous = s_threads[i].suspend;
            if (s_threads[i].suspend > 0 && --s_threads[i].suspend == 0) {
                start = &s_threads[i];
            }
            break;
        }
    }
    port_mutex_unlock(s_kernel);
    if (start) {
        port_thread_create(ThreadEntry, start, 0x10000, "game");
    }
    return previous;
}

OSThread* fn_800D1360(void) { // OSGetCurrentThread
    uintptr_t me = port_thread_id();
    OSThread* found = 0;
    OSPortInit();
    port_mutex_lock(s_kernel);
    for (int i = 0; i < MAX_THREADS; i++) {
        if (s_threads[i].os && s_threads[i].host == me) {
            found = s_threads[i].os;
            break;
        }
    }
    port_mutex_unlock(s_kernel);
    return found ? found : (OSThread*)s_mainThread;
}

void fn_800D18D0(void) { // OSYieldThread
    port_yield();
}

// --- System ------------------------------------------------------------------------------------
static u32 s_soundMode = 1; // stereo

u32 fn_800D0DE4(void) { return s_soundMode; }           // OSGetSoundMode
void fn_800D0E64(u32 mode) { s_soundMode = mode; }      // OSSetSoundMode
unsigned char fn_800D0F08(void) { return 0; }           // OSGetLanguage: English (TODO: setting)

OSResetCallback fn_800D0414(OSResetCallback callback) { // OSSetResetCallback
    static OSResetCallback s_callback;
    OSResetCallback old = s_callback;
    s_callback = callback;
    return old;
}

int fn_800D0488(void) { return 0; } // OSGetResetButtonState: the reset button is never pressed

void OSResetSystem(int reset, u32 resetCode, int forceMenu) {
    port_log("[port] OSResetSystem(%d, %u, %d): exiting", reset, (unsigned)resetCode, forceMenu);
    exit(0);
}

void OSReport(const char* msg, ...) {
    char buf[1024];
    va_list args;
    va_start(args, msg);
    vsnprintf(buf, sizeof(buf), msg, args);
    va_end(args);
    size_t n = strlen(buf);
    if (n && buf[n - 1] == '\n') {
        buf[n - 1] = 0; // port_log ends the line itself
    }
    port_log("%s", buf);
}

// Radical's debug output (radcore/raddebug.h; the functions after the SDK in main.dol).
void fn_801D038C(const char* message) { // debug print
    if (port_fmvtime_on() && strncmp(message, "radMovie: Warning: ", 19) == 0) {
        port_fmvtime_add(message[19] == 'S' ? FMV_SKIP : FMV_DISCARD, 0);
    }
    OSReport("%s", message);
}
void fn_801D03B4(const char* message) { // fatal print + halt
    port_fatal("%s", message);
}
