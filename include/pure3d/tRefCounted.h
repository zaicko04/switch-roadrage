#ifndef PURE3D_TREFCOUNTED_H
#define PURE3D_TREFCOUNTED_H

// pure3d tRefCounted: ctor 0x8015A45C, dtor 0x8015A474, Release 0x8015A4C0 (not yet named; it
// compares the count unsigned: `(unsigned)m_refCount < 2` deletes).
// vtable { dtor }; size 0x8.
//
// Older TODO(header) copies in game headers use the same guard (PURE3D_TREFCOUNTED_TODO) and the
// same layout, without the Release() inline; whichever comes first wins.
#ifndef PURE3D_TREFCOUNTED_TODO
#define PURE3D_TREFCOUNTED_TODO
class tRefCounted;
extern "C" void fn_8015A4C0(tRefCounted* obj); // tRefCounted::Release

class tRefCounted {
public:
    tRefCounted();
    virtual ~tRefCounted();
    void AddRef() { m_refCount++; }
    void Release() { fn_8015A4C0(this); }

    // pure3d's release-and-clear helper: tRefCounted::Release(ptr) releases (if set) and nulls ptr.
    template <class T>
    static void Release(T*& object) {
        if (object) {
            object->Release();
            object = 0;
        }
    }

    int m_refCount; // 0x4
};
#endif

#endif
