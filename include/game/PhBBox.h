#ifndef GAME_PHBBOX_H
#define GAME_PHBBOX_H

#include "game/PhCollEl.h"

// size 0x40 (TU: see PhCollEl.h). The box around its children.
class PhBBox : public PhCollEl {
public:
    PhBBox();
    virtual ~PhBBox();
    virtual void UpdateExtents();
    virtual void UpdateSphereExtents();
    virtual void UpdatePosition() { m_unk34 = false; }
};

#endif
