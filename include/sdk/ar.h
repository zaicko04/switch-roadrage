#ifndef SDK_AR_H
#define SDK_AR_H

// Dolphin SDK AR / ARQ (auxiliary RAM, its allocator and its DMA request queue) types and prototypes (the SDK
// stays linked from asm). Not named in symbols.txt yet: fn_ names with the SDK name in a comment.
#include "sdk/types.h"

#ifdef __cplusplus
extern "C" {
#endif

#define ARQ_TYPE_MRAM_TO_ARAM 0
#define ARQ_TYPE_ARAM_TO_MRAM 1

#define ARQ_PRIORITY_LOW 0
#define ARQ_PRIORITY_HIGH 1

typedef void (*ARQCallback)(u32 pointerToARQRequest);

typedef struct ARQRequest {
    struct ARQRequest* next; // 0x0
    u32 owner;               // 0x4
    u32 type;                // 0x8
    u32 priority;            // 0xC
    u32 source;              // 0x10
    u32 dest;                // 0x14
    u32 length;              // 0x18
    ARQCallback callback;    // 0x1C
} ARQRequest; // 0x20

u32 fn_800DD27C(u32 length);  // ARAlloc
u32 fn_800DD2E4(u32* length); // ARFree

// ARQPostRequest
void fn_800DDFD8(ARQRequest* task, u32 owner, u32 type, u32 priority, u32 source, u32 dest,
                 u32 length, ARQCallback callback);

#ifdef __cplusplus
}
#endif

#endif
