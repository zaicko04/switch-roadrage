#ifndef SCROOBY_SPRITE_H
#define SCROOBY_SPRITE_H

// Scrooby::Sprite: a bounded drawable showing one of several images. Pure interface (implemented
// by FeSprite). Layout as a standalone object: vbptr to BoundedDrawable @0x0, vptr @0x4; as a
// virtual base it takes 8 bytes. Its vtable group (all pure) is emitted in the FeSprite TU
// (0x80249AE8): { SetIndex, GetIndex, GetNumOfImages } then the Drawable and BoundedDrawable parts.

#include "scrooby/BoundedDrawable.h"

namespace Scrooby {

class Sprite : public virtual BoundedDrawable {
public:
    virtual void SetIndex(int index) = 0; // +0x08
    virtual int GetIndex() = 0;           // +0x0C
    virtual int GetNumOfImages() = 0;     // +0x10
};

} // namespace Scrooby

#endif
