// UNIT-NOTE: the tDrawable TU: .text 0x801457E4-0x80146390 (GetBoundingBox, GetBoundingSphere,
// DisplayBoundingBox, ProcessShaders, then the empty __sinit 0x8014638C, .ctors 0x801FC550);
// .data 0x8024E088-0x8024E158 ("p3d_default", the tSafeEntityCaster<tShader> RTTI names,
// "tDrawable", RTTI records, vtable 0x8024E124); .bss 0x8029B860-0x8029B888 (the default box /
// sphere), .sbss 0x802A9920-0x802A9924 (their static guards), .sdata2 0x802AB870-0x802AB878.
// The __sinit initialises a file-scope object with an empty inline constructor; its one-byte
// storage is probably .sbss 0x802A9924.
#include "pure3d/tEntity.h"
#include "radmath/radmath.hpp"
#include "pure3d/tContext.h"
#include "pure3d/tPlatform.h"
#include "pure3d/tEntityStore.h"
#include "pure3d/tShader.h"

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

// TODO(header): pddi render context / gcPrimStream (only what is used)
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
template <class T>
inline T* p3dFind(const char* name) {
    tEntityStore* inventory = p3dContextD()->m_inventory;
    T* t = inventory->Find<T>(name);
    return t;
}
// end TODO(header)

#include "radmath/geometry.hpp" // rmt::Box3D, rmt::Sphere
// TODO(header): bounds as stored in the drawable chunks
struct VectorData {
    float x, y, z;
};
struct BoxData {
    VectorData low;
    VectorData high;
};
struct SphereData {
    VectorData centre;
    float radius;
};
// end TODO(header)

class tDrawable : public tEntity {
public:
    tDrawable() {}
    virtual ~tDrawable() {}
    virtual void Display() = 0;
    virtual void DisplayBoundingBox(tColour colour);
    virtual void ProcessShaders(void* callback);
    virtual void GetBoundingBox(rmt::Box3D* box);
    virtual void GetBoundingSphere(rmt::Sphere* sphere);
};

// 0x801457E4
void tDrawable::GetBoundingBox(rmt::Box3D* box) {
    static bool first = true;
    static BoxData s_box;
    if (first) {
        s_box.low.x = 0.0f;
        s_box.low.y = 0.0f;
        s_box.low.z = 0.0f;
        s_box.high.x = 1.0f;
        s_box.high.y = 1.0f;
        s_box.high.z = 1.0f;
        first = false;
    }
    box->low.x = s_box.low.x;
    box->low.y = s_box.low.y;
    box->low.z = s_box.low.z;
    box->high.x = s_box.high.x;
    box->high.y = s_box.high.y;
    box->high.z = s_box.high.z;
}

// 0x8014586C
void tDrawable::GetBoundingSphere(rmt::Sphere* sphere) {
    static bool first = true;
    static SphereData s_sphere;
    if (first) {
        s_sphere.centre.x = 0.0f;
        s_sphere.centre.y = 0.0f;
        s_sphere.centre.z = 0.0f;
        s_sphere.radius = 1.0f;
        first = false;
    }
    sphere->centre.x = s_sphere.centre.x;
    sphere->centre.y = s_sphere.centre.y;
    sphere->centre.z = s_sphere.centre.z;
    sphere->radius = s_sphere.radius;
}

// 0x801458DC
// NONMATCHING: stack layout only (the tSafeEntityCaster temporary sits 0x20 lower than in the
// target; frame size, box and colour temporaries match)
void tDrawable::DisplayBoundingBox(tColour colour) {
    rmt::Box3D box;
    GetBoundingBox(&box);
    tShader* shader = p3dFind<tShader>("p3d_default");

    gcPrimStream* stream = p3dPddi()->BeginPrims(shader->GetShader(), 3, 0x20, 5);
    stream->Colour(colour);
    stream->Coord(box.low.x, box.low.y, box.low.z);
    stream->Next();
    stream->Colour(colour);
    stream->Coord(box.high.x, box.low.y, box.low.z);
    stream->Next();
    stream->Colour(colour);
    stream->Coord(box.high.x, box.high.y, box.low.z);
    stream->Next();
    stream->Colour(colour);
    stream->Coord(box.low.x, box.high.y, box.low.z);
    stream->Next();
    stream->Colour(colour);
    stream->Coord(box.low.x, box.low.y, box.low.z);
    stream->Next();
    p3dPddi()->EndPrims(stream);

    stream = p3dPddi()->BeginPrims(shader->GetShader(), 3, 0x20, 5);
    stream->Colour(colour);
    stream->Coord(box.high.x, box.high.y, box.high.z);
    stream->Next();
    stream->Colour(colour);
    stream->Coord(box.low.x, box.high.y, box.high.z);
    stream->Next();
    stream->Colour(colour);
    stream->Coord(box.low.x, box.low.y, box.high.z);
    stream->Next();
    stream->Colour(colour);
    stream->Coord(box.high.x, box.low.y, box.high.z);
    stream->Next();
    stream->Colour(colour);
    stream->Coord(box.high.x, box.high.y, box.high.z);
    stream->Next();
    p3dPddi()->EndPrims(stream);

    stream = p3dPddi()->BeginPrims(shader->GetShader(), 3, 0x20, 5);
    stream->Colour(colour);
    stream->Coord(box.high.x, box.high.y, box.high.z);
    stream->Next();
    stream->Colour(colour);
    stream->Coord(box.high.x, box.low.y, box.high.z);
    stream->Next();
    stream->Colour(colour);
    stream->Coord(box.high.x, box.low.y, box.low.z);
    stream->Next();
    stream->Colour(colour);
    stream->Coord(box.high.x, box.high.y, box.low.z);
    stream->Next();
    stream->Colour(colour);
    stream->Coord(box.high.x, box.high.y, box.high.z);
    stream->Next();
    p3dPddi()->EndPrims(stream);

    stream = p3dPddi()->BeginPrims(shader->GetShader(), 3, 0x20, 5);
    stream->Colour(colour);
    stream->Coord(box.low.x, box.high.y, box.high.z);
    stream->Next();
    stream->Colour(colour);
    stream->Coord(box.low.x, box.low.y, box.high.z);
    stream->Next();
    stream->Colour(colour);
    stream->Coord(box.low.x, box.low.y, box.low.z);
    stream->Next();
    stream->Colour(colour);
    stream->Coord(box.low.x, box.high.y, box.low.z);
    stream->Next();
    stream->Colour(colour);
    stream->Coord(box.low.x, box.high.y, box.high.z);
    stream->Next();
    p3dPddi()->EndPrims(stream);
}

// 0x80146388
void tDrawable::ProcessShaders(void* callback) {}

// TODO(header): unknown file-scope object with an empty inline constructor
struct EmptyStatic {
    EmptyStatic() {}
};
// end TODO(header)

EmptyStatic s_emptyStatic;

// @rename 0x8014638C __sinit_tDrawable_2_cpp
