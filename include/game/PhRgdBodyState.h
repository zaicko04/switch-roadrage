#ifndef GAME_PHRGDBODYSTATE_H
#define GAME_PHRGDBODYSTATE_H

// PhRgdBodyState: a saved PhRgdBody state (PhParticleState plus the angular velocity), size 0x7C.
// All of its members are inline; its dtor is emitted weak at the end of the PhRgdBody TU
// (0x80136398), vtable 0x8024CC90.

#include "radmath/vector.hpp"
#include "game/PhParticle.h"

class PhRgdBodyState : public PhParticleState {
public:
    PhRgdBodyState(short cls) : PhParticleState(cls) {}
    virtual ~PhRgdBodyState() {}

    rmt::Vector m_angVelocity; // 0x70
};

#endif
