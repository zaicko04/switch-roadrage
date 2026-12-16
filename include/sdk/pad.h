#ifndef SDK_PAD_H
#define SDK_PAD_H

// Dolphin SDK PAD prototypes (the SDK stays linked from asm). Not named in symbols.txt yet: fn_
// names with the SDK name in a comment.
#include "sdk/types.h"

#ifdef __cplusplus
extern "C" {
#endif

#define PAD_MAX_CONTROLLERS 4

#define PAD_ERR_NONE 0
#define PAD_ERR_NO_CONTROLLER -1
#define PAD_ERR_NOT_READY -2
#define PAD_ERR_TRANSFER -3

#define PAD_MOTOR_STOP 0
#define PAD_MOTOR_RUMBLE 1
#define PAD_MOTOR_STOP_HARD 2

#define PAD_CHAN0_BIT 0x80000000

typedef struct PADStatus {
    u16 button;        // 0x0
    s8 stickX;         // 0x2
    s8 stickY;         // 0x3
    s8 substickX;      // 0x4
    s8 substickY;      // 0x5
    u8 triggerLeft;    // 0x6
    u8 triggerRight;   // 0x7
    u8 analogA;        // 0x8
    u8 analogB;        // 0x9
    s8 err;            // 0xA
} PADStatus;

void fn_800DACB8(PADStatus* status);              // PADClamp
void fn_800DB620(u32 mask);                       // PADReset
void fn_800DB720(u32 mask);                       // PADRecalibrate
void fn_800DB824(void);                           // PADInit
void fn_800DBA34(PADStatus* status);              // PADRead
void fn_800DBDE0(s32 chan, u32 command);          // PADControlMotor

#ifdef __cplusplus
}
#endif

#endif
