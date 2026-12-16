// R8: AArch32 fault report for RoadRage-NX.
//
// libnx32 calls __libnx_exception_handler32 on its exception stack when a thread faults. The
// handler writes sdmc:/switch/RoadRage-NX/crash.log through an FsFile opened at start-up (no
// newlib stdio or malloc here: the faulting thread may hold their locks), then returns a failure
// so the kernel still ends the process and Atmosphère still writes its own report.
//
// Every code address is also written relative to the module (__start__), so the ELF of the same
// build maps it to a function with addr2line. The stack words that point into the module are
// listed as likely return addresses.
#include <switch.h>
#include <string.h>

extern char __start__[];
extern char __code_end[] __attribute__((weak));
extern char __rodata_start[];

static FsFile crashFile;
static bool crashReady;
static s64 crashOffset;
static char line[160];

void nx_crash_init(void) {
    FsFileSystem *sd = fsdevGetDeviceFileSystem("sdmc");
    if (!sd) return;
    static const char path[] = "/switch/RoadRage-NX/crash.log";
    fsFsDeleteFile(sd, path);
    if (R_FAILED(fsFsCreateFile(sd, path, 0, 0))) return;
    if (R_FAILED(fsFsOpenFile(sd, path, FsOpenMode_Write | FsOpenMode_Append, &crashFile))) return;
    crashReady = true;
}

static char *hex(char *p, u32 v) {
    for (int i = 28; i >= 0; i -= 4) *p++ = "0123456789abcdef"[(v >> i) & 15];
    return p;
}
static char *text(char *p, const char *s) {
    while (*s) *p++ = *s++;
    return p;
}
static void put(char *end) {
    *end++ = '\n';
    if (crashReady && R_SUCCEEDED(fsFileWrite(&crashFile, crashOffset, line, end - line, FsWriteOption_Flush)))
        crashOffset += end - line;
}
static int in_code(u32 a) {
    u32 base = (u32)(uintptr_t)__start__, end = (u32)(uintptr_t)__rodata_start;
    return a >= base && a < end;
}
// "name=XXXXXXXX (+YYYYYYYY)": the module offset only for addresses inside the code.
static char *addr(char *p, const char *name, u32 v) {
    p = text(p, name); p = hex(p, v);
    if (in_code(v & ~1u)) { p = text(p, " (+"); p = hex(p, (v & ~1u) - (u32)(uintptr_t)__start__); *p++ = ')'; }
    return p;
}

Result __libnx_exception_handler32(u32 type, ThreadExceptionInfo32 *info, ThreadExceptionFrame32 *frame) {
    char *p = line;
    p = text(p, "[R8] FAULT type="); p = hex(p, type);
    p = text(p, " class="); p = hex(p, threadExceptionClass32(info));
    p = text(p, " esr="); p = hex(p, info->esr);
    p = text(p, " far="); p = hex(p, info->far);
    put(p);
    p = line; p = addr(p, "pc=", info->pc); p = addr(p, " lr=", info->lr); put(p);
    p = line; p = text(p, "sp="); p = hex(p, info->sp);
    p = text(p, " cpsr="); p = hex(p, info->pstate);
    p = text(p, info->pstate & 0x20 ? " thumb" : " arm");
    p = text(p, " module="); p = hex(p, (u32)(uintptr_t)__start__); put(p);
    for (int i = 0; i < 8; i += 4) {
        p = line;
        for (int j = i; j < i + 4; j++) { p = text(p, " r"); *p++ = '0' + j; *p++ = '='; p = hex(p, info->r[j]); }
        put(p);
    }
    p = line;
    for (int j = 0; j < 5; j++) { p = text(p, j < 2 ? " r" : " r1"); *p++ = '0' + (j < 2 ? 8 + j : j - 2); *p++ = '='; p = hex(p, frame->r8_12[j]); }
    put(p);
    // Return addresses still on the stack: words that point into the code.
    u32 sp = info->sp;
    int found = 0;
    for (int i = 0; i < 512 && found < 24; i++) {
        u32 word;
        u32 at = sp + 4u * i;
        MemoryInfo mi; u32 pi;
        if (R_FAILED(svcQueryMemory(&mi, &pi, at)) || !(mi.perm & Perm_R)) break;
        word = *(const volatile u32 *)(uintptr_t)at;
        if (in_code(word & ~1u)) {
            p = line; p = text(p, "  stack+"); p = hex(p, 4u * i); p = addr(p, " ", word); put(p);
            found++;
        }
    }
    // R12: boot.log lines still in the memory ring (platform.c) when the fault came.
    {
        extern u32 nx_log_unwritten(const char **first, u32 *firstLen, const char **second);
        const char *a, *b; u32 alen, n = nx_log_unwritten(&a, &alen, &b);
        p = text(line, "[R12] log lines not yet in boot.log:"); put(p);
        if (crashReady && n) {
            if (R_SUCCEEDED(fsFileWrite(&crashFile, crashOffset, a, alen, FsWriteOption_Flush))) crashOffset += alen;
            if (n > alen && R_SUCCEEDED(fsFileWrite(&crashFile, crashOffset, b, n - alen, FsWriteOption_Flush))) crashOffset += n - alen;
        }
    }
    p = text(line, "[R8] end of fault report"); put(p);
    if (crashReady) fsFileClose(&crashFile);
    crashReady = false;
    (void)frame;
    return MAKERESULT(Module_Libnx, LibnxError_BadInput); // let the kernel end the process
}
