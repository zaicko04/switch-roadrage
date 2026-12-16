#ifndef SCROOBY_OWNER_H
#define SCROOBY_OWNER_H

// Scrooby::Owner: an element that owns child drawables (base of Group). Declares no virtual
// functions of its own. Layout as a standalone object: vbptr to Drawable @0x0, vptr @0x4,
// Drawable @0x8. Vtable 0x80246C58 (emitted in the FeGroup TU): { } then the Drawable part.
// (Created by the FeGroup worker because Group needs it; the FeOwner worker may extend it.)

#include "scrooby/Drawable.h"

namespace Scrooby {

class Owner : public virtual Drawable {
};

} // namespace Scrooby

#endif
