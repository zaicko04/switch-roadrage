#ifndef SDK_CARD_H
#define SDK_CARD_H

// Dolphin SDK CARD (memory card) types and prototypes (the SDK stays linked from asm). Not named
// in symbols.txt yet: fn_ names with the SDK name in a comment.
#include "sdk/types.h"

#ifdef __cplusplus
extern "C" {
#endif

#define CARD_RESULT_UNLOCKED 1
#define CARD_RESULT_READY 0
#define CARD_RESULT_BUSY -1
#define CARD_RESULT_WRONGDEVICE -2
#define CARD_RESULT_NOCARD -3
#define CARD_RESULT_NOFILE -4
#define CARD_RESULT_IOERROR -5
#define CARD_RESULT_BROKEN -6
#define CARD_RESULT_EXIST -7
#define CARD_RESULT_NOENT -8
#define CARD_RESULT_INSSPACE -9
#define CARD_RESULT_NOPERM -10
#define CARD_RESULT_LIMIT -11
#define CARD_RESULT_NAMETOOLONG -12
#define CARD_RESULT_ENCODING -13
#define CARD_RESULT_CANCELED -14
#define CARD_RESULT_FATAL_ERROR -128

#define CARD_WORKAREA_SIZE (5 * 8 * 1024)
#define CARD_MAX_FILE 127

#define CARD_STAT_ICON_NONE 0
#define CARD_STAT_ICON_C8 1
#define CARD_STAT_ICON_RGB5A3 2
#define CARD_STAT_ICON_MASK 3
#define CARD_STAT_BANNER_RGB5A3 2
#define CARD_STAT_ANIM_MASK 0x04

typedef void (*CARDCallback)(s32 chan, s32 result);

typedef struct CARDFileInfo {
    s32 chan;       // 0x0
    s32 fileNo;     // 0x4
    s32 offset;     // 0x8
    s32 length;     // 0xC
    u16 iBlock;     // 0x10
    u16 __padding;  // 0x12
} CARDFileInfo;

typedef struct CARDStat {
    char fileName[32];     // 0x0
    u32 length;            // 0x20
    u32 time;              // 0x24
    u8 gameName[4];        // 0x28
    u8 company[2];         // 0x2C
    u8 bannerFormat;       // 0x2E
    u8 __padding;          // 0x2F
    u32 iconAddr;          // 0x30
    u16 iconFormat;        // 0x34
    u16 iconSpeed;         // 0x36
    u32 commentAddr;       // 0x38
    u32 offsetBanner;      // 0x3C
    u32 offsetBannerTlut;  // 0x40
    u32 offsetIcon[8];     // 0x44
    u32 offsetIconTlut;    // 0x64
    u32 offsetData;        // 0x68
} CARDStat;

void fn_800DFB44(void);                                        // CARDInit
s32 fn_800DFD34(s32 chan, s32* bytesNotUsed, s32* filesNotUsed); // CARDFreeBlocks
s32 fn_800DFE84(s32 chan, u32* sectorSize);                    // CARDGetSectorSize
s32 fn_800E2968(s32 chan, CARDCallback callback);              // CARDCheckAsync
s32 fn_800E2990(s32 chan, s32* memSize, s32* sectorSize);      // CARDProbeEx
s32 fn_800E30D8(s32 chan, void* workArea, CARDCallback detachCallback,
                CARDCallback attachCallback);                  // CARDMountAsync
s32 fn_800E3314(s32 chan);                                     // CARDUnmount
s32 fn_800E3B5C(s32 chan, CARDCallback callback);              // CARDFormatAsync
s32 fn_800E3E24(s32 chan, const char* fileName, CARDFileInfo* fileInfo); // CARDOpen
s32 fn_800E3F9C(CARDFileInfo* fileInfo);                       // CARDClose
s32 fn_800E4128(s32 chan, const char* fileName, u32 size, CARDFileInfo* fileInfo,
                CARDCallback callback);                        // CARDCreateAsync
s32 fn_800E4630(CARDFileInfo* fileInfo, void* buf, s32 length, s32 offset,
                CARDCallback callback);                        // CARDReadAsync
s32 fn_800E4998(CARDFileInfo* fileInfo, const void* buf, s32 length, s32 offset,
                CARDCallback callback);                        // CARDWriteAsync
s32 fn_800E4B50(s32 chan, s32 fileNo, CARDCallback callback);  // CARDFastDeleteAsync
s32 fn_800E4C7C(s32 chan, const char* fileName, CARDCallback callback); // CARDDeleteAsync
s32 fn_800E4F84(s32 chan, s32 fileNo, CARDStat* stat);         // CARDGetStatus
s32 fn_800E50B0(s32 chan, s32 fileNo, CARDStat* stat, CARDCallback callback); // CARDSetStatusAsync
s32 fn_800E5224(s32 chan, const char* oldName, const char* newName,
                CARDCallback callback);                        // CARDRenameAsync

#ifdef __cplusplus
}
#endif

#endif
