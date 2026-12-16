// Crash records through kubridge exception handlers (after the Journey Vita port's vita_crash.c).
//
// On a data abort, prefetch abort or undefined instruction the handler writes ux0:data/roadrage/
// crash.txt (registers, the thread, its stack words) and ends the process, instead of the
// system's crash dialog that waits for a button. It runs on the faulting thread with about
// 0x400 bytes of stack to spare, so it formats into a static buffer with its own hex writer (no
// snprintf) and makes as few calls as it can. The first thread to fault writes the record; any
// other that faults meanwhile waits for the exit.
//
// Symbolising: the record gives pc, lr and the stack words, plus the run-time address of
// vita_crash_init; subtract (anchor - its address in roadrage.elf) to get ELF addresses for
// arm-vita-eabi-addr2line.
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <psp2/io/fcntl.h>
#include <psp2/kernel/processmgr.h>
#include <psp2/kernel/threadmgr.h>

#include "kubridge/kubridge_min.h"
#include "vita.h"
#include "port/platform.h"

volatile unsigned vita_crash_frame;
volatile unsigned vita_present_count;
static SceUID s_fd = -1;
static volatile int s_claimed;
static char s_rec[4096];
static int s_len;
static SceKernelThreadInfo s_thread;

static void PutStr(const char* s) {
    while (*s && s_len < (int)sizeof(s_rec) - 1) {
        s_rec[s_len++] = *s++;
    }
}

static void PutHex(uint32_t v) {
    static const char digits[] = "0123456789abcdef";
    char t[9];
    for (int i = 7; i >= 0; i--, v >>= 4) {
        t[i] = digits[v & 15];
    }
    t[8] = 0;
    PutStr(t);
}

static void PutReg(const char* name, uint32_t v) {
    PutStr(name);
    PutStr("=");
    PutHex(v);
    PutStr(" ");
}

static void Handler(KuKernelExceptionContext* c) {
    if (__atomic_exchange_n(&s_claimed, 1, __ATOMIC_ACQ_REL)) {
        for (;;) {
            sceKernelDelayThread(1000000);
        }
    }
    static const char* const kinds[] = {"data abort", "prefetch abort", "undefined instruction"};
    s_len = 0;
    PutStr("crash: ");
    PutStr(c->exceptionType < 3 ? kinds[c->exceptionType] : "exception");
    PutStr("\n");
    PutReg("pc", c->pc);
    PutReg("lr", c->lr);
    PutReg("sp", c->sp);
    PutReg("far", c->FAR);
    PutReg("fsr", c->FSR);
    PutReg("spsr", c->SPSR);
    PutStr("\n");
    const uint32_t* r = &c->r0;
    static const char* const names[] = {"r0", "r1", "r2", "r3", "r4", "r5", "r6",
                                        "r7", "r8", "r9", "r10", "r11", "r12"};
    for (int i = 0; i < 13; i++) {
        PutReg(names[i], r[i]);
        if (i == 6) {
            PutStr("\n");
        }
    }
    PutStr("\n");
    PutReg("frame", vita_crash_frame);
    PutReg("anchor vita_crash_init", (uint32_t)(uintptr_t)&vita_crash_init);
    PutStr("\n");
    SceUID tid = sceKernelGetThreadId();
    PutReg("thread", (uint32_t)tid);
    memset(&s_thread, 0, sizeof(s_thread));
    s_thread.size = sizeof(s_thread);
    uint32_t lo = 0, hi = 0;
    if (sceKernelGetThreadInfo(tid, &s_thread) >= 0) {
        PutStr(s_thread.name);
        lo = (uint32_t)(uintptr_t)s_thread.stack;
        hi = lo + (uint32_t)s_thread.stackSize;
        PutStr(" stack ");
        PutHex(lo);
        PutStr("-");
        PutHex(hi);
    }
    PutStr("\n");
    // Stack words, only inside the thread's own stack (a bad sp must not fault again here). The
    // debug build keeps frame pointers (r11 in ARM code, r7 in Thumb), so return addresses show
    // up among them.
    uint32_t sp = c->sp & ~3u;
    if (sp >= lo && sp < hi) {
        for (int i = 0; i < 256 && sp + 4 * i + 4 <= hi; i++) {
            if (i % 8 == 0) {
                PutHex(sp + 4 * i);
                PutStr(":");
            }
            PutStr(" ");
            PutHex(((const uint32_t*)(uintptr_t)sp)[i]);
            if (i % 8 == 7) {
                PutStr("\n");
            }
        }
        PutStr("\n");
    } else {
        PutStr("sp outside the thread's stack: no stack words\n");
    }
    PutStr("end\n");
    if (s_fd >= 0) {
        sceIoWrite(s_fd, s_rec, s_len);
        sceIoClose(s_fd);
    }
    vita_log_sync();
    sceKernelExitProcess(0);
    for (;;) {
        sceKernelDelayThread(1000000);
    }
}

// --- Hang watchdog -------------------------------------------------------------------------------
#define WATCH_MAX 48
#define WATCH_SECONDS 25 // longer than the slowest legitimate stall (a first shader compile: 18 s)
static struct {
    SceUID uid;
    const char* name;
} s_watch[WATCH_MAX];
static volatile int s_watchCount;

void vita_watch_thread(const char* name) {
    int i = __atomic_fetch_add(&s_watchCount, 1, __ATOMIC_ACQ_REL);
    if (i < WATCH_MAX) {
        s_watch[i].name = name ? name : "?";
        s_watch[i].uid = sceKernelGetThreadId();
    }
}

void vita_thread_cpu_report(char* out, int size) {
    static uint64_t last[WATCH_MAX];
    SceKernelThreadInfo info;
    int len = 0;
    int n = s_watchCount < WATCH_MAX ? s_watchCount : WATCH_MAX;
    for (int t = 0; t < n && len < size - 48; t++) {
        memset(&info, 0, sizeof(info));
        info.size = sizeof(info);
        if (sceKernelGetThreadInfo(s_watch[t].uid, &info) < 0) {
            continue;
        }
        uint64_t run = info.runClocks;
        len += snprintf(out + len, (size_t)(size - len), " %s %.1f@%d/%x", s_watch[t].name,
                        (double)(run - last[t]) / 1000.0, (int)info.lastExecutedCpuId,
                        (unsigned)info.currentCpuAffinityMask);
        last[t] = run;
    }
    if (len == 0 && size > 0) {
        out[0] = 0;
    }
}

static void WatchDump(void) {
    static SceKernelThreadInfo info;
    uint32_t textLo = (uint32_t)(uintptr_t)&vita_crash_init & 0xFF000000u;
    uint32_t textHi = textLo + 0x01000000u;
    // crash.txt is held open by vita_crash_init (a second open of it fails), so write through that.
    SceUID fd = s_fd;
    if (fd < 0) {
        return;
    }
    sceIoLseek(fd, 0, SCE_SEEK_SET);
    s_len = 0;
    PutStr("hang: no frame presented for a while\n");
    PutReg("frame", vita_crash_frame);
    PutReg("presented", vita_present_count);
    PutReg("anchor vita_crash_init", (uint32_t)(uintptr_t)&vita_crash_init);
    PutStr("\n");
    int n = s_watchCount < WATCH_MAX ? s_watchCount : WATCH_MAX;
    for (int t = 0; t < n; t++) {
        memset(&info, 0, sizeof(info));
        info.size = sizeof(info);
        if (sceKernelGetThreadInfo(s_watch[t].uid, &info) < 0) {
            continue; // ended
        }
        // Code addresses on the stack, from the top (outermost frames) down. Below the live
        // part are stale words from earlier, deeper calls, so the list is a superset.
        PutStr("== thread ");
        PutStr(s_watch[t].name);
        PutStr(" ");
        PutReg("uid", (uint32_t)s_watch[t].uid);
        PutReg("status", info.status);
        PutReg("waitType", info.waitType);
        PutReg("waitId", (uint32_t)info.waitId);
        PutReg("prio", (uint32_t)info.currentPriority);
        PutReg("cpu", (uint32_t)info.lastExecutedCpuId);
        PutReg("runClocksLo", (uint32_t)info.runClocks);
        PutStr("\n");
        sceIoWrite(fd, s_rec, s_len);
        s_len = 0;
        const uint32_t* lo = (const uint32_t*)info.stack;
        const uint32_t* w = (const uint32_t*)((const char*)info.stack + info.stackSize);
        int found = 0;
        while (--w >= lo && found < 400) {
            if (*w >= textLo && *w < textHi && (*w & 1)) { // Thumb return addresses
                PutStr(" ");
                PutHex(*w);
                if (++found % 8 == 0) {
                    PutStr("\n");
                }
                if (s_len > (int)sizeof(s_rec) - 64) {
                    sceIoWrite(fd, s_rec, s_len);
                    s_len = 0;
                }
            }
        }
        PutStr("\n");
        sceIoWrite(fd, s_rec, s_len);
        s_len = 0;
    }
    PutStr("end\n");
    sceIoWrite(fd, s_rec, s_len); // (left open for the crash handler)
    port_log("[watchdog] frame loop stalled for %d s: thread states in crash.txt", WATCH_SECONDS);
    vita_log_sync();
}

static int WatchThread(SceSize args, void* argp) {
    (void)args;
    (void)argp;
    // Fires once when fewer than 5 frames were presented in the last WATCH_SECONDS: a stopped
    // loop, or one crawling (a frame a minute) that a "no frame at all" test would miss.
    static unsigned history[WATCH_SECONDS];
    int seconds = 0, fired = 0;
    for (;;) {
        sceKernelDelayThread(1000000);
        sceKernelPowerTick(SCE_KERNEL_POWER_TICK_DEFAULT); // also during loads (see gfx_gxm.c)
        unsigned now = vita_present_count;
        unsigned then = history[seconds % WATCH_SECONDS];
        history[seconds % WATCH_SECONDS] = now;
        seconds++;
        if (!fired && seconds > WATCH_SECONDS && now - then < 5) {
            fired = 1;
            WatchDump();
        }
    }
    return 0;
}

void vita_watchdog_start(void) {
    SceUID t = sceKernelCreateThread("watchdog", WatchThread, 0x40, 0x4000, 0, 0, NULL);
    if (t >= 0 && sceKernelStartThread(t, 0, NULL) >= 0) {
        port_log("[watchdog] reports a frame loop stalled for %d s", WATCH_SECONDS);
    } else {
        port_log("[watchdog] could not start (0x%08X)", (unsigned)t);
    }
}

int vita_crash_init(void) {
    s_fd = sceIoOpen(VITA_DIR "/crash.txt", SCE_O_WRONLY | SCE_O_CREAT | SCE_O_TRUNC, 0666);
    KuKernelExceptionHandlerOpt opt = {sizeof(opt)};
    int e0 = kuKernelRegisterExceptionHandler(KU_KERNEL_EXCEPTION_TYPE_DATA_ABORT, Handler, NULL, &opt);
    if (e0 >= 0) {
        int e1 = kuKernelRegisterExceptionHandler(KU_KERNEL_EXCEPTION_TYPE_PREFETCH_ABORT, Handler, NULL, &opt);
        int e2 = kuKernelRegisterExceptionHandler(KU_KERNEL_EXCEPTION_TYPE_UNDEFINED_INSTRUCTION, Handler,
                                                  NULL, &opt);
        port_log("[crash] kubridge handlers registered (%08x %08x %08x), anchor vita_crash_init %p",
                 (unsigned)e0, (unsigned)e1, (unsigned)e2, (void*)&vita_crash_init);
        return 1;
    }
    int ea = kuKernelRegisterAbortHandler(Handler, NULL, NULL);
    if (ea >= 0) {
        port_log("[crash] old kubridge (%08x): abort handler only, anchor vita_crash_init %p",
                 (unsigned)e0, (void*)&vita_crash_init);
        return 1;
    }
    port_log("[crash] kubridge not loaded (%08x / %08x): crashes show the system dialog",
             (unsigned)e0, (unsigned)ea);
    return 0;
}
