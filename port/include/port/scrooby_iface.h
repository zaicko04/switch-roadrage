// The real Scrooby element interfaces (include/scrooby), for the game's stand-in blocks on the port.
//
// Game TUs declare their own copies of these interfaces (TODO(header) blocks in include/game/CGui*.h
// and some src/game/CGui*.cpp), shaped after CodeWarrior's layout: each class's own slots start at
// +0x08 of its own vtable. GCC (Itanium ABI) instead makes the nearly-empty virtual base Drawable
// the primary base, so a derived class's slots follow Drawable's 21, the same-signature overrides
// reuse Drawable's slots, and so on. Only the real class definitions give the layout that the Fe*
// implementations use, so on the port the stand-in blocks include this header instead.
//
// Stand-in-only spellings that the game calls (placeholder vfXX names, guessed names) are
// provided as PORT-only inline aliases inside the real headers. Port check: tools/scroobycheck.py.
#ifndef PORT_SCROOBY_IFACE_H
#define PORT_SCROOBY_IFACE_H

// pure3d's tColour and tRefCounted first: they define every stand-in guard (or step aside for a
// stand-in that came earlier, all of which are the same packed ARGB word); otherwise Drawable.h and
// FeEntity.h bring their own partial stand-ins.
#include "pure3d/tColour.h"
#include "pure3d/tRefCounted.h"
#if defined(P3D_TCOLOUR_TODO) || defined(PURE3D_TCOLOUR_TODO) || defined(PURE3D_TCOLOUR_P3D_TODO) ||     defined(PURE3D_TCOLOUR_TODO_GUI2) || defined(TCOLOUR_TODO_DECLARED)
#ifndef PURE3D_TCOLOUR_TODO_SCROOBY
#define PURE3D_TCOLOUR_TODO_SCROOBY
#endif
#endif

#include "scrooby/Drawable.h"
#include "scrooby/BoundedDrawable.h"
#include "scrooby/Owner.h"
#include "scrooby/Text.h"
#include "scrooby/Sprite.h"
#include "scrooby/Group.h"
#include "scrooby/Layer.h"
#include "scrooby/Page.h"
#include "scrooby/Screen.h"
#include "scrooby/Polygon.h"
#include "scrooby/Movie.h"
#include "scrooby/Pure3dObject.h"

#endif
