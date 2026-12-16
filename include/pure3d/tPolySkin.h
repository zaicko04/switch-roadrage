#ifndef PURE3D_TPOLYSKIN_H
#define PURE3D_TPOLYSKIN_H

// pure3d tPolySkin: a skinned mesh (skinned prim groups driven by a skeleton pose), chunk 0x10001
// (sub-chunks 0x10002 prim group, 0x10003 bounding box, 0x10004 bounding sphere).
// TU .text 0x80170C90-0x8017159C (provisional units tPolySkin, tChunkHandler_24, tPolySkinLoader,
// tPolySkin_2), .data 0x80254020-0x80254248 (vtables 0x8025410C loader, 0x802541D8 tPolySkin),
// .sdata2 0x802ABA38-0x802ABA40.
#include "pure3d/tDrawablePose.h"
#include "pure3d/tChunkHandler.h"
#include "radmath/radmath.hpp"

class tPrimGroup;

// vtable 0x802541D8. size 0x58
class tPolySkin : public tDrawablePose {
public:
    tPolySkin(int numPrimGroups)
        : m_matrices(0), m_numPrimGroups(numPrimGroups), m_primGroups(0) {
        m_sphere.m_centre[0] = 0.0f;
        m_sphere.m_centre[1] = 0.0f;
        m_sphere.m_centre[2] = 0.0f;
        m_sphere.m_radius = 1.0f;
        m_box.m_low[0] = 0.0f;
        m_box.m_low[1] = 0.0f;
        m_box.m_low[2] = 0.0f;
        m_box.m_high[0] = 1.0f;
        m_box.m_high[1] = 1.0f;
        m_box.m_high[2] = 1.0f;
        if (m_numPrimGroups) {
            m_primGroups = new tPrimGroup*[m_numPrimGroups];
        }
    }
    virtual ~tPolySkin();                                   // 0x80170C90
    virtual void Display() { tDrawablePose::Display(); }    // 0x80171524 (weak)
    virtual void GetBoundingBox(tBox3D* box) {              // 0x80171544 (weak)
        box->m_low[0] = m_box.m_low[0];
        box->m_low[1] = m_box.m_low[1];
        box->m_low[2] = m_box.m_low[2];
        box->m_high[0] = m_box.m_high[0];
        box->m_high[1] = m_box.m_high[1];
        box->m_high[2] = m_box.m_high[2];
    }
    virtual void GetBoundingSphere(tSphere* sphere) {       // 0x80171578 (weak)
        sphere->m_centre[0] = m_sphere.m_centre[0];
        sphere->m_centre[1] = m_sphere.m_centre[1];
        sphere->m_centre[2] = m_sphere.m_centre[2];
        sphere->m_radius = m_sphere.m_radius;
    }
    virtual void Display(tPose* pose);                      // 0x2C 0x80170D64
    virtual void DisplayInstance(tPose* pose, int instance); // 0x3C 0x80170E74 (no Evaluate)

    int GetNumPrimGroups() { return m_numPrimGroups; }
    tPrimGroup* GetPrimGroup(int i) { return m_primGroups[i]; }

    unsigned int m_unk1C;      // 0x1C
    rmt::Matrix* m_matrices;   // 0x20 skinning matrices (numJoints + 1, the last one identity)
    int m_numPrimGroups;       // 0x24
    tPrimGroup** m_primGroups; // 0x28 tPrimGroupSkinned*, ref-counted
    tSphere m_sphere;          // 0x2C
    tBox3D m_box;              // 0x3C
    unsigned int m_unk54;      // 0x54
};

// vtable 0x8025410C. size 0x1C
class tPolySkinLoader : public tSimpleChunkHandler {
public:
    tPolySkinLoader();                // 0x80170FDC
    virtual ~tPolySkinLoader() {}     // 0x80171498 (weak)
    virtual tEntity* LoadObject(tChunkFile* file, tEntityStore* store); // 0x80171044
    virtual void SetHardwareSkinning(bool hardware) { m_hardware = hardware; } // 0x1C 0x8017151C (weak)

    bool m_hardware; // 0x18 passed to tPrimGroupLoader::LoadSkinned
};

#endif
