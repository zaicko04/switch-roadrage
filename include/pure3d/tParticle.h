#ifndef PURE3D_TPARTICLE_H
#define PURE3D_TPARTICLE_H

// pure3d particles. The particle constructors live in the tParticle TU (src/pure3d/tParticle.cpp):
// .text 0x801861A0-0x801863E0 (tParticle 0x801861A0, tPointParticle 0x80186254, tSpriteParticle
// 0x80186330, __sinit 0x801863A4, .ctors 0x801FC570), .sdata2 0x802ABB58-0x802ABB68,
// .bss 0x8029BAD8 (0x24), .sbss 0x802A9980.
// The vtables and the weak inline virtuals / out-of-line particle dtors are in the particle pool TU
// (tParticleArray.cpp). tEmitterInstance (tEmitterInstance.h) derives from tParticle.
#include "radmath/vector.hpp"

// vtable 0x802566C8, size 0x64
class tParticle {
public:
    tParticle(); // 0x801861A0
    virtual ~tParticle() {}                           // 0x08 0x8017F0F0 (weak)
    virtual float GetAge() { return m_age; }          // 0x0C 0x8017F0E0 (weak)
    virtual void SetAge(float age) { m_age = age; }   // 0x10 0x8017F0E8 (weak)

    float m_age;            // 0x04
    float m_life;           // 0x08 the particle dies once m_age passes it (default 30)
    float m_unkC;           // 0x0C (default 1)
    float m_unk10;          // 0x10 (default 1)
    float m_unk14;          // 0x14 (default 0.005)
    float m_unk18;          // 0x18 (default 0.005)
    rmt::Vector m_unk1C;    // 0x1C (default (0, 1, 0))
    rmt::Vector m_unk28;    // 0x28
    rmt::Vector m_direction; // 0x34 unit direction (set by the generators)
    rmt::Vector m_position; // 0x40
    rmt::Vector m_unk4C;    // 0x4C
    rmt::Vector m_unk58;    // 0x58
};

// vtable 0x802566DC, size 0x74
class tPointParticle : public tParticle {
public:
    tPointParticle();          // 0x80186254
    virtual ~tPointParticle(); // 0x8017EAC4

    unsigned int m_colour; // 0x64 (default: the header static handle word, -1 = white)
    unsigned int m_unk68;  // 0x68
    int m_unk6C;           // 0x6C
    float m_unk70;         // 0x70 (default 1)
};

// vtable 0x80256644, size 0x80
class tSpriteParticle : public tPointParticle {
public:
    tSpriteParticle();          // 0x80186330
    virtual ~tSpriteParticle(); // 0x8017EE58

    int m_unk74;   // 0x74
    float m_unk78; // 0x78
    float m_unk7C; // 0x7C
};

#endif
