#ifndef PURE3D_UTILITY_H
#define PURE3D_UTILITY_H

// pure3d utility TU (src/pure3d/utility.cpp, .text 0x801633CC-0x80163530): UCS-2 helpers, the
// file-open helper and the pure3d temporary-heap allocator hooks (.sdata 0x802A5E80/0x802A5E84).
// Real names unknown; declared on their addresses.
class tFile;

extern "C" int fn_801633CC(const unsigned short* s);                       // UCS-2 strlen
extern "C" int fn_801633F0(const char* src, unsigned short* dst, int max); // char -> UCS-2 copy
extern "C" tFile* fn_80163438(const char* name, bool sync);                // new tFileFTT(name, sync)
extern "C" void* fn_80163498(unsigned long size);                          // default alloc (new char[])
extern "C" void fn_801634B8(void* p);                                      // default free (delete[])
extern "C" void* fn_801634D8(unsigned long size);                          // temporary-heap alloc
extern "C" void fn_80163500(void* p);                                      // temporary-heap free

#endif
