// UNIT-NOTE: the tParticle TU (particle constructors): .text 0x801861A0-0x801863E0 (__sinit
// 0x801863A4, .ctors 0x801FC570), .sdata2 0x802ABB58-0x802ABB68, .bss 0x8029BAD8 (0x24),
// .sbss 0x802A9980. No .data of its own (the particle vtables are in the tParticleArray TU).
#include "pure3d/tParticle.h"

// Header statics every pure3d/game TU constructs (see game/VehicleDB.cpp). The handle word is
// read here as a colour (-1 = opaque white).
struct UnkHandle {
    UnkHandle() : m_id(-1) {}
    int m_id;
};
static rmt::Vector s_unkVector0(0.0f, 1.0f, 0.0f);
static UnkHandle s_unkHandle;
static rmt::Vector s_unkVector1(0.0f, 0.0f, 0.0f), s_unkVector2(0.0f, 0.0f, 0.0f);

// 0x801861A0
tParticle::tParticle()
    : m_age(0.0f), m_life(30.0f), m_unkC(1.0f), m_unk10(1.0f), m_unk14(0.005f), m_unk18(0.005f),
      m_unk1C(s_unkVector0), m_unk28(0.0f, 0.0f, 0.0f), m_direction(0.0f, 0.0f, 0.0f),
      m_position(s_unkVector1), m_unk4C(s_unkVector1), m_unk58(s_unkVector2) {}

// 0x80186254
tPointParticle::tPointParticle() {
    unsigned int colour = s_unkHandle.m_id;
    m_colour = colour;
    m_unk68 = colour;
    m_unk6C = 0;
    m_unk70 = 1.0f;
}

// 0x80186330
tSpriteParticle::tSpriteParticle() : m_unk74(0), m_unk78(0.0f), m_unk7C(0.0f) {}

// 0x801863A4
// @rename 0x801863A4 __sinit_tParticle_cpp
