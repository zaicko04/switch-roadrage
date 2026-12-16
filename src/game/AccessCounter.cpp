// UNIT-NOTE: game/AccessCounter.cpp and game/unk_8013ED94.cpp (this TU's __sinit) form one TU:
// .text 0x8013E794-0x8013EDD0, .data 0x8024D948-0x8024D964 ("AccessCounter", its vtable).
// Besides AccessCounter it holds three physics debug-draw helpers (line, box, cross) drawn
// through pddi with a lazily created "simple" shader.
#define RMT_VECTOR_COPY_CTOR
#define RMT_VECTOR_ASSIGN
#include "radmath/vector.hpp"
#include "game/AccessCounter.h"

// TODO(header): pddi / pure3d stand-ins (only what this TU uses)
#include "pddi/pddiTypes.h" // pddiColour

class gcPrimStream {
public:
    struct Vert {
        float position[3];   // 0x0
        float normal[3];     // 0xC
        float uv[4][2];      // 0x18
        unsigned int colour; // 0x38, stored RGBA
    };

    void Next();
    static unsigned int ToRGBA(const pddiColour& col) {
        unsigned int c = (col.Red() << 24) | (col.Green() << 16) | (col.Blue() << 8) | col.Alpha();
        return c;
    }
    void Colour(pddiColour col) {
        m_verts[m_current].colour = ToRGBA(col);
    }
    void Vertex(const rmt::Vector* v, pddiColour c) {
        Colour(c);
        Coord(v->x, v->y, v->z);
        Next();
    }
    void Coord(float x, float y, float z) {
        m_verts[m_current].position[0] = x;
        m_verts[m_current].position[1] = y;
        m_verts[m_current].position[2] = z;
    }

    unsigned char m_pad0[0x14];
    int m_current;   // 0x14
    Vert m_verts[2]; // 0x18
};

class pddiShader {
public:
    virtual void vf08();
    virtual void vf0C();
    virtual void vf10();
    virtual void vf14();
#ifdef PORT
    virtual void port_dtor_slot_vf14(); // GCC's second destructor slot
#endif
    virtual void vf18();
    virtual void vf1C();
    virtual void SetInt(unsigned int param, int value); // 0x20
};

class pddiRenderContext {
public:
    virtual void vf08();
    virtual void vf0C();
    virtual void vf10();
    virtual void vf14();
#ifdef PORT
    virtual void port_dtor_slot_vf14(); // GCC's second destructor slot
#endif
    virtual void vf18();
    virtual void vf1C();
    virtual void vf20();
    virtual void vf24();
    virtual void vf28();
    virtual void vf2C();
    virtual void vf30();
    virtual void vf34();
    virtual void vf38();
    virtual void vf3C();
    virtual void vf40();
    virtual void vf44();
    virtual void vf48();
    virtual void vf4C();
    virtual void vf50();
    virtual void vf54();
    virtual void vf58();
    virtual void vf5C();
    virtual void vf60();
    virtual void vf64();
    virtual void vf68();
    virtual void vf6C();
    virtual void vf70();
    virtual gcPrimStream* BeginPrims(pddiShader* shader, int type, int vertexType, int count); // 0x74
    virtual void EndPrims(gcPrimStream* stream);                                             // 0x78
};

class pddiDevice {
public:
    virtual void vf08();
    virtual void vf0C();
    virtual void vf10();
    virtual void vf14();
#ifdef PORT
    virtual void port_dtor_slot_vf14(); // GCC's second destructor slot
#endif
    virtual void vf18();
    virtual void vf1C();
    virtual void vf20();
    virtual void vf24();
    virtual void vf28();
    virtual pddiShader* NewShader(pddiRenderContext* context, const char* name, const char* aux); // 0x2C
};

class tContext {
public:
    unsigned char m_pad0[0xE8];
    pddiDevice* m_device;              // 0xE8
    pddiRenderContext* m_renderContext; // 0xEC
};
extern "C" tContext** fn_801402F0(); // p3d::context
// end TODO(header)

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

static pddiShader* s_shader;

static inline void ScaleVector(rmt::Vector& out, const rmt::Vector& v, float s) {
    out.x = v.x * s;
    out.y = v.y * s;
    out.z = v.z * s;
}

#pragma auto_inline off

// 0x8013E794
AccessCounter::AccessCounter() {
    m_count = 0;
}

// 0x8013E7AC
AccessCounter::~AccessCounter() {}

// 0x8013E7F8
void AccessCounter::Release() {
    m_count--;
    if (m_count == 0) {
        delete this;
    }
}

// 0x8013E848
// Draws a line from a to b.
void fn_8013E848(const rmt::Vector& a, const rmt::Vector& b, const pddiColour& colourA,
                 const pddiColour& colourB) {
    if (s_shader == 0) {
        pddiRenderContext* context = (*fn_801402F0())->m_renderContext;
        s_shader = (*fn_801402F0())->m_device->NewShader(context, "simple", 0);
        s_shader->SetInt('TIL', 0);
    }
    gcPrimStream* stream = (*fn_801402F0())->m_renderContext->BeginPrims(s_shader, 2, 0x20, 0);
    stream->Colour(colourA);
    stream->Coord(a.x, a.y, a.z);
    stream->Next();
    stream->Colour(colourB);
    stream->Coord(b.x, b.y, b.z);
    stream->Next();
    (*fn_801402F0())->m_renderContext->EndPrims(stream);
}

// 0x8013EA0C
// Draws the vector dir starting at pos.
void fn_8013EA0C(const rmt::Vector& pos, const rmt::Vector& dir, int unused, const pddiColour& colour) {
    rmt::Vector end;
    end.x = pos.x + dir.x;
    end.y = pos.y + dir.y;
    end.z = pos.z + dir.z;
    fn_8013E848(pos, end, colour, colour);
}

// 0x8013EA64
// Draws the three edges at two opposite corners of a box.
void fn_8013EA64(const rmt::Vector& centre, const rmt::Vector& extent, const pddiColour& colour) {
    rmt::Vector corner;
    rmt::Vector p;
    rmt::Vector size;
    ScaleVector(size, extent, 2.0f);
    corner.x = centre.x + extent.x;
    corner.y = centre.y + extent.y;
    corner.z = centre.z + extent.z;
    p = corner;
    p.x -= size.x;
    fn_8013E848(corner, p, colour, colour);
    p.x = corner.x;
    p.y = corner.y - size.y;
    fn_8013E848(corner, p, colour, colour);
    p.y = corner.y;
    p.z = corner.z - size.z;
    fn_8013E848(corner, p, colour, colour);
    corner.x = centre.x - extent.x;
    corner.y = centre.y - extent.y;
    corner.z = centre.z - extent.z;
    p = corner;
    p.x += size.x;
    fn_8013E848(corner, p, colour, colour);
    p.x = corner.x;
    p.y = corner.y + size.y;
    fn_8013E848(corner, p, colour, colour);
    p.y = corner.y;
    p.z = corner.z + size.z;
    fn_8013E848(corner, p, colour, colour);
}

// 0x8013EC40
// Draws an axis-aligned cross of half-size size at pos.
void fn_8013EC40(const rmt::Vector& pos, float size, const pddiColour& colour) {
    rmt::Vector a = pos;
    a.x += size;
    rmt::Vector b = pos;
    b.x -= size;
    fn_8013E848(a, b, colour, colour);
    a = pos;
    a.y += size;
    b = pos;
    b.y -= size;
    fn_8013E848(a, b, colour, colour);
    a = pos;
    a.z += size;
    b = pos;
    b.z -= size;
    fn_8013E848(a, b, colour, colour);
}

#pragma auto_inline reset

// (merged from game/unk_8013ED94.cpp)
// @rename 0x8013ED94 __sinit_AccessCounter_cpp
