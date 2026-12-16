#ifndef RADCORE_RADOBJECT_HPP
#define RADCORE_RADOBJECT_HPP

// radcore object basics: the memory allocator handle, radObject (remembers the allocator it was
// created from), radRefCount (the ref-counted base most radcore / game objects derive from), the
// IMPLEMENT_REFCOUNTED helper, and radKey (the radcore name hash type).
//
// The memory manager functions are kept on their fn_ names (many done units call them that way);
// radcore/radmemory.h declares the whole memory manager.

#include "radcore/IRefCount.h" // IRefCount { AddRef 0x8, Release 0xC }

// Also set the old TODO(header) guard so stale copies (if any are left) are skipped.
#ifndef RADCORE_REFCOUNT_TODO_DECLARED
#define RADCORE_REFCOUNT_TODO_DECLARED
#endif

typedef int radMemoryAllocator;

extern "C" {
void* fn_801D1564(radMemoryAllocator allocator, unsigned long size); // radMemoryAlloc
void fn_801D1508(radMemoryAllocator allocator, void* p);            // radMemoryFree(allocator, p)
void fn_801D148C(void* p);                                          // radMemoryFree(p)
extern radMemoryAllocator lbl_802A9A10; // radObject::s_Allocator
}

class radObject {
public:
    radObject() { m_thisAllocator = lbl_802A9A10; }
    virtual ~radObject() { lbl_802A9A10 = m_thisAllocator; }

    static void* operator new(unsigned long size, radMemoryAllocator allocator) {
        lbl_802A9A10 = allocator;
        return fn_801D1564(allocator, size);
    }
    static void operator delete(void* p) { fn_801D1508(lbl_802A9A10, p); }

    radMemoryAllocator m_thisAllocator; // 0x4
};

class radRefCount : public radObject {
public:
    radRefCount(unsigned int count) : m_refCount(count) {}

    void AddRef() { m_refCount++; }
    void Release() {
        m_refCount--;
        if (m_refCount == 0) {
            m_refCount = 1000;
            delete this;
        }
    }

    int m_refCount; // 0x8
};

#define IMPLEMENT_REFCOUNTED(ClassName)              \
    virtual void AddRef() { radRefCount::AddRef(); } \
    virtual void Release() { radRefCount::Release(); }

#ifndef RADCORE_RADKEY_DEFINED
#define RADCORE_RADKEY_DEFINED
typedef unsigned int radKey;
#endif

// radMakeKey (the name hash) is in radcore/radtypeinfo.h: an inline body here shifts the
// compiler's anonymous label numbers (@N) of every includer.

#endif
