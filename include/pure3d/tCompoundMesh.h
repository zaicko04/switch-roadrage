#ifndef PURE3D_TCOMPOUNDMESH_H
#define PURE3D_TCOMPOUNDMESH_H

// pure3d tCompoundMesh: a skeleton pose plus a list of rigid drawables, each attached to one joint.
// Loaded by tCompoundMeshLoader (chunk 0x4510, one 0x4511 sub-chunk per element).
// The TU is .text 0x8016A570-0x8016B028 (provisional units pure3d/tCompoundMesh.cpp,
// tChunkHandler_18, tCompoundMeshLoader, tCompoundMesh_2 up to 0x8016B028; code in
// src/pure3d/tCompoundMesh.cpp), .data 0x80252910-0x80252BC0, .sdata2 0x802AB9B0-0x802AB9C0.
// vtables: tCompoundMesh 0x80252B58, tCompoundMeshLoader 0x80252A8C, weak tPosable 0x80252B94.
#include "pure3d/tDrawablePose.h"
#include "pure3d/tChunkHandler.h"

// vtable 0x80252B58, size 0x50
class tCompoundMesh : public tDrawablePose {
public:
    // size 0x18
    struct Element {
        tUID uid;            // 0x0
        int joint;           // 0x8
        tDrawable* drawable; // 0xC (ref-counted)
        bool visible;        // 0x10
    };

    tCompoundMesh(int count) : m_count(count) {
        m_elements = new Element[count];
        m_box.m_low[0] = 0.0f;
        m_box.m_low[1] = 0.0f;
        m_box.m_low[2] = 0.0f;
        m_box.m_high[0] = 1.0f;
        m_box.m_high[1] = 1.0f;
        m_box.m_high[2] = 1.0f;
        m_sphere.m_centre[0] = 0.0f;
        m_sphere.m_centre[1] = 0.0f;
        m_sphere.m_centre[2] = 0.0f;
        m_sphere.m_radius = 1.0f;
    }
    virtual ~tCompoundMesh();                                  // 0x08 0x8016A570
    virtual void Display() { tDrawablePose::Display(); }       // 0x0C weak 0x8016AFA8
    virtual void GetBoundingBox(tBox3D* box) { // 0x18 weak 0x8016AFC8
        box->m_low[0] = m_box.m_low[0];
        box->m_low[1] = m_box.m_low[1];
        box->m_low[2] = m_box.m_low[2];
        box->m_high[0] = m_box.m_high[0];
        box->m_high[1] = m_box.m_high[1];
        box->m_high[2] = m_box.m_high[2];
    }
    virtual void GetBoundingSphere(tSphere* sphere) { // 0x1C weak 0x8016AFFC
        sphere->m_centre[0] = m_sphere.m_centre[0];
        sphere->m_centre[1] = m_sphere.m_centre[1];
        sphere->m_centre[2] = m_sphere.m_centre[2];
        sphere->m_radius = m_sphere.m_radius;
    }
    virtual void Display(tPose* pose);                         // 0x2C 0x8016A638

    int m_unk1C;         // 0x1C (not touched by this TU)
    int m_count;         // 0x20
    Element* m_elements; // 0x24
    tBox3D m_box;        // 0x28
    tSphere m_sphere;    // 0x40
};

// vtable 0x80252A8C, size 0x18
class tCompoundMeshLoader : public tSimpleChunkHandler {
public:
    tCompoundMeshLoader();                                              // 0x8016A74C
    virtual ~tCompoundMeshLoader() {}                                   // weak 0x8016AF24
    virtual tEntity* LoadObject(tChunkFile* file, tEntityStore* store); // 0x8016A7A8
};

#endif
