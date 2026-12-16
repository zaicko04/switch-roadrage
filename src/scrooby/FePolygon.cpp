// The FePolygon TU: .text 0x8010C164-0x8010CE20.

#include "scrooby/FePolygon.h"
#include "pure3d/tPlatform.h"
#include "pure3d/tMatrixStack.h"

// TODO(header): the Scrooby core object returned by fn_80104900 (FeApp; slots used here)
class FeCore {
public:
    virtual void vf08() = 0;
    virtual void vf0C() = 0;
    virtual void vf10() = 0;
    virtual void vf14() = 0;
    virtual void vf18() = 0;
    virtual void vf1C() = 0;
    virtual void* CreatePolygon(FeDrawable* drawable, int count, rmt::Vector* points,
                                tColour* colours) = 0; // +0x20
};
extern "C" FeCore* fn_80104900();
extern "C" void fn_801161A4(FeCore* core, FeDrawable* drawable, void* resource, int count,
                            rmt::Vector* points, tColour* colours); // update a polygon resource
// end TODO(header)

// p3d::stack (pure3d/utility.hpp in the original)
inline tMatrixStack* p3dStack() { return tPlatform::Get()->GetContext()->GetMatrixStack(0); }
// One more inline level (one more 4-byte frame slot); DrawDirect needs exactly one such slot. frame filler
inline tContext* p3dContext() { return tPlatform::Get()->GetContext(); }
inline tMatrixStack* p3dStackNested() { return p3dContext()->GetMatrixStack(0); }

// TODO(header): Pure2D::Poly (pure3d/tDrawable.cpp; ctor 0x80117114, size 0x28)
namespace Pure2D {
class Poly : public FeAllocatesMemory {
public:
    Poly(int count, const rmt::Vector* points, const tColour* colours);
    virtual ~Poly();
    virtual void Display(); // +0x0C

    unsigned char m_pad4[0x28 - 0x4];
};
}
// end TODO(header)

// TODO(header): rmt::Vector::Add(const Vector&) (not in radmath/vector.hpp yet)
inline void VectorAdd(rmt::Vector& v, const rmt::Vector& add) {
    v.x += add.x;
    v.y += add.y;
    v.z += add.z;
}
// end TODO(header)

// 0x8010C164
FePolygon::FePolygon(const char* name) : FeDrawable(name) {
    fn_80107E04();
}

// 0x8010C2A0
FePolygon::~FePolygon() {
}

// 0x8010C338
void FePolygon::fn_80107E04() {
    FeDrawable::fn_80107E04();
    m_numPoints = 0;
}

// 0x8010C36C
void FePolygon::SetNumOfVertices(int count) {
    m_numPoints = count;
}

// 0x8010C374
void FePolygon::SetVertexLocation(int index, int x, int y) {
    SetVertexLocationValue(index, x, y);
    Refresh();
}

// 0x8010C3B4
void FePolygon::SetVertexColour(int index, int r, int g, int b) {
    SetVertexColourValue(index, r, g, b);
    Refresh();
}

// 0x8010C3F4
void FePolygon::SetVertexAlpha(int index, float alpha) {
    SetVertexAlphaValue(index, alpha);
    Refresh();
}

// 0x8010C434
// Matches ignoring reloc names, with a frame filler for the target's 0x18 bytes of unknown temporaries.
void FePolygon::SetVertexLocationValue(int index, int x, int y) {
    float fy;
    float fx;
    fn_80107D5C(x, y, fx, fy);
    int pad[6]; // frame filler
    m_points[index].Set(fx, fy, 0.0f);
}

// 0x8010C494
// Matches with a frame filler (the stand-in tColour(r, g, b) ctor in scrooby/Drawable.h masks each
// channel, the target does not).
void FePolygon::SetVertexColourValue(int index, int r, int g, int b) {
    tColour colour;
    int pad; // frame filler
    colour.c = b | (g << 8) | (r << 16) | 0xFF000000;
    m_colours[index] = colour;
}

// 0x8010C4C8
// Matches ignoring reloc names, with a frame filler (8 bytes of unknown temporaries).
void FePolygon::SetVertexAlphaValue(int index, float alpha) {
    int pad; // frame filler
    m_colours[index].Set(m_colours[index].Red(), m_colours[index].Green(), m_colours[index].Blue(),
                         (int)(alpha * 255.0f));
}

// 0x8010C508
void FePolygon::GetBoundingBox(int& x1, int& y1, int& x2, int& y2) {
    bool found = false;
    for (int i = 0; i < m_numPoints; i++) {
        int x;
        int y;
        fn_80107B40(m_points[i].x + m_posX, m_points[i].y + m_posY, x, y);
        if (!found) {
            found = true;
            x1 = x;
            x2 = x;
            y1 = y;
            y2 = y;
        } else {
            if (x < x1) {
                x1 = x;
            }
            if (x > x2) {
                x2 = x;
            }
            if (y < y1) {
                y1 = y;
            }
            if (y > y2) {
                y2 = y;
            }
        }
    }
}

// 0x8010C610
void FePolygon::GetBoundingBoxSize(int& width, int& height) {
    float minX = m_points[0].x;
    float minY = m_points[0].y;
    float maxX = minX;
    float maxY = minY;
    for (int i = 1; i < m_numPoints; i++) {
        float x = m_points[i].x;
        float y = m_points[i].y;
        if (x < minX) {
            minX = x;
        } else if (x > maxX) {
            maxX = x;
        }
        if (y < minY) {
            minY = y;
        } else if (y > maxY) {
            maxY = y;
        }
    }
    int x1 = 0;
    int x2 = 0;
    int y1 = 0;
    int y2 = 0;
    fn_80107B40(minX, minY, x1, y1);
    fn_80107B40(maxX, maxY, x2, y2);
    width = x2 - x1;
    height = y2 - y1;
}

// 0x8010C724
int FePolygon::GetNumOfVertices() {
    return m_numPoints;
}

// 0x8010C72C
float FePolygon::GetVertexAlpha(int index) {
    tColour colour = m_colours[index];
    return colour.Alpha() / 255.0f;
}

// 0x8010C76C
tColour FePolygon::GetVertexColour(int index) {
    return m_colours[index];
}

// 0x8010C780
void FePolygon::GetVertexLocation(int index, int& x, int& y) {
    fn_80107B40(m_points[index].x, m_points[index].y, x, y);
}

// 0x8010C7B8
// NONMATCHING: 79%; the colour modulation loop (FeDrawable::fn_80107BF0 inlined; unsolved there too) is scheduled differently (target converts/multiplies/fctiwz per channel) and its int->float temporaries get other stack slots; int named channel locals and an inline helper called in the loop are worse
void FePolygon::Refresh() {
    float a = m_colour.Alpha() / 255.0f;
    float r = m_colour.Red() / 255.0f;
    float g = m_colour.Green() / 255.0f;
    float b = m_colour.Blue() / 255.0f;
    for (int i = 0; i < m_numPoints; i++) {
        tColour& colour = m_drawColours[i];
        colour = m_colours[i];
        float ca = colour.Alpha();
        float cr = colour.Red();
        float cg = colour.Green();
        float cb = colour.Blue();
        colour.SetAlpha(a * ca);
        colour.SetRed(r * cr);
        colour.SetGreen(g * cg);
        colour.SetBlue(b * cb);
    }
    int count = m_numPoints;
    void* resource = m_resource;
    if (resource) {
        fn_801161A4(fn_80104900(), this, resource, count, m_points, m_drawColours);
    } else {
        fn_80108370(fn_80104900()->CreatePolygon(this, count, m_points, m_drawColours));
    }
}

// 0x8010C9C8
void FePolygon::DrawDirect(tColour colour) {
    tColour c = colour;
    fn_80108610(c);
    p3dStackNested()->Push();
    rmt::Matrix* top = p3dStack()->Top();
    rmt::Matrix translate;
    translate.Identity();
    float x;
    float y;
    fn_80108784(x, y);
    translate.FillTranslate(rmt::Vector(x, y, 0.0f));
    top->Mult(translate, *top);
    rmt::Matrix* matrix = FeDrawable::fn_80107A3C();
    rmt::Matrix m;
    m.Identity();
    m.Mult(*matrix, *top);
    p3dStack()->Load(m);
    for (int i = 0; i < m_numPoints; i++) {
        m_drawColours[i] = m_colours[i];
        fn_80107BF0(m_drawColours[i], c);
    }
    Pure2D::Poly* poly = new Pure2D::Poly(m_numPoints, m_points, m_drawColours);
    poly->Display();
    p3dStack()->Pop();
}

// 0x8010CB68
void FePolygon::fn_80108840(int dx, int dy) {
    float fy;
    float fx;
    fn_80107D5C(dx, dy, fx, fy);
    for (int i = 0; i < m_numPoints; i++) {
        VectorAdd(m_points[i], rmt::Vector(fx, fy, 0.0f));
    }
}

// Virtual-base thunks and weak functions (emitted at the end of the TU).
// @rename 0x8010C29C __ct__7tColourFv
// @rename 0x8010CBF0 @248@8@GetNumOfVertices__9FePolygonFv
// @rename 0x8010CC04 @248@8@SetVertexAlpha__9FePolygonFif
// @rename 0x8010CC18 @248@8@SetVertexColour__9FePolygonFiiii
// @rename 0x8010CC2C @248@8@SetVertexLocation__9FePolygonFiii
// @rename 0x8010CC40 @248@8@GetVertexLocation__9FePolygonFiRiRi
// @rename 0x8010CC54 @248@8@GetVertexColour__9FePolygonFi
// @rename 0x8010CC68 @248@8@GetVertexAlpha__9FePolygonFi
// @rename 0x8010CC7C @240@4@Translate__10FeDrawableFii
// @rename 0x8010CC90 @240@4@SetVisible__10FeDrawableFb
// @rename 0x8010CCA4 @240@4@SetTranslation__10FeDrawableFii
// @rename 0x8010CCB8 @240@4@SetTransform__10FeDrawableFRCQ23rmt6Matrix
// @rename 0x8010CCCC @240@4@SetPosition__10FeDrawableFii
// @rename 0x8010CCE0 @240@4@SetColour__10FeDrawableF7tColour
// @rename 0x8010CCF4 @240@4@SetAlpha__10FeDrawableFf
// @rename 0x8010CD08 @240@4@Scale__10FeDrawableFf
// @rename 0x8010CD1C @240@4@Scale__10FeDrawableFfff
// @rename 0x8010CD30 @240@4@RotateZ__10FeDrawableFf
// @rename 0x8010CD44 @240@4@RotateY__10FeDrawableFf
// @rename 0x8010CD58 @240@4@RotateX__10FeDrawableFf
// @rename 0x8010CD6C @240@4@Rotate__10FeDrawableFffff
// @rename 0x8010CD80 @240@4@ResetTransformation__10FeDrawableFv
// @rename 0x8010CD94 @240@4@IsVisible__10FeDrawableFv
// @rename 0x8010CDA8 @240@4@GetMatrix__10FeDrawableFv
// @rename 0x8010CDBC @240@4@GetBoundingBox__9FePolygonFRiRiRiRi
// @rename 0x8010CDD0 @240@4@GetBoundingBoxSize__9FePolygonFRiRi
// @rename 0x8010CDE4 @240@4@GetPosition__10FeDrawableFRiRi
// @rename 0x8010CDF8 @240@4@GetColour__10FeDrawableFv
// @rename 0x8010CE0C @240@4@GetAlpha__10FeDrawableFv
