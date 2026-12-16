#ifndef SCROOBY_POLYGON_H
#define SCROOBY_POLYGON_H

// Scrooby::Polygon: a flat-shaded polygon of up to four vertices with a colour per vertex. Pure
// interface (implemented by FePolygon). Layout as a standalone object: vbptr to Drawable @0x0,
// vptr @0x4; as a virtual base it takes 0xC bytes (vbptr, vptr, CW displacement word).
// Vtable group (all pure) 0x80248164, emitted in the FePolygon TU. Names are from FePolygon's
// implementations; the original declaration order is not known (the slots are given).

#include "scrooby/Drawable.h"

namespace Scrooby {

class Polygon : public virtual Drawable {
public:
    virtual float GetVertexAlpha(int index) = 0;                  // +0x08
    virtual tColour GetVertexColour(int index) = 0;               // +0x0C
    virtual void GetVertexLocation(int index, int& x, int& y) = 0; // +0x10
    virtual void SetVertexLocation(int index, int x, int y) = 0;  // +0x14
    virtual void SetVertexColour(int index, int r, int g, int b) = 0; // +0x18
    virtual void SetVertexAlpha(int index, float alpha) = 0;      // +0x1C
    virtual int GetNumOfVertices() = 0;                           // +0x20
};

} // namespace Scrooby

#endif
