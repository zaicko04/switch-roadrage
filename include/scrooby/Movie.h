#ifndef SCROOBY_MOVIE_H
#define SCROOBY_MOVIE_H

// Scrooby::Movie: a bounded drawable playing a movie clip. Pure interface (implemented by FeMovie,
// whose implementations are all empty in this build). Layout as a standalone object: vbptr to
// BoundedDrawable @0x0, vptr @0x4; as a virtual base it takes 0xC bytes.
// Vtable group (all pure) 0x80247318, emitted in the FeMovie TU. Slot names unknown.

#include "scrooby/BoundedDrawable.h"

namespace Scrooby {

class Movie : public virtual BoundedDrawable {
public:
    virtual void vf08() = 0; // +0x08
    virtual void vf0C() = 0; // +0x0C
    virtual void vf10() = 0; // +0x10
    virtual int vf14() = 0;  // +0x14 (FeMovie returns 0)
    virtual void vf18() = 0; // +0x18
};

} // namespace Scrooby

#endif
