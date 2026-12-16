#ifndef SDK_OS_H
#define SDK_OS_H

// Dolphin SDK OS / cache prototypes (the SDK stays linked from asm). Names from symbols.txt;
// unnamed ones keep their fn_ names with the SDK name in a comment.
#include "sdk/types.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef s64 OSTime;
typedef u32 OSTick;

// Clocks (dolphin/os.h): the bus clock is read from the boot info at 0x800000F8.
// The SDK declares the bus clock as an absolute-address variable; CW hoists loads of it out of
// loops (GCNManager::Sleep / WaitForController need that form: they redefine OS_BUS_CLOCK as
// __OSBusClock). OS_BUS_CLOCK here reads through a pointer, reloading every use, which is what
// game/gcDisplay.cpp's SwapBuffers needs (it also defines the same macros locally).
#ifdef PORT
extern u32 __OSBusClock; // provided by the port's OS layer
#define OS_BUS_CLOCK __OSBusClock
#else
extern u32 __OSBusClock : 0x800000F8;
#define OS_BUS_CLOCK (*(u32*)0x800000F8)
#endif
#define OS_TIMER_CLOCK (OS_BUS_CLOCK / 4)
#define OSTicksToMicroseconds(ticks) (((ticks) * 8) / (OS_TIMER_CLOCK / 125000))
#define OSTicksToMilliseconds(ticks) ((ticks) / (OS_TIMER_CLOCK / 1000))

OSTime OSGetTime(void);
OSTick OSGetTick(void);
void OSReport(const char* msg, ...);
void* OSGetArenaHi(void);
void* OSGetArenaLo(void);
void OSSetArenaHi(void* addr);
void OSSetArenaLo(void* addr);
u32 OSGetConsoleType(void);
int OSDisableInterrupts(void);
int OSEnableInterrupts(void);
int OSRestoreInterrupts(int level);
void fn_800D18D0(void); // OSYieldThread

// Sound output mode (OS_SOUND_MODE_MONO 0, OS_SOUND_MODE_STEREO 1).
u32 fn_800D0DE4(void);      // OSGetSoundMode
void fn_800D0E64(u32 mode); // OSSetSoundMode

// Reset (dolphin/os/OSReset.h).
typedef void (*OSResetCallback)(void);
OSResetCallback fn_800D0414(OSResetCallback callback); // OSSetResetCallback
int fn_800D0488(void);                                 // OSGetResetButtonState
void OSResetSystem(int reset, u32 resetCode, int forceMenu);

// Stopwatch (dolphin/os/OSStopwatch.h).
typedef struct OSStopwatch {
    char* name;    // 0x0
    OSTime total;  // 0x8
    u32 hits;      // 0x10
    OSTime min;    // 0x18
    OSTime max;    // 0x20
    OSTime last;   // 0x28
    int running;   // 0x30
} OSStopwatch;
void fn_800D10A4(OSStopwatch* sw, char* name); // OSInitStopwatch
void fn_800D10D0(OSStopwatch* sw);             // OSStartStopwatch
OSTime fn_800D110C(OSStopwatch* sw);           // OSCheckStopwatch
void fn_800D117C(OSStopwatch* sw);             // OSResetStopwatch

void DCEnable(void);
void DCFlushRange(void* addr, u32 nBytes);
void fn_800CDF2C(void* addr, u32 nBytes); // DCStoreRange
void DCFlushRangeNoSync(void* addr, u32 nBytes);
void DCInvalidateRange(void* addr, u32 nBytes);

#ifdef __cplusplus
}
#endif

#endif
