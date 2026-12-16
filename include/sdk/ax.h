#ifndef SDK_AX_H
#define SDK_AX_H

// Dolphin SDK AX (audio DSP voice library) and AXFX prototypes (the SDK stays linked from asm).
// The functions are unnamed in symbols.txt and keep their fn_ names; the SDK name is in the
// comment. Structures follow dolphin/ax.h of the SDK this game links (AXVPB.pb at 0x138:
// pb.state at 0x146 and pb.addr.currentAddressHi/Lo at 0x1B2/0x1B4, as the radsound voice
// reads them).
#include "sdk/types.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct _AXPBMIX {
    u16 vL;          // 0x0
    u16 vDeltaL;     // 0x2
    u16 vR;          // 0x4
    u16 vDeltaR;     // 0x6
    u16 vAuxAL;      // 0x8
    u16 vDeltaAuxAL; // 0xA
    u16 vAuxAR;      // 0xC
    u16 vDeltaAuxAR; // 0xE
    u16 vAuxBL;      // 0x10
    u16 vDeltaAuxBL; // 0x12
    u16 vAuxBR;      // 0x14
    u16 vDeltaAuxBR; // 0x16
    u16 vAuxBS;      // 0x18
    u16 vDeltaAuxBS; // 0x1A
    u16 vS;          // 0x1C
    u16 vDeltaS;     // 0x1E
    u16 vAuxAS;      // 0x20
    u16 vDeltaAuxAS; // 0x22
} AXPBMIX;

typedef struct _AXPBITD {
    u16 flag;         // 0x0
    u16 bufferHi;     // 0x2
    u16 bufferLo;     // 0x4
    u16 shiftL;       // 0x6
    u16 shiftR;       // 0x8
    u16 targetShiftL; // 0xA
    u16 targetShiftR; // 0xC
} AXPBITD;

typedef struct _AXPBUPDATE {
    u16 updNum[5]; // 0x0
    u16 dataHi;    // 0xA
    u16 dataLo;    // 0xC
} AXPBUPDATE;

typedef struct _AXPBDPOP {
    s16 aL;      // 0x0
    s16 aAuxAL;  // 0x2
    s16 aAuxBL;  // 0x4
    s16 aR;      // 0x6
    s16 aAuxAR;  // 0x8
    s16 aAuxBR;  // 0xA
    s16 aS;      // 0xC
    s16 aAuxAS;  // 0xE
    s16 aAuxBS;  // 0x10
} AXPBDPOP;

typedef struct _AXPBVE {
    u16 currentVolume; // 0x0
    s16 currentDelta;  // 0x2
} AXPBVE;

typedef struct _AXPBFIR {
    u16 numCoefs; // 0x0
    u16 coefsHi;  // 0x2
    u16 coefsLo;  // 0x4
} AXPBFIR;

typedef struct _AXPBADDR {
    u16 loopFlag;         // 0x0
    u16 format;           // 0x2
    u16 loopAddressHi;    // 0x4
    u16 loopAddressLo;    // 0x6
    u16 endAddressHi;     // 0x8
    u16 endAddressLo;     // 0xA
    u16 currentAddressHi; // 0xC
    u16 currentAddressLo; // 0xE
} AXPBADDR;

typedef struct _AXPBSRC {
    u16 ratioHi;            // 0x0
    u16 ratioLo;            // 0x2
    u16 currentAddressFrac; // 0x4
    u16 last_samples[4];    // 0x6
} AXPBSRC;

// The voice parameter block (only up to the address block; the ADPCM / SRC / loop blocks that
// follow are not used by the game code).
typedef struct _AXPB {
    u16 nextHi;     // 0x0
    u16 nextLo;     // 0x2
    u16 currHi;     // 0x4
    u16 currLo;     // 0x6
    u16 srcSelect;  // 0x8
    u16 coefSelect; // 0xA
    u16 mixerCtrl;  // 0xC
    u16 state;      // 0xE (AX_PB_STATE_*)
    u16 type;       // 0x10
    AXPBMIX mix;       // 0x12
    AXPBITD itd;       // 0x36
    AXPBUPDATE update; // 0x44
    AXPBDPOP dpop;     // 0x52
    AXPBVE ve;         // 0x64
    AXPBFIR fir;       // 0x68
    AXPBADDR addr;     // 0x6E
} AXPB;

typedef struct _AXVPB {
    void* next;             // 0x0
    void* prev;             // 0x4
    void* next1;            // 0x8
    u32 priority;           // 0xC
    void (*callback)(void*); // 0x10
    u32 userContext;        // 0x14
    u32 index;              // 0x18
    u32 sync;               // 0x1C
    u32 depop;              // 0x20
    u32 updateMS;           // 0x24
    u32 updateCounter;      // 0x28
    u32 updateTotal;        // 0x2C
    u16* updateWrite;       // 0x30
    u16 updateData[128];    // 0x34
    void* itdBuffer;        // 0x134
    AXPB pb;                // 0x138
} AXVPB;

#define AX_PB_STATE_STOP 0
#define AX_PB_STATE_RUN 1

#define AX_PB_FORMAT_ADPCM 0x00
#define AX_PB_FORMAT_PCM16 0x0A
#define AX_PB_FORMAT_PCM8 0x19

#define AX_SRC_TYPE_LINEAR 1

#define AX_PRIORITY_NODROP 31

typedef void (*AXUserCallback)(void);
typedef void (*AXVoiceCallback)(void* voice);
typedef void (*AXAuxCallback)(void* data, void* context);

void fn_800D27B4(void);                  // AXInit
void fn_800D27E8(void);                  // AXQuit
void fn_800D2AFC(AXVPB* voice);          // AXFreeVoice
AXVPB* fn_800D2B7C(u32 priority, AXVoiceCallback callback, u32 userContext); // AXAcquireVoice
void fn_800D300C(AXAuxCallback callback, void* context); // AXRegisterAuxACallback
void fn_800D3018(AXAuxCallback callback, void* context); // AXRegisterAuxBCallback
AXUserCallback fn_800D3B50(AXUserCallback callback); // AXRegisterCallback
void fn_800D4B98(AXVPB* voice, u32 type);            // AXSetVoiceSrcType
void fn_800D4C5C(AXVPB* voice, u16 state);           // AXSetVoiceState
void fn_800D4CB8(AXVPB* voice, AXPBMIX* mix);        // AXSetVoiceMix
void fn_800D4F14(AXVPB* voice, AXPBVE* ve);          // AXSetVoiceVe
void fn_800D4F6C(AXVPB* voice, AXPBADDR* addr);      // AXSetVoiceAddr
void fn_800D507C(AXVPB* voice, AXPBSRC* src);        // AXSetVoiceSrc
void fn_800D5114(AXVPB* voice, f32 ratio);           // AXSetVoiceSrcRatio

// Called by the radsound HAL system around AXInit / AXQuit and from its AX frame callback
// (library unknown; the 0x800ED424-0x800ED5CC AXFX standard reverb sits right before them).
void fn_800ED5CC(void); // (init)
void fn_800ED6CC(void); // (quit; empty)
void fn_800ED6D0(void); // (per audio frame update)

// AXFX standard reverb (dolphin/axfx.h). The work area is opaque here.
typedef struct AXFX_REVSTD_WORK {
    u8 m_pad[0x13C];
} AXFX_REVSTD_WORK;

typedef struct AXFX_REVERBSTD {
    AXFX_REVSTD_WORK rv; // 0x0
    u8 tempDisableFX;    // 0x13C
    f32 coloration;      // 0x140
    f32 mix;             // 0x144
    f32 time;            // 0x148
    f32 damping;         // 0x14C
    f32 preDelay;        // 0x150
} AXFX_REVERBSTD;

int fn_800ED424(AXFX_REVERBSTD* reverb);                // AXFXReverbStdInit
int fn_800ED490(AXFX_REVERBSTD* reverb);                // AXFXReverbStdShutdown
int fn_800ED4DC(AXFX_REVERBSTD* reverb);                // AXFXReverbStdSettings
void fn_800ED54C(void* data, void* context);            // AXFXReverbStdCallback

#ifdef __cplusplus
}
#endif

#endif
