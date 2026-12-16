#ifndef SCROOBY_TEXT_H
#define SCROOBY_TEXT_H

// Scrooby::Text: a bounded drawable showing one of several strings (implemented by FeText).
// Pure interface. Layout as a standalone object: vbptr to BoundedDrawable @0x0, vptr @0x4,
// Drawable @0x8, BoundedDrawable @0x10. As a virtual base (FeText) it takes 0xC bytes (vbptr, vptr
// and the CW displacement word). Its vtable group (all pure) is emitted in the FeText TU
// (0x8024A0B8). Slot offsets below are those of the vtable (+0x8 is the first function); names of
// the zero-argument helpers are guessed from behaviour.

#include "scrooby/BoundedDrawable.h"
#include "scrooby/FeString.h"

namespace Scrooby {

class Text : public virtual BoundedDrawable {
public:
    virtual const tColour& GetColour() = 0;                  // +0x08
    virtual void SetColour(tColour colour) = 0;              // +0x0C
    virtual void RestoreDefaultColour() = 0;                 // +0x10 (back to the text style's colour)
    virtual int GetIndex() = 0;                              // +0x14
    virtual void SetIndex(int index) = 0;                    // +0x18
    virtual int GetNumOfStrings() = 0;                       // +0x1C
    virtual FeString GetString(int index) = 0;               // +0x20
    virtual FeString GetString() = 0;                        // +0x24 (the current one)
    virtual void SetString(int index, const char* string) = 0; // +0x28
    virtual void SetColour(int red, int green, int blue) = 0; // +0x2C
#ifdef PORT
    // Spelling from the game's stand-in declarations (see port/include/port/scrooby_iface.h).
    void SetShadow(int red, int green, int blue) { SetColour(red, green, blue); }
#endif
};

} // namespace Scrooby

#endif
