#ifndef GAME_PHCONTACT_H
#define GAME_PHCONTACT_H

// PhContact: one collision between two collision elements (and their owning bodies), size 0x94.
// Implemented in the PhPairEl TU (src/game/PhPairEl.cpp: .text 0x801224EC-0x8012257C ctor/Set,
// 0x80122704 AddBody, 0x80122810/0x801228D0 GetPoint0/1). Created by PhCollData::fn_8012830C,
// solved by PhCollSolver.

#include "radmath/vector.hpp"

class PhCollEl;
class PhBasicObj;

#include "game/PhSymMat.h"

#define GAME_PHCONTACT_TODO // keeps older stand-ins in other files out
struct PhContact {
    PhContact(PhCollEl* el0, rmt::Vector* point0, PhCollEl* el1, rmt::Vector* point1,
              rmt::Vector* normal, float depth);
    void Set(PhCollEl* el0, rmt::Vector* point0, PhCollEl* el1, rmt::Vector* point1,
             rmt::Vector* normal, float depth);
    // marks obj as touched; for a body with mass makes point relative to its centre
    void AddBody(PhBasicObj* obj, rmt::Vector* point);
    rmt::Vector GetPoint0(); // world contact point on m_obj0
    rmt::Vector GetPoint1(); // world contact point on m_obj1

    PhCollEl* m_el0;        // 0x0
    PhCollEl* m_el1;        // 0x4 (0 for a contact with the world)
    rmt::Vector m_normal;   // 0x8 (from obj1 towards obj0)
    float m_depth;          // 0x14
    bool m_active;          // 0x18 (one of the bodies has mass)
    bool m_unk19;           // 0x19
    bool m_valid;           // 0x1A (both bodies accept the collision)
    PhBasicObj* m_obj0;     // 0x1C (m_el0's owner)
    PhBasicObj* m_obj1;     // 0x20
    bool m_unk24;           // 0x24 (cleared for bodies of class 0x50/0x208)
    PhSymMat m_mat0;        // 0x28
    PhSymMat m_mat1;        // 0x44
    PhSymMat m_mat2;        // 0x60
    rmt::Vector m_point0;   // 0x7C (relative to m_obj0's centre if it has mass)
    rmt::Vector m_point1;   // 0x88
};

#endif
