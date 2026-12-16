// UNIT-NOTE: the debug-draw TU: .text 0x80143594-0x80145608 (wireframe box / sphere / cylinder /
// capsule helpers drawn with gcPrimStream lines; called from game/PhCollElDraw.cpp), .sdata2
// 0x802AB848-0x802AB864, .bss 0x8029B838 + .sbss 0x802A9918 (the usual header statics),
// __sinit 0x801455CC (.ctors 0x801FC54C). No .data of its own.
#include "radmath/radmath.hpp"
#include "pure3d/tContext.h"
#include "pure3d/tPlatform.h"
#include "pure3d/tMatrixStack.h"
#include "pure3d/tEntity.h"


// TODO(header): tColour (game/SkidMark.h has a stand-in under the same guard without the ctors)
#ifndef P3D_TCOLOUR_TODO
#define P3D_TCOLOUR_TODO
class tColour {
public:
    tColour() {}
    tColour(int r, int g, int b, int a = 255) { c = b | (g << 8) | (r << 16) | (a << 24); }
    int Alpha() const { return c >> 24; }
    int Red() const { return (c >> 16) & 0xFF; }
    int Green() const { return (c >> 8) & 0xFF; }
    int Blue() const { return c & 0xFF; }
    unsigned int c;
};
#endif
// end TODO(header)

#include "pddi/pddiRenderContext.h"
#include "pddi/pddiPrimStream.h"
#include "pure3d/tShader.h"

#include "msl/math.h"
// @rename 0x801A3A50 SphericalToCartesian__3rmtFfffPfPfPf

#ifndef P3D_ACCESSORS_A2_TODO
#define P3D_ACCESSORS_A2_TODO
inline tContext* p3dContextA2() {
    tContext* context = tPlatform::Get()->m_context;
    return context;
}
inline pddiDisplay* p3dDisplayA2() {
    return p3dContextA2()->GetDisplay();
}
inline pddiRenderContext* p3dPddiA2() {
    return p3dContextA2()->GetRenderContext();
}
inline tPlatform* p3dPlatformA2() {
    tPlatform* platform = tPlatform::Get();
    return platform;
}
#endif
// The matrix-stack calls below mix these spellings: each nested accessor inline adds frame slots
// and the per-call mix that reproduces the frame sizes was found by trial.
inline tMatrixStack* p3dStackA2() {
    return p3dContextA2()->GetMatrixStack(0);
}

// Header-level statics seen in many game TUs (each TU has its own copy).
// TODO(header): unknown 8-byte type whose constructor sets its first word to -1
#ifndef UNKHANDLE_A2_TODO
#define UNKHANDLE_A2_TODO
struct UnkHandle {
    UnkHandle() : m_id(-1) {}
    int m_id;   // 0x0
    int m_unk4; // 0x4
};
#endif
// end TODO(header)
static rmt::Vector s_unkVector0(0.0f, 1.0f, 0.0f);
static UnkHandle s_unkHandle;
static rmt::Vector s_unkVector1(0.0f, 0.0f, 0.0f);
static rmt::Vector s_unkVector2(0.0f, 0.0f, 0.0f);

// Same bit trick as rmt::Abs, but rmt::Abs's extra int local costs 8 bytes of frame here.
static inline float AbsA2(float x) {
    *(int*)&x &= 0x7FFFFFFF;
    return x;
}

static inline void CopyVector(rmt::Vector& dst, const rmt::Vector& src) {
    dst.x = src.x;
    dst.y = src.y;
    dst.z = src.z;
}

// None of these helpers is inlined into its callers.
// NOTE: compiled on its own, this TU emits fn_80143594 / fn_80143740 after the capsule (and the
// cylinder before the capsule), so these extern "C" helpers are mapped by @rename rather than by
// in-order annotations. With the tContext TU's code in front of it (as in the round-13
// provisional unit) CW emitted them in source order; something the original TU had before them
// is still missing.
#pragma auto_inline off

// A frame at 'from' whose x axis points at 'to'.
// @rename 0x80143594 fn_80143594
extern "C" rmt::Matrix fn_80143594(rmt::Vector from, rmt::Vector to) {
    rmt::Matrix m;
    m.Identity();
    m.Row(3).x = from.x;
    m.Row(3).y = from.y;
    m.Row(3).z = from.z;
    rmt::Vector& row0 = m.Row(0);
    rmt::Vector& row1 = m.Row(1);
    rmt::Vector& row2 = m.Row(2);
    rmt::Vector y(0.0f, 1.0f, 0.0f);
    rmt::Vector z(0.0f, 0.0f, 1.0f);
    row0.x = to.x - from.x;
    row0.y = to.y - from.y;
    row0.z = to.z - from.z;
    row0.Normalize();
    if (AbsA2(row0.y) > 0.95f) {
        row1.CrossProduct(z, row0);
        row1.Normalize();
        row2.CrossProduct(row0, row1);
    } else {
        row2.CrossProduct(row0, y);
        row2.Normalize();
        row1.CrossProduct(row2, row0);
    }
    return m;
}

// A frame at 'from' whose z axis points at 'to'.
// @rename 0x80143740 fn_80143740
extern "C" rmt::Matrix fn_80143740(rmt::Vector from, rmt::Vector to) {
    rmt::Matrix m;
    m.Identity();
    m.Row(3).x = from.x;
    m.Row(3).y = from.y;
    m.Row(3).z = from.z;
    rmt::Vector& row0 = m.Row(0);
    rmt::Vector& row1 = m.Row(1);
    rmt::Vector& row2 = m.Row(2);
    rmt::Vector x(1.0f, 0.0f, 0.0f);
    rmt::Vector y(0.0f, 1.0f, 0.0f);
    row2.x = to.x - from.x;
    row2.y = to.y - from.y;
    row2.z = to.z - from.z;
    row2.Normalize();
    if (AbsA2(row2.y) > 0.95f) {
        row1.CrossProduct(row2, x);
        row1.Normalize();
        row0.CrossProduct(row1, row2);
    } else {
        row0.CrossProduct(y, row2);
        row0.Normalize();
        row1.CrossProduct(row2, row0);
    }
    return m;
}

#define BOX_LINE()                                                                                 \
    stream->Vertex(a, colour);                                                                     \
    stream->Vertex(b, colour)

// Wireframe box (12 edges, plus 6 face diagonals when 'diagonals').
// @rename 0x801438EC fn_801438EC
// NONMATCHING: the target reloads lo/hi for every component copy (no CSE across the float stores)
// and keeps lo/hi/colour in r30/r28/r29; one stack slot fewer. Logic is identical.
extern "C" void fn_801438EC(rmt::Vector lo, rmt::Vector hi, tShader* shader, tColour colour,
                            bool diagonals) {
    rmt::Vector a;
    rmt::Vector b;
    pddiShader* pddiShader;
    CopyVector(a, lo);
    CopyVector(b, lo);
    int count = 0x18;
    if (diagonals) {
        count = 0x24;
    }
    pddiShader = shader->GetShader();
    gcPrimStream* stream = p3dPddiA2()->BeginPrims(pddiShader, 2, 0x20, count);

    b.x = hi.x;
    BOX_LINE();
    a.z = hi.z;
    b.z = hi.z;
    BOX_LINE();
    a.y = hi.y;
    b.y = hi.y;
    BOX_LINE();
    a.z = lo.z;
    b.z = lo.z;
    BOX_LINE();

    CopyVector(a, lo);
    CopyVector(b, lo);
    b.z = hi.z;
    BOX_LINE();
    a.x = hi.x;
    b.x = hi.x;
    BOX_LINE();
    a.y = hi.y;
    b.y = hi.y;
    BOX_LINE();
    a.x = lo.x;
    b.x = lo.x;
    BOX_LINE();

    CopyVector(a, lo);
    CopyVector(b, lo);
    b.y = hi.y;
    BOX_LINE();
    a.x = hi.x;
    b.x = hi.x;
    BOX_LINE();
    a.z = hi.z;
    b.z = hi.z;
    BOX_LINE();
    a.x = lo.x;
    b.x = lo.x;
    BOX_LINE();

    if (diagonals) {
        CopyVector(a, lo);
        CopyVector(b, hi);
        b.z = lo.z;
        BOX_LINE();
        CopyVector(a, b);
        CopyVector(b, hi);
        b.y = lo.y;
        BOX_LINE();
        CopyVector(a, b);
        CopyVector(b, hi);
        b.x = lo.x;
        BOX_LINE();
        CopyVector(a, b);
        CopyVector(b, lo);
        BOX_LINE();
        CopyVector(a, b);
        CopyVector(b, hi);
        b.y = lo.y;
        BOX_LINE();
        CopyVector(a, hi);
        CopyVector(b, hi);
        a.z = lo.z;
        b.x = lo.x;
        BOX_LINE();
    }
    p3dPddiA2()->EndPrims(stream);
}

// Wireframe sphere: meridians, then parallels.
// @rename 0x80144870 fn_80144870
// NONMATCHING: float register allocation only (target: b in f31, radius in f30; pi/b reuses f31).
extern "C" void fn_80144870(rmt::Vector centre, tShader* shader, tColour colour, float radius,
                            float a, float b) {
    rmt::Vector prev;
    rmt::Vector p;
    rmt::Matrix m;
    float theta;
    float phi;
    tPlatform::Get()->m_context->GetMatrixStack(0)->Push();
    m.Identity();
    m.FillTranslate(centre);
    p3dContextA2()->GetMatrixStack(0)->Multiply(m);
    pddiShader* pddiShader = shader->GetShader();
    gcPrimStream* stream = p3dPddiA2()->BeginPrims(pddiShader, 2, 0x20, 0);

    rmt::SphericalToCartesian(radius, 0.0f, 0.0f, &p.x, &p.y, &p.z);
    for (theta = 0.0f; theta <= 6.2831855f; theta += 3.1415927f / b) {
        for (phi = 0.0f; phi <= 3.1415927f; phi += 3.1415927f / a) {
            CopyVector(prev, p);
            rmt::SphericalToCartesian(radius, theta, phi, &p.x, &p.y, &p.z);
            stream->Vertex(prev, colour);
            stream->Vertex(p, colour);
        }
    }
    rmt::SphericalToCartesian(radius, 0.0f, 0.0f, &p.x, &p.y, &p.z);
    for (phi = 0.0f; phi <= 3.1415927f; phi += 3.1415927f / b) {
        for (theta = 0.0f; theta <= 6.2831855f; theta += 3.1415927f / a) {
            CopyVector(prev, p);
            rmt::SphericalToCartesian(radius, theta, phi, &p.x, &p.y, &p.z);
            stream->Vertex(prev, colour);
            stream->Vertex(p, colour);
        }
    }
    p3dPddiA2()->EndPrims(stream);
    p3dContextA2()->GetMatrixStack(0)->Pop();
}

extern "C" void fn_80144C60(rmt::Vector a, rmt::Vector b, tShader* shader, tColour colour,
                            float radius, float segments, float unused);

// Wireframe capsule: two spheres and a cylinder.
// The binary has the cylinder (0x80144C60) before the capsule (0x8014528C). CW emits these two
// in reverse source order (the capsule calls the cylinder), so the capsule is defined first and
// both are mapped explicitly.
// @rename 0x8014528C fn_8014528C
extern "C" void fn_8014528C(rmt::Vector a, rmt::Vector b, tShader* shader, tColour colour,
                            float radius, float c, float d) {
    rmt::Vector v;
    v.Sub(b, a);
    float half = v.Magnitude();
    half *= 0.5f;
    v.Normalize();
    v.Scale(half);
    v.Add(a);
    rmt::Matrix m = fn_80143740(v, b);
    tPlatform::Get()->m_context->GetMatrixStack(0)->Push();
    p3dContextA2()->GetMatrixStack(0)->Multiply(m);
    v.x = 0.0f;
    v.y = 0.0f;
    v.z = 0.0f;
    v.z = half;
    fn_80144870(v, shader, colour, radius, c, d);
    v.z = -half;
    fn_80144870(v, shader, colour, radius, c, d);
    p3dStackA2()->Pop();
    fn_80144C60(a, b, shader, colour, radius, c, d);
}
// Wireframe cylinder from 'a' to 'b' (its axis is the frame's x axis).
// @rename 0x80144C60 fn_80144C60
extern "C" void fn_80144C60(rmt::Vector a, rmt::Vector b, tShader* shader, tColour colour,
                            float radius, float segments, float unused) {
    rmt::Vector p;
    rmt::Vector prev;
    rmt::Vector d;
    d.Sub(b, a);
    float half = d.Magnitude();
    half *= 0.5f;
    d.Normalize();
    d.Scale(half);
    d.Add(a);
    rmt::Matrix m = fn_80143594(d, b);
    tPlatform::Get()->m_context->GetMatrixStack(0)->Push();
    tPlatform::Get()->m_context->GetMatrixStack(0)->Multiply(m);

    pddiShader* pddiShader;
    int count = (int)(12.0f * (1.0f + segments));
    pddiShader = shader->GetShader();
    gcPrimStream* stream = p3dPddiA2()->BeginPrims(pddiShader, 2, 0x20, count);

    float t;
    p.x = -half;
    p.y = radius;
    p.z = 0.0f;
    for (t = 0.0f; t <= 6.2831855f; t += 3.1415927f / segments) {
        CopyVector(prev, p);
        p.y = radius * fn_80103310(t);
        p.z = radius * fn_801034A4(t);
        stream->Vertex(prev, colour);
        stream->Vertex(p, colour);
    }
    p.y = radius;
    p.z = 0.0f;
    p.x = half;
    for (t = 0.0f; t <= 6.2831855f; t += 3.1415927f / segments) {
        CopyVector(prev, p);
        p.y = radius * fn_80103310(t);
        p.z = radius * fn_801034A4(t);
        stream->Vertex(prev, colour);
        stream->Vertex(p, colour);
    }
    p.y = radius;
    p.z = 0.0f;
    for (t = 0.0f; t <= 6.2831855f; t += 3.1415927f / segments) {
        p.y = radius * fn_80103310(t);
        p.z = radius * fn_801034A4(t);
        p.x = half;
        stream->Vertex(p, colour);
        p.x = -half;
        stream->Vertex(p, colour);
    }
    p3dPddiA2()->EndPrims(stream);
    p3dContextA2()->GetMatrixStack(0)->Pop();
}

#pragma auto_inline reset

// @rename 0x801455CC __sinit_tDebugDraw_cpp
