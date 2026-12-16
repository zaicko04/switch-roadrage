// UNIT-NOTE: the tCorona TU: .text 0x8017C3F0-0x8017CB04, .data 0x80256068-0x80256158 (RTTI
// records, vtable 0x8025611C), .sdata 0x802A6978 (__RTTI__7tCorona), .sdata2 0x802ABAC0-0x802ABAD0.
#pragma fp_contract off
#define PURE3D_TMATRIXSTACK_REAL
#include "pure3d/tCorona.h"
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

// 0x8017C3F0
tCorona::tCorona() : m_shader(0), m_colour(0xFFFFFFFF) {
    m_frameDelay = 1;
    m_numFrames = 1;
    m_halfWidth = 1.0f;
    m_halfHeight = 1.0f;
    m_fixedSize = true;
}

// 0x8017C458
tCorona::~tCorona() {
    if (m_shader) {
        m_shader->Release();
        m_shader = 0;
    }
}

// 0x8017C4D4
void tCorona::SetColour(tColour colour) {
    m_colour = colour;
}

// 0x8017C4E0
void tCorona::SetShader(tShader* shader) {
    tRefCounted* p = shader;
    if (p) {
        p->AddRef();
    }
    if (m_shader) {
        m_shader->Release();
    }
    m_shader = shader;
}

// 0x8017C538
// NONMATCHING: frame 0x1B0 vs 0x208 (the target has 0x58 more unused inline slots between the
// colour build temps 0x14-0x1C and the Colour() arg copies; everything above shifts by 0x58;
// PURE3D_P3DCONTEXT_GAME_FORM doesn't add them) and the colour build is scheduled differently
// (target masks the alpha early, `clrrwi r0, m_colour, 24`, then rlwimi's the RGB into it; the
// SetAlpha operand order doesn't change it); the matrix transform and the four vertices match
void tCorona::DisplayEffect(const rmt::Vector& position, float intensity) {
    tColour colour;
    SetRGBA(colour, (int)(intensity * ColourRed(m_colour)), (int)(intensity * ColourGreen(m_colour)),
            (int)(intensity * ColourBlue(m_colour)), ColourAlpha(m_colour));
    float halfWidth = m_halfWidth;
    float halfHeight = m_halfHeight;
    rmt::Matrix view = *p3dCtx()->GetView()->m_camera->GetWorldToCameraMatrix();
    float x = view.m[0][0] * position.x + view.m[1][0] * position.y + view.m[2][0] * position.z + view.m[3][0];
    float y = view.m[0][1] * position.x + view.m[1][1] * position.y + view.m[2][1] * position.z + view.m[3][1];
    float z = view.m[0][2] * position.x + view.m[1][2] * position.y + view.m[2][2] * position.z + view.m[3][2];
    if (!m_fixedSize) {
        halfWidth *= z;
        halfHeight *= z;
    }
    float cell = 1.0f / m_numFrames;
    int frame = ((int)m_frame / m_frameDelay) % m_numFrames;
    float u0 = cell * frame;
    float u1 = u0 + cell;

    p3dCtx()->GetMatrixStack(0)->Push();
    p3dCtx()->GetMatrixStack(0)->LoadIdentity();
    pddiShader* shader = m_shader->m_shader;
    gcPrimStream* stream = p3dPddi()->BeginPrims(shader, 1, 0x21, 4);
    stream->Colour(colour);
    stream->UV(u0, 1.0f);
    stream->Coord(x - halfWidth, y + halfHeight, z);
    stream->Next();
    stream->Colour(colour);
    stream->UV(u1, 1.0f);
    stream->Coord(x + halfWidth, y + halfHeight, z);
    stream->Next();
    stream->Colour(colour);
    stream->UV(u0, 0.0f);
    stream->Coord(x - halfWidth, y - halfHeight, z);
    stream->Next();
    stream->Colour(colour);
    stream->UV(u1, 0.0f);
    stream->Coord(x + halfWidth, y - halfHeight, z);
    stream->Next();
    p3dPddi()->EndPrims(stream);
    p3dCtx()->GetMatrixStack(0)->Pop();
}
