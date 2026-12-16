#ifndef GAME_PHOBBOX_H
#define GAME_PHOBBOX_H

#include "game/PhCollEl.h"

// size 0xA0 (TU: see PhCollEl.h). An oriented box.
class PhOBBox : public PhCollEl {
public:
    PhOBBox() {}
    PhOBBox(const rmt::Vector& pos, float ex, float ey, float ez, const rmt::Vector& ax,
            const rmt::Vector& ay, const rmt::Vector& az);
    virtual ~PhOBBox();
    virtual void Scale(float scale);
    virtual void UpdateExtents();
    virtual void UpdateSphereExtents();
    virtual float Volume();
    virtual void Inertia(PhSymMat* inertia);
    virtual void UpdateOrientation();

    float ProjectedRadius(const rmt::Vector& dir);
    float ProjectedRadius(const rmt::Vector& dir, int skipAxis);
    void GetCorner(rmt::Vector* out, int corner);
    void GetEdge(rmt::Vector* out, int axis, int negate);

    rmt::Vector m_axes[3];      // 0x40 (world)
    float m_halfExtents[3];     // 0x64
    rmt::Vector m_baseAxes[3];  // 0x70 (owner space)
    float m_baseExtents[3];     // 0x94 (unscaled)
};

#endif
