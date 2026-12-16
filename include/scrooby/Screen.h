#ifndef SCROOBY_SCREEN_H
#define SCROOBY_SCREEN_H

// Scrooby::Screen: public interface of a front-end screen (a set of pages). Implemented by
// FeScreen. As a standalone object: vbptr to Drawable @0x0, vptr @0x4, Drawable @0x8.
// Vtable group 0x802496BC (emitted in the FeScreen TU): 5 slots, then the Drawable part at +0x1C.

#include "scrooby/Drawable.h"
#include "scrooby/FeEntity.h" // tUID

namespace Scrooby {

class Page;

class Screen : public virtual Drawable {
public:
    virtual void fn_80111E6C() = 0;                  // +0x08 (empty in FeScreen; meaning unknown)
    virtual Page* GetPage(tUID uid) = 0;             // +0x0C
    virtual Page* GetPage(const char* name) = 0;     // +0x10
    virtual Page* GetPage(int index) = 0;            // +0x14
    virtual int GetNumberOfPages() = 0;              // +0x18
};

} // namespace Scrooby

#endif
