// UNIT-NOTE: the tEffectController TU: .text 0x8017E4A8-0x8017E85C, .data 0x802564A0-0x802565F8,
// .sdata2 0x802ABAF8-0x802ABB08. No static initializer.
#include "pure3d/tEffect.h"

#pragma fp_contract off

// 0x8017E4A8
tEffectController::tEffectController() : m_effect(0), m_speed(1.0f), m_frame(0.0f) {}

// 0x8017E520
tFrameController* tEffectController::Clone() {
    return new tEffectController(*this);
}

// 0x8017E5E4
void tEffectController::SetRelativeSpeed(float speed) {
    m_speed = speed;
}

// 0x8017E5EC
float tEffectController::GetRelativeSpeed() {
    return m_speed;
}

// 0x8017E5F4
void tEffectController::SetFrame(float frame) {
    m_effect->SetFrame(frame);
}

// 0x8017E624
float tEffectController::GetFrame() {
    return m_effect->GetFrame();
}

// 0x8017E654
void tEffectController::SetEffect(tEffect* effect) {
    tRefCounted* ref = effect;
    if (ref) {
        ref->AddRef();
    }
    if (m_effect) {
        m_effect->Release();
    }
    m_effect = effect;
}

// 0x8017E6AC
tEffect* tEffectController::GetEffect() const {
    return m_effect;
}

// 0x8017E6B4
void tEffectController::Update() {
    m_effect->Advance(m_frame);
    m_frame = 0.0f;
}

// 0x8017E6FC
void tEffectController::Advance(float deltaTime, bool update) {
    m_frame += deltaTime * m_speed;
    if (update) {
        Update();
    }
}

// 0x8017E744
tEffectController::~tEffectController() {
    if (m_effect) {
        m_effect->Release();
        m_effect = 0;
    }
}

// @rename 0x8017E7E4 SetAnimation__17tEffectControllerFP10tAnimationff
// @rename 0x8017E7E8 SetAnimation__17tEffectControllerFP10tAnimation
// @rename 0x8017E7EC GetAnimation__17tEffectControllerFv
// @rename 0x8017E7F4 ValidAnimation__17tEffectControllerFP10tAnimation
// @rename 0x8017E7FC Reset__17tEffectControllerFv
// @rename 0x8017E82C LastFrameReached__17tEffectControllerFv
