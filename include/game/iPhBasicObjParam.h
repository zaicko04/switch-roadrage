#ifndef GAME_IPHBASICOBJPARAM_H
#define GAME_IPHBASICOBJPARAM_H
#define GAME_IPHBASICOBJPARAM_TODO // the stand-ins in older files
#include "game/AccessCounter.h"
#include "game/PhUnits.h"

// Per-object physics parameters, shared and reference-counted (PhBasicObj::m_param; the game's
// concrete class is PhBasicObjParam, game/PhBasicObjParam.cpp). vtable 0x8024DA50, size 0x24.
// Implemented in game/PhUnits.cpp.
class iPhBasicObjParam : public AccessCounter, public PhUnits {
public:
    iPhBasicObjParam();          // 0x8013F230
    virtual ~iPhBasicObjParam(); // 0x8013F300
    virtual void UpdateUnits();  // 0x8013F3C0
    void SetFriction(float value);    // 0x8013F3DC (m_frictionUser and m_friction)
    void SetRestitution(float value); // 0x8013F3EC
    void SetMargin(float value);      // 0x8013F3F4 (m_marginUser and m_margin)

    float GetMargin() { return m_margin; }
    float GetFriction() { return m_friction; }

    // 0x0 AccessCounter, 0x8 PhUnits
    union {
        float m_restitution; // 0xC (1.5; the contact solver takes the smaller of the two
                             //      bodies' values)
        float m_unkC;        // old name, still used by game/PhCollSolver.cpp: remove
    };
    float m_unk10;        // 0x10
    float m_friction;     // 0x14 internal copy of m_frictionUser (dimensionless)
    float m_margin;       // 0x18 collision margin, internal units (m_marginUser * length)
    float m_frictionUser; // 0x1C
    float m_marginUser;   // 0x20 collision margin in user units (1.0)
};

// The game's concrete parameter class: all inline (its dtor is emitted weak in the
// PhizObjectManager TU, game/PhBasicObjParam.cpp, 0x8008AA80). vtable in that TU.
class PhBasicObjParam : public iPhBasicObjParam {};

#endif
