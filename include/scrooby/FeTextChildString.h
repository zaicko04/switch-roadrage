#ifndef SCROOBY_FETEXTCHILDSTRING_H
#define SCROOBY_FETEXTCHILDSTRING_H

// FeTextChildString: one string of a FeText (the FeText's FeParent children). Abstract; the
// subclasses hold a literal string or a text-bible key. Code in the FeText TU
// (src/scrooby/FeText.cpp): dtor 0x80113D04, vtable __vt__17FeTextChildString 0x80249E04.
// Layout: FeEntity 0x0-0x1C (vbptr 0x8), then the subclass data; virtual base FeAllocatesMemory.

#include "scrooby/FeEntity.h"
#include "scrooby/FeString.h"

class FeTextChildString : public FeEntity {
public:
    FeTextChildString() {}
    virtual ~FeTextChildString(); // 0x80113D04

    virtual FeString GetString() = 0; // +0xC

    // FeAllocatesMemory::operator new(size_t, int heap) (0x8011DEE0) called out of line.
    static void* operator new(size_t size, int heap);
};

#endif
