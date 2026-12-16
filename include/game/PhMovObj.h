#ifndef GAME_PHMOVOBJ_H
#define GAME_PHMOVOBJ_H

// PhMovObj: a kinematic (scripted) PhObj; moving it with a time step derives its linear and
// angular velocity. Size 0xC0, vtable 0x8024C804. Its TU: game/PhMovObj.cpp,
// .text 0x8013263C-0x80132E98. Physics library: built with GC/1.2.5n.

#include "game/PhObj.h"

// size 0xAC, vtable 0x8024C75C (dtor emitted weak at 0x80132E18)
class PhMovObjState : public PhObjState {
public:
    PhMovObjState(short cls) : PhObjState(cls) {}
    virtual ~PhMovObjState() {}

    unsigned char m_pad5C[0xAC - 0x5C];
};

// size 0xC0
class PhMovObj : public PhObj {
public:
    PhMovObj();                                                          // 0x8013263C
    virtual ~PhMovObj();
    virtual PhBasicObj* Clone();
    virtual void SetTransform(const rmt::Vector* pos, const rmt::Matrix* rot);
    virtual void fn_8012C8EC(rmt::Vector* point, rmt::Vector* velocity);
    virtual PhBasicObjState* CreateState();
    virtual void RestoreState(PhBasicObjState* state);
    virtual void SaveState(PhBasicObjState* state);
    virtual void Move(const rmt::Vector* delta, const rmt::Matrix* rot);
    virtual void Translate(const rmt::Vector* delta);
    virtual void Move(const rmt::Vector* delta, const rmt::Matrix* rot, float dt);         // 0x8C
    virtual void SetTransform(const rmt::Vector* pos, const rmt::Matrix* rot, float dt);   // 0x90

    void fn_801328AC(PhMovObj* clone);

    float m_dt;              // 0xA0 (time step of the last move; 0 = teleported)
    rmt::Vector m_velocity;  // 0xA4
    rmt::Vector m_angVel;    // 0xB0
    bool m_unkBC;            // 0xBC (velocity is uniform: no angular part)
};

#endif
