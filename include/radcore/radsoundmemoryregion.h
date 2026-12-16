#ifndef RADCORE_RADSOUNDMEMORYREGION_H
#define RADCORE_RADSOUNDMEMORYREGION_H

// radsound HAL memory regions: a tree of sound memory (ARAM on the GameCube) areas, each managed
// by an external memory heap. The root region covers the whole sound memory; child regions are
// carved out of their parent's heap. Portable code.
//
// TU radsoundmemoryregion.cpp: .text 0x801EFD84-0x801F0640 (provisional radSoundMemoryRegion,
// which starts with the tail of the radsoundheader.cpp TU), .data 0x80267858-0x802679B8,
// .sdata 0x802A8840 (alignment), .sbss 0x802A9B38 (root region).

#include "radcore/radsoundhal.h"      // IRadSoundHalMemoryRegion
#include "radcore/ref.hpp"            // ref<T>
#include "radcore/radmemory.h"        // IRadMemoryHeap, IRadMemoryObject, fn_801D0844
#include "radcore/radcementlibrary.h" // fn_801D038C (debug print)

class radSoundMemoryRegion : public IRadSoundHalMemoryRegion, public radRefCount {
public:
    virtual void AddRef();
    virtual void Release();

    radSoundMemoryRegion();

    virtual IRadSoundHalMemoryRegion* CreateChildRegion(unsigned int size);
    void InitializeHeap(unsigned int address, unsigned int size);
    void InitializeChild(radSoundMemoryRegion* parent, IRadMemoryObject* object);
    virtual ~radSoundMemoryRegion();
    virtual void CreateMemoryObject(IRadMemoryObject** object, unsigned int size);
    virtual unsigned int GetSize();
    virtual IRadSoundHalMemoryRegion* GetParent();
    virtual IRadSoundHalMemoryRegion* GetFirstChild();
    virtual IRadSoundHalMemoryRegion* GetNextChild(IRadSoundHalMemoryRegion* child);
    virtual void GetStats(unsigned int* freeBytes, unsigned int* numObjects,
                          unsigned int* largestFree, bool recursive);
    void AddStats(unsigned int* freeBytes, unsigned int* numObjects, unsigned int* largestFree,
                  bool recursive);

    static unsigned int s_alignment;            // .sdata 0x802A8840 (1)
    static radSoundMemoryRegion* s_pRootRegion; // .sbss 0x802A9B38

    radSoundMemoryRegion* m_pNextSibling;     // 0x10
    radSoundMemoryRegion* m_pPrevSibling;     // 0x14
    radSoundMemoryRegion* m_pFirstChild;      // 0x18
    ref<radSoundMemoryRegion> m_xParent;      // 0x1C
    ref<IRadMemoryObject> m_xMemoryObject;    // 0x20 (the parent heap's block; 0 for the root)
    ref<IRadMemoryHeap> m_xHeap;              // 0x24
};

// Kept on their fn_ names: the not yet decompiled HAL system calls them so.
extern "C" {
void fn_801EFD84(); // empty
void fn_801EFD88(unsigned int address, unsigned int size, unsigned int alignment,
                 radMemoryAllocator allocator); // radSoundMemoryRegionInitialize (root region)
void fn_801EFE0C(); // radSoundMemoryRegionTerminate
IRadSoundHalMemoryRegion* fn_801EFEA0(); // root region
}

#endif
