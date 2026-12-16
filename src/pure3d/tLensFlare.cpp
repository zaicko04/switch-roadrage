// UNIT-NOTE: the tLensFlare TU: .text 0x8017CB04-0x8017D33C, .data 0x80256158-0x80256258
// (RTTI records, vtable 0x80256218), .sdata2 0x802ABAD0-0x802ABAE8.
#pragma fp_contract off
#define PURE3D_TMATRIXSTACK_REAL
#include "pure3d/tLensFlare.h"
#include "pure3d/tShader.h"
#include "pure3d/tEntityStore.h"
#include "pure3d/tMatrixStack.h"
#include "pure3d/tView.h"
#include "pure3d/tCamera.h"

#include "pddi/pddiRenderContext.h"
#include "pddi/pddiPrimStream.h"

// p3d::context / p3d::pddi (their local shapes set the frame sizes)
inline tContext* p3dCtx() {
    tContext* context = p3dContext();
    return context;
}
inline pddiRenderContext* p3dPddi() {
    tContext* context = p3dContext();
    return context->GetRenderContext();
}

// tColour channel helpers (packed ARGB)
inline int ColourRed(const tColour& c) { return (c.c >> 16) & 0xFF; }
inline int ColourGreen(const tColour& c) { return (c.c >> 8) & 0xFF; }
inline int ColourBlue(const tColour& c) { return c.c & 0xFF; }
inline void SetRed(tColour& c, int r) { c.c = (c.c & 0xFF00FFFF) | ((r & 0xFF) << 16); }
inline void SetGreen(tColour& c, int g) { c.c = (c.c & 0xFFFF00FF) | ((g & 0xFF) << 8); }
inline void SetBlue(tColour& c, int b) { c.c = (c.c & 0xFFFFFF00) | (b & 0xFF); }
inline int ColourAlpha(const tColour& c) { return c.c >> 24; }
inline void SetAlpha(tColour& c, int a) { c.c = (c.c & 0xFFFFFF) | (a << 24); }
inline void SetRGBA(tColour& c, int r, int g, int b, int a) {
    SetRed(c, r);
    SetGreen(c, g);
    SetBlue(c, b);
    SetAlpha(c, a);
}

// 0x8017CB04
tLensFlare::tLensFlare(unsigned int numFlares) : m_numFlares(numFlares), m_flares(0) {
    Flare* flares = new Flare[m_numFlares];
    m_flares = flares;
    for (unsigned int i = 0; i < m_numFlares; i++) {
        m_flares[i].shader = 0;
        m_flares[i].colour.c = 0xFFFFFFFF;
        m_flares[i].distance = 0.0f;
        m_flares[i].halfWidth = 0.5f;
        m_flares[i].halfHeight = 0.5f;
    }
}

// @rename 0x8017CBFC __ct__Q210tLensFlare5FlareFv

// 0x8017CC00
tLensFlare::~tLensFlare() {
    for (unsigned int i = 0; i < m_numFlares; i++) {
        Flare& flare = m_flares[i];
        if (flare.shader) {
            flare.shader->Release();
            flare.shader = 0;
        }
    }
    delete[] m_flares;
}

// 0x8017CCA8
void tLensFlare::SetShader(unsigned int index, tShader* shader) {
    Flare& flare = m_flares[index];
    tRefCounted* p = shader;
    if (p) {
        p->AddRef();
    }
    if (flare.shader) {
        flare.shader->Release();
    }
    flare.shader = shader;
}

// 0x8017CD08
void tLensFlare::SetColour(unsigned int index, tColour colour) {
    m_flares[index].colour = colour;
}

// 0x8017CD20
void tLensFlare::SetDistance(unsigned int index, float distance) {
    m_flares[index].distance = distance;
}

// 0x8017CD34
void tLensFlare::SetWidth(unsigned int index, float width) {
    m_flares[index].halfWidth = 0.5f * width;
}

// 0x8017CD50
void tLensFlare::SetHeight(unsigned int index, float height) {
    m_flares[index].halfHeight = 0.5f * height;
}

// 0x8017CD6C
// NONMATCHING: frame size / stack offsets and the colour build scheduling (same as tCorona);
// the quad corner math and the six vertex emits match
void tLensFlare::DisplayEffect(const rmt::Vector& position, float intensity) {
    if (m_numFlares == 0) {
        return;
    }
    Flare* flares = m_flares;
    Flare* flare = flares;
    Flare* end = flares + m_numFlares;
    rmt::Vector pos;
    p3dCtx()->GetView()->m_camera->WorldToCamera(position, &pos);
    p3dCtx()->GetMatrixStack(0)->Push();
    p3dCtx()->GetMatrixStack(0)->LoadIdentity();
    pddiShader* shader = flares->shader->m_shader;
    gcPrimStream* stream = p3dPddi()->BeginPrims(shader, 0, 0x21, (end - flare) * 6);
    for (; flare < end; flare++) {
        tColour colour;
        SetRGBA(colour, (int)(intensity * ColourRed(flare->colour)), (int)(intensity * ColourGreen(flare->colour)),
                (int)(intensity * ColourBlue(flare->colour)), ColourAlpha(flare->colour));
        float x = pos.x - pos.x * flare->distance;
        float y = pos.y - pos.y * flare->distance;
        float halfWidth = flare->halfWidth * pos.z;
        float halfHeight = flare->halfHeight * pos.z;
        rmt::Vector p3, p2, p1, p0;
        pddiVector2 uv3, uv2, uv1, uv0;
        p3.x = x + halfWidth;
        p2.x = x - halfWidth;
        p1.x = x - halfWidth;
        p0.x = x + halfWidth;
        p3.y = y + halfHeight;
        p2.y = y + halfHeight;
        p1.y = y - halfHeight;
        p0.y = y - halfHeight;
        p3.z = pos.z;
        p2.z = pos.z;
        p1.z = pos.z;
        p0.z = pos.z;
        uv3.u = 1.0f;
        uv3.v = 1.0f;
        uv2.u = 0.0f;
        uv2.v = 1.0f;
        uv1.u = 0.0f;
        uv1.v = 0.0f;
        uv0.u = 1.0f;
        uv0.v = 0.0f;
        stream->Vertex(p3, colour, uv3);
        stream->Vertex(p1, colour, uv1);
        stream->Vertex(p2, colour, uv2);
        stream->Vertex(p3, colour, uv3);
        stream->Vertex(p0, colour, uv0);
        stream->Vertex(p1, colour, uv1);
    }
    p3dPddi()->EndPrims(stream);
    p3dCtx()->GetMatrixStack(0)->Pop();
}
