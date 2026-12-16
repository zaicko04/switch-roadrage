// UNIT-NOTE: radcore MemoryPool TU: .text 0x801D16B0-0x801D1D78,
// .data 0x80262E98-0x80262F00. No .sdata / .bss / .ctors. 0x801D1D78
// (radObjectBTreeNodeStack::~radObjectBTreeNodeStack) is the head of radcore/radobjectbtree.cpp.

#include "radcore/radmemory.h"
#include "game/GameLoopInfo.h" // fn_80014BE4 / fn_80014C24 (the game's malloc / free)

// @data 0x80205F64 __vt__9IRefCount
// @data 0x80262EC4 __vt__14IRadMemoryPool

// 0x801D16B0
void fn_801D16B0(IRadMemoryPool** out, unsigned int elementSize, unsigned int numElements,
                 bool flag, int type, radMemoryAllocator allocator) {
    MemoryPool* pool = new (allocator) MemoryPool;
    pool->Initialize(0, elementSize, numElements, flag, type, allocator);
    *out = pool;
}

// 0x801D1730
MemoryPool::MemoryPool() {
}

// 0x801D1758
void MemoryPool::Initialize(void* memory, unsigned int elementSize, unsigned int numElements,
                            bool flag, int type, radMemoryAllocator allocator) {
    m_memory = memory;
    m_elementSize = elementSize;
    m_numElements = numElements;
    m_unk2C = flag;
    m_type = type;
    m_child = 0;
    m_callback = 0;
    m_refCount = 1;
    m_numFree = m_numElements;
    m_numAllocated = 0;
    m_alignedSize = Align(elementSize, 32);
    m_alignedWords = m_alignedSize - 4;
    m_alignedWords /= 4;
    m_memorySize = m_alignedSize * numElements;
    if (memory == 0) {
        m_memory = fn_801D1564(allocator, m_memorySize);
        memory = m_memory;
    }
    m_first = Align((unsigned int)memory, 32);
    m_freeHead = (void**)m_first;
    unsigned int* p = (unsigned int*)m_first;
    for (unsigned int i = 0; i < m_numElements; i++) {
        *p = (unsigned int)p + m_alignedSize;
        p = (unsigned int*)*p;
    }
    p = (unsigned int*)((unsigned int)p - m_alignedSize);
    *p = 0;
    m_freeTail = (void**)p;
    m_last = (unsigned int)m_freeTail;
}

// 0x801D1870
void* MemoryPool::GetMemory() {
    void** memory = 0;
    for (;;) {
        if (m_freeHead != 0) {
            memory = m_freeHead;
            if (memory == m_freeTail) {
                m_freeTail = 0;
                m_freeHead = 0;
            } else {
                m_freeHead = (void**)*memory;
            }
            *memory = 0;
            AddRef();
            m_numFree--;
            m_numAllocated++;
            break;
        } else if (m_child != 0) {
            memory = (void**)m_child->GetMemory();
            break;
        } else if (m_callback == 0 || !m_callback->OnOutOfMemory(this, m_userData)) {
            break;
        }
    }
    return memory;
}

// 0x801D195C
void MemoryPool::FreeMemory(void* p) {
    if (IsInPool(p)) {
        if (m_freeTail == 0) {
            m_freeHead = (void**)p;
        } else {
            *m_freeTail = p;
        }
        *(void**)p = 0;
        m_freeTail = (void**)p;
        Release();
        m_numFree++;
        m_numAllocated--;
    } else if (m_child != 0) {
        m_child->FreeMemory(p);
    }
}

// 0x801D1A08
void MemoryPool::GetStatus(unsigned int* elementSize, unsigned int* numFree,
                           unsigned int* numAllocated) {
    *elementSize = m_elementSize;
    if (m_type == 2) {
        *numFree = 0;
        for (void** p = m_freeHead; p != 0; p = (void**)*p) {
            (*numFree)++;
        }
        *numAllocated = m_numElements - *numFree;
    } else {
        *numFree = m_numFree;
        *numAllocated = m_numAllocated;
    }
    if (m_child != 0) {
        unsigned int childSize;
        unsigned int childFree;
        unsigned int childAllocated;
        m_child->GetStatus(&childSize, &childFree, &childAllocated);
        *numFree += childFree;
        *numAllocated += childAllocated;
    }
}

// 0x801D1ADC
void MemoryPool::SetChildPool(IRadMemoryPool* child) {
    if (child == 0) {
        if (m_child != 0) {
            if (m_callback != 0) {
                m_child->ClearCallback(m_callback);
            }
            m_child->Release();
        }
    } else {
        child->AddRef();
        if (m_callback != 0) {
            child->SetCallback(m_callback, m_userData);
        }
    }
    m_child = child;
}

// 0x801D1B88
void MemoryPool::SetCallback(IRadMemoryPoolCallback* callback, void* userData) {
    m_callback = callback;
    m_userData = userData;
    if (m_child != 0) {
        m_child->SetCallback(callback, m_userData);
    }
}

// 0x801D1BD0
void MemoryPool::ClearCallback(IRadMemoryPoolCallback* callback) {
    m_callback = 0;
    if (m_child != 0) {
        m_child->ClearCallback(callback);
    }
}

// 0x801D1C10
void MemoryPool::AddRef() {
    m_refCount++;
}

// 0x801D1C20
void MemoryPool::Release() {
    m_refCount--;
    if (m_refCount == 0) {
        delete this;
    }
}

// 0x801D1C70
MemoryPool::~MemoryPool() {
    SetChildPool(0);
    if (m_memory != 0) {
        fn_801D148C(m_memory);
        m_memory = 0;
    }
}

inline void* MemoryPool::operator new(unsigned long size, radMemoryAllocator allocator) {
    return fn_801D1564(allocator, size);
}

inline void MemoryPool::operator delete(void* p) {
    fn_801D148C(p);
}

inline bool MemoryPool::IsInPool(void* p) {
    if ((unsigned int)p >= m_first && (unsigned int)p <= m_last) {
        return true;
    }
    return false;
}

inline unsigned int MemoryPool::Align(unsigned int value, unsigned int alignment) {
    return (value + (alignment - 1)) & ~(alignment - 1);
}

// @rename 0x801D1CF0 __nw__10MemoryPoolFUli
// @rename 0x801D1D1C __dl__10MemoryPoolFPv
// @rename 0x801D1D3C IsInPool__10MemoryPoolFPv
// @rename 0x801D1D64 Align__10MemoryPoolFUiUi
