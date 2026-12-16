#ifndef SCROOBY_FEPOLYGON_H
#define SCROOBY_FEPOLYGON_H

// FePolygon: implementation of Scrooby::Polygon, a flat polygon of up to four coloured vertices
// drawn through a Pure2D::Poly.
// TU .text 0x8010C164-0x8010CE20 (the second part of the provisional unit scrooby/FePolygon.cpp;
// virtual-base thunks at the end), vtable __vt__9FePolygon 0x80248044: main 38 slots (FeDrawable's
// 31 + the 7 Polygon overriders, appended in declaration order), Drawable part +0xA0, Polygon part
// +0xFC. Scrooby::Polygon vtable group 0x80248164.
// Layout: FeDrawable 0x0-0x98, vbptr to Scrooby::Polygon 0x98, own data 0x9C-0xF0, then the
// virtual bases Scrooby::Drawable 0xF0, Scrooby::Polygon 0xF8, FeAllocatesMemory 0x104; size 0x108.


#include "scrooby/FeDrawable.h"
#include "scrooby/Polygon.h"

class FePolygon : public virtual Scrooby::Polygon, public FeDrawable {
public:
    FePolygon(const char* name); // 0x8010C164
    virtual ~FePolygon();        // 0x8010C2A0

    // FeDrawable overrides.
    virtual void fn_80107E04();                                      // +0x78 0x8010C338 (reset)
    virtual void GetBoundingBox(int& x1, int& y1, int& x2, int& y2); // +0x30 0x8010C508
    virtual void GetBoundingBoxSize(int& width, int& height);        // +0x2C 0x8010C610
    virtual void Refresh();                                          // +0x0C 0x8010C7B8
    virtual void DrawDirect(tColour colour);                         // +0x10 0x8010C9C8
    virtual void fn_80108840(int dx, int dy);                        // +0x6C 0x8010CB68

    // Scrooby::Polygon (also appended to the main vtable, +0x84.. in this order).
    virtual int GetNumOfVertices();                                   // 0x8010C724
    virtual float GetVertexAlpha(int index);                          // 0x8010C72C
    virtual tColour GetVertexColour(int index);                       // 0x8010C76C
    virtual void GetVertexLocation(int index, int& x, int& y);        // 0x8010C780
    virtual void SetVertexLocation(int index, int x, int y);          // 0x8010C374
    virtual void SetVertexColour(int index, int r, int g, int b);     // 0x8010C3B4
    virtual void SetVertexAlpha(int index, float alpha);              // 0x8010C3F4

    void SetNumOfVertices(int count);                          // 0x8010C36C
    void SetVertexLocationValue(int index, int x, int y);      // 0x8010C434
    void SetVertexColourValue(int index, int r, int g, int b); // 0x8010C494 (alpha 255)
    void SetVertexAlphaValue(int index, float alpha);          // 0x8010C4C8

    // vbptr 0x98
    rmt::Vector m_points[4];    // 0x9C (relative to the position)
    tColour m_colours[4];       // 0xCC
    tColour m_drawColours[4];   // 0xDC (m_colours modulated by the element colour)
    int m_numPoints;            // 0xEC
};

#endif
