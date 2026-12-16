#ifndef SDK_VI_H
#define SDK_VI_H

// Dolphin SDK VI prototypes (the SDK stays linked from asm). Not named in symbols.txt yet: fn_
// names with the SDK name in a comment.
#include "sdk/gx.h"

#ifdef __cplusplus
extern "C" {
#endif

void fn_800D972C(void);                        // VIInit
void fn_800D9BA4(void);                        // VIWaitForRetrace
void fn_800DA06C(const GXRenderModeObj* rm);   // VIConfigure
void fn_800DA808(void);                        // VIFlush
void fn_800DA924(void* fb);                    // VISetNextFrameBuffer
void fn_800DA990(GXBool black);                // VISetBlack

extern GXRenderModeObj lbl_80244818;           // the PAL 528-line render mode (GXNtsc480IntDf-style)

#ifdef __cplusplus
}
#endif

#endif
