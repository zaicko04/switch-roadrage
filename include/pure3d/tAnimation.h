#ifndef PURE3D_TANIMATION_H
#define PURE3D_TANIMATION_H

// pure3d tAnimation (base of all animation resources) and the camera animation classes.
// The camera animation TU (provisional units pure3d/tAnimation.cpp .. tCameraAnimationLoader.cpp)
// is .text 0x80166CBC-0x80167820, .data 0x8025220C-0x80252490, .sdata 0x802A6008-0x802A6070,
// .sdata2 0x802AB978-0x802AB9A0. vtables: tAnimation 0x80252480, tCameraAnimation 0x80252474,
// tCameraAnimationController 0x80252404, tCameraAnimationLoader 0x802522F0 (chunk 0x4900).
// tAnimation::RelativeFrame (0x80164BB8) is in the frame controller TU.
#include "pure3d/tEntity.h"
#include "pure3d/tChunkHandler.h"
#include "pure3d/tFrameController.h"
#include "pure3d/tVectorCamera.h"

class tVectorChannel;
class tChunkFile;
class tEntityStore;

// size 0x1C (0x20 with tail padding in derived classes)
class tAnimation : public tEntity {
public:
    tAnimation() : m_numFrames(0), m_frameRate(30.0f), m_cyclic(false) {}
    virtual ~tAnimation() {} // 0x80166CBC (weak)

    // frame + start when a range is given (start and end >= 0), else frame.
    float RelativeFrame(float frame, float start, float end); // 0x80164BB8

    int GetNumFrames() { return m_numFrames; }
    float GetFrameRate() { return m_frameRate; }
    bool GetCyclic() { return m_cyclic; }

    int m_numFrames;   // 0x10
    float m_frameRate; // 0x14 frames per second
    bool m_cyclic;     // 0x18
#ifdef PORT
    // 0x19-0x1C is tail padding: CodeWarrior never reuses it, GCC would.
    unsigned char port_tail19[3];
#endif
};

// size 0x30. Four optional vector channels, owned (deleted by the dtor).
class tCameraAnimation : public tAnimation {
public:
    tCameraAnimation();          // stripped (inlined into the loader)
    virtual ~tCameraAnimation(); // 0x80166D20

    unsigned int m_unk1C;        // 0x1C
    tVectorChannel* m_position;  // 0x20 chunk 0x4902
    tVectorChannel* m_direction; // 0x24 chunk 0x4903
    tVectorChannel* m_up;        // 0x28 chunk 0x4904
    tVectorChannel* m_fov;       // 0x2C chunk 0x4905 (x = field of view)
};

// size 0xC8. Drives a tVectorCamera from one or several blended tCameraAnimations.
class tCameraAnimationController : public tBlendFrameController {
public:
    tCameraAnimationController();                                        // 0x80166E64
    tCameraAnimationController(const tCameraAnimationController& c) {
        SetNameObject(*(const tName*)&c);
        m_speed = c.m_speed;
        if (c.m_camera) {
            c.m_camera->AddRef();
        }
        if (m_camera) {
            m_camera->Release();
        }
        m_camera = c.m_camera;
    }
    virtual ~tCameraAnimationController();                               // 0x80166EA8
    virtual tFrameController* Clone();                                   // 0x80166F1C
    virtual bool ValidAnimation(tAnimation* anim);                       // 0x80167028
    virtual void UpdateSingle();                                         // 0x80167068
    virtual void UpdateBlended();                                        // 0x801671DC

    void SetCamera(tVectorCamera* camera);                               // 0x80166FD0

    void AssignCamera(tVectorCamera* camera) {
        if (camera) {
            camera->AddRef();
        }
        if (m_camera) {
            m_camera->Release();
        }
        m_camera = camera;
    }

    tVectorCamera* m_camera; // 0xC0
    unsigned int m_unkC4;    // 0xC4
};

class tCameraAnimationLoader : public tSimpleChunkHandler {
public:
    tCameraAnimationLoader();                                           // 0x80167488
    virtual ~tCameraAnimationLoader() {}                                // 0x8016779C
    virtual tEntity* LoadObject(tChunkFile* file, tEntityStore* store); // 0x801674E4
};

#endif
