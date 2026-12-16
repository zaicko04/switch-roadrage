#ifndef SCROOBY_FEBOUNDEDDRAWABLE_H
#define SCROOBY_FEBOUNDEDDRAWABLE_H

// FeBoundedDrawable: FeDrawable with a bounding box and justification (base of FeSprite, FeText,
// FeMovie, FePure3dObject). TU .text 0x801053E0-0x80105C2C (scrooby/FeBoundedDrawable.cpp, ending
// with the Drawable/BoundedDrawable thunks), .data 0x80246348-0x80246640 (vtable
// __vt__17FeBoundedDrawable 0x8024643C; it also emits the weak Scrooby::BoundedDrawable vtable
// 0x80246548 and Scrooby::Drawable vtable 0x802465C0 that the other Scrooby TUs share).
// Layout: FeDrawable 0x0-0x98, vbptr to BoundedDrawable 0x98, own data 0x9C-0xB8, then the virtual
// bases Drawable 0xB8, BoundedDrawable 0xC0 (0xC bytes), FeAllocatesMemory 0xCC.

#include "scrooby/FeDrawable.h"
#include "scrooby/BoundedDrawable.h"

class FeBoundedDrawable : public virtual Scrooby::BoundedDrawable, public FeDrawable {
public:
    FeBoundedDrawable(const char* name); // 0x801053E0
    virtual ~FeBoundedDrawable();        // 0x801054C8

    // Overrides of FeDrawable slots.
    virtual void GetBoundingBoxSize(int& width, int& height);            // +0x2C 0x80105668
    virtual void GetBoundingBox(int& x1, int& y1, int& x2, int& y2);     // +0x30 0x80105560
    virtual rmt::Matrix* fn_80107A34();                                  // +0x70 0x801058A4
    virtual rmt::Matrix* fn_80107A3C();                                  // +0x74 0x80105964
    virtual void fn_80107E04();                                          // +0x78 0x8010567C

    // New slots.
    virtual void SetHorizontalJustification(int justification);         // +0x84 0x801056C8
    virtual void SetVerticalJustification(int justification);           // +0x88 0x801056D8
    virtual void SetBoundingBoxSize(int width, int height);             // +0x8C 0x8010573C
    virtual void UpdateJustification();                                 // +0x90 0x80105750 (name guessed)

    void fn_801056E8(); // translate the pure3d matrix stack by the justification offset

    // vbptr 0x98
    int m_width;         // 0x9C
    int m_height;        // 0xA0
    int m_hJustify;      // 0xA4 (Scrooby::BoundedDrawable::Justification, default Left)
    int m_vJustify;      // 0xA8 (default Top)
    bool m_dirty;        // 0xAC (justification offset needs recomputing)
    float m_offsetX;     // 0xB0
    float m_offsetY;     // 0xB4
};

#endif
