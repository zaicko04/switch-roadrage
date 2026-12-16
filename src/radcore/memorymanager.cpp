// UNIT-NOTE: radcore memory manager TU (radMemoryAlloc/Free & co.): .text 0x801D148C-0x801D16B0,
// .bss 0x8029FE90 (0x78, the registered allocators). No .data / .sdata / .ctors.

#include "radcore/radmemory.h"
#include "game/GameLoopInfo.h" // fn_80014BE4 / fn_80014C24 (the game's malloc / free)

// @data 0x8029FE90 lbl_8029FE90

#pragma auto_inline off

extern "C" {

IRadMemoryAllocator* lbl_8029FE90[30]; // the registered allocators (radMemoryAllocator index)

// 0x801D148C
void fn_801D148C(void* p) {
    for (unsigned int i = 0; i < 30; i++) {
        if (lbl_8029FE90[i] != 0 && lbl_8029FE90[i]->FreeMemory(p)) {
            return;
        }
    }
    fn_80014C24(p);
}

// 0x801D1508
void fn_801D1508(radMemoryAllocator allocator, void* p) {
    if (lbl_8029FE90[allocator] != 0) {
        if (!lbl_8029FE90[allocator]->FreeMemory(p)) {
            return; // (a failed free is ignored)
        }
    } else {
        fn_80014C24(p);
    }
}

// 0x801D1564
void* fn_801D1564(radMemoryAllocator allocator, unsigned long size) {
    if (lbl_8029FE90[allocator] != 0) {
        return lbl_8029FE90[allocator]->GetMemory(size);
    }
    return fn_80014BE4(size);
}

// 0x801D15B8
void* fn_801D15B8(radMemoryAllocator allocator, unsigned int size, unsigned int alignment) {
    if (lbl_8029FE90[allocator] != 0) {
        return lbl_8029FE90[allocator]->GetMemoryAligned(size, alignment);
    }
    unsigned int p = (unsigned int)fn_80014BE4(size + alignment);
    unsigned int offset = alignment - p % alignment;
    unsigned int aligned = p + offset;
    unsigned int* header = (unsigned int*)aligned - 1; // the unaligned block, for FreeAligned
    *header = p;
    return (void*)aligned;
}

// 0x801D1638
unsigned int fn_801D1638(unsigned int value, unsigned int alignment) {
    unsigned int remainder = value % alignment;
    if (remainder != 0) {
        value += alignment - remainder;
    }
    return value;
}

// 0x801D1654
void fn_801D1654(radMemoryAllocator allocator, void* p) {
    if (p != 0) {
        if (lbl_8029FE90[allocator] != 0) {
            lbl_8029FE90[allocator]->FreeMemory(p);
        } else {
            fn_80014C24(((void**)p)[-1]);
        }
    }
}

} // extern "C"

#pragma auto_inline reset
