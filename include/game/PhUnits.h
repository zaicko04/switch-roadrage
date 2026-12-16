#ifndef GAME_PHUNITS_H
#define GAME_PHUNITS_H
#define GAME_PHUNITS_TODO // the PhUnits stand-ins in older files
#include "game/VoidPList.h"

// Physics unit conversion. Every PhUnits object registers itself in a global list; a
// parameter object keeps the user's values and their internal (scaled) equivalents, which
// UpdateUnits() recomputes from the global length/mass/time scales.
// Implemented in game/PhUnits.cpp (.text 0x8013EDD0-0x8013F83C).
class PhUnits {
public:
    PhUnits();          // 0x8013EDD0
    virtual ~PhUnits(); // 0x8013EE54
    virtual void UpdateUnits() {} // 0x0C (weak copy 0x80133F50, game/PhBasicObj.cpp)

    static float s_mass;   // 0x802A5520
    static float s_length; // 0x802A5524
    static float s_time;   // 0x802A5528
    static bool s_unitsSet;              // 0x802A98F8
    static TList<PhUnits*>* s_instances; // 0x802A98FC
};

// vtable 0x8024DAC0
class PhUnitsManager : public PhUnits {
public:
    PhUnitsManager() {}
    virtual ~PhUnitsManager() {}
    virtual void UpdateUnits(); // 0x8013EF50
    void SetUnits(float length, float mass, float time); // 0x8013EF54
};

// Unit-converted scalars: the value as given at 0x8, in internal units at 0x4. Everything is
// inline in the original: the ctors and setters have weak copies at the end of the PhUnits TU
// (the linker kept those), the dtors in the first TU that used them (iPhTime/iPhLength in
// game/PhBasicObj.cpp, iPhSpeed in game/PhSTreeObj.cpp). The ctors and setters are declared
// out of line here and defined inline in game/PhUnits.cpp, so other TUs call them as the
// target does.
// size 0xC
class iPhSpeed : public PhUnits {
public:
    iPhSpeed(float value); // weak 0x8013F5D4
    virtual ~iPhSpeed() {}
    void Set(float value); // weak 0x8013F67C
    float Get() { return m_internal; }

    float m_internal; // 0x4 (length / time units)
    float m_value;    // 0x8
};

// size 0xC
class iPhLength : public PhUnits {
public:
    iPhLength(float value); // weak 0x8013F6A4
    virtual ~iPhLength() {}
    void Set(float value);  // weak 0x8013F74C
    float Get() { return m_internal; }

    float m_internal; // 0x4
    float m_value;    // 0x8
};

// size 0xC
class iPhTime : public PhUnits {
public:
    iPhTime(float value); // weak 0x8013F764
    virtual ~iPhTime() {}
    void Set(float value); // weak 0x8013F80C
    float Get() { return m_internal; }

    float m_internal; // 0x4
    float m_value;    // 0x8
};

// The concrete unit classes (RTTI PhSpeed / PhLength / PhTime); all inline.
class PhSpeed : public iPhSpeed {
public:
    PhSpeed(float value) : iPhSpeed(value) {}
    virtual ~PhSpeed() {}
};

class PhLength : public iPhLength {
public:
    PhLength(float value) : iPhLength(value) {}
    virtual ~PhLength() {}
};

class PhTime : public iPhTime {
public:
    PhTime(float value) : iPhTime(value) {}
    virtual ~PhTime() {}
};

#endif
