#ifndef PURE3D_TLIGHTANIMATION_H
#define PURE3D_TLIGHTANIMATION_H

// pure3d light animation. The TU is .text 0x8016F630-0x8017020C (provisional units
// pure3d/tLightAnimation.cpp .. pure3d/tLightAnimationLoader.cpp), .sdata2 0x802ABA08-0x802ABA28:
//   tLightAnimation           vtable 0x80253DB4, size 0x30
//   tLightAnimationController size 0xC8
//   tLightAnimationLoader     (chunk 0x4980)
// tLight.h comes first: its inline tColour() must win over tChannel.h's out-of-line one.
#include "pure3d/tLight.h"
#include "pure3d/tAnimation.h"
#include "pure3d/tChannel.h"
#include "pure3d/tFrameController.h"

// size 0x30. The channels are owned (deleted by the dtor).
class tLightAnimation : public tAnimation {
public:
    tLightAnimation() {
        m_colour = 0;
        m_position = 0;
        m_enable = 0;
    }
    virtual ~tLightAnimation(); // 0x8016F630

    unsigned int m_unk1C;      // 0x1C
    tColourChannel* m_colour;  // 0x20
    tVectorChannel* m_position; // 0x24 position (point light) or direction (directional light)
    tVectorChannel* m_enable;  // 0x28 x > 0.5 = enabled
    unsigned int m_unk2C;      // 0x2C
};

// size 0xC8
class tLightAnimationController : public tBlendFrameController {
public:
    enum { TYPE_AMBIENT = 0, TYPE_POINT = 1, TYPE_DIRECTIONAL = 2 };

    tLightAnimationController(); // 0x8016F708
    tLightAnimationController(const tLightAnimationController& c) : tBlendFrameController(c) {
        m_light = 0;
        SetNameObject(*(const tName*)&c);
        m_speed = c.m_speed;
        if (((tLightAnimationController&)c).GetAnimation()) {
            SetAnimation(((tLightAnimationController&)c).GetAnimation());
        }
        if (c.m_light) {
            c.m_light->AddRef();
        }
        if (m_light) {
            m_light->Release();
        }
        m_light = c.m_light;
        m_lightType = c.m_lightType;
    }
    virtual ~tLightAnimationController();          // 0x8016F754
    virtual tFrameController* Clone();             // 0x20 0x8016F7C8
    virtual bool ValidAnimation(tAnimation* anim); // 0x38 0x8016F9AC
    virtual void UpdateSingle();                   // 0x44 0x8016F9EC
    virtual void UpdateBlended();                  // 0x48 0x8016FB9C

    void SetLight(tLight* light); // 0x8016F8D8

    tLight* m_light;  // 0xC0
    int m_lightType;  // 0xC4 TYPE_*, -1 before SetLight
};

class tLightAnimationLoader : public tSimpleChunkHandler {
public:
    tLightAnimationLoader(); // 0x8016FEEC
    virtual ~tLightAnimationLoader() {}
    virtual tEntity* LoadObject(tChunkFile* file, tEntityStore* store); // 0x8016FF48
};

#endif
