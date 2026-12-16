#ifndef GAME_PHOBJ_H
#define GAME_PHOBJ_H

// PhObj: a PhBasicObj with an orientation and a scale, size 0xA0, vtable 0x8024C920.
// Same TU as PhBasicObj (see game/PhBasicObj.h).

#include "game/PhBasicObj.h"

// size 0x5C, vtable 0x8024C768 (dtor emitted weak at 0x80132D70)
class PhObjState : public PhBasicObjState {
public:
    PhObjState(short cls) : PhBasicObjState(cls) {}
    virtual ~PhObjState() {}

    rmt::Vector m_position;  // 0xC
    rmt::Matrix m_transform; // 0x18
    float m_scale;           // 0x58
};

// size 0xA0
class PhObj : public PhBasicObj {
public:
    PhObj();                                                            // 0x801335F4
    virtual ~PhObj();
    virtual PhBasicObj* Clone();
    virtual rmt::Matrix* GetTransform() { return &m_transform; }        // weak 0x800786E8
    virtual void Scale(float scale);
    virtual void SetTransform(const rmt::Vector* pos, const rmt::Matrix* rot);
    virtual void GetScaledTransform(rmt::Matrix* out);
    virtual PhBasicObjState* CreateState();
    virtual void RestoreState(PhBasicObjState* state);
    virtual void SaveState(PhBasicObjState* state);
    virtual void Move(const rmt::Vector* delta, const rmt::Matrix* rot); // 0x84
    virtual void Translate(const rmt::Vector* delta);                   // 0x88

    void fn_80133860(PhObj* clone);

    rmt::Matrix m_transform; // 0x58 (rotation only; the position is m_position)
    float m_scale;           // 0x98
#ifdef PORT
    // The class is 8-byte aligned (tEntity's 64-bit uid), so 0x9C-0xA0 is tail padding.
    // CodeWarrior starts derived members after it (PhParticle at 0xA0); GCC would reuse it, so
    // make it a member.
    unsigned char port_tail9C[4];
#endif
};

#endif
