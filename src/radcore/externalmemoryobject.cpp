// UNIT-NOTE: radcore ExternalMemoryObject TU: .text 0x801D1340-0x801D148C,
// .data 0x80262DC4-0x80262E98. No .sdata / .bss / .ctors.

#include "radcore/radmemory.h"
#include "game/GameLoopInfo.h" // fn_80014BE4 / fn_80014C24 (the game's malloc / free)

// @data 0x80205F64 __vt__9IRefCount
// @data 0x80262DC4 __vt__16IRadMemoryObject

// 0x801D1340
void ExternalMemoryObject::AddRef() {
    m_refCount++;
}

// 0x801D1350
void ExternalMemoryObject::Release() {
    if (m_refCount == 1) {
        m_heap->FreeObject(this);
    } else {
        m_refCount--;
    }
}

// 0x801D1390
void* ExternalMemoryObject::GetMemoryAddress() {
    return (void*)m_alignedAddress;
}

// 0x801D1398
unsigned int ExternalMemoryObject::GetMemorySize() {
    return m_requestedSize;
}

// 0x801D13A0
IRadMemoryHeap* ExternalMemoryObject::GetMemoryHeap() {
    return m_heap;
}

// 0x801D13A8
ExternalMemoryObject::ExternalMemoryObject(ExternalMemoryHeap* heap, unsigned int refCount,
                                           unsigned int address, unsigned int size,
                                           ExternalMemoryObject* next, ExternalMemoryObject* prev)
    : m_refCount(refCount), m_address(address), m_size(size), m_requestedSize(0),
      m_alignedAddress(0), m_heap(heap), m_next(next), m_prev(prev) {
}

// 0x801D1410
ExternalMemoryObject::~ExternalMemoryObject() {
}

// @rename 0x801D1484 @4@__dt__20ExternalMemoryObjectFv
