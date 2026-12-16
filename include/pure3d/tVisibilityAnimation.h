#ifndef PURE3D_TVISIBILITYANIMATION_H
#define PURE3D_TVISIBILITYANIMATION_H

// pure3d visibility animation (round 16, worker C). One TU: .text 0x8017B180-0x8017BDB0
// (src/pure3d/tVisibilityAnimation.cpp):
//   tVisibilityAnimation                   size 0x30
//   tVisibilityAnimationController         size 0x30 (scenegraph Visibility nodes)
//   tCompDrawVisibilityAnimationController size 0x30 (tCompositeDrawable elements)
//   tVisibilityAnimationLoader             (chunk 0x4290, channels 0x4291)
// Each channel toggles its target's visibility at its key frames (odd number of keys passed =
// the inverse of the channel's initial visibility).
#include "pure3d/tAnimation.h"
#include "pure3d/tChannel.h"
#include "pure3d/tFrameController.h"
#include "pure3d/tCompositeDrawable.h"

namespace Scenegraph {
class Scenegraph;
class Visibility;
}

// size 0x30
class tVisibilityAnimation : public tAnimation {
public:
    tVisibilityAnimation() {
        m_numChannels = 0;
        m_channels = 0;
    }
    virtual ~tVisibilityAnimation(); // 0x8017B190

    tUID GetSceneGraphUID(); // 0x8017B180 (the scenegraph / composite drawable the animation drives)
    int GetNumChannels() { return m_numChannels; }
    tVisibilityChannel* GetChannel(int i) { return &m_channels[i]; }
    void SetNumChannels(int count) {
        delete[] m_channels;
        if (count) {
            m_channels = new tVisibilityChannel[count];
        }
    }

    unsigned int m_unk1C;             // 0x1C
    tUID m_sceneGraphUID;             // 0x20
    unsigned int m_numChannels;       // 0x28
    tVisibilityChannel* m_channels;   // 0x2C new[]
};

// size 0x30
class tVisibilityAnimationController : public tSimpleFrameController {
public:
    tVisibilityAnimationController(); // 0x8017B218
    tVisibilityAnimationController(const tVisibilityAnimationController& c) {
        SetNameObject(*(const tName*)&c);
        m_speed = c.m_speed;
    }
    virtual ~tVisibilityAnimationController();     // 0x8017B584
    virtual tFrameController* Clone();             // 0x20 0x8017B2B8
    virtual void Update();                         // 0x24 0x8017B438
    virtual bool ValidAnimation(tAnimation* anim); // 0x38 0x8017B334

    void SetSceneGraph(Scenegraph::Scenegraph* sg); // 0x8017B260
    void SetAnimation(tVisibilityAnimation* anim);  // 0x8017B374

    unsigned int m_unk24;             // 0x24
    Scenegraph::Scenegraph* m_sceneGraph; // 0x28 referenced
    Scenegraph::Visibility** m_nodes; // 0x2C one per channel
};

// size 0x30
class tCompDrawVisibilityAnimationController : public tSimpleFrameController {
public:
    tCompDrawVisibilityAnimationController(); // 0x8017B618
    tCompDrawVisibilityAnimationController(const tCompDrawVisibilityAnimationController& c) {
        SetNameObject(*(const tName*)&c);
        m_speed = c.m_speed;
    }
    virtual ~tCompDrawVisibilityAnimationController(); // 0x8017B96C
    virtual tFrameController* Clone();                 // 0x20 0x8017B660
    virtual void Update();                             // 0x24 0x8017B820
    virtual bool ValidAnimation(tAnimation* anim);     // 0x38 0x8017B6DC

    void SetDrawable(tCompositeDrawable* drawable); // 0x8017B71C

    void SetAnimation(tVisibilityAnimation* anim);  // 0x8017B774

    unsigned int m_unk24;           // 0x24
    tCompositeDrawable* m_drawable; // 0x28 referenced
    tCompositeDrawable::DrawableElement** m_elements; // 0x2C one per channel
};

class tVisibilityAnimationLoader : public tSimpleChunkHandler {
public:
    tVisibilityAnimationLoader(); // 0x8017BCD0
    virtual ~tVisibilityAnimationLoader() {} // 0x8017BD2C (weak)
    virtual tEntity* LoadObject(tChunkFile* file, tEntityStore* store); // 0x8017BA00
};

#endif
