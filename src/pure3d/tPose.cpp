// UNIT-NOTE: the tPose TU: .text 0x8017159C-0x8017198C (ctor, Joint ctor, dtor, FindJoint, Evaluate,
// ResetToRestPose), .data 0x80254248-0x80254270 (RTTI "tRefCounted", vtable 0x80254260). The next
// function (0x8017198C, the weak tPoseAnimation dtor) starts the tPoseAnimation TU.
#include "pure3d/tPose.h"

// 0x8017159C
tPose::tPose(tSkeleton* skeleton) {
    m_skeleton = skeleton;
    m_skeleton->AddRef();
    m_numJoints = m_skeleton->GetNumJoints();
    m_joints = new Joint[m_numJoints];
    ResetToRestPose();
    m_evaluated = false;
}

// 0x80171648
tPose::Joint::Joint() {}

// 0x8017164C
tPose::~tPose() {
    tRefCounted::Release(m_skeleton);
    delete[] m_joints;
}

// 0x801716D4
tPose::Joint* tPose::FindJoint(tUID uid) {
    for (int i = 0; i < m_numJoints; i++) {
        if (m_skeleton->m_joints[i].uid == uid) {
            return &m_joints[i];
        }
    }
    return 0;
}

// 0x80171734
// NONMATCHING: register allocation only (loop registers numbered in a different order)
void tPose::Evaluate(const rmt::Matrix* world) {
    if (!m_evaluated) {
        if (world) {
            m_joints[0].worldMatrix.Mult(m_joints[0].objectMatrix, *world);
        } else {
            m_joints[0].worldMatrix = m_joints[0].objectMatrix;
        }
        for (int i = 1; i < m_numJoints; i++) {
            Joint* joint = &m_joints[i];
            Joint* parent = joint->parent;
            joint->worldMatrix.Mult(joint->objectMatrix, parent->worldMatrix);
        }
    }
    m_evaluated = true;
}

// 0x8017185C
void tPose::ResetToRestPose() {
    for (int i = 0; i < m_numJoints; i++) {
        tSkeleton::Joint* joint = m_skeleton->GetJoint(i);
        m_joints[i].parent = &m_joints[joint->parent];
        m_joints[i].objectMatrix = joint->restPose;
        m_joints[i].worldMatrix.Identity();
    }
    m_joints[0].parent = 0;
}
