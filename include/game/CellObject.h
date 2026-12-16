#ifndef GAME_CELLOBJECT_H
#define GAME_CELLOBJECT_H

// TODO(header): pure3d tRefCounted (ctor 0x8015A45C, dtor 0x8015A474, Release 0x8015A4C0)
#ifndef PURE3D_TREFCOUNTED_TODO
#define PURE3D_TREFCOUNTED_TODO
class tRefCounted {
public:
    tRefCounted();
    virtual ~tRefCounted();
    void AddRef() { m_refCount++; }
    int m_refCount; // 0x4
};
extern "C" void fn_8015A4C0(tRefCounted* obj); // tRefCounted::Release
#endif
// end TODO(header)

class cGridCell;

// A reference-counted object registered in a cGridCell; cells keep them in a doubly linked
// list. vtable 0x8020CCE4. size 0x1C
class CellObject : public tRefCounted {
public:
    CellObject(void* object, unsigned int flags)
        : m_cell(0), m_object(object), m_flags(flags), m_next(0), m_prev(0) {}
    // the dtor is implicit (weak, 0x80054AF8)

    cGridCell* m_cell;     // 0x8
    void* m_object;        // 0xC
    unsigned int m_flags;  // 0x10
    CellObject* m_next;    // 0x14
    CellObject* m_prev;    // 0x18
};

#endif
