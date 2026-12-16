#ifndef GAME_PHCYL_H
#define GAME_PHCYL_H

#include "game/PhCollEl.h"

// size 0x6C (TU: see PhCollEl.h). A cylinder, or with m_flat false a capsule.
class PhCyl : public PhCollEl {
public:
    PhCyl() {}
    PhCyl(const rmt::Vector& pos, const rmt::Vector& axis, float halfLength, float radius, bool flat);
    virtual ~PhCyl();
    virtual void Scale(float scale);
    virtual void UpdateExtents();
    virtual void UpdateSphereExtents();
    virtual float Volume();
    virtual void Inertia(PhSymMat* inertia);
    virtual void UpdateOrientation();

    rmt::Vector m_axis;       // 0x40 (world)
    float m_halfLength;       // 0x4C
    float m_cylRadius;        // 0x50
    bool m_flat;              // 0x54
    rmt::Vector m_baseAxis;   // 0x58 (owner space)
    float m_baseHalfLength;   // 0x64 (unscaled)
    float m_baseCylRadius;    // 0x68 (unscaled)
};

#endif
