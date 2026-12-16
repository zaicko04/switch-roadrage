// UNIT-NOTE: radcore ExternalMemoryHeap TU: .text 0x801D0844-0x801D1340,
// .data 0x80262CA0-0x80262DC4. No .sdata / .bss / .ctors.

#include "radcore/raddispatch.h"
#include "radcore/radmemory.h"
#include "sdk/os.h"

// @data 0x80205F64 __vt__9IRefCount
// @data 0x80262CA0 __vt__14IRadMemoryHeap

// 0x801D0844
void fn_801D0844(IRadMemoryHeap** out, unsigned int address, unsigned int size,
                 radMemoryAllocator allocator) {
    *out = 0;
    ExternalMemoryHeap* heap = new (allocator) ExternalMemoryHeap;
    heap->Initialize(address, size, allocator);
    *out = heap;
}

// 0x801D08B8
void* ExternalMemoryHeap::operator new(unsigned long size, radMemoryAllocator allocator) {
    return fn_801D1564(allocator, size);
}

// 0x801D08E4
void ExternalMemoryHeap::AddRef() {
    m_refCount++;
}

// 0x801D08F4
void ExternalMemoryHeap::Release() {
    m_refCount--;
    if (m_refCount == 0 && m_head == m_tail && m_head->m_refCount == 0) {
        delete this;
    }
}

// 0x801D0960
void ExternalMemoryHeap::AllocateObject(IRadMemoryObject** out, unsigned int size, int strategy) {
    *out = AllocateBlock(size, 4, strategy);
}

// 0x801D0998
void ExternalMemoryHeap::AllocateObjectAligned(IRadMemoryObject** out, unsigned int size,
                                               unsigned int alignment, int strategy) {
    *out = AllocateBlock(size, alignment, strategy);
}

// 0x801D09D4
void* ExternalMemoryHeap::Allocate(unsigned int size, int strategy) {
    ExternalMemoryObject* object = AllocateBlock(size, 4, strategy);
    if (object != 0) {
        return object->GetMemoryAddress();
    }
    return 0;
}

// 0x801D0A1C
void* ExternalMemoryHeap::AllocateAligned(unsigned int size, int strategy, unsigned int alignment) {
    ExternalMemoryObject* object = AllocateBlock(size, alignment, strategy);
    if (object != 0) {
        return object->GetMemoryAddress();
    }
    return 0;
}

// 0x801D0A68
bool ExternalMemoryHeap::vf20(void* p) {
    ExternalMemoryObject* object = m_head;
    while (object->m_address != (unsigned int)p && object != 0) {
        object = object->m_next;
    }
    if (m_refCount == 0 && m_head == m_tail && m_head->m_refCount == 0) {
        return false;
    }
    return true;
}

// 0x801D0AC0
void ExternalMemoryHeap::Free(void* p) {
    ExternalMemoryObject* object = m_head;
    while (object->m_address != (unsigned int)p && object != 0) {
        object = object->m_next;
    }
    if (!(m_refCount == 0 && m_head == m_tail && m_head->m_refCount == 0)) {
        object->Release();
    }
}

// 0x801D0B38
void* ExternalMemoryHeap::GetMemory(unsigned int size, int strategy) {
    return Allocate(size, strategy);
}

// 0x801D0B64
void ExternalMemoryHeap::FreeMemory(void* p) {
    Free(p);
}

// 0x801D0B90
void ExternalMemoryHeap::GetStatus(unsigned int* freeBytes, unsigned int* largestFree,
                                   unsigned int* numAllocated) {
    unsigned int totalFree = 0;
    unsigned int largest = 0;
    unsigned int allocated = 0;
    for (ExternalMemoryObject* object = m_head; object != 0; object = object->m_next) {
        if (object->m_refCount == 0) {
            totalFree += object->m_size;
            if (object->m_size > largest) {
                largest = object->m_size;
            }
        } else {
            allocated++;
        }
    }
    if (freeBytes != 0) {
        *freeBytes = totalFree;
    }
    if (largestFree != 0) {
        *largestFree = largest;
    }
    if (numAllocated != 0) {
        *numAllocated = allocated;
    }
}

// 0x801D0C00
void ExternalMemoryHeap::vf38() {
}

// 0x801D0C04
void ExternalMemoryHeap::SetCallback(IRadMemoryHeapCallback* callback, void* userData) {
    m_callback = callback;
    m_userData = userData;
}

// 0x801D0C10
void ExternalMemoryHeap::ClearCallback() {
    m_callback = 0;
    m_userData = 0;
}

// 0x801D0C20
void ExternalMemoryHeap::Initialize(unsigned int address, unsigned int size,
                                    radMemoryAllocator allocator) {
    m_size = size;
    m_tail = m_head = new (m_thisAllocator) ExternalMemoryObject(this, 0, address, size, 0, 0);
}

// 0x801D0C90
ExternalMemoryHeap::ExternalMemoryHeap()
    : m_refCount(1), m_size(0), m_callback(0), m_userData(0), m_head(0), m_tail(0) {
}

// 0x801D0CF4
ExternalMemoryHeap::~ExternalMemoryHeap() {
    delete m_head;
}

// 0x801D0D88
ExternalMemoryObject* ExternalMemoryHeap::AllocateBlock(unsigned int size, unsigned int alignment,
                                                        int strategy) {
    ExternalMemoryObject* object = 0;
    if (size != 0) {
        do {
            switch (strategy) {
            case 0:
                object = FindFirstFit(size, alignment);
                break;
            case 1:
                object = FindLastFit(size, alignment);
                break;
            case 2:
                object = FindBestFit(size, alignment);
                break;
            }
        } while (object == 0 && m_callback != 0 &&
                 m_callback->OnOutOfMemory(this, m_userData) == true);
    }
    return object;
}

// 0x801D0E68
ExternalMemoryObject* ExternalMemoryHeap::FindFirstFit(unsigned int size, unsigned int alignment) {
    unsigned int needed = size + alignment;
    ExternalMemoryObject* object;
    for (object = m_head; object != 0; object = object->m_next) {
        if (object->m_refCount == 0 && object->m_size >= needed) {
            break;
        }
    }
    if (object != 0) {
        object = SplitFront(object, size, alignment);
    }
    return object;
}

// 0x801D0ED4
ExternalMemoryObject* ExternalMemoryHeap::FindBestFit(unsigned int size, unsigned int alignment) {
    ExternalMemoryObject* best = 0;
    ExternalMemoryObject* object;
    for (object = m_head; object != 0; object = object->m_next) {
        if (object->m_refCount == 0 && object->m_size >= size + alignment) {
            if ((best != 0 && best->m_size > object->m_size) || best == 0) {
                best = object;
            }
        }
    }
    if (best != 0) {
        object = SplitFront(best, size, alignment);
    }
    return object;
}

// 0x801D0F64
ExternalMemoryObject* ExternalMemoryHeap::FindLastFit(unsigned int size, unsigned int alignment) {
    unsigned int needed = size + alignment;
    ExternalMemoryObject* object;
    for (object = m_tail; object != 0; object = object->m_prev) {
        if (object->m_refCount == 0 && object->m_size >= needed) {
            break;
        }
    }
    if (object != 0) {
        object = SplitBack(object, size, alignment);
    }
    return object;
}

// 0x801D0FD0
ExternalMemoryObject* ExternalMemoryHeap::SplitFront(ExternalMemoryObject* object,
                                                     unsigned int size, unsigned int alignment) {
    if (object->m_size == size) {
        object->m_refCount = 1;
    } else {
        ExternalMemoryObject* rest = new (m_thisAllocator)
            ExternalMemoryObject(this, 0, object->m_address + (size + alignment),
                                 object->m_size - (size + alignment), object->m_next, object);
        if (rest != 0) {
            if (object->m_next != 0) {
                object->m_next->m_prev = rest;
            }
            object->m_next = rest;
            object->m_refCount = 1;
            object->m_size = size + alignment;
            object->m_requestedSize = size;
            object->m_alignedAddress = fn_801D1638(object->m_address, alignment);
            if (m_tail == object) {
                m_tail = rest;
            }
        } else {
            return 0;
        }
    }
    return object;
}

// 0x801D10C8
// NONMATCHING: register allocation only (object/total/rest get r29/r30/r31 instead of r31/r29/r30)
ExternalMemoryObject* ExternalMemoryHeap::SplitBack(ExternalMemoryObject* block,
                                                    unsigned int size, unsigned int alignment) {
    ExternalMemoryObject* object = block;
    unsigned int total = size + alignment;
    ExternalMemoryObject* rest;
    if (object->m_size == total) {
        object->m_refCount = 1;
    } else {
        rest = new (m_thisAllocator)
            ExternalMemoryObject(this, 0, object->m_address, object->m_size - total, object,
                                 object->m_prev);
        if (rest != 0) {
            if (object->m_prev != 0) {
                object->m_prev->m_next = rest;
            }
            object->m_address = rest->m_address + rest->m_size;
            object->m_prev = rest;
            object->m_refCount = 1;
            object->m_size = total;
            object->m_requestedSize = size;
            object->m_alignedAddress = fn_801D1638(object->m_address, alignment);
            if (m_head == object) {
                m_head = rest;
            }
        } else {
            return 0;
        }
    }
    return object;
}

// 0x801D11C8
void ExternalMemoryHeap::FreeObject(ExternalMemoryObject* object) {
    object->m_refCount = 0;
    object->m_alignedAddress = 0;
    object->m_requestedSize = 0;

    ExternalMemoryObject* neighbour = object->m_next;
    if (neighbour != 0 && neighbour->m_refCount == 0) {
        object->m_size += neighbour->m_size;
        object->m_next = neighbour->m_next;
        if (neighbour->m_next != 0) {
            neighbour->m_next->m_prev = object;
        }
        if (neighbour == m_tail) {
            m_tail = object;
        }
        delete neighbour;
    }

    if ((neighbour = object->m_prev) != 0 && neighbour->m_refCount == 0) {
        object->m_size += neighbour->m_size;
        object->m_prev = neighbour->m_prev;
        object->m_address = neighbour->m_address;
        if (neighbour->m_prev != 0) {
            neighbour->m_prev->m_next = object;
        }
        if (neighbour == m_head) {
            m_head = object;
        }
        delete neighbour;
    }

    if (m_refCount == 0 && m_head == m_tail) {
        delete this;
    }
}

// @rename 0x801D1328 GetSize__18ExternalMemoryHeapFv
// @rename 0x801D1330 vf3C__18ExternalMemoryHeapFv
// @rename 0x801D1338 @4@__dt__18ExternalMemoryHeapFv
