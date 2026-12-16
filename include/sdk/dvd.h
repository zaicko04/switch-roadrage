#ifndef SDK_DVD_H
#define SDK_DVD_H

// Dolphin SDK DVD prototypes (dolphin/dvd.h; the SDK stays linked from asm). The functions have no
// names in symbols.txt yet, so they keep their fn_ names with the SDK name in a comment.
#include "sdk/types.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct DVDCommandBlock {
    char m_opaque[0x30]; // 0x0 (not accessed by the decompiled code)
} DVDCommandBlock;

struct DVDFileInfo;
typedef void (*DVDCallback)(s32 result, struct DVDFileInfo* fileInfo);

// size 0x3C
typedef struct DVDFileInfo {
    DVDCommandBlock cb;   // 0x0
    u32 startAddr;        // 0x30
    u32 length;           // 0x34 (radGcnDVDDrive: 0xFFFFFFFF = slot free)
    DVDCallback callback; // 0x38
} DVDFileInfo;

void fn_800D68F8(void);                                            // DVDInit
int fn_800D64F8(const char* fileName, DVDFileInfo* fileInfo);      // DVDOpen
int fn_800D65C0(DVDFileInfo* fileInfo);                            // DVDClose
int fn_800D6808(DVDFileInfo* fileInfo, void* addr, s32 length, s32 offset, DVDCallback callback,
                s32 prio);                                         // DVDReadAsyncPrio
s32 fn_800D865C(DVDFileInfo* fileInfo);                            // DVDGetCommandBlockStatus
s32 fn_800D86A8(void);                                             // DVDGetDriveStatus

#ifdef __cplusplus
}
#endif

#endif
