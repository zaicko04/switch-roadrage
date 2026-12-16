#ifndef GAME_PHWALL_H
#define GAME_PHWALL_H

#include "game/PhCollEl.h"

// size 0x58 (TU: see PhCollEl.h). An infinite plane.
class PhWall : public PhCollEl {
public:
    PhWall(const rmt::Vector& pos, const rmt::Vector& normal);
    PhWall();
    virtual ~PhWall();
    virtual void UpdateExtents();
    virtual void UpdateSphereExtents();
    virtual void UpdateOrientation();

    rmt::Vector m_normal;     // 0x40 (world)
    rmt::Vector m_baseNormal; // 0x4C (owner space)
};

#endif
