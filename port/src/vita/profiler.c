// Development aid: a sampling profiler for the main thread, for builds configured with
// -DPORT_INSTRUMENT=ON (port/CMakeLists.txt compiles the game, pddi and the renderer with -pg).
// GCC's -pg calls __gnu_mcount_nc at every function entry; that hook preserves every register, so
// the instrumented code behaves as it does without it (-finstrument-functions did not: the decomp
// has register-sensitive spots). There is no exit hook: the shadow call stack of the main thread
// is kept by stack pointer - an entry pops every frame at or below its own sp, which can no longer
// be live. A sampler thread reads it about every millisecond while PORT_PROF=<start s>,<seconds>
// is running and then logs "[prof]" lines: self and inclusive sample counts per function
// (addresses just after each prologue; symbolise with port/tools/profsym.py). "Self" leans
// towards leaves that already returned; inclusive counts are the reliable ones.
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <psp2/kernel/threadmgr.h>

#include "port/platform.h"
#include "vita.h"

#define NOINST __attribute__((no_instrument_function))
#define PROF_DEPTH 256

static uintptr_t s_lo, s_hi; // the main thread's stack
static void* volatile s_stack[PROF_DEPTH];
static uintptr_t s_sp[PROF_DEPTH];
static volatile int s_depth;

NOINST void port_prof_enter(void* fn, uintptr_t sp) {
    if (sp - s_lo >= s_hi - s_lo) {
        return;
    }
    int d = s_depth;
    while (d > 0 && s_sp[d - 1] <= sp) {
        d--;
    }
    if (d < PROF_DEPTH) {
        s_sp[d] = sp;
        s_stack[d] = fn;
        d++;
    }
    s_depth = d;
}

// Entered (from the instrumented function's prologue) with that function's lr pushed and lr = the
// return into the function; returns with lr restored. r0-r3 are preserved (r12 is the scratch for
// the return, as in glibc's version: the -pg call sequence treats it as clobbered).
__asm__(
    ".text\n"
    ".arm\n"
    ".align 2\n"
    ".global __gnu_mcount_nc\n"
    ".type __gnu_mcount_nc, %function\n"
    "__gnu_mcount_nc:\n"
    "    push {r0, r1, r2, r3, r12, lr}\n"
    "    mov r0, lr\n"
    "    add r1, sp, #24\n"
    "    bl port_prof_enter\n"
    "    pop {r0, r1, r2, r3, r12, lr}\n"
    "    mov r12, lr\n"
    "    pop {lr}\n"
    "    bx r12\n"
    ".size __gnu_mcount_nc, .-__gnu_mcount_nc\n"
    ".thumb\n"); // back to the mode GCC compiles this file in

typedef struct {
    void* fn;
    unsigned self, incl;
} Hit;

#define HITS 8192
static Hit s_hits[HITS];
static unsigned s_samples;

NOINST static Hit* Find(void* fn) {
    unsigned h = ((uintptr_t)fn >> 1) * 2654435761u % HITS;
    for (int i = 0; i < HITS; i++) {
        Hit* e = &s_hits[(h + i) % HITS];
        if (e->fn == fn) {
            return e;
        }
        if (!e->fn) {
            e->fn = fn;
            return e;
        }
    }
    return NULL;
}

NOINST static int BySelf(const void* a, const void* b) {
    return (int)((const Hit*)b)->self - (int)((const Hit*)a)->self;
}

NOINST static int ByIncl(const void* a, const void* b) {
    return (int)((const Hit*)b)->incl - (int)((const Hit*)a)->incl;
}

NOINST static int Sampler(SceSize args, void* argp) {
    (void)args;
    const char* spec = *(const char**)argp;
    int start = atoi(spec), secs = 20;
    const char* c = strchr(spec, ',');
    if (c) {
        secs = atoi(c + 1);
    }
    sceKernelDelayThread((SceUInt)start * 1000000u);
    port_log("[prof] sampling for %d s", secs);
    uint64_t end = port_time_us() + (uint64_t)secs * 1000000u;
    void* local[PROF_DEPTH];
    while (port_time_us() < end) {
        sceKernelDelayThread(1000);
        int d = s_depth;
        if (d <= 0) {
            continue;
        }
        if (d > PROF_DEPTH) {
            d = PROF_DEPTH;
        }
        for (int i = 0; i < d; i++) {
            local[i] = s_stack[i];
        }
        s_samples++;
        Hit* top = Find(local[d - 1]);
        if (top) {
            top->self++;
        }
        for (int i = 0; i < d; i++) {
            int seen = 0; // count recursion once
            for (int j = 0; j < i && !seen; j++) {
                seen = local[j] == local[i];
            }
            Hit* e = seen ? NULL : Find(local[i]);
            if (e) {
                e->incl++;
            }
        }
    }
    port_log("[prof] %u samples (depth now %d)", s_samples, s_depth);
    qsort(s_hits, HITS, sizeof(Hit), BySelf);
    for (int i = 0; i < 80 && s_hits[i].self; i++) {
        port_log("[prof] self %p %u %u", s_hits[i].fn, s_hits[i].self, s_hits[i].incl);
    }
    qsort(s_hits, HITS, sizeof(Hit), ByIncl);
    for (int i = 0; i < 150 && s_hits[i].incl; i++) {
        port_log("[prof] incl %p %u %u", s_hits[i].fn, s_hits[i].self, s_hits[i].incl);
    }
    return 0;
}

NOINST void vita_profiler_init(void) {
    const char* spec = getenv("PORT_PROF");
    if (!spec) {
        return;
    }
    SceKernelThreadInfo info;
    memset(&info, 0, sizeof(info));
    info.size = sizeof(info);
    if (sceKernelGetThreadInfo(sceKernelGetThreadId(), &info) < 0) {
        return;
    }
    s_lo = (uintptr_t)info.stack;
    s_hi = s_lo + (uintptr_t)info.stackSize;
    SceUID t = sceKernelCreateThread("prof", Sampler, 0x10000100 - 10, 0x4000, 0, 0, NULL);
    if (t >= 0) {
        sceKernelStartThread(t, sizeof(spec), &spec);
    }
    port_log("[prof] main stack %08X-%08X", (unsigned)s_lo, (unsigned)s_hi);
}
