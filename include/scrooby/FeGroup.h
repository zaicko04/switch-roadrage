#ifndef SCROOBY_FEGROUP_H
#define SCROOBY_FEGROUP_H

// FeGroup: implementation of Scrooby::Group, an FeOwner whose bounding box is the union of its
// children's. TU .text 0x80108C48-0x80109430 (inside the provisional unit scrooby/FeGroup.cpp,
// which also holds the FeEntity TU; virtual-base thunks at the end), .data from 0x80246970
// (vtable __vt__7FeGroup; it also emits the weak Scrooby::Group vtable 0x80246BE4 and
// Scrooby::Owner vtable 0x80246C58). Main vtable = FeOwner's 36 slots, no new virtuals.
// Layout: FeOwner 0x0-0x9C (vbptr to FeParent 0x98), vbptr to Scrooby::Group 0x9C, own data 0xA0,
// then the virtual bases Scrooby::Drawable 0xA4, Scrooby::Owner 0xAC, Scrooby::Group 0xB4,
// FeAllocatesMemory 0xC0, FeParent 0xC4; size 0xD4.

#include "scrooby/FeOwner.h"
#include "scrooby/Group.h"

class FeGroup : public virtual Scrooby::Group, public FeOwner {
public:
    FeGroup(const char* name); // 0x80108C48
    virtual ~FeGroup();        // 0x80108DCC

    virtual void GetBoundingBox(int& x1, int& y1, int& x2, int& y2); // +0x30 0x80108EA8
    virtual void fn_8010842C();                                      // +0x7C 0x80109028
    virtual void GetBoundingBoxSize(int& width, int& height);        // +0x2C 0x8010906C

    // Moves the children so that the top-left of their union is the group's origin and moves the
    // group to that point instead (done once, before the first refresh).
    void NormalisePosition(); // 0x801090D8 (name guessed)

    // vbptr to Scrooby::Group 0x9C
    bool m_normalised; // 0xA0
};

#endif
