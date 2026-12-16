#ifndef PURE3D_TGEOMETRY_H
#define PURE3D_TGEOMETRY_H

// pure3d tGeometry (a drawable made of primitive groups) and its chunk loaders.
// The geometry TU is .text 0x8014AED4-0x8014B9E4 (provisional units pure3d/tDrawable_2.cpp,
// tGeometry.cpp, tGeometryLoaderV13.cpp, tGeometryLoader.cpp), .data 0x8024E6D0-0x8024E890
// (vtables tGeometryLoaderV13 0x8024E774, tGeometryLoader 0x8024E7C8, tGeometry 0x8024E844),
// .sdata2 0x802AB890-0x802AB898. The loader ctors are not in this TU.
#include "pure3d/tChunkHandler.h"
#include "pure3d/tDrawable.h"
#include "pure3d/tPrimGroup.h"

class tShader;

// Element type of tGeometry::m_unk3C (allocated with new[]: it has a constructor, no destructor).
struct tGeometryUnk3C {
    tGeometryUnk3C();
};

// vtable 0x8024E844, size 0x48
class tGeometry : public tDrawable {
public:
    tGeometry(int numPrimGroups); // 0x8014AED4
    virtual ~tGeometry();         // 0x8014AF94
    virtual void Display();       // 0x8014B114
    virtual void GetBoundingBox(tBox3D* box) { *box = m_box; }
    virtual void GetBoundingSphere(tSphere* sphere) { *sphere = m_sphere; }
    virtual void SetBoundingBox(float x0, float y0, float z0, float x1, float y1,
                                float z1);                    // 0x8014B18C
    virtual void SetBoundingSphere(float x, float y, float z, float r); // 0x8014B1A8
    virtual int GetNumPrimGroupInline() { return m_numPrimGroups; }
    virtual tShader* GetShader(int i);                 // 0x8014B058
    virtual void SetShader(int i, tShader* shader);    // 0x8014B07C
    virtual int GetNumPrimGroup() { return m_numPrimGroups; }
    virtual tPrimGroup* GetPrimGroup(int i) { return m_primGroups[i]; }
    virtual void SetPrimGroup(int i, tPrimGroup* primGroup); // 0x8014B0B4
    virtual int GetUnk38() { return m_unk38; }
    virtual tGeometryUnk3C* GetUnk3C() { return m_unk3C; }

    tBox3D m_box;              // 0x10
    tSphere m_sphere;          // 0x28
    int m_unk38;               // 0x38
    tGeometryUnk3C* m_unk3C;   // 0x3C
    int m_numPrimGroups;       // 0x40
    tPrimGroup** m_primGroups; // 0x44
};

// Loader for geometry chunks (0x10000). vtable 0x8024E7C8, size 0x20
class tGeometryLoader : public tSimpleChunkHandler {
public:
    tGeometryLoader(); // not in this TU
    virtual ~tGeometryLoader() {}
    virtual tEntity* LoadObject(tChunkFile* file, tEntityStore* store); // 0x8014B20C
    virtual tGeometry* CreateGeometry(int numPrimGroups);               // 0x8014B1BC

    bool m_unk18;  // 0x18
    bool m_unk19;  // 0x19 use the optimised prim group loader for version 1 chunks
    int m_unk1C;   // 0x1C passed on to the prim group loader
};

// Loader for the older (version 13) geometry chunks. vtable 0x8024E774, size 0x20
class tGeometryLoaderV13 : public tSimpleChunkHandler {
public:
    tGeometryLoaderV13(); // not in this TU
    virtual ~tGeometryLoaderV13() {}
    virtual tEntity* LoadObject(tChunkFile* file, tEntityStore* store); // 0x8014B5A0
    virtual tGeometry* CreateGeometry(int numPrimGroups);               // 0x8014B550

    bool m_unk18;  // 0x18
    bool m_unk19;  // 0x19
    int m_unk1C;   // 0x1C passed on to the vertex list loader
};

#endif
