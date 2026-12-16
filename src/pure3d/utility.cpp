// UNIT-NOTE: the pure3d utility TU: .text 0x801633CC-0x80163530 (UCS-2 helpers, file open, the
// pure3d allocator hooks), .sdata 0x802A5E80-0x802A5E88.
#include "pure3d/utility.h"
#include "pure3d/tFileFTT.h"

// 0x801633CC
extern "C" int fn_801633CC(const unsigned short* s) {
    int n = 0;
    while (*s) {
        n++;
        s++;
    }
    return n;
}

// 0x801633F0
extern "C" int fn_801633F0(const char* src, unsigned short* dst, int max) {
    unsigned short* p;
    char c;
    int i;
    p = dst;
    max--;
    i = 0;
    while ((c = *src) != 0) {
        *p = (unsigned char)c;
        src++;
        if (i == max) {
            break;
        }
        p++;
        i++;
    }
    dst[i] = 0;
    return i;
}

// 0x80163438
extern "C" tFile* fn_80163438(const char* name, bool sync) { return new tFileFTT(name, sync); }

// 0x80163498
extern "C" void* fn_80163498(unsigned long size) { return new char[size]; }

// 0x801634B8
extern "C" void fn_801634B8(void* p) { delete[] (char*)p; }

// .sdata 0x802A5E80 / 0x802A5E84: the allocator hooks
extern "C" {
void* (*lbl_802A5E80)(unsigned long size) = fn_80163498;
void (*lbl_802A5E84)(void* p) = fn_801634B8;
}

// 0x801634D8
extern "C" void* fn_801634D8(unsigned long size) { return lbl_802A5E80(size); }

// 0x80163500
extern "C" void fn_80163500(void* p) {
    if (p) {
        lbl_802A5E84(p);
    }
}
