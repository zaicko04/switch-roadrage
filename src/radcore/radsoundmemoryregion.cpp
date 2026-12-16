// UNIT-NOTE: radcore/radsoundmemoryregion.cpp: .text 0x801EFD84-0x801F0640, .data 0x80267858-0x802679B8,
// .sdata 0x802A8840, .sbss 0x802A9B38.
#include "radcore/radsoundmemoryregion.h"

// @data 0x802A8840 s_alignment__20radSoundMemoryRegion
unsigned int radSoundMemoryRegion::s_alignment = 1;
// @data 0x802A9B38 s_pRootRegion__20radSoundMemoryRegion
radSoundMemoryRegion* radSoundMemoryRegion::s_pRootRegion;

extern "C" {

// 0x801EFD84
void fn_801EFD84() {}

// 0x801EFD88
void fn_801EFD88(unsigned int address, unsigned int size, unsigned int alignment,
                 radMemoryAllocator allocator) {
    radSoundMemoryRegion::s_alignment = alignment;
    radSoundMemoryRegion::s_pRootRegion = new (allocator) radSoundMemoryRegion;
    radSoundMemoryRegion::s_pRootRegion->AddRef();
    radSoundMemoryRegion::s_pRootRegion->InitializeHeap(address, size);
}

}

// 0x801EFDFC
void radSoundMemoryRegion::AddRef() {
    radRefCount::AddRef();
}

extern "C" {

// 0x801EFE0C
void fn_801EFE0C() {
    radSoundMemoryRegion::s_pRootRegion->Release();
    radSoundMemoryRegion::s_pRootRegion = 0;
}

}

// 0x801EFE44
void radSoundMemoryRegion::Release() {
    radRefCount::Release();
}

extern "C" {

// 0x801EFEA0
IRadSoundHalMemoryRegion* fn_801EFEA0() {
    return radSoundMemoryRegion::s_pRootRegion;
}

}

// 0x801EFEA8
radSoundMemoryRegion::radSoundMemoryRegion()
    : radRefCount(0), m_pNextSibling(0), m_pPrevSibling(0), m_pFirstChild(0) {}

inline void radSoundMemoryRegion::InitializeChild(radSoundMemoryRegion* parent,
                                                  IRadMemoryObject* object) {
    m_xParent = parent;
    m_xMemoryObject = object;
    radMemoryAllocator allocator = m_thisAllocator;
    IRadMemoryObject* memory = m_xMemoryObject;
    fn_801D0844(&m_xHeap, (unsigned int)memory->GetMemoryAddress(), memory->GetMemorySize(),
                allocator);
    m_pNextSibling = m_xParent->m_pFirstChild;
    if (m_pNextSibling != 0) {
        m_pNextSibling->m_pPrevSibling = this;
    }
    m_pPrevSibling = 0;
    m_xParent->m_pFirstChild = this;
}

// Out-of-line weak copy (one of the identical ref<T> destructors; which T is a guess).
// @rename 0x801EFF18 __dt__23ref<16IRadMemoryObject>Fv

// 0x801EFF80
// NONMATCHING: regalloc only (this / child and the inlined InitializeChild temporaries)
IRadSoundHalMemoryRegion* radSoundMemoryRegion::CreateChildRegion(unsigned int size) {
    ref<IRadMemoryObject> xObject(0);
    m_xHeap->AllocateObjectAligned(&xObject, size, s_alignment, 0);
    radSoundMemoryRegion* child;
    if (xObject != 0) {
        child = new (m_thisAllocator) radSoundMemoryRegion;
        child->InitializeChild(this, xObject);
    } else {
        child = 0;
        fn_801D038C("radSound: WARNING - Out of memory creating child region\n");
    }
    return child;
}

// @rename 0x801F00F8 __as__23ref<16IRadMemoryObject>FP16IRadMemoryObject
// @rename 0x801F016C __as__27ref<20radSoundMemoryRegion>FP20radSoundMemoryRegion

// 0x801F01E0
void radSoundMemoryRegion::InitializeHeap(unsigned int address, unsigned int size) {
    fn_801D0844(&m_xHeap, address, size, m_thisAllocator);
}

// 0x801F0208
radSoundMemoryRegion::~radSoundMemoryRegion() {
    if (m_xParent != 0) {
        if (m_pPrevSibling != 0) {
            m_pPrevSibling->m_pNextSibling = m_pNextSibling;
        } else {
            m_xParent->m_pFirstChild = m_pNextSibling;
        }
        if (m_pNextSibling != 0) {
            m_pNextSibling->m_pPrevSibling = m_pPrevSibling;
        }
    }
}

// 0x801F0358
void radSoundMemoryRegion::CreateMemoryObject(IRadMemoryObject** object, unsigned int size) {
    m_xHeap->AllocateObjectAligned(object, size, s_alignment, 0);
}

// 0x801F0390
unsigned int radSoundMemoryRegion::GetSize() {
    return m_xHeap->GetSize();
}

// 0x801F03C0
IRadSoundHalMemoryRegion* radSoundMemoryRegion::GetParent() {
    return m_xParent;
}

// 0x801F03C8
IRadSoundHalMemoryRegion* radSoundMemoryRegion::GetFirstChild() {
    return m_pFirstChild;
}

// 0x801F03D0
IRadSoundHalMemoryRegion* radSoundMemoryRegion::GetNextChild(IRadSoundHalMemoryRegion* child) {
    return ((radSoundMemoryRegion*)child)->m_pNextSibling;
}

// 0x801F03D8
void radSoundMemoryRegion::GetStats(unsigned int* freeBytes, unsigned int* numObjects,
                                    unsigned int* largestFree, bool recursive) {
    if (freeBytes != 0) {
        *freeBytes = 0;
    }
    if (numObjects != 0) {
        *numObjects = 0;
    }
    if (largestFree != 0) {
        *largestFree = 0;
    }
    AddStats(freeBytes, numObjects, largestFree, recursive);
}

// 0x801F0428
// NONMATCHING: frame 8 bytes smaller; the target has 8 more bytes below the inlined recursion's
// status locals (an inline-level local after the recursive call?), so all status slots sit 8 higher
void radSoundMemoryRegion::AddStats(unsigned int* freeBytes, unsigned int* numObjects,
                                    unsigned int* largestFree, bool recursive) {
    unsigned int regionFree;
    unsigned int regionLargest;
    unsigned int regionObjects;
    m_xHeap->GetStatus(freeBytes != 0 ? &regionFree : 0, largestFree != 0 ? &regionLargest : 0,
                       numObjects != 0 ? &regionObjects : 0);
    if (freeBytes != 0) {
        *freeBytes += regionFree;
    }
    if (largestFree != 0) {
        *largestFree += regionLargest;
    }
    if (numObjects != 0) {
        *numObjects += regionObjects;
    }
    if (recursive == true) {
        for (IRadSoundHalMemoryRegion* child = GetFirstChild(); child != 0;
             child = GetNextChild(child)) {
            // The original swaps the last two outputs on every level of the recursion.
            ((radSoundMemoryRegion*)child)->AddStats(freeBytes, largestFree, numObjects, recursive);
        }
    }
}

// @rename 0x801F0638 @4@__dt__20radSoundMemoryRegionFv
