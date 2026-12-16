// UNIT-NOTE: the CPrimGroupShadow TU, .text 0x800BC38C-0x800BE7D0: the script tokenizer
// (ScriptReader, 0x800BC38C-0x800BCAA8), the shadow generator, CPrimGroupShadow and the shadow
// renderer; __sinit 0x800BE794 (.ctors 0x801FC508). The tokenizer may be a TU of its own: it uses
// no data, so nothing in the binary decides it.
#define PURE3D_P3DCONTEXT_GAME_FORM
#include "game/ScriptReader.h"

// TODO(header): MSL string / ctype
extern "C" int strcmp(const char* a, const char* b);
extern "C" void* memcpy(void* dst, const void* src, unsigned long n);
extern "C" unsigned char lbl_801FE4F8[256]; // __ctype_map
inline int isalnum(int c) { return lbl_801FE4F8[(unsigned char)c] & 0xD0; }
// end TODO(header)

#include "pure3d/tFile.h"

// 0x800BC38C
ScriptReader::ScriptReader(tFile* file) : m_buf(0), m_count(0), m_depth(0), m_saved(false) {
    m_count = file->GetSize();
    m_buf = new char[m_count];
    file->GetData(m_buf, m_count, 1);
    Reset();
}

// 0x800BC424
ScriptReader::~ScriptReader() {
    if (m_buf) {
        delete[] m_buf;
    }
    m_buf = 0;
    m_count = 0;
    m_pos = 0;
    m_tokLen = 0;
    m_line = 0;
    m_depth = 0;
    m_saved = false;
}

// 0x800BC4A0
void ScriptReader::Reset() {
    m_pos = -1;
    m_tokLen = 0;
    m_line = 1;
    m_depth = 0;
}

// 0x800BC4C0
bool ScriptReader::Next() {
    if (!m_buf) {
        return false;
    }
    if (m_pos >= 0) {
        m_pos += m_tokLen + 1;
    } else {
        m_pos = 0;
    }
    m_tokLen = 0;
    while (m_pos < m_count && IsSeparator(m_buf[m_pos])) {
        m_pos++;
    }
    if (m_pos >= m_count) {
        return false;
    }
    int left = m_count - m_pos;
    while (m_tokLen < left && !IsSeparator(m_buf[m_pos + m_tokLen])) {
        m_tokLen++;
    }
    if (IsComment()) {
        m_tokLen = 0;
        while (m_pos < m_count && m_buf[m_pos] != '\n') {
            m_pos++;
        }
        if (m_pos >= m_count) {
            return false;
        }
        m_line++;
        return Next();
    }
    if (m_tokLen == 1) {
        if (m_buf[m_pos] == '{') {
            m_depth++;
        }
        if (m_buf[m_pos] == '}') {
            m_depth--;
        }
    }
    return true;
}

// 0x800BC690
bool ScriptReader::Find(const char* token) {
    while (m_pos < m_count) {
        char buf[128];
        GetToken(buf, 128);
        if (strcmp(buf, token) == 0) {
            return true;
        }
        Next();
    }
    return false;
}

// 0x800BC710
int ScriptReader::GetToken(char* buf, int size) {
    if (!m_buf) {
        return 0;
    }
    if (!buf || !size) {
        return m_tokLen;
    }
    if (m_pos < 0) {
        return 0;
    }
    buf[0] = 0;
    if (size < m_tokLen) {
        memcpy(buf, m_buf + m_pos, size - 1);
        buf[size - 1] = 0;
    } else {
        memcpy(buf, m_buf + m_pos, m_tokLen);
        buf[m_tokLen] = 0;
    }
    return m_tokLen;
}

// 0x800BC7F0
bool ScriptReader::IsSeparator(char c) {
    if (c == '\n') {
        m_line++;
    }
    if (isalnum(c)) {
        return false;
    }
    if (c == '_') {
        return false;
    }
    if (c == '+') {
        return false;
    }
    if (c == '-') {
        return false;
    }
    if (c == '{') {
        return false;
    }
    if (c == '}') {
        return false;
    }
    if (c == '/') {
        return false;
    }
    if (c == '.') {
        return false;
    }
    if (c == ':') {
        return false;
    }
    if (c == '\\') {
        return false;
    }
    return true;
}

// 0x800BC8C8
bool ScriptReader::IsComment() {
    char* p = m_buf + m_pos;
    if ((p[0] == '/' && p[1] == '/') || p[0] == '#') {
        return true;
    }
    return false;
}

// 0x800BC908
int ScriptReader::Count(const char* token) {
    if (!Save()) {
        return 0;
    }
    int count;
    int depth = m_depth;
    count = 0;
    char buf[256];
    while (m_depth >= depth) {
        if (m_pos >= m_count) {
            break;
        }
        Next();
        GetToken((char*)buf, 256);
        if (m_depth == depth && strcmp(token, buf) == 0) {
            count++;
        }
    }
    Restore();
    return count;
}

// 0x800BCA20
bool ScriptReader::Save() {
    if (m_saved) {
        return false;
    }
    m_saved = true;
    m_savedPos = m_pos;
    m_savedLen = m_tokLen;
    m_savedLine = m_line;
    m_savedDepth = m_depth;
    return true;
}

// 0x800BCA64
bool ScriptReader::Restore() {
    if (!m_saved) {
        return false;
    }
    m_saved = false;
    m_pos = m_savedPos;
    m_tokLen = m_savedLen;
    m_line = m_savedLine;
    m_depth = m_savedDepth;
    return true;
}

#include "game/CPrimGroupShadow.h"
#include "game/AnimatingObject.h" // Normalize

#include "pure3d/tColour.h"
#include "pddi/pddiBaseShader.h"
#include "pddi/pddiRenderContext.h"
#include "pddi/pddiDisplay.h"
#include "pddi/pddiTexture.h"
#include "pddi/pddiPrimStream.h"
#include "pddi/gc/gcExtBufferCopy.h"
#include "pure3d/tShader.h"
#include "pure3d/tMatrixStack.h"
#include "pure3d/tPlatform.h"
#include "pure3d/tContext.h"
extern "C" tShader* lbl_802A934C; // the shadow volume shader
#include "radmath/geometry.hpp" // rmt::Vector4



// TODO(header): Dolphin GX (write-gather pipe and vertex setup)
union PPCWGPipe {
    unsigned char u8;
    unsigned short u16;
    unsigned int u32;
    float f32;
};
#ifdef PORT
// No write-gather pipe on the port: the vertices go to its immediate-mode gatherer (gx_state.cpp).
extern "C" void port_gx_position(float x, float y, float z);
extern "C" void port_gx_colour(unsigned char r, unsigned char g, unsigned char b, unsigned char a);
extern "C" void port_gx_end();
#include "port/gfx.h"
extern "C" GfxVertex* port_gx_vertices(int n); // gx_state.cpp
extern "C" GfxVertex* port_gx_ring_vertices(int n);
extern "C" void port_gx_draw_ring(GfxVertex* verts, int n);
extern "C" void* port_gx_defer(void (*fn)(void* data), int size);
extern "C" void port_gx_deferred_flush(const void* key);
// A shadow volume's vertices, written by deferred work (gfx_defer: the Vita's submission thread)
// instead of the game thread. The mesh positions are read in place (~CPrimGroupShadow waits for
// pending work); the silhouette edges are copied, the next FindSilhouette overwrites them.
struct PortShadowJob {
    const float* vertices; // first: the gfx_deferred_flush key (m_vertices)
    GfxVertex* out;
    float lx, ly, lz;
    int numEdges;
    // numEdges * 2 vertex numbers follow
};
static void PortShadowFill(void* data) {
    PortShadowJob* j = (PortShadowJob*)data;
    const unsigned short* edges = (const unsigned short*)(j + 1);
    GfxVertex v;
    __builtin_memset(&v, 0, sizeof(v));
    v.colour[0] = 0x30;
    v.colour[3] = 0x04;
    GfxVertex* out = j->out;
    for (int i = 0; i < j->numEdges; i++) {
        const float* a = j->vertices + edges[i * 2] * 3;
        const float* b = j->vertices + edges[i * 2 + 1] * 3;
        const float p[4][3] = {{a[0], a[1], a[2]},
                               {a[0] + j->lx, a[1] + j->ly, a[2] + j->lz},
                               {b[0], b[1], b[2]},
                               {b[0] + j->lx, b[1] + j->ly, b[2] + j->lz}};
        static const int order[6] = {0, 1, 2, 2, 1, 3};
        for (int k = 0; k < 6; k++, out++) {
            v.pos[0] = p[order[k]][0];
            v.pos[1] = p[order[k]][1];
            v.pos[2] = p[order[k]][2];
            *out = v;
        }
    }
}
inline void GXPosition3f32(float x, float y, float z) { port_gx_position(x, y, z); }
inline void GXColor1u32(unsigned int c) { port_gx_colour(c >> 24, c >> 16, c >> 8, c); }
inline void GXEnd() { port_gx_end(); }
#else
#define GXWGFifo (*(volatile PPCWGPipe*)0xCC008000)
inline void GXPosition3f32(float x, float y, float z) {
    GXWGFifo.f32 = x;
    GXWGFifo.f32 = y;
    GXWGFifo.f32 = z;
}
inline void GXColor1u32(unsigned int c) { GXWGFifo.u32 = c; }
inline void GXEnd() {}
#endif
extern "C" void fn_800E7404();                                          // GXClearVtxDesc
extern "C" void fn_800E7450(int fmt, int attr, int cnt, int type, int frac); // GXSetVtxAttrFmt
extern "C" void fn_800E6F3C(int attr, int type);                        // GXSetVtxDesc
extern "C" void fn_800E8150(int prim, int fmt, int count);              // GXBegin
extern "C" void fn_80193AD8(pddiRenderContext* context);                // gc context: load the matrices
// end TODO(header)

// TODO(header): game settings, GX
#include "game/CGameSettings.h"
extern "C" void fn_800E7D10(); // GX: flush before the copy
extern "C" void fn_800E7D90(); // GX: after the copy
// end TODO(header)

// TODO(header): shadow globals of this TU (.bss / .sbss)
extern "C" bool lbl_802A3998; // flip the shadow texture vertically this frame (starts true)
void fn_800BCEE8(float z, float u0, float u1, float v0, float v1);
void fn_800BCF84(float z, float u0, float u1, float v0, float v1);
extern "C" pddiExtBufferCopy* lbl_802A9350; // buffer copy extension
extern "C" pddiTexture* lbl_802A9354;       // shadow texture
extern "C" tShader* lbl_802A9358;    // shadow texture shader
// end TODO(header)

// 0x800BCAA8
// NONMATCHING: frame matches; the pddiColour temporaries / SetColour argument copy sit 4 bytes
// lower than the target's (0x40/0x38/0x28 vs 0x44/0x3C/0x30); code identical
CShadowGenerator::CShadowGenerator()
    : m_lightDir(1.0f, -1.0f, 0.0f), m_unk20(0), m_unk24(10.0f) {
    m_unk28 = new tShader;
    m_unk28->AddRef();
    m_colour = pddiColour(0, 0, 0, 0);
    lbl_802A9350 = (pddiExtBufferCopy*)p3dContext()->GetRenderContext()->GetExtension(0x00600001);
    lbl_802A9354 = lbl_802A9350->CreateDepthTexture(0x280, 0x210, 8);
    lbl_802A9350->CopyDepth(lbl_802A9354, false, 8, 8);
    lbl_802A9358 = new tShader("shadow", 0);
    lbl_802A9358->GetShader()->SetTexture(0x58544853, lbl_802A9354);
    lbl_802A9358->SetColour(0x4C434853, pddiColour(0, 0, 0, 0x69));
    lbl_802A9350->AddRef();
    lbl_802A9354->AddRef();
    lbl_802A9358->AddRef();
    m_length = 10.0f;
}

// @rename 0x800BCC7C __dt__16CShadowGeneratorFv
inline CShadowGenerator::~CShadowGenerator() {
    if (m_unk20) {
        fn_8015A4C0(m_unk20);
        m_unk20 = 0;
    }
    fn_8015A4C0(m_unk28);
    m_unk28 = 0;
    if (lbl_802A9358) {
        fn_8015A4C0(lbl_802A9358);
        lbl_802A9358 = 0;
    }
    if (lbl_802A9354) {
        lbl_802A9354->Release();
        lbl_802A9354 = 0;
    }
    if (lbl_802A9350) {
        lbl_802A9350->Release();
        lbl_802A9350 = 0;
    }
}

// 0x800BCD6C
void CShadowGenerator::SetPosition(rmt::Vector position) {
    m_position.x = position.x;
    m_position.y = position.y;
    m_position.z = position.z;
}

inline CGameSettings* GetGameSettings() {
    CGameSettings* settings = &lbl_80269DA4;
    return settings;
}

// 0x800BCD88
void fn_800BCD88() {
    pddiRenderContext* context = p3dContext()->m_renderContext;
    context->EnableZBuffer(true);
    context->SetZWrite(true);
    context->SetColourWrite(true, true, true, false);
    if (GetGameSettings()->fn_8001825C() == 2) {
        if (GetGameSettings()->fn_80017A8C(0x80)) {
            if (lbl_802A3998) {
                fn_800BCEE8(1.001f, 0.0f, 0.5f, 0.0f, 1.0f);
            } else {
                fn_800BCEE8(1.001f, 0.5f, 1.0f, 0.0f, 1.0f);
            }
        } else {
            if (lbl_802A3998) {
                fn_800BCEE8(1.001f, 0.0f, 1.0f, 0.0f, 0.5f);
            } else {
                fn_800BCEE8(1.001f, 0.0f, 1.0f, 0.5f, 1.0f);
            }
        }
        lbl_802A3998 = !lbl_802A3998;
    } else {
        fn_800BCEE8(1.001f, 0.0f, 1.0f, 0.0f, 1.0f);
    }
}

// 0x800BCEE8
void fn_800BCEE8(float z, float u0, float u1, float v0, float v1) {
    fn_800E7D10();
    lbl_802A9350->CopyDepth(lbl_802A9354, false, 8, 8);
    fn_800E7D90();
    fn_800BCF84(z, u0, u1, v0, v1);
}

inline tMatrixStack* p3dStack() {
    tMatrixStack* stack = p3dContext()->GetMatrixStack(0);
    return stack;
}

// 0x800BCF84
void fn_800BCF84(float z, float u0, float u1, float v0, float v1) {
    bool zWrite = p3dContext()->m_renderContext->GetZWrite();
    p3dContext()->m_renderContext->SetZWrite(false);
    p3dContext()->m_renderContext->SetProjectionMode(2);
    p3dStack()->Push();
    p3dStack()->LoadIdentity();
    pddiShader* shader = lbl_802A9358->m_shader;
    gcPrimStream* stream = p3dContext()->m_renderContext->BeginPrims(shader, 0, 1, 6);
    float width = p3dContext()->m_display->GetWidth();
    float height = p3dContext()->m_display->GetHeight();
    stream->UV(u0, v1);
    stream->Coord(rmt::Vector(0.0f, height, z));
    stream->Next();
    stream->UV(u0, v0);
    stream->Coord(rmt::Vector(0.0f, 0.0f, z));
    stream->Next();
    stream->UV(u1, v0);
    stream->Coord(rmt::Vector(width, 0.0f, z));
    stream->Next();
    stream->UV(u0, v1);
    stream->Coord(rmt::Vector(0.0f, height, z));
    stream->Next();
    stream->UV(u1, v0);
    stream->Coord(rmt::Vector(width, 0.0f, z));
    stream->Next();
    stream->UV(u1, v1);
    stream->Coord(rmt::Vector(width, height, z));
    stream->Next();
    p3dContext()->m_renderContext->EndPrims(stream);
    p3dStack()->Pop();
    p3dContext()->m_renderContext->SetProjectionMode(0);
    p3dContext()->m_renderContext->SetZWrite(zWrite);
}

// 0x800BD3EC
// NONMATCHING: frame matches; the SetColour argument copy is at 0x2C vs the target's 0x28; code identical
CPrimGroupShadow::CPrimGroupShadow(tPrimGroup* primGroup)
    : m_primType(0), m_numTriangles(0), m_numEdges(0), m_maxEdges(0), m_triangles(0),
      m_vertices(0), m_normals(0), m_facing(0), m_edges(0), m_primGroup(0) {
    m_primGroup = (tPrimGroupStreamed*)primGroup;
    m_primGroup->AddRef();
    m_primType = ((tPrimGroupStreamed*)primGroup)->GetVertexCount();
    m_numTriangles = GetNumTriangles(primGroup->m_primType, ((tPrimGroupStreamed*)primGroup)->GetIndexCount());
    m_maxEdges = m_numTriangles * 3;
    m_triangles = new Triangle[m_numTriangles];
    m_vertices = ((tPrimGroupStreamed*)primGroup)->m_vertices->m_coords;
    m_normals = new rmt::Vector[m_numTriangles];
    m_facing = new unsigned char[m_numTriangles];
    m_edges = new unsigned short[m_maxEdges * 2];
    if (!lbl_802A934C) {
        lbl_802A934C = new tShader;
    }
    lbl_802A934C->SetColour(0x46464944, pddiColour(0x19, 0, 0, 4));
    lbl_802A934C->m_shader->SetInt(0x444D4853, 0);
    lbl_802A934C->GetShader()->SetInt(0x0054494C, 0);
    lbl_802A934C->GetShader()->SetInt(0x444D4C42, 0);
    Build();
}

// @rename 0x800BD5E4 __dt__9tDrawableFv

// 0x800BD648
CPrimGroupShadow::~CPrimGroupShadow() {
#ifdef PORT
    port_gx_deferred_flush(m_vertices); // PortShadowFill reads the mesh's positions
#endif
    if (m_primGroup) {
        fn_8015A4C0(m_primGroup);
        m_primGroup = 0;
    }
    delete[] m_triangles;
    delete[] m_normals;
    delete[] m_facing;
    delete[] m_edges;
}

// 0x800BD6FC
int CPrimGroupShadow::GetNumTriangles(int primType, int numVertices) {
    switch (primType) {
    case 0:
        return numVertices / 3;
    case 1:
        return numVertices - 2;
    case 2:
        return numVertices / 2;
    case 3:
        return numVertices - 1;
    case 4:
        return numVertices;
    }
    return 0;
}

// 0x800BD76C
void CPrimGroupShadow::FindNeighbours() {
    for (unsigned short i = 0; i < m_numTriangles; i++) {
        unsigned short j = 0;
        Triangle* t = &m_triangles[i];
        for (; j < m_numTriangles; j++) {
            if (i == j) {
                continue;
            }
            Triangle* o = &m_triangles[j];
            if (t->m_neighbour[0] == 0xFFFF) {
                if ((t->m_vertex[1] == o->m_vertex[0] && t->m_vertex[0] == o->m_vertex[1]) ||
                    (t->m_vertex[1] == o->m_vertex[1] && t->m_vertex[0] == o->m_vertex[2]) ||
                    (t->m_vertex[1] == o->m_vertex[2] && t->m_vertex[0] == o->m_vertex[0])) {
                    t->m_neighbour[0] = j;
                }
            }
            if (t->m_neighbour[1] == 0xFFFF) {
                if ((t->m_vertex[2] == o->m_vertex[0] && t->m_vertex[1] == o->m_vertex[1]) ||
                    (t->m_vertex[2] == o->m_vertex[1] && t->m_vertex[1] == o->m_vertex[2]) ||
                    (t->m_vertex[2] == o->m_vertex[2] && t->m_vertex[1] == o->m_vertex[0])) {
                    t->m_neighbour[1] = j;
                }
            }
            if (t->m_neighbour[2] == 0xFFFF) {
                if ((t->m_vertex[0] == o->m_vertex[0] && t->m_vertex[2] == o->m_vertex[1]) ||
                    (t->m_vertex[0] == o->m_vertex[1] && t->m_vertex[2] == o->m_vertex[2]) ||
                    (t->m_vertex[0] == o->m_vertex[2] && t->m_vertex[2] == o->m_vertex[0])) {
                    t->m_neighbour[2] = j;
                }
            }
        }
    }
}

// 0x800BD914
// NONMATCHING: frame 0x70 vs 0x80 (0x10 more below e2 in the target) and the first loop copies
// the index base pointer (addi r10,r4,0) where the target uses it directly
void CPrimGroupShadow::Build() {
    unsigned short i;
    unsigned short stride = 0;
    switch (m_primGroup->m_primType) {
    case 0:
        stride = 3;
        break;
    case 1:
        stride = 1;
        break;
    }
    unsigned short* indices = m_primGroup->m_indices;
    unsigned short a = 0;
    unsigned short b = 1;
    unsigned short c = 2;
    for (i = 0; i < m_numTriangles; i++) {
        m_triangles[i].m_vertex[0] = indices[a];
        m_triangles[i].m_vertex[1] = indices[b];
        m_triangles[i].m_vertex[2] = indices[c];
        m_triangles[i].m_neighbour[0] = 0xFFFF;
        m_triangles[i].m_neighbour[1] = 0xFFFF;
        m_triangles[i].m_neighbour[2] = 0xFFFF;
        a += stride;
        b += stride;
        c += stride;
    }
    FindNeighbours();
    a = 0;
    b = 1;
    c = 2;
    for (i = 0; i < m_numTriangles; i++) {
        Triangle* t = &m_triangles[i];
        rmt::Vector p0 = m_vertices[t->m_vertex[0]];
        rmt::Vector p1 = m_vertices[t->m_vertex[1]];
        rmt::Vector p2 = m_vertices[t->m_vertex[2]];
        rmt::Vector e1;
        rmt::Vector e2;
        e1.Sub(p1, p0);
        e2.Sub(p2, p1);
        m_normals[i].CrossProduct(e1, e2);
        a += stride;
        b += stride;
        c += stride;
    }
}

inline rmt::Vector GetLight(CShadowGenerator* generator) {
    generator->m_lightDir.x = generator->m_position.x;
    generator->m_lightDir.y = generator->m_position.y;
    generator->m_lightDir.z = generator->m_position.z;
    generator->m_lightDir.y += -10000.0f;
    generator->m_lightDir.x += -2500.0f;
    rmt::Vector light;
    p3dContext()->ViewToWorld(generator->m_lightDir, &light);
    Normalize(&light);
    light.Scale(generator->m_length);
    return light;
}
// 0x800BDAF8
// NONMATCHING: frame 0x80 vs 0x78 (one more 8-byte temporary in the target); code identical
void CPrimGroupShadow::FindSilhouette() {
    m_primGroup->GetVertexCount();
    rmt::Vector light;
    light = GetLight(m_generator);
    rmt::Vector toLight = light * -1.0f;
    unsigned short i;
    for (i = 0; i < m_numTriangles; i++) {
        m_facing[i] = m_normals[i].DotProduct(toLight) > 0.0f;
    }
    m_numEdges = 0;
    for (i = 0; i < m_numTriangles; i++) {
        if (m_facing[i]) {
            continue;
        }
        for (unsigned short e = 0; e < 3; e++) {
            unsigned short n = m_triangles[i].m_neighbour[e];
            if (n == 0xFFFF || m_facing[n]) {
                m_edges[m_numEdges * 2 + 1] = m_triangles[i].m_vertex[e];
                m_edges[m_numEdges * 2] = m_triangles[i].m_vertex[(e + 1) % 3];
                m_numEdges++;
            }
        }
    }
}

// 0x800BDD20
void CPrimGroupShadow::SetBlendMode2() {
    lbl_802A934C->m_shader->SetInt(0x444D4C42, 2);
}

// 0x800BDD60
void CPrimGroupShadow::SetBlendMode3() {
    lbl_802A934C->m_shader->SetInt(0x444D4C42, 3);
}

// 0x800BDDA0
// NONMATCHING: frame 0x138 vs 0xD8 (inline temporaries) and the shader pointer is loaded straight
// into r30; vertex b's first reload/fp register order differs slightly
void CPrimGroupShadow::Display() {
    pddiShader* shader = lbl_802A934C->m_shader;
    if (shader->m_id != lbl_802A70A0) {
        if (lbl_802A99FC) {
            lbl_802A99FC->EndShader();
        }
        lbl_802A70A0 = shader->m_id;
        ((pddiBaseShader*)shader)->SetupShader();
        ((pddiBaseShader*)shader)->SetPass(0);
        lbl_802A99FC = (pddiBaseShader*)shader;
    } else if (shader->GetPasses() != 1) {
        ((pddiBaseShader*)shader)->SetPass(0);
    }
    fn_80193AD8(p3dContext()->m_renderContext);
    rmt::Vector light;
    light = GetLight(m_generator);
    float lx = light.x;
    float ly = light.y;
    float lz = light.z;
    fn_800E7404();
    fn_800E7450(0, 9, 1, 4, 0);
    fn_800E6F3C(9, 1);
    fn_800E7450(0, 11, 1, 5, 0);
    fn_800E6F3C(11, 1);
#ifdef PORT
    if (GfxVertex* ring = port_gx_ring_vertices(m_numEdges * 6)) {
        int edgeBytes = m_numEdges * 2 * (int)sizeof(unsigned short);
        PortShadowJob* job = (PortShadowJob*)port_gx_defer(PortShadowFill, (int)sizeof(PortShadowJob) + edgeBytes);
        if (job) {
            job->vertices = (const float*)m_vertices;
            job->out = ring;
            job->lx = lx;
            job->ly = ly;
            job->lz = lz;
            job->numEdges = m_numEdges;
            __builtin_memcpy(job + 1, m_edges, edgeBytes);
            port_gx_draw_ring(ring, m_numEdges * 6);
            return;
        }
    }
#endif
    fn_800E8150(0x90, 0, m_numEdges * 6);
#ifdef PORT
    // The same vertices written straight into the immediate-mode buffer (~4000 a frame in a
    // race; two calls per vertex cost the main thread ~0.6 ms).
    if (GfxVertex* out = port_gx_vertices(m_numEdges * 6)) {
        for (int i = 0; i < m_numEdges; i++) {
            const rmt::Vector& a = m_vertices[m_edges[i * 2]];
            const rmt::Vector& b = m_vertices[m_edges[i * 2 + 1]];
            const float p[4][3] = {{a.x, a.y, a.z},
                                   {a.x + lx, a.y + ly, a.z + lz},
                                   {b.x, b.y, b.z},
                                   {b.x + lx, b.y + ly, b.z + lz}};
            static const int order[6] = {0, 1, 2, 2, 1, 3};
            for (int k = 0; k < 6; k++, out++) {
                out->pos[0] = p[order[k]][0];
                out->pos[1] = p[order[k]][1];
                out->pos[2] = p[order[k]][2];
                out->colour[0] = 0x30;
                out->colour[1] = 0x00;
                out->colour[2] = 0x00;
                out->colour[3] = 0x04;
            }
        }
        GXEnd();
        return;
    }
#endif
    for (int i = 0; i < m_numEdges; i++) {
        rmt::Vector a = m_vertices[m_edges[i * 2]];
        rmt::Vector* b = &m_vertices[m_edges[i * 2 + 1]];
        rmt::Vector aExt = a + rmt::Vector(lx, ly, lz);
        rmt::Vector bExt = *b + rmt::Vector(lx, ly, lz);
        GXPosition3f32(a.x, a.y, a.z);
        GXColor1u32(0x30000004);
        GXPosition3f32(aExt.x, aExt.y, aExt.z);
        GXColor1u32(0x30000004);
        GXPosition3f32(b->x, b->y, b->z);
        GXColor1u32(0x30000004);
        GXPosition3f32(b->x, b->y, b->z);
        GXColor1u32(0x30000004);
        GXPosition3f32(aExt.x, aExt.y, aExt.z);
        GXColor1u32(0x30000004);
        GXPosition3f32(bExt.x, bExt.y, bExt.z);
        GXColor1u32(0x30000004);
    }
    GXEnd();
}

// 0x800BE074
void CPrimGroupShadow::SetGenerator(CShadowGenerator* generator) {
    m_generator = generator;
}

// 0x800BE07C
ShadowRenderable::ShadowRenderable() {}

// 0x800BE0CC
ShadowRenderable::~ShadowRenderable() {}

// TODO(header): players, vehicles and traffic (game/VehicleAIRenderData.h, game/DrawTraffic)
// The shadow passes take the CShadowGenerator (ShadowRenderable+0x4); the other units declare
// the parameter as CPrimGroupShadow*, so the same mangled names are kept here.
class VehicleAIRenderData {
public:
    float GetRideHeight();                        // 0x800AC9E4
    void DisplayShadow(CPrimGroupShadow* shadow); // 0x800ACA08
    unsigned char m_pad0[0x474];
    bool m_unk474; // 0x474 has a ride height
};
struct ShadowVehicle {
    unsigned char m_pad0[0x120];
    VehicleAIRenderData* m_renderData; // 0x120
};
struct ShadowPlayer {
    unsigned char m_pad0[0xC];
    ShadowVehicle* m_vehicle; // 0xC
    unsigned char m_pad10[0x20];
};
extern "C" ShadowPlayer lbl_8026AA48[2];
struct ShadowAiDriver {
    unsigned char m_pad0[0x60];
    bool m_active; // 0x60
};
struct ShadowAiPlayer {
    unsigned char m_pad0[0xC];
    ShadowVehicle* m_vehicle; // 0xC
    unsigned char m_pad10[0x24];
    ShadowAiDriver* m_driver; // 0x34
};
extern "C" ShadowAiPlayer lbl_8026AE20[2];
class TrafficManager {
public:
    void fn_800530C0(CPrimGroupShadow* shadow);
};
extern "C" TrafficManager lbl_8026ABF0;
class tView;
extern "C" tView* fn_8014315C(tContext* context);              // tContext::GetView
extern "C" tRefCounted* fn_8016473C(tView* view, int i);       // tView::GetLight?
extern "C" void fn_800EB9CC(int enable, int i);
// end TODO(header)

inline void SetRef(tRefCounted*& ref, tRefCounted* obj) {
    if (ref != obj) {
        if (obj) {
            obj->AddRef();
        }
        if (ref) {
            fn_8015A4C0(ref);
        }
        ref = obj;
    }
}
inline VehicleAIRenderData* GetRenderData(ShadowVehicle* vehicle) {
    VehicleAIRenderData* r = vehicle->m_renderData;
    return r;
}
inline ShadowPlayer* GetShadowPlayer(int i) {
    ShadowPlayer* p = &lbl_8026AA48[i];
    return p;
}
inline ShadowAiPlayer* GetShadowAiPlayer(int i) {
    ShadowAiPlayer* p = &lbl_8026AE20[i];
    return p;
}
inline bool IsActive(ShadowAiPlayer* ai) { return ai->m_driver ? ai->m_driver->m_active : false; }
inline void DrawVehicleShadow(VehicleAIRenderData* renderData, CShadowGenerator* generator) {
    if (renderData->m_unk474) {
        generator->m_length = 5.0f + renderData->GetRideHeight();
    } else {
        generator->m_length = 5.0f;
    }
    renderData->DisplayShadow((CPrimGroupShadow*)generator);
}
inline TrafficManager* GetTrafficManager() {
    TrafficManager* t = &lbl_8026ABF0;
    return t;
}

// 0x800BE1E4
// NONMATCHING: frame 0xA0 vs 0xD0 (more inline-local slots in the target) and callee-saved
// register assignment in the player loop; the instruction sequence is otherwise the same
void ShadowRenderable::Display() {
    tRefCounted* light = fn_8016473C(fn_8014315C(p3dContext()), 0);
    if (m_generator.m_unk20 != light) {
        if (light) {
            light->AddRef();
        }
        if (m_generator.m_unk20) {
            fn_8015A4C0(m_generator.m_unk20);
        }
        m_generator.m_unk20 = light;
    }
    p3dContext()->m_renderContext->SetZWrite(false);
    p3dContext()->m_renderContext->SetColourWrite(false, false, false, true);
    fn_800EB9CC(1, 0);
    fn_800BCF84(1.001f, 0.0f, 1.0f, 0.0f, 1.0f);
    fn_800EB9CC(0, 0);
    int numPlayers = GetGameSettings()->fn_8001825C();
    for (int i = 0; i < numPlayers + 2; i++) {
        VehicleAIRenderData* renderData;
        if (i >= numPlayers) {
            ShadowAiPlayer* ai = GetShadowAiPlayer(i - numPlayers);
            if (!IsActive(ai)) {
                continue;
            }
            renderData = GetRenderData(ai->m_vehicle);
        } else {
            renderData = GetRenderData(GetShadowPlayer(i)->m_vehicle);
        }
        DrawVehicleShadow(renderData, &m_generator);
    }
    m_generator.m_length = 5.0f;
    GetTrafficManager()->fn_800530C0((CPrimGroupShadow*)&m_generator);
    if (GetGameSettings()->fn_8001825C() == 1) {
        p3dContext()->m_renderContext->EnableZBuffer(true);
        p3dContext()->m_renderContext->SetZWrite(true);
        p3dContext()->m_renderContext->SetColourWrite(true, true, true, false);
    } else {
        fn_800BCD88();
    }
}

// TODO(header): shadow projection (radmath)
extern "C" void fn_8005BC60(rmt::Matrix* out, rmt::Vector4* plane, rmt::Vector4* light);
// end TODO(header)

// 0x800BE434
// NONMATCHING: frame 0x178 vs 0x1F8 (0x80 more inline-temporary space in the target) and r29/r30
// swapped between shadow and normal/fog; the instruction sequence is otherwise identical
// Draws a drawable flattened onto the ground plane (normal through the matrix position at
// height) as a blob shadow; zCompare forces the z compare mode to 1 while drawing.
extern "C" void fn_800BE434(rmt::Matrix m, tDrawable* shadow, rmt::Vector normal, bool zCompare,
                            float height) {
    rmt::Matrix projection;
    rmt::Matrix translate;
    rmt::Matrix rotation;
    rmt::Vector4 light = {0.0f, 1.0f, 0.0f, 0.0f};
    rmt::Vector4 plane;
    float x = m.m[3][0];
    float z = m.m[3][2];
    translate.Identity();
    translate.m[3][0] = m.m[3][0];
    translate.m[3][1] = height + 0.25f;
    translate.m[3][2] = m.m[3][2];
    rotation = m;
    rotation.m[3][0] = 0.0f;
    rotation.m[3][1] = 0.0f;
    rotation.m[3][2] = 0.0f;
    plane.x = normal.x;
    plane.y = normal.y;
    plane.z = normal.z;
    plane.w = -1.0f * (x * normal.x + height * normal.y + z * normal.z);
    projection.Identity();
    fn_8005BC60(&projection, &plane, &light);
    int compare;
    if (zCompare) {
        compare = p3dContext()->m_renderContext->GetZCompare();
        p3dContext()->m_renderContext->SetZCompare(1);
    }
    p3dContext()->m_renderContext->SetZWrite(false);
    bool fog = p3dContext()->m_renderContext->IsFogEnabled();
    p3dContext()->m_renderContext->EnableFog(false);
    p3dStack()->Push();
    p3dStack()->Multiply(translate);
    p3dStack()->Multiply(projection);
    p3dStack()->Multiply(rotation);
    shadow->Display();
    p3dStack()->Pop();
    p3dContext()->m_renderContext->EnableFog(fog);
    p3dContext()->m_renderContext->SetZWrite(true);
    if (zCompare) {
        p3dContext()->m_renderContext->SetZCompare(compare);
    }
}

// Header-level statics seen in many game TUs (each TU has its own copy).
// TODO(header): unknown 8-byte type whose constructor sets its first word to -1
struct UnkHandle {
    UnkHandle() : m_id(-1) {}
    int m_id;   // 0x0
    int m_unk4; // 0x4
};
// end TODO(header)
static rmt::Vector s_unkVector0(0.0f, 1.0f, 0.0f);
static UnkHandle s_unkHandle;
static rmt::Vector s_unkVector1(0.0f, 0.0f, 0.0f);
static rmt::Vector s_unkVector2(0.0f, 0.0f, 0.0f);

// 0x800BE794
// (__sinit_CPrimGroupShadow_cpp: the header statics above)

// @rename 0x801A1F58 Identity__Q23rmt6MatrixFv
