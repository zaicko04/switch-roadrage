#ifndef GAME_PHSPHERE_H
#define GAME_PHSPHERE_H

#include "game/PhCollEl.h"

// size 0x44 (TU: see PhCollEl.h)
class PhSphere : public PhCollEl {
public:
    PhSphere() {}
    PhSphere(const rmt::Vector& pos, float radius);
    virtual ~PhSphere();
    virtual void Scale(float scale);
    virtual float Volume();
    virtual void Inertia(PhSymMat* inertia);

    float m_baseRadius; // 0x40 (unscaled)
};

#endif
