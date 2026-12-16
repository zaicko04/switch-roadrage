// The FeAllocatesMemory allocators TU: .text 0x8011DE4C-0x8011DF58, .sdata 0x802A4D48-0x802A4D50
// (heap ids), .bss 0x8029A9C8-0x8029A9F0 (bytes per heap).

#include "scrooby/FeAllocatesMemory.h"

extern "C" int lbl_802A4D48 = 0x15;
extern "C" int lbl_802A4D4C = 0x16;
static unsigned int sAllocated[10];
// @data 0x8029A9C8 sAllocated

// 0x8011DE4C
extern "C" void fn_8011DE4C(void* p) {
    delete[] (char*)p;
}

// 0x8011DE6C
extern "C" void* fn_8011DE6C(int heap, unsigned int size) {
    sAllocated[heap] += size;
    return new char[size];
}

// 0x8011DEAC
void* FeAllocatesMemory::operator new(size_t size) {
    sAllocated[2] += size;
    return new char[size];
}

// 0x8011DEE0
void* FeAllocatesMemory::operator new(size_t size, int heap) {
    sAllocated[heap] += size;
    return new char[size];
}

// 0x8011DF1C
// FeAllocatesMemory::operator new[](size_t, int heap) by its use in Pure2D::Core (real name unknown).
extern "C" void* fn_8011DF1C(size_t size, int heap) {
    sAllocated[heap] += size;
    return new char[size];
}
