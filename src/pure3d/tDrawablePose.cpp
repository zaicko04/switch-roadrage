// UNIT-NOTE: the tDrawablePose TU: .text 0x8016C7AC-0x8016C950 (dtor, Display, SetPose,
// GetPose), .data 0x80253048-0x80253100 (RTTI names/records, vtable 0x802530C0). No .sdata2.
#include "pure3d/tDrawablePose.h"
#include "pure3d/tPose.h"

#include "pure3d/tSkeleton.h"

// 0x8016C7AC
tDrawablePose::~tDrawablePose() {
    if (m_pose) {
        m_pose->Release();
    }
}

// 0x8016C83C
void tDrawablePose::Display() {
    if (m_pose == 0) {
        GetPose();
    }
    if (m_pose) {
        Display(m_pose);
    }
}

// 0x8016C8A4
void tDrawablePose::SetPose(tPose* pose) {
    tRefCounted* p = pose;
    if (p) {
        p->AddRef();
    }
    if (m_pose) {
        m_pose->Release();
    }
    m_pose = pose;
}

// 0x8016C8FC
tPose* tDrawablePose::GetPose() {
    if (m_pose == 0) {
        m_pose = m_skeleton->NewPose();
        m_pose->AddRef();
    }
    return m_pose;
}
