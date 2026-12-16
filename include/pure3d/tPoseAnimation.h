#ifndef PURE3D_TPOSEANIMATION_H
#define PURE3D_TPOSEANIMATION_H

// pure3d skeletal pose animations: tPoseAnimation (interface), tPoseAnimationConcrete (one rotation
// and one translation channel per joint), tPoseAnimationMirrored (plays a concrete animation
// through the skeleton's mirror table), tPoseAnimationController (drives a tPose) and
// tPoseAnimationLoader (chunk 0x4700: channel lists 0x4201, mirrored animation 0x4703).
// TU .text 0x8017198C-0x80172EBC (the weak tPoseAnimation dtor is the last function of provisional
// unit tPose; then tPoseAnimationConcrete, tPoseAnimationMirrored, tChunkHandler_25,
// tPoseAnimationLoader, tPoseAnimationConcrete_2), .data 0x80254270-0x802546C8,
// .sdata2 0x802ABA40-0x802ABA50.
#include "pure3d/tAnimation.h"
#include "pure3d/tChannel.h"
#include "pure3d/tChunkHandler.h"

class tSkeleton;
class tPose;

// vtable 0x80254674. size 0x20
class tPoseAnimation : public tAnimation {
public:
    virtual ~tPoseAnimation() {} // 0x8017198C (weak)
    virtual int GetNumJoints() = 0;                                                // 0xC
    virtual bool HasRotation(int joint) = 0;                                       // 0x10
    virtual bool HasTranslation(int joint) = 0;                                    // 0x14
    virtual void GetEuler(int joint, float frame, rmt::Vector* out) = 0;           // 0x18
    virtual void GetQuaternion(int joint, float frame, rmt::Quaternion* out) = 0;  // 0x1C
    virtual void GetMatrix(int joint, float frame, rmt::Matrix* out) = 0;          // 0x20
    virtual void GetTranslation(int joint, float frame, rmt::Vector* out) = 0;     // 0x24
};

// vtable 0x80254600. size 0x30
class tPoseAnimationConcrete : public tPoseAnimation {
public:
    tPoseAnimationConcrete() : m_numJoints(0), m_rotations(0), m_translations(0) {}
    virtual ~tPoseAnimationConcrete();                                       // 0x80171A00
    virtual int GetNumJoints() { return m_numJoints; }                       // 0x80172EB4 (weak)
    virtual bool HasRotation(int joint);                                     // 0x80171B30
    virtual bool HasTranslation(int joint);                                  // 0x80171B70
    virtual void GetEuler(int joint, float frame, rmt::Vector* out);         // 0x80171BA8
    virtual void GetQuaternion(int joint, float frame, rmt::Quaternion* out); // 0x80171BEC
    virtual void GetMatrix(int joint, float frame, rmt::Matrix* out);        // 0x80171C30
    virtual void GetTranslation(int joint, float frame, rmt::Vector* out);   // 0x80171C74

    void SetNumJoints(int numJoints) {
        m_numJoints = numJoints;
        m_rotations = 0;
        m_translations = 0;
    }

    unsigned int m_unk1C;              // 0x1C
    int m_numJoints;                   // 0x20
    tRotationChannel** m_rotations;    // 0x24 owned (deleted with the animation)
    tVectorChannel** m_translations;   // 0x28 owned
    unsigned int m_unk2C;              // 0x2C
};

// vtable 0x8025459C. size 0x28
class tPoseAnimationMirrored : public tPoseAnimation {
public:
    tPoseAnimationMirrored() : m_source(0), m_skeleton(0) {}
    virtual ~tPoseAnimationMirrored();                                       // 0x80171CB8
    virtual int GetNumJoints();                                              // 0x80171D50
    virtual bool HasRotation(int joint);                                     // 0x80171D5C
    virtual bool HasTranslation(int joint);                                  // 0x80171D8C
    virtual void GetEuler(int joint, float frame, rmt::Vector* out);         // 0x80171DBC
    virtual void GetQuaternion(int joint, float frame, rmt::Quaternion* out); // 0x80171F48
    virtual void GetMatrix(int joint, float frame, rmt::Matrix* out);        // 0x80171FB0
    virtual void GetTranslation(int joint, float frame, rmt::Vector* out);   // 0x80172018

    unsigned int m_unk1C;              // 0x1C
    tPoseAnimationConcrete* m_source;  // 0x20 (ref-counted)
    tSkeleton* m_skeleton;             // 0x24 (ref-counted)
};

// vtable 0x80254510. size 0xC8
class tPoseAnimationController : public tBlendFrameController {
public:
    tPoseAnimationController();                       // 0x80172134
    tPoseAnimationController(const tPoseAnimationController& c)
        : tBlendFrameController(c), m_pose(0) {
        tPose* pose = c.m_pose;
        SetPose(pose);
        if (const_cast<tPoseAnimationController&>(c).GetAnimation()) {
            SetAnimation(const_cast<tPoseAnimationController&>(c).GetAnimation());
        }
    }
    virtual ~tPoseAnimationController();              // 0x80172178
    virtual tFrameController* Clone();                // 0x801721EC
    virtual bool ValidAnimation(tAnimation* anim);    // 0x8017230C
    virtual void UpdateSingle();                      // 0x80172354
    virtual void UpdateBlended();                     // 0x80172520

    void SetPose(tPose* pose);                        // 0x801722B4

    tPose* m_pose;        // 0xC0 (ref-counted)
    unsigned int m_unkC4; // 0xC4
};

// vtable 0x802543FC. size 0x18
class tPoseAnimationLoader : public tSimpleChunkHandler {
public:
    tPoseAnimationLoader();            // 0x801728B8
    virtual ~tPoseAnimationLoader() {} // 0x80172E30 (weak)
    virtual tEntity* LoadObject(tChunkFile* file, tEntityStore* store); // 0x80172914
};

#endif
