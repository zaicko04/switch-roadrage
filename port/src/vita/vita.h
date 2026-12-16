// Internals of the Vita backend (port/src/vita), shared between its files.
#ifndef PORT_VITA_H
#define PORT_VITA_H

#ifdef __cplusplus
extern "C" {
#endif

// Everything the port keeps on the memory card: the disc's files (data/), saves (save/), the
// log, crash records, shader cache and the development switches (env.txt, run_seconds).
#define VITA_DIR "ux0:data/roadrage"

// install_ui.c: the disc installer at boot (port/disc_install.h) with its own screens. Returns 0
// when the game can't start (no game files and no usable disc image; the player was told).
int vita_disc_install(void);
// Draws a title and text into fb (a 960x544 display buffer, stride 960) and shows it.
void vita_notice(void* fb, const char* title, const char* text);
// platform_vita.c: the log file (log.txt), opened first thing in main.
void vita_log_open(void);
void vita_log_sync(void); // pushes the log to the card (the crash handler and exits call it)

// crash.c: kubridge exception handlers that write crash.txt and end the process, so a crash
// needs no one to close the system's error dialog. Returns 0 without kubridge.skprx.
int vita_crash_init(void);
// Hang watchdog: if no frame is presented for a while, writes crash.txt with every registered
// thread's state and the code addresses on its stack (the app keeps running; vita_run.py ends it).
void vita_watchdog_start(void);
extern volatile unsigned vita_present_count; // frames queued for display (the watchdog's pulse)
void vita_watch_thread(const char* name); // call on each thread that should be in the record
int vita_aux_cores(void);         // PORT_AUXCORES=1 (platform_vita.c)
extern volatile unsigned vita_crash_frame; // bumped per presented frame (gfx), for the record
// Appends "name cpu-ms@core" per registered thread: CPU time each used since the last call.
void vita_thread_cpu_report(char* out, int size);
// profiler.c: starts the sampling profiler when PORT_PROF is set (instrumented builds only).
void vita_profiler_init(void);
// gfx_gxm.c: lets the submission thread finish its frame and gives it no more (before an exit:
// the process torn down under a running sceGxmEndScene faulted on that thread).
void vita_gfx_stop(void);

#ifdef __cplusplus
}
#endif

#endif
