#ifndef RADCORE_RADMEMORY_H
#define RADCORE_RADMEMORY_H

// radcore memory: the memory manager free functions, the allocator / heap / pool interfaces and
// the GameCube build's ExternalMemoryHeap (+ ExternalMemoryObject) and MemoryPool.
// TUs: ExternalMemoryHeap .text 0x801D0844-0x801D1340, ExternalMemoryObject 0x801D1340-0x801D148C,
// memory manager 0x801D148C-0x801D16B0, MemoryPool 0x801D16B0-0x801D1D78.

#include "radcore/radobject.hpp" // radMemoryAllocator, radObject, IRefCount

// Memory manager (radMemoryAlloc & co.). Kept on their fn_ names: many done units call them that
// way. Real radcore names in the comments.
extern "C" {
void fn_801D148C(void* p);                                    // radMemoryFree(void*)
void fn_801D1508(radMemoryAllocator allocator, void* p);      // radMemoryFree(allocator, p)
void* fn_801D1564(radMemoryAllocator allocator, unsigned long size); // radMemoryAlloc
void* fn_801D15B8(radMemoryAllocator allocator, unsigned int size,
                  unsigned int alignment);                    // radMemoryAllocAligned
unsigned int fn_801D1638(unsigned int value, unsigned int alignment); // round up to alignment
void fn_801D1654(radMemoryAllocator allocator, void* p);      // radMemoryFreeAligned
}

// The registered allocators (bss 0x8029FE90, 30 entries), indexed by radMemoryAllocator.
class IRadMemoryAllocator : public IRefCount {
public:
    virtual void* GetMemory(unsigned int size) = 0;                                // 0x10
    virtual void* GetMemoryAligned(unsigned int size, unsigned int alignment) = 0; // 0x14
    virtual void vf18() = 0;                                                       // 0x18
    virtual bool FreeMemory(void* p) = 0; // 0x1C (true when this allocator owned p)
};

class IRadMemoryHeap;
class IRadMemoryPool;

class IRadMemoryObject : public IRefCount {
public:
    virtual void* GetMemoryAddress() = 0;     // 0x10
    virtual unsigned int GetMemorySize() = 0; // 0x14
    virtual IRadMemoryHeap* GetMemoryHeap() = 0; // 0x18
};

// Called when an allocation fails; returning true retries it.
class IRadMemoryHeapCallback {
public:
    virtual bool OnOutOfMemory(IRadMemoryHeap* heap, void* userData) = 0; // 0x8
};

class IRadMemoryHeap : public IRefCount {
public:
    virtual void AllocateObject(IRadMemoryObject** out, unsigned int size, int strategy) = 0; // 0x10
    virtual void AllocateObjectAligned(IRadMemoryObject** out, unsigned int size,
                                       unsigned int alignment, int strategy) = 0;  // 0x14
    virtual void* Allocate(unsigned int size, int strategy) = 0;                    // 0x18
    virtual void* AllocateAligned(unsigned int size, int strategy, unsigned int alignment) = 0; // 0x1C
    virtual bool vf20(void* p) = 0;                                                 // 0x20
    virtual void Free(void* p) = 0;                                                 // 0x24
    virtual void* GetMemory(unsigned int size, int strategy) = 0;                   // 0x28
    virtual void FreeMemory(void* p) = 0;                                           // 0x2C
    virtual void GetStatus(unsigned int* freeBytes, unsigned int* largestFree,
                           unsigned int* numAllocated) = 0;                         // 0x30
    virtual unsigned int GetSize() = 0;                                             // 0x34
    virtual void vf38() = 0;                                                        // 0x38
    virtual bool vf3C() = 0;                                                        // 0x3C
    virtual void SetCallback(IRadMemoryHeapCallback* callback, void* userData) = 0; // 0x40
    virtual void ClearCallback() = 0;                                               // 0x44
};

class ExternalMemoryHeap;

// One block of an ExternalMemoryHeap (free when m_refCount is 0).
class ExternalMemoryObject : public IRadMemoryObject, public radObject {
public:
    virtual void AddRef();
    virtual void Release();
    virtual void* GetMemoryAddress();
    virtual unsigned int GetMemorySize();
    virtual IRadMemoryHeap* GetMemoryHeap();

    ExternalMemoryObject(ExternalMemoryHeap* heap, unsigned int refCount, unsigned int address,
                         unsigned int size, ExternalMemoryObject* next, ExternalMemoryObject* prev);
    virtual ~ExternalMemoryObject();

    unsigned int m_refCount;      // 0xC
    unsigned int m_address;       // 0x10 block start
    unsigned int m_size;          // 0x14 block size
    unsigned int m_requestedSize; // 0x18
    unsigned int m_alignedAddress; // 0x1C
    ExternalMemoryHeap* m_heap;   // 0x20
    ExternalMemoryObject* m_next; // 0x24
    ExternalMemoryObject* m_prev; // 0x28
};

// A heap that manages memory it doesn't own (e.g. ARAM): a list of ExternalMemoryObject blocks.
class ExternalMemoryHeap : public IRadMemoryHeap, public radObject {
public:
    virtual void AddRef();
    virtual void Release();
    virtual void AllocateObject(IRadMemoryObject** out, unsigned int size, int strategy);
    virtual void AllocateObjectAligned(IRadMemoryObject** out, unsigned int size,
                                       unsigned int alignment, int strategy);
    virtual void* Allocate(unsigned int size, int strategy);
    virtual void* AllocateAligned(unsigned int size, int strategy, unsigned int alignment);
    virtual bool vf20(void* p);
    virtual void Free(void* p);
    virtual void* GetMemory(unsigned int size, int strategy);
    virtual void FreeMemory(void* p);
    virtual void GetStatus(unsigned int* freeBytes, unsigned int* largestFree,
                           unsigned int* numAllocated);
    virtual unsigned int GetSize() { return m_size; }
    virtual void vf38();
    virtual bool vf3C() { return true; }
    virtual void SetCallback(IRadMemoryHeapCallback* callback, void* userData);
    virtual void ClearCallback();

    static void* operator new(unsigned long size, radMemoryAllocator allocator);
    static void operator delete(void* p) { fn_801D148C(p); }

    void Initialize(unsigned int address, unsigned int size, radMemoryAllocator allocator);
    ExternalMemoryHeap();
    virtual ~ExternalMemoryHeap();

    ExternalMemoryObject* AllocateBlock(unsigned int size, unsigned int alignment, int strategy);
    ExternalMemoryObject* FindFirstFit(unsigned int size, unsigned int alignment);
    ExternalMemoryObject* FindBestFit(unsigned int size, unsigned int alignment);
    ExternalMemoryObject* FindLastFit(unsigned int size, unsigned int alignment);
    ExternalMemoryObject* SplitFront(ExternalMemoryObject* object, unsigned int size,
                                     unsigned int alignment);
    ExternalMemoryObject* SplitBack(ExternalMemoryObject* object, unsigned int size,
                                    unsigned int alignment);
    void FreeObject(ExternalMemoryObject* object);

    unsigned int m_refCount;            // 0xC
    unsigned int m_size;                // 0x10
    IRadMemoryHeapCallback* m_callback; // 0x14
    void* m_userData;                   // 0x18
    ExternalMemoryObject* m_head;       // 0x1C
    ExternalMemoryObject* m_tail;       // 0x20
};

void fn_801D0844(IRadMemoryHeap** out, unsigned int address, unsigned int size,
                 radMemoryAllocator allocator); // create an ExternalMemoryHeap

// Called when a pool runs empty; returning true retries.
class IRadMemoryPoolCallback {
public:
    virtual bool OnOutOfMemory(IRadMemoryPool* pool, void* userData) = 0; // 0x8
};

class IRadMemoryPool : public IRefCount {
public:
    virtual void* GetMemory() = 0;          // 0x10
    virtual void FreeMemory(void* p) = 0;   // 0x14
    virtual void GetStatus(unsigned int* elementSize, unsigned int* numFree,
                           unsigned int* numAllocated) = 0;                         // 0x18
    virtual void SetChildPool(IRadMemoryPool* child) = 0;                           // 0x1C
    virtual void SetCallback(IRadMemoryPoolCallback* callback, void* userData) = 0; // 0x20
    virtual void ClearCallback(IRadMemoryPoolCallback* callback) = 0;                // 0x24
};

// A fixed-size element pool with an optional overflow (child) pool.
class MemoryPool : public IRadMemoryPool {
public:
    virtual void AddRef();
    virtual void Release();
    virtual void* GetMemory();
    virtual void FreeMemory(void* p);
    virtual void GetStatus(unsigned int* elementSize, unsigned int* numFree,
                           unsigned int* numAllocated);
    virtual void SetChildPool(IRadMemoryPool* child);
    virtual void SetCallback(IRadMemoryPoolCallback* callback, void* userData);
    virtual void ClearCallback(IRadMemoryPoolCallback* callback);
    virtual ~MemoryPool();

    // These four are inline, defined at the end of the MemoryPool TU (after their callers, so
    // they are emitted out of line as weak functions there).
    static void* operator new(unsigned long size, radMemoryAllocator allocator);
    static void operator delete(void* p);

    MemoryPool();
    void Initialize(void* memory, unsigned int elementSize, unsigned int numElements,
                    bool flag, int type, radMemoryAllocator allocator);

    bool IsInPool(void* p);
    static unsigned int Align(unsigned int value, unsigned int alignment);

    unsigned int m_first;          // 0x4 first element (aligned)
    unsigned int m_last;           // 0x8 last element
    void** m_freeHead;             // 0xC
    void** m_freeTail;             // 0x10
    IRadMemoryPool* m_child;       // 0x14
    int m_refCount;                // 0x18
    unsigned int m_elementSize;    // 0x1C requested element size
    unsigned int m_alignedSize;    // 0x20 element size rounded up to 32
    unsigned int m_alignedWords;   // 0x24 (m_alignedSize - 4) / 4
    unsigned int m_numElements;    // 0x28
    bool m_unk2C;                  // 0x2C
    int m_type;                    // 0x30 (2: count the free list in GetStatus)
    unsigned int m_memorySize;     // 0x34
    void* m_memory;                // 0x38
    IRadMemoryPoolCallback* m_callback; // 0x3C
    void* m_userData;              // 0x40
    unsigned int m_numFree;        // 0x44
    unsigned int m_numAllocated;   // 0x48
};

void fn_801D16B0(IRadMemoryPool** out, unsigned int elementSize, unsigned int numElements,
                 bool flag, int type, radMemoryAllocator allocator); // create a MemoryPool

#endif
