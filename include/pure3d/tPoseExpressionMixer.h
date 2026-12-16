#ifndef PURE3D_TPOSEEXPRESSIONMIXER_H
#define PURE3D_TPOSEEXPRESSIONMIXER_H

// pure3d tPoseExpressionMixer: blends the tPoseAnimation stages of a tExpressionGroup into the pose
// of a tDrawablePose. TU .text 0x80172EBC-0x801738F8 (first part of provisional unit
// pure3d/tPoseExpressionMixer.cpp; the weak GetTarget 0x801738F0 is its last function),
// .data 0x802546C8-0x80254870 (RTTI names, vtable 0x80254848), .sdata2 0x802ABA50-0x802ABA58.
#include "pure3d/tExpression.h"

class tPose;
class tDrawable;

#include "radmath/quaternion.hpp"

// vtable 0x80254848. size 0x48
class tPoseExpressionMixer : public tExpressionMixer {
public:
    tPoseExpressionMixer();                         // 0x80172EBC
    virtual ~tPoseExpressionMixer();                // 0x08 0x80172F24
    virtual void Apply();                           // 0x0C 0x8017338C
    virtual void SetTarget(tDrawable* target);      // 0x10 0x80173048
    virtual tDrawable* GetTarget() { return m_target; } // 0x14 0x801738F0 (weak)
    virtual bool ValidGroup(tExpressionGroup* group); // 0x18 0x801731EC (all stages tPoseAnimation)
    virtual bool ValidTarget(tEntity* target);      // 0x20 0x80173264 (a tDrawablePose with a matching skeleton)
    virtual void ResetPose();                       // 0x24 0x80173634 (pose to rest pose)

    void ClearAccumulators(); // 0x80173660
    void ComposePose();       // 0x80173714
    void FreeSet(int i) {
        if (m_counts[i]) {
            delete[] m_counts[i];
            m_counts[i] = 0;
        }
        if (m_translations[i]) {
            delete[] m_translations[i];
            m_translations[i] = 0;
        }
        if (m_rotations[i]) {
            delete[] m_rotations[i];
            m_rotations[i] = 0;
        }
        if (m_weights[i]) {
            delete[] m_weights[i];
            m_weights[i] = 0;
        }
    }

    tDrawable* m_target;          // 0x20 (ref-counted; a tDrawablePose)
    tPose* m_pose;                // 0x24 (ref-counted)
    // Per accumulation set (stage index 0/1 of the group), one entry per joint:
    int* m_counts[2];             // 0x28 rotations blended so far
    rmt::Vector* m_translations[2]; // 0x30 weighted translation sums
    rmt::Quaternion* m_rotations[2]; // 0x38
    float* m_weights[2];          // 0x40 weight sums
};

#endif
