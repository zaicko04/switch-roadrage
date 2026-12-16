#ifndef SCROOBY_FELAYER_H
#define SCROOBY_FELAYER_H

// FeLayer: implementation of Scrooby::Layer, an FeOwner covering the whole screen.
// TU .text 0x80109430-0x80109830 (scrooby/FeLayer.cpp, virtual-base thunks at the end), vtable
// __vt__7FeLayer 0x80246E68 (Drawable part +0x98, Layer part +0xF4, FeParent part +0xFC); it also
// emits the weak Scrooby::Layer vtable 0x80246F70. Main vtable = FeOwner's 36 slots.
// Layout: FeOwner 0x0-0x9C (vbptr to FeParent 0x98), vbptr to Scrooby::Layer 0x9C, then the
// virtual bases Scrooby::Drawable 0xA0, Scrooby::Layer 0xA8, FeAllocatesMemory 0xB0, FeParent 0xB4;
// size 0xC4.

#include "scrooby/FeOwner.h"
#include "scrooby/Layer.h"

class FeLayer : public virtual Scrooby::Layer, public FeOwner {
public:
    FeLayer(const char* name); // 0x80109430
    virtual ~FeLayer();        // 0x80109524

    virtual void GetBoundingBoxSize(int& width, int& height);        // +0x2C 0x801095DC (screen size)
    virtual void GetBoundingBox(int& x1, int& y1, int& x2, int& y2); // +0x30 0x80109620 (screen rect)

    // vbptr to Scrooby::Layer 0x9C
};

#endif
