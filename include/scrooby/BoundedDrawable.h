#ifndef SCROOBY_BOUNDEDDRAWABLE_H
#define SCROOBY_BOUNDEDDRAWABLE_H

// Scrooby::BoundedDrawable: a drawable with a bounding box and text-style justification
// (sprites, text, movies, 3D objects). Pure interface, virtual base of the Scrooby element
// interfaces (Text, Sprite, ...) and of FeBoundedDrawable.
// Layout as a standalone object: vbptr to Drawable @0x0, vptr @0x4, Drawable @0x8 (so a
// pointer to it reaches Drawable through one more virtual-base hop). As a virtual base it takes
// 0xC bytes (vbptr, vptr, CW displacement word). Vtable 0x80246548 (all pure), emitted in the
// FeBoundedDrawable TU: { SetBoundingBoxSize, SetHorizontalJustification,
// SetVerticalJustification, GetBoundingBoxSize, GetBoundingBox } then the Drawable part.

#include "scrooby/Drawable.h"

namespace Scrooby {

class BoundedDrawable : public virtual Drawable {
public:
    enum Justification {
        Left = 0,   // (meaning guessed; FeBoundedDrawable default horizontal is 0)
        Right = 1,  // x offset = -width
        Top = 2,    // FeBoundedDrawable default vertical
        Bottom = 3, // y offset 0
        Centre = 4  // offset = -size / 2
    };

    virtual void SetBoundingBoxSize(int width, int height) = 0;               // +0x08
#ifdef PORT
    // Spelling from the game's stand-in declarations (see port/include/port/scrooby_iface.h).
    void SetPivot(int width, int height) { SetBoundingBoxSize(width, height); }
#endif
    virtual void SetHorizontalJustification(int justification) = 0;          // +0x0C
    virtual void SetVerticalJustification(int justification) = 0;            // +0x10
    virtual void GetBoundingBoxSize(int& width, int& height) = 0;            // +0x14
    virtual void GetBoundingBox(int& x1, int& y1, int& x2, int& y2) = 0;     // +0x18
};

} // namespace Scrooby

#endif
