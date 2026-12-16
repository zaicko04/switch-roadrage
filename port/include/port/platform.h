// The host interface the port's SDK layer (port/src/sdk) runs on. One implementation per target:
// port/src/pc (SDL2) now, the Vita one later.
//
// Plain C with scalar and pointer arguments only: on PC the SDK layer is built with the game's
// ABI (-mabi=sysv) and the backend with the toolchain default, and C functions like these are
// called the same way under both. Never pass or return structs by value across this boundary.
#ifndef PORT_PLATFORM_H
#define PORT_PLATFORM_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// --- Diagnostics -------------------------------------------------------------------------------
void port_log(const char* fmt, ...);
void port_fatal(const char* fmt, ...); // logs, then stops the program

// --- Time --------------------------------------------------------------------------------------
uint64_t port_time_us(void);          // monotonic microseconds since an arbitrary start
int64_t port_unix_time_us(void);      // wall clock, microseconds since 1970-01-01 UTC
void port_sleep_us(uint32_t us);
void port_yield(void);

// Movie playback timing (PORT_FMVTIME=1, port/src/sdk/vi.c): per-stage times, logged as "[fmv]"
// every 2 s while a movie plays.
enum {
    FMV_I_BITS, FMV_I_PIX, FMV_P_BITS, FMV_P_PIX, FMV_B_BITS, FMV_B_PIX, // the decoder
    FMV_VIWAIT, FMV_PACK, FMV_CONVERT, FMV_PRESENT, // DisplayFrame: retrace wait, YUY2 pack, to RGB, hand-off
    FMV_SKIP, FMV_DISCARD,                          // radMovie's dropped-frame warnings
    FMV_STAGES
};
int port_fmvtime_on(void);
void port_fmvtime_add(int stage, uint64_t us);

// --- Threads -----------------------------------------------------------------------------------
typedef struct PortThread PortThread;
typedef struct PortMutex PortMutex;
typedef struct PortCond PortCond;

// Starts fn(arg) on a new host thread. The stack size is a hint.
PortThread* port_thread_create(void* (*fn)(void*), void* arg, size_t stack_size, const char* name);
uintptr_t port_thread_id(void); // the calling thread's id (never 0)

PortMutex* port_mutex_create(void); // recursive
void port_mutex_lock(PortMutex* m);
void port_mutex_unlock(PortMutex* m);

// Runs fn(arg, 1) on a helper thread on another core while the caller runs fn(arg, 0), and
// returns once both are done (for splitting short CPU-bound work in two). Backends without a
// helper run both on the caller.
void port_split2(void (*fn)(void* arg, int part), void* arg);

PortCond* port_cond_create(void);
void port_cond_wait(PortCond* c, PortMutex* m); // m locked once by the caller
void port_cond_broadcast(PortCond* c);

// --- Memory ------------------------------------------------------------------------------------
// The block the game's OS arena (OSGetArenaLo/Hi) covers. Aligned to 32 bytes.
void* port_arena_alloc(size_t size);

// --- Audio -------------------------------------------------------------------------------------
// Fills `frames` interleaved stereo frames (L, R) of 16-bit samples. Runs on the audio thread.
typedef void (*PortAudioFill)(int16_t* out, int frames, void* user);

// Starts stereo 16-bit output at `rate` Hz (exactly that rate: the backend converts if the
// device differs). Returns 0 when there is no output device; the game then runs silent.
int port_audio_open(int rate, PortAudioFill fill, void* user);

// --- Files -------------------------------------------------------------------------------------
// The folder holding the disc's file tree (always.rcf, art/, sound/...), without a trailing slash.
const char* port_data_dir(void);

// The folder for save data (the emulated memory card), created if missing; no trailing slash.
const char* port_save_dir(void);

// --- Controllers -------------------------------------------------------------------------------
// One controller as the game sees a GameCube pad (button bits as PAD_BUTTON_*, sticks -128..127
// with up positive, triggers 0..255). Returns 0 if nothing is connected on that channel.
typedef struct PortPad {
    uint16_t buttons;
    int8_t stick_x, stick_y;
    int8_t substick_x, substick_y;
    uint8_t trigger_l, trigger_r;
} PortPad;

int port_pad_read(int chan, PortPad* pad); // also processes pending window/input events
void port_pad_rumble(int chan, int on);

#ifdef __cplusplus
}
#endif

#endif
