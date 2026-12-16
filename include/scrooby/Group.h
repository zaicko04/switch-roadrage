#ifndef SCROOBY_GROUP_H
#define SCROOBY_GROUP_H

// Scrooby::Group: a named group of drawables inside a layer. Layout as a standalone object:
// vbptr to Owner @0x0, vptr @0x4, Drawable @0x8, Owner @0x10. As a virtual base it takes 0xC bytes
// (vbptr, vptr, CW displacement word). Vtable 0x80246BE4 (emitted in the FeGroup TU):
// { GetBoundingBoxSize, GetBoundingBox } then the Drawable and Owner parts.

#include "scrooby/Owner.h"

namespace Scrooby {

class Group : public virtual Owner {
public:
    virtual void GetBoundingBoxSize(int& width, int& height) = 0;         // +0x08
    virtual void GetBoundingBox(int& x1, int& y1, int& x2, int& y2) = 0;  // +0x0C
};

} // namespace Scrooby

#endif
