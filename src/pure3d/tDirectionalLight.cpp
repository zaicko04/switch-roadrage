// UNIT-NOTE: the tDirectionalLight TU: .text 0x80145608-0x801457E4 (ctor, SetDirection, the
// hardware update, dtor); .data 0x8024E010-0x8024E088 ("tDirectionalLight", RTTI records, vtable
// 0x8024E06C); .sdata2 0x802AB868-0x802AB870.
#include "pure3d/tEntity.h"
#include "radmath/radmath.hpp"
#include "pure3d/tContext.h"
#include "pure3d/tPlatform.h"

// TODO(header): tColour
#ifndef PURE3D_TCOLOUR_P3D_TODO
#define PURE3D_TCOLOUR_P3D_TODO
struct tColour {
    int Alpha() const { return c >> 24; }
    int Red() const { return (c >> 16) & 0xFF; }
    int Green() const { return (c >> 8) & 0xFF; }
    int Blue() const { return c & 0xFF; }
    unsigned int c;
};
#endif
// end TODO(header)

// TODO(header): pddi render context / gcPrimStream / tShader (only what is used)
class pddiShader;
class gcPrimStream {
public:
    struct Vert {
        float position[3];
        float normal[3];
        float uv[4][2];
        unsigned int colour; // 0x38, stored RGBA
    };

    void Next();
    void Colour(tColour c) {
        unsigned int rgba = (c.Red() << 24) | (c.Green() << 16) | (c.Blue() << 8) | c.Alpha();
        m_verts[m_current].colour = rgba;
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
    virtual void vf7C();
    virtual void vf80();
    virtual void vf84();
    virtual void vf88();
    virtual void vf8C();
    virtual void EnableLight(int handle, bool enable);                      // 0x90
    virtual void vf94();
    virtual void SetLightType(int handle, int type);                        // 0x98
    virtual void vf9C();
    virtual void SetLightColour(int handle, tColour colour);                // 0xA0
    virtual void vfA4();
    virtual void vfA8();
    virtual void vfAC();
    virtual void SetLightDirection(int handle, const rmt::Vector& dir);     // 0xB0
};
inline tContext* p3dContextD() {
    tPlatform* pl = tPlatform::Get();
    tContext* c = pl->m_context;
    return c;
}
inline pddiRenderContext* p3dPddi() {
    tContext* c = p3dContextD();
    return c->m_renderContext;
}
// end TODO(header)

// TODO(header): tLight (TU pure3d/tLight.cpp)
class tLight : public tEntity {
public:
    tLight();                       // 0x80150CD8
    virtual ~tLight();              // 0x80150D30
    virtual void Activate(int handle); // 0x80150D94
    virtual void Deactivate();      // 0x80150DCC
    virtual void Update() = 0;      // 0x14

    tColour m_colour; // 0x10
    int m_handle;     // 0x14
    bool m_active;    // 0x18
    bool m_enabled;   // 0x19
#ifdef PORT
    // 0x1A-0x1C is tail padding: CodeWarrior never reuses it, GCC would.
    unsigned char port_tail1A[2];
#endif
};
// @rename 0x80150CD8 __ct__6tLightFv
// @rename 0x80150D30 __dt__6tLightFv
// end TODO(header)

// size 0x2C
class tDirectionalLight : public tLight {
public:
    tDirectionalLight();
    virtual ~tDirectionalLight();
    virtual void Update();
    void SetDirection(float x, float y, float z);

    int m_unk1C;             // 0x1C
    rmt::Vector m_direction; // 0x20
};

// 0x80145608
tDirectionalLight::tDirectionalLight() {
    m_direction.x = 0.0f;
    m_direction.y = 0.0f;
    m_direction.z = 1.0f;
}

// 0x80145658
void tDirectionalLight::SetDirection(float x, float y, float z) {
    m_direction.x = x;
    m_direction.y = y;
    m_direction.z = z;
    m_direction.Normalize();
    Update();
}

// 0x801456A8
void tDirectionalLight::Update() {
    if (m_active) {
        p3dPddi()->EnableLight(m_handle, m_enabled);
        p3dPddi()->SetLightType(m_handle, 0);
        p3dPddi()->SetLightColour(m_handle, m_colour);
        p3dPddi()->SetLightDirection(m_handle, m_direction);
    }
}

// 0x80145780
tDirectionalLight::~tDirectionalLight() {}
