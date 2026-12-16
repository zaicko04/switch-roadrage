// Dolphin AR / ARQ for the port: ARAM is a 16 MB host block, and ARAM addresses are offsets into
// it (the audio mixer reads samples through port_aram). Transfers complete at once; the callback
// runs before ARQPostRequest returns (the game only polls the flag it sets).
#include "port/platform.h"
#include "sdk/ar.h"
#include "sdk/os.h"

#include <string.h>

#define ARAM_SIZE (16u << 20)
#define ARAM_USER_BASE 0x4000u // the SDK reserves the first 16 KB for the DSP / audio library

static u8* s_aram;
static u32* s_stack;      // ARAlloc's block stack (the game's storage)
static u32 s_stackLimit;
static u32 s_stackCount;
static u32 s_top;         // next free ARAM address

void* port_aram(u32 address) {
    return s_aram + address;
}

u32 fn_800DD358(u32* stack, u32 numEntries) { // ARInit
    if (!s_aram) {
        s_aram = (u8*)port_arena_alloc(ARAM_SIZE);
        memset(s_aram, 0, ARAM_SIZE);
    }
    s_stack = stack;
    s_stackLimit = numEntries;
    s_stackCount = 0;
    s_top = ARAM_USER_BASE;
    return ARAM_USER_BASE;
}

u32 fn_800DD27C(u32 length) { // ARAlloc
    u32 address = s_top;
    if (s_stackCount >= s_stackLimit || s_top + length > ARAM_SIZE) {
        port_fatal("ARAlloc(0x%x): out of ARAM", (unsigned)length);
    }
    s_stack[s_stackCount++] = length;
    s_top += length;
    return address;
}

u32 fn_800DD2E4(u32* length) { // ARFree: frees the last block
    if (s_stackCount == 0) {
        return s_top;
    }
    u32 size = s_stack[--s_stackCount];
    s_top -= size;
    if (length) {
        *length = size;
    }
    return s_top;
}

void fn_800DDF70(void) {}            // ARQInit
void fn_800DE134(u32 size) { (void)size; } // ARQSetChunkSize

void fn_800DDFD8(ARQRequest* task, u32 owner, u32 type, u32 priority, u32 source, u32 dest,
                 u32 length, ARQCallback callback) { // ARQPostRequest
    task->next = 0;
    task->owner = owner;
    task->type = type;
    task->priority = priority;
    task->source = source;
    task->dest = dest;
    task->length = length;
    task->callback = callback;
    if (type == ARQ_TYPE_MRAM_TO_ARAM) {
        memcpy(s_aram + dest, (void*)(uintptr_t)source, length);
    } else {
        memcpy((void*)(uintptr_t)dest, s_aram + source, length);
    }
    if (callback) {
        int level = OSDisableInterrupts();
        callback((u32)(uintptr_t)task);
        OSRestoreInterrupts(level);
    }
}
