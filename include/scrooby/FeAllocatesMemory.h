#ifndef SCROOBY_FEALLOCATESMEMORY_H
#define SCROOBY_FEALLOCATESMEMORY_H

// FeAllocatesMemory: empty mix-in giving the Scrooby classes their own heap-tracking
// operator new/delete (virtual base of FeEntity and FeParent). The out-of-line allocators are the
// FeAllocatesMemory TU, src/scrooby/FeAllocatesMemory.cpp (.text 0x8011DE4C-0x8011DF58).
// Units that call operator new(size_t, int) need, until the coordinator's name sync:
//   // @rename 0x8011DEE0 __nw__17FeAllocatesMemoryFUli

typedef unsigned long size_t;

extern "C" void fn_8011DE4C(void* p);                       // free (FeAllocatesMemory::operator delete)
extern "C" void* fn_8011DE6C(int heap, unsigned int size);   // allocate size bytes, counted on heap
extern "C" int lbl_802A4D4C;                                // current Scrooby allocation heap

class FeAllocatesMemory {
public:
    static void* operator new(size_t size);           // 0x8011DEAC
    static void* operator new(size_t size, int heap); // 0x8011DEE0
    static void operator delete(void* p) { fn_8011DE4C(p); }
};

#endif
