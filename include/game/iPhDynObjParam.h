#ifndef GAME_IPHDYNOBJPARAM_H
#define GAME_IPHDYNOBJPARAM_H
#define GAME_IPHDYNOBJPARAM_TODO // the stand-ins in older files
#include "game/AccessCounter.h"
#include "game/PhUnits.h"

// Dynamic-object physics parameters, shared and reference-counted (PhParticle::m_dynParam; the
// game's concrete class is PhDynObjParam). The value is a density: PhParticle's mass is its
// volume times it. vtable 0x8024DA08, size 0x14. Implemented in game/PhUnits.cpp.
class iPhDynObjParam : public AccessCounter, public PhUnits {
public:
    iPhDynObjParam(float mass);  // 0x8013F40C
    virtual ~iPhDynObjParam();   // 0x8013F4D0
    virtual void UpdateUnits();  // 0x8013F590
    void SetMass(float mass);    // 0x8013F5A4

    float GetDensity() { return m_massInternal; }

    // 0x0 AccessCounter, 0x8 PhUnits
    float m_massInternal; // 0xC  (m_mass * PhUnits::s_mass)
    float m_mass;         // 0x10 user units
};

#endif
