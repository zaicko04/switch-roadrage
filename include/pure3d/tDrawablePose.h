#ifndef PURE3D_TDRAWABLEPOSE_H
#define PURE3D_TDRAWABLEPOSE_H

// pure3d tPosable / tDrawablePose: a drawable that is displayed with a skeleton pose.
// The tDrawablePose TU is .text 0x8016C7AC-0x8016C950 (provisional unit pure3d/tEvent.cpp):
// dtor 0x8016C7AC, Display 0x8016C83C, SetPose 0x8016C8A4, GetPose 0x8016C8FC;
// .data 0x80253048-0x80253100 (RTTI names/records, vtable 0x802530C0).
// The weak tPosable vtable is lbl_80252B94 (first emitted by the tCompoundMesh TU); the weak
// thunk 0x8016B020 (this-0x10 -> GetPose) and the inline GetSkeleton 0x8013E678 are emitted
// elsewhere first.
//
// CW appends overriders of the non-primary base's virtuals (tPosable::GetPose) to the end of the
// whole vtable, so the tDrawablePose slots follow the tPosable sub-vtable:
//   primary 0x08 dtor .. 0x1C GetBoundingSphere (tDrawable), 0x20/0x24 tPosable RTTI header,
//   0x28 GetPose thunk, 0x2C Display(tPose*), 0x30 SetPose, 0x34 GetPose, 0x38 GetSkeleton.
#include "pure3d/tDrawable.h"

class tPose;
class tSkeleton;

// size 0x4 (vptr only); no dtor
class tPosable {
public:
    virtual tPose* GetPose() = 0;
};

// vtable 0x802530C0, size 0x1C
class tDrawablePose : public tDrawable, public tPosable {
public:
    tDrawablePose() : m_skeleton(0), m_pose(0) {}
    virtual ~tDrawablePose();                          // 0x08 0x8016C7AC
    virtual void Display();                            // 0x0C 0x8016C83C
    virtual void Display(tPose* pose) = 0;             // 0x2C
    virtual void SetPose(tPose* pose);                 // 0x30 0x8016C8A4
    virtual tPose* GetPose();                          // 0x34 0x8016C8FC (thunk 0x28)
    virtual tSkeleton* GetSkeleton() { return m_skeleton; } // 0x38 weak 0x8013E678

    tSkeleton* m_skeleton; // 0x14
    tPose* m_pose;         // 0x18
};

#endif
