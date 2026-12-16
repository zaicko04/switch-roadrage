#ifndef PURE3D_TEFFECT_H
#define PURE3D_TEFFECT_H

// pure3d tEffect: an animated drawable (optic effects, particle systems, particle forces).
// vtable 0x8025602C (0x3C bytes: tDrawable's slots + seven pure slots 0x20-0x38). No data of its
// own (size 0x10). ~tEffect is inline (emitted weak at 0x8017BE50 in the tOpticEffect TU, which
// also holds the tEffect vtable); the ctor is inline (tOpticEffect ctor 0x8017BDB0 stores tDrawable,
// tEffect, tOpticEffect vtables).
// The particle TUs (tParticleSystem.h, tParticleForce.h define PURE3D_TEFFECT_PARTICLE) see a tEffect
// without the 0x38 slot: each of their classes declares its own, different 0x38 virtual
// (tParticleSystemInstance::Update(rmt::Matrix*), tParticleForce::SetParameter(int, float)), which
// is impossible with one shared pure DisplayEffect(const rmt::Vector&, float) there. The vtable
// layouts are unchanged.
// Slot names from tEffectController, which forwards its frame-controller calls to them, and
// from the tOpticEffect / tParticleSystemInstance overrides.
//
// tEffectController (TU .text 0x8017E4A8-0x8017E85C, .data 0x802564A0-0x802565F8,
// .sdata2 0x802ABAF8-0x802ABB08): the frame controller created for EFFECT (13) chunks.
#include "pure3d/tDrawable.h"
#include "pure3d/tFrameController.h"
#include "radmath/radmath.hpp"

// vtable 0x8025602C, size 0x10
class tEffect : public tDrawable {
public:
    tEffect() {}
#ifdef PORT
    // Out of line in tOpticEffect.cpp: as the key function it gives the vtable a single home
    // with the full layout (the particle TUs' view lacks slot 0x38 and emitted a shorter copy).
    virtual ~tEffect();
#else
    virtual ~tEffect() {}                        // 0x08 weak 0x8017BE50
#endif
    virtual void SetFrame(float frame) = 0;      // 0x20
    virtual float GetFrame() = 0;                // 0x24
    virtual void Advance(float deltaFrames) = 0; // 0x28
    virtual void Reset() = 0;                    // 0x2C
    virtual void SetVisible(bool visible) = 0;   // 0x30
    virtual bool LastFrameReached() = 0;         // 0x34
#ifndef PURE3D_TEFFECT_PARTICLE
    // Draws the effect at the given view-space position (tOpticEffect). 0x38
    virtual void DisplayEffect(const rmt::Vector& position, float intensity) = 0;
#endif
};

// vtable 0x80256550, size 0x28. Advance() only accumulates the scaled time; Update() hands the
// accumulated frames to the effect and clears them.
class tEffectController : public tAnimationFrameController {
public:
    tEffectController(); // 0x8017E4A8
    tEffectController(const tEffectController& c)
        : m_effect(0), m_speed(c.m_speed), m_frame(c.m_frame) {
        SetNameObject(*(const tName*)&c);
        SetEffect(c.GetEffect());
    }
    virtual ~tEffectController();                           // 0x8017E744
    virtual void Advance(float deltaTime, bool update);     // 0x8017E6FC
    virtual void SetRelativeSpeed(float speed);             // 0x8017E5E4
    virtual float GetRelativeSpeed();                       // 0x8017E5EC
    virtual void SetFrame(float frame);                     // 0x8017E5F4
    virtual float GetFrame();                               // 0x8017E624
    virtual tFrameController* Clone();                      // 0x8017E520
    virtual void Update();                                  // 0x8017E6B4
    virtual void SetAnimation(tAnimation* anim) {}          // 0x8017E7E8 (weak)
    virtual void SetAnimation(tAnimation* anim, float frame, float blendFrames) {} // 0x8017E7E4 (weak)
    virtual tAnimation* GetAnimation() { return 0; }        // 0x8017E7EC (weak)
    virtual bool LastFrameReached() { return m_effect->LastFrameReached(); } // 0x8017E82C (weak)
    virtual bool ValidAnimation(tAnimation* anim) { return false; }          // 0x8017E7F4 (weak)
    virtual void Reset() { m_effect->Reset(); }             // 0x8017E7FC (weak)

    void SetEffect(tEffect* effect);                        // 0x8017E654
    tEffect* GetEffect() const;                             // 0x8017E6AC

    tEffect* m_effect; // 0x18
    float m_speed;     // 0x1C
    float m_frame;     // 0x20 frames accumulated since the last Update
    unsigned int m_unk24; // 0x24 never initialised or used here
};

#endif
