// Pure2D::Poly and the pure3d/pddi stand-ins it needs (TODO(header) blocks inside are still
// stand-ins). Shared by src/pure3d/tDrawable.cpp (the Poly TU) and scrooby/FeResourceManager.cpp.
#ifndef PURE3D_PURE2DPOLY_H
#define PURE3D_PURE2DPOLY_H
#include "scrooby/FeAllocatesMemory.h"
#include "scrooby/FeEntity.h"
#include "scrooby/Drawable.h"

// TODO(header): pure3d tEntity / tDrawable
#ifndef PURE3D_TENTITY_POLY_TODO
#define PURE3D_TENTITY_POLY_TODO
class tEntity : public tRefCounted {
public:
    tEntity();
    virtual ~tEntity();
    unsigned long long m_uid; // 0x8
};
#endif
class tDrawable : public tEntity {
public:
    tDrawable() {}
    virtual ~tDrawable() {}
    virtual void Display() = 0;
    virtual void ProcessShaders(void* callback); // 0x801458DC
    virtual void SetShader(void* shader);        // 0x80146388
    virtual void GetBoundingBox(void* box);      // 0x801457E4
    virtual void GetBoundingSphere(void* sphere); // 0x8014586C
};
// end TODO(header)

// TODO(header): pure3d tShader / pddiShader
class pddiShader {
public:
    virtual void vf00();
    virtual void vf04();
    virtual void vf08();
    virtual void vf0C();
#ifdef PORT
    virtual void port_dtor_slot_vf0C(); // GCC's second destructor slot
#endif
    virtual void vf10();
    virtual void vf14();
    virtual void SetInt(unsigned int param, int value); // 0x20
};
class tShader : public tRefCounted {
public:
    tShader(); // 0x8015A510
    unsigned char m_pad8[0x8];
    pddiShader* m_pddiShader; // 0x10
    unsigned char m_pad14[0x4];
};
// end TODO(header)

// TODO(header): gcPrimStream (pddi GameCube prim stream)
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
        m_verts[m_current].colour = (c.Red() << 24) | (c.Green() << 16) | (c.Blue() << 8) | c.Alpha();
    }
    void Vertex(const rmt::Vector& v, tColour c) {
        Colour(c);
        Coord(v.x, v.y, v.z);
        Next();
    }
    void Coord(float x, float y, float z) {
        m_verts[m_current].position[0] = x;
        m_verts[m_current].position[1] = y;
        m_verts[m_current].position[2] = z;
    }

    unsigned char m_pad0[0x14];
    int m_current; // 0x14
    Vert m_verts[2]; // 0x18
};
class pddiRenderContext {
public:
    virtual void vf00();
    virtual void vf04();
    virtual void vf08();
    virtual void vf0C();
#ifdef PORT
    virtual void port_dtor_slot_vf0C(); // GCC's second destructor slot
#endif
    virtual void vf10();
    virtual void vf14();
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
    virtual gcPrimStream* BeginPrims(pddiShader* shader, int type, int vertexType, int count); // 0x74
    virtual void EndPrims(gcPrimStream* stream);                                             // 0x78
};
class tInventory;
class tLoadManager;
class tContext {
public:
    tInventory* m_inventory;     // 0x0
    tLoadManager* m_loadManager; // 0x4
    unsigned char m_pad8[0xE4];
    pddiRenderContext* m_pddi; // 0xEC

    tInventory* GetInventory() { return m_inventory; }
    tLoadManager* GetLoadManager() { return m_loadManager; }
};
extern "C" tContext** fn_801402F0(); // p3d::context
// end TODO(header)

// TODO(header): FeDrawable (scrooby/FeDrawable.h declares it as a static member)
extern "C" void fn_80107BF0(tColour& colour, const tColour& modulate); // modulate colour by tint
// end TODO(header)

namespace Pure2D {

// vtable 0x8024A6A8, size 0x24
class Poly : public tDrawable, public FeAllocatesMemory {
public:
    Poly(int count, const rmt::Vector* points, const tColour* colours);
    virtual ~Poly();
    virtual void Display();
    void SetColour(const tColour& colour);

    int m_count;            // 0x10 vertices of the triangle list
    rmt::Vector* m_points;  // 0x14
    tColour* m_colours;     // 0x18
    tShader* m_shader;      // 0x1C
    tColour m_colour;       // 0x20 tint
};
} // namespace Pure2D


#endif
