#ifndef PURE3D_TPOSE_H
#define PURE3D_TPOSE_H

// pure3d tSkeleton (joint hierarchy with rest pose) and tPose (one evaluated set of joint matrices
// for a skeleton). tPose TU: .text 0x8017159C-0x8017198C (provisional unit pure3d/tPose.cpp, first
// five functions), .data 0x80254248-0x80254270 (RTTI, vtable 0x80254260). tSkeleton is declared
// in pure3d/tSkeleton.h.
#include "pure3d/tEntity.h"
#include "pure3d/tSkeleton.h"
#include "radmath/radmath.hpp"

// vtable 0x80254260 { dtor }. size 0x18
class tPose : public tRefCounted {
public:
    // size 0x90
    struct Joint {
        Joint();
        rmt::Matrix objectMatrix;  // 0x0 relative to the parent
        rmt::Matrix worldMatrix;   // 0x40 object space (after Evaluate)
        Joint* parent;             // 0x80
        unsigned char m_pad84[0xC]; // 0x84
    };

    tPose(tSkeleton* skeleton); // 0x8017159C
    virtual ~tPose();           // 0x8017164C
    Joint* FindJoint(tUID uid); // 0x801716D4
    void Evaluate(const rmt::Matrix* world = 0); // 0x80171734
    void ResetToRestPose();     // 0x8017185C

    tSkeleton* GetSkeleton() { return m_skeleton; }
    int GetNumJoints() { return m_numJoints; }
    Joint* GetJoint(int i) { return &m_joints[i]; }

    int m_numJoints;       // 0x8
    tSkeleton* m_skeleton; // 0xC (ref-counted)
    Joint* m_joints;       // 0x10
    bool m_evaluated;      // 0x14 world matrices up to date
};

#endif
