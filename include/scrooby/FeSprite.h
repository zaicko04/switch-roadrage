#ifndef SCROOBY_FESPRITE_H
#define SCROOBY_FESPRITE_H

// FeSprite: implementation of Scrooby::Sprite. A FeParent whose children are FeResourceEntry
// image references; m_index selects the one shown.
// TU .text 0x801121DC-0x80112B2C (scrooby/FeSprite.cpp; virtual-base thunks at the end),
// .data 0x802497B0-0x80249C68 (vtable __vt__8FeSprite 0x802499A4, Scrooby::Sprite vtable group
// 0x80249AE8).
// Layout: FeParent 0x0-0xC, FeBoundedDrawable 0x10-0xC8, vbptr to Scrooby::Sprite 0xC8, m_index
// 0xCC, then the virtual bases FeAllocatesMemory 0xD0, Scrooby::Drawable 0xD4,
// Scrooby::BoundedDrawable 0xDC, Scrooby::Sprite 0xE8; size 0xF0.
// The primary vtable is FeParent's, so the overriders of FeBoundedDrawable virtuals get new slots
// appended after the FeBoundedDrawable part (+0xA0 is the first).


#include "scrooby/FeBoundedDrawable.h"
#include "scrooby/FeParent.h"
#include "scrooby/FeResourceEntry.h"
#include "scrooby/Sprite.h"

class FeSprite : public FeParent, public virtual Scrooby::Sprite, public FeBoundedDrawable {
public:
    FeSprite(const char* name, int x, int y); // 0x801121DC
    virtual ~FeSprite();                      // 0x8011237C

    // Overriders of FeBoundedDrawable virtuals (new slots +0xA0.. of the primary vtable).
    virtual void fn_80107E04();               // 0x8011244C (FeDrawable +0x78: reset, index 0)
    virtual void Refresh();                   // 0x80112484 (FeDrawable +0xC)
    virtual void DrawDirect(tColour colour);  // 0x80112530 (FeDrawable +0x10)

    void AddImage(int resource);              // 0x801127E0

    // Scrooby::Sprite (declared in this order: slots +0xAC, +0xB0, +0xB4)
    virtual int GetIndex();                   // 0x801128A0
    virtual int GetNumOfImages();             // 0x801128A8
    virtual void SetIndex(int index);         // 0x8011283C

    // vbptr 0xC8
    int m_index; // 0xCC
};

#endif
