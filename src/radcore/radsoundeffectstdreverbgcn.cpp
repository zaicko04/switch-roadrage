// UNIT-NOTE: radcore/radsoundeffectstdreverbgcn.cpp (real name unknown: the radsound GameCube AXFX
// standard reverb aux effect): .text 0x801F97B4-0x801F9D84, .data 0x80269298-0x80269518 (vtable
// 0x80269484), .sdata2 0x802ABFE0-0x802AC008.
// GameCube-only backend: done at the GC bar (regalloc / scheduling only).
#pragma auto_inline off
#include "radcore/radsoundvoicegcn.h"

// The parameters are stored clamped to their AXFX ranges; the getters map them back.

void radSoundEffectStdReverbGcn::SetPreDelay(float preDelay) {
    SetParameter(&m_reverb.preDelay, preDelay, 0.0f, 0.0001f);
}

float radSoundEffectStdReverbGcn::GetPreDelay() {
    float min = 0.0f;
    float range = 0.0001f;
    float scaled = m_reverb.preDelay * range;
    return min + scaled;
}

void radSoundEffectStdReverbGcn::SetTime(float time) {
    SetParameter(&m_reverb.time, time, 0.00001f, 0.01f);
}

float radSoundEffectStdReverbGcn::GetTime() {
    float min = 0.00001f;
    float range = 0.00999f;
    float scaled = m_reverb.time * range;
    return min + scaled;
}

void radSoundEffectStdReverbGcn::SetColoration(float coloration) {
    SetParameter(&m_reverb.coloration, coloration, 0.0f, 1.0f);
}

float radSoundEffectStdReverbGcn::GetColoration() {
    float min = 0.0f;
    float range = 1.0f;
    float scaled = m_reverb.coloration * range;
    return min + scaled;
}

void radSoundEffectStdReverbGcn::SetDamping(float damping) {
    SetParameter(&m_reverb.damping, damping, 0.0f, 1.0f);
}

float radSoundEffectStdReverbGcn::GetDamping() {
    float min = 0.0f;
    float range = 1.0f;
    float scaled = m_reverb.damping * range;
    return min + scaled;
}

void radSoundEffectStdReverbGcn::Attach() {
    fn_800ED424(&m_reverb);
}

void radSoundEffectStdReverbGcn::Detach() {
    fn_800ED490(&m_reverb);
}

void radSoundEffectStdReverbGcn::Update() {
    fn_800ED4DC(&m_reverb);
}

void radSoundEffectStdReverbGcn::GetCallback(radSoundAuxCallback* callback, void** context) {
    *callback = fn_800ED54C;
    *context = &m_reverb;
}

void radSoundEffectStdReverbGcn::SetGain(float gain) {
    if (gain < 0.0f) {
        gain = 0.0f;
    } else if (gain > 1.0f) {
        gain = 1.0f;
    }
    if (m_gain != gain) {
        m_gain = gain;
        m_dirty |= 1;
    }
}

float radSoundEffectStdReverbGcn::GetGain() {
    return m_gain;
}

void radSoundEffectStdReverbGcn::SetEnabled(bool enabled) {
    if (enabled != m_enabled) {
        m_enabled = enabled;
        if (m_enabled == true) {
            RegisterAuxCallback();
        } else {
            UnregisterAuxCallback();
        }
    }
}

bool radSoundEffectStdReverbGcn::GetEnabled() {
    return m_enabled;
}

// NONMATCHING: the original calls radSoundEffectGcn::SetParameter out of line here (weak copy at
// 0x801F9BD4, frame 0x20) while the setters inline it; CW inlines it here regardless of
// dont_inline / inline_depth pragmas around the ctor (they have no effect on this ctor)
radSoundEffectStdReverbGcn::radSoundEffectStdReverbGcn() {
    m_reverb.tempDisableFX = 0;
    SetPreDelay(0.1f);
    SetTime(3.0f);
    SetColoration(0.5f);
    SetDamping(0.5f);
    SetParameter(&m_reverb.mix, 1.0f, 0.0f, 0.01f);
}

IRadSoundEffectStdReverbGcn* fn_801F9C10(radMemoryAllocator allocator) {
    return new (allocator) radSoundEffectStdReverbGcn;
}

// @data 0x80205F64 __vt__9IRefCount
// @data 0x80269364 __vt__27IRadSoundEffectStdReverbGcn
// @data 0x802693A4 __vt__18IRadSoundHalEffect
// @data 0x80269484 __vt__26radSoundEffectStdReverbGcn
// @data 0x80268D54 __vt__17radSoundEffectGcn
// @rename 0x801F97B4 SetPreDelay__26radSoundEffectStdReverbGcnFf
// @rename 0x801F97F8 GetPreDelay__26radSoundEffectStdReverbGcnFv
// @rename 0x801F9810 SetTime__26radSoundEffectStdReverbGcnFf
// @rename 0x801F9854 GetTime__26radSoundEffectStdReverbGcnFv
// @rename 0x801F986C SetColoration__26radSoundEffectStdReverbGcnFf
// @rename 0x801F98B0 GetColoration__26radSoundEffectStdReverbGcnFv
// @rename 0x801F98C8 SetDamping__26radSoundEffectStdReverbGcnFf
// @rename 0x801F990C GetDamping__26radSoundEffectStdReverbGcnFv
// @rename 0x801F9924 Attach__26radSoundEffectStdReverbGcnFv
// @rename 0x801F9948 Detach__26radSoundEffectStdReverbGcnFv
// @rename 0x801F996C Update__26radSoundEffectStdReverbGcnFv
// @rename 0x801F9990 GetCallback__26radSoundEffectStdReverbGcnFPPFPvPv_vPPv
// @rename 0x801F99A8 SetGain__26radSoundEffectStdReverbGcnFf
// @rename 0x801F99EC GetGain__26radSoundEffectStdReverbGcnFv
// @rename 0x801F99F4 SetEnabled__26radSoundEffectStdReverbGcnFb
// @rename 0x801F9A44 GetEnabled__26radSoundEffectStdReverbGcnFv
// @rename 0x801F9A4C __ct__26radSoundEffectStdReverbGcnFv
// @rename 0x801F9BD4 SetParameter__17radSoundEffectGcnFPffff
// @rename 0x801F9C10 fn_801F9C10
// @rename 0x801F9C44 __dt__26radSoundEffectStdReverbGcnFv
// @rename 0x801F9CB8 Release__26radSoundEffectStdReverbGcnFv
// @rename 0x801F9D14 AddRef__26radSoundEffectStdReverbGcnFv
// @rename 0x801F9D24 @4@Release__26radSoundEffectStdReverbGcnFv
// @rename 0x801F9D2C @4@AddRef__26radSoundEffectStdReverbGcnFv
// @rename 0x801F9D34 @4@GetEnabled__26radSoundEffectStdReverbGcnFv
// @rename 0x801F9D3C @4@SetEnabled__26radSoundEffectStdReverbGcnFb
// @rename 0x801F9D44 @4@GetGain__26radSoundEffectStdReverbGcnFv
// @rename 0x801F9D4C @4@SetGain__26radSoundEffectStdReverbGcnFf
// @rename 0x801F9D54 @8@__dt__26radSoundEffectStdReverbGcnFv
// @rename 0x801F9D5C @4@GetCallback__26radSoundEffectStdReverbGcnFPPFPvPv_vPPv
// @rename 0x801F9D64 @4@Detach__26radSoundEffectStdReverbGcnFv
// @rename 0x801F9D6C @4@Update__26radSoundEffectStdReverbGcnFv
// @rename 0x801F9D74 @4@Attach__26radSoundEffectStdReverbGcnFv
// @rename 0x801F9D7C @4@__dt__26radSoundEffectStdReverbGcnFv
