// Vita entry point: sets up the card folders, the log and the crash handler, then runs the game's
// own main() (game/GameLoopInfo.cpp, renamed RoadRageMain by port/compat.h).
//
// Everything lives in ux0:data/roadrage (vita.h):
//   data/        the disc's file tree (always.rcf, art/, sound/, ...): copied there by hand, or
//                installed at boot from a disc image (*.rvz, *.iso, *.gcm) put in ux0:data/roadrage
//   save/        the emulated memory card
//   log.txt      this run's log; crash.txt a crash record (crash.c)
//   shaders/     the compiled shader cache (gfx_gxm.c)
//   env.txt      optional development switches, one NAME=value per line, set as environment
//                variables (PORT_INPUT, PORT_DRAWTRACE, ... as on PC)
//   run_seconds  optional: end the run after that many seconds (port/tools/vita_run.py writes
//                it), so an unattended run never leaves the game going
// Log markers port/tools/vita_run.py looks for: "[exit]" (a clean end).
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <psp2/io/fcntl.h>
#include <psp2/io/stat.h>
#include <psp2/kernel/processmgr.h>
#include <psp2/kernel/threadmgr.h>
#include <psp2/power.h>

#include "port/platform.h"
#include "vita.h"

// (a C++ function: game/GameLoopInfo.cpp)
int RoadRageMain(int argc, char** argv) __asm__("_Z12RoadRageMainiPPc");

// The game's own heap is its arena (port_arena_alloc); the rest is the port's: textures and
// meshes on the CPU side, the stream buffers, FreeType. 256 MB: the combined world (PORT_WORLD=1)
// holds all six level files (one location needs well under 192 MB); ~28 MB of user memory stays
// free after the graphics heaps.
int _newlib_heap_size_user = 256 * 1024 * 1024;
// The game runs on the main thread; the debug build's frames are big.
unsigned int sceUserMainThreadStackSize = 4 * 1024 * 1024;

static int ReadFile(const char* path, char* buf, int size) {
    SceUID fd = sceIoOpen(path, SCE_O_RDONLY, 0);
    if (fd < 0) {
        return -1;
    }
    int n = sceIoRead(fd, buf, size - 1);
    sceIoClose(fd);
    if (n < 0) {
        return -1;
    }
    buf[n] = 0;
    return n;
}

static void LoadEnv(void) {
    static char text[4096];
    if (ReadFile(VITA_DIR "/env.txt", text, sizeof(text)) <= 0) {
        return;
    }
    char* save = NULL;
    for (char* line = strtok_r(text, "\r\n", &save); line; line = strtok_r(NULL, "\r\n", &save)) {
        char* eq = strchr(line, '=');
        if (line[0] == '#' || !eq) {
            continue;
        }
        *eq = 0;
        setenv(line, eq + 1, 1);
        port_log("[port] env %s=%s", line, eq + 1);
    }
}

static int s_runSeconds;

static int Watchdog(SceSize args, void* argp) {
    (void)args;
    (void)argp;
    sceKernelDelayThread((SceUInt)s_runSeconds * 1000000u);
    vita_gfx_stop();
    port_log("[exit] run_seconds reached (%d)", s_runSeconds);
    vita_log_sync();
    sceKernelExitProcess(0);
    return 0;
}

int main(int argc, char** argv) {
    sceIoMkdir(VITA_DIR, 0777);
    vita_log_open();
    port_log("[port] Simpsons Road Rage (Vita), built " __DATE__ " " __TIME__);
    vita_crash_init();
    vita_watch_thread("main");

    scePowerSetArmClockFrequency(444);
    scePowerSetBusClockFrequency(222);
    scePowerSetGpuClockFrequency(222);
    scePowerSetGpuXbarClockFrequency(166);

    // No game files in data/ yet: install them from a disc image in VITA_DIR (install_ui.c).
    // Before the hang watchdog, which would take the install's minutes without frames for a hang.
    if (!vita_disc_install()) {
        vita_log_sync();
        sceKernelExitProcess(0);
        return 0;
    }
    vita_watchdog_start();

    LoadEnv();
    vita_profiler_init();
    char text[32];
    if (ReadFile(VITA_DIR "/run_seconds", text, sizeof(text)) > 0 && (s_runSeconds = atoi(text)) > 0) {
        port_log("[port] run_seconds %d", s_runSeconds);
        SceUID t = sceKernelCreateThread("watchdog", Watchdog, 0x10000100, 0x4000, 0, 0, NULL);
        if (t >= 0) {
            sceKernelStartThread(t, 0, NULL);
        }
    }

    // stderr catches what the SDK layer prints directly (stub reports and the like).
    freopen(VITA_DIR "/stderr.txt", "w", stderr);
    setvbuf(stderr, NULL, _IONBF, 0);

    int result = RoadRageMain(argc, argv);
    port_log("[exit] the game's main returned %d", result);
    vita_log_sync();
    sceKernelExitProcess(0);
    return 0;
}
