#ifndef GAME_SIMPSONGEOMETRY_H
#define GAME_SIMPSONGEOMETRY_H

#include "game/SimpsonGeometryLoader.h"

// TODO(header): pure3d tDrawable / tPrimGroup / tGeometry (only what SimpsonGeometry needs).
// Replace with #include "pure3d/tGeometry.h" once game/SimpsonGeometryLoader.h drops its own
// tEntity / tChunkHandler / tSimpleChunkHandler stand-ins (guard PURE3D_TCHUNKHANDLER_SGEO_TODO),
// which clash with pure3d/tChunkHandler.h.
#ifndef PURE3D_TGEOMETRY_SGEO_TODO
#define PURE3D_TGEOMETRY_SGEO_TODO
class tDrawable : public tEntity {
public:
    virtual void Display(); // +0xC
    virtual void vf10();
    virtual void vf14();
};

class tPrimGroup : public tRefCounted {
public:
    virtual void Display(); // +0xC
};

struct tBox3D {
    float m_low[3];   // 0x0
    float m_high[3];  // 0xC
};

struct tSphere {
    float m_centre[3]; // 0x0
    float m_radius;    // 0xC
};

// vtable 0x8024E844, size 0x48
class tGeometry : public tDrawable {
public:
    tGeometry(int numPrimGroups); // 0x8014AED4
    virtual ~tGeometry();         // 0x8014AF94
    virtual void Display();
    // float-wise copies (the real types hold rmt::Vectors, which copy float by float)
    virtual void GetBoundingBox(tBox3D* box) {
        box->m_low[0] = m_box.m_low[0];
        box->m_low[1] = m_box.m_low[1];
        box->m_low[2] = m_box.m_low[2];
        box->m_high[0] = m_box.m_high[0];
        box->m_high[1] = m_box.m_high[1];
        box->m_high[2] = m_box.m_high[2];
    }
    virtual void GetBoundingSphere(tSphere* sphere) {
        sphere->m_centre[0] = m_sphere.m_centre[0];
        sphere->m_centre[1] = m_sphere.m_centre[1];
        sphere->m_centre[2] = m_sphere.m_centre[2];
        sphere->m_radius = m_sphere.m_radius;
    }
    virtual void SetBoundingBox(float x0, float y0, float z0, float x1, float y1, float z1);
    virtual void SetBoundingSphere(float x, float y, float z, float r);
    virtual int GetNumPrimGroupInline() { return m_numPrimGroups; }
    virtual void vf2C();
    virtual void vf30();
    virtual int GetNumPrimGroup() { return m_numPrimGroups; }
    virtual tPrimGroup* GetPrimGroup(int i) { return m_primGroups[i]; }
    virtual void vf3C();
    virtual int GetUnk38() { return m_unk38; }
    virtual int GetUnk3C() { return m_unk3C; }

    tBox3D m_box;              // 0x10
    tSphere m_sphere;          // 0x28
    int m_unk38;               // 0x38
    int m_unk3C;               // 0x3C
    int m_numPrimGroups;       // 0x40
    tPrimGroup** m_primGroups; // 0x44
};
#endif
// end TODO(header)

// TODO(header): CPrimGroupShadow (game/CPrimGroupShadow.cpp, size 0x38)
#ifndef GAME_CPRIMGROUPSHADOW_TODO
#define GAME_CPRIMGROUPSHADOW_TODO
class CPrimGroupShadow : public tRefCounted {
public:
    CPrimGroupShadow(tPrimGroup* primGroup); // 0x800BD3EC
    virtual void Display(); // +0xC
    unsigned char m_pad8[0x30];
};
extern "C" void fn_800BE074(CPrimGroupShadow* shadow, CPrimGroupShadow* source);
extern "C" void fn_800BDAF8(CPrimGroupShadow* shadow);
extern "C" void fn_800BDD20(CPrimGroupShadow* shadow);
extern "C" void fn_800BDD60(CPrimGroupShadow* shadow);
#endif
// end TODO(header)

// A tGeometry that can carry a projected shadow (one CPrimGroupShadow per primitive group).
// Created by SimpsonGeometryLoader for geometry chunks whose name ends in "_shadow".
// vtable 0x8020D610, size 0x58
class SimpsonGeometry : public tGeometry {
public:
    SimpsonGeometry(int numPrimGroups, bool shadow) : tGeometry(numPrimGroups) {
        m_unk4C = 0;
        m_unk50 = 0;
        m_shadows = 0;
        if (shadow) {
            m_shadows = new CPrimGroupShadow*[numPrimGroups];
        }
    }
    virtual ~SimpsonGeometry();
    virtual void Display();

    CPrimGroupShadow** m_shadows; // 0x48
    int m_unk4C;                  // 0x4C
    int m_unk50;                  // 0x50
    int m_unk54;                  // 0x54
};

// Not known to be members (callers use these names): DrawTraffic / DriverDialogCallback call
// fn_8005BB64 / fn_8005BE38 and CPrimGroupShadow calls fn_8005BC60.
extern "C" void fn_8005BB64(SimpsonGeometry* geometry, CPrimGroupShadow* source);
extern "C" void fn_8005BE38(SimpsonGeometry* geometry);

#endif
