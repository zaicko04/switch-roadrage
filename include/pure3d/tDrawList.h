#ifndef PURE3D_TDRAWLIST_H
#define PURE3D_TDRAWLIST_H

// pure3d draw list: a depth-sorted list of (drawable, matrix) entries drawn after the opaque
// geometry (used by tCompoundMesh, tCompositeDrawable, tDrawable_5 and Scenegraph). TU
// pure3d/tDrawList.cpp, .text 0x80146390-0x80146A00. The real class name is unknown; the
// symbols use tDrawList. The entry class's RTTI name is DisplayListDrawable; tDrawList::Add's
// symbol still uses the old stand-in name tDrawListEntry (kept here as an incomplete type).
#include "radmath/radmath.hpp"

class tDrawable;

// vtable 0x80252F64 (weak): { GetDrawable, GetMatrix } (both pure); no dtor
class DisplayListDrawable {
public:
    virtual tDrawable* GetDrawable() = 0;         // 0x08
    virtual const rmt::Matrix* GetMatrix() = 0;   // 0x0C
};

class tDrawListEntry; // = DisplayListDrawable (symbol name only)

// size 0x10
class tDrawList {
public:
    tDrawList();                         // 0x80146390
    ~tDrawList();                        // 0x801463AC
    void Display(const rmt::Matrix* m);  // 0x80146400
    void Display();                      // 0x8014655C
    void Add(tDrawListEntry* e);         // 0x801466A4
    void Clear();                        // 0x801466D0
    void Resize(int size);               // 0x80146708
    void Sort();                         // 0x80146760

    int m_size;               // 0x0
    int m_count;              // 0x4
    tDrawListEntry** m_items; // 0x8
    float m_unkC;             // 0xC
};

#endif
