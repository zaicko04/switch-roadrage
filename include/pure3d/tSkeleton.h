#ifndef PURE3D_TSKELETON_H
#define PURE3D_TSKELETON_H

// pure3d tSkeleton (joint hierarchy with rest pose) and its loader. TU
// src/pure3d/tSkeleton.cpp: .text 0x80178BB8-0x801793B0
// (Joint ctor, ~tSkeleton, FindJoint, NewPose, tSkeletonLoader ctor / LoadObject, weak loader dtor),
// .data 0x80255400-0x80255540 (loader warning strings, RTTI names, loader vtable 0x802554E0,
// tSkeleton vtable 0x80255530), .sdata2 0x802ABA68 (1.0f).
//
// tPose.h (owned by another worker) still has its own copy of this class from round 15; until it
// includes this header, the guard below keeps the first definition seen.
#include "pure3d/tEntity.h"
#include "pure3d/tChunkHandler.h"
#include "radmath/radmath.hpp"

class tPose;

#ifndef PURE3D_TSKELETON_DEFINED
#define PURE3D_TSKELETON_DEFINED
// vtable 0x80255530 { dtor }. size 0x18
class tSkeleton : public tEntity {
public:
    // size 0xF0
    struct Joint {
        Joint();                         // 0x80178BB8 (empty; passed to __construct_new_array)
        tUID uid;                        // 0x0
        int parent;                      // 0x8 index of the parent joint
        int unkC;                        // 0xC
        rmt::Matrix restPose;            // 0x10 relative to the parent
        rmt::Matrix worldMatrix;         // 0x50 rest pose in object space
        rmt::Matrix inverseWorldMatrix;  // 0x90
        int mirrorJoint;                 // 0xD0 -1 / own index = mirrors itself (loader default: own index)
        rmt::Vector mirrorScale;         // 0xD4 loader default (1,1,1); one axis is -1
        rmt::Vector mirrorOffset;        // 0xE0 loader default: euler angles of restPose (rmt::Vector::ExtractEulerYZX)
        bool fixedTranslation;           // 0xEC translation always from the rest pose
    };

    tSkeleton(int numJoints) {
        m_numJoints = numJoints;
        m_joints = new Joint[m_numJoints];
    }
    virtual ~tSkeleton();      // 0x80178BBC
    Joint* FindJoint(tUID uid); // 0x80178C2C
    tPose* NewPose();          // 0x80178C84

    int GetNumJoints() { return m_numJoints; }
    Joint* GetJoint(int i) { return &m_joints[i]; }

    int m_numJoints; // 0x10
    Joint* m_joints; // 0x14
};
#endif

// vtable 0x802554E0 { dtor (weak), Load, CheckChunkID, ReleaseObject, LoadObject }. chunk 0x4500
class tSkeletonLoader : public tSimpleChunkHandler {
public:
    tSkeletonLoader(); // 0x80178CD4
    virtual tEntity* LoadObject(tChunkFile* file, tEntityStore* store); // 0x80178D30
};

#endif
