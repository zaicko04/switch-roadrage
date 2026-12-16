#ifndef SCROOBY_LAYER_H
#define SCROOBY_LAYER_H

// Scrooby::Layer: one layer of a page. Declares no virtual functions of its own. Layout as a
// standalone object: vbptr to Drawable @0x0, vptr @0x4, Drawable @0x8 (as a virtual base: 8 bytes).

#include "scrooby/Drawable.h"

namespace Scrooby {

class Layer : public virtual Drawable {
};

} // namespace Scrooby

#endif
