// UNIT-NOTE: game/PhUnits.cpp, game/TList_PhUnits___.cpp, game/iPhEnv.cpp,
// game/iPhBasicObjParam.cpp and game/iPhDynObjParam.cpp form one TU:
// .text 0x8013EDD0-0x8013F83C, .data 0x8024D964-0x8024DB18 (the iPh* RTTI/vtables, PhUnitsManager,
// PhUnits and TList<PhUnits *>; the zeroed vtable copies at the start are this TU's
// iPhTime/iPhLength/iPhSpeed vtables, deduplicated by the linker).
// Code order: PhUnits, the weak TList<PhUnits *> dtor, PhUnitsManager, iPhEnv, iPhBasicObjParam,
// iPhDynObjParam, the weak iPhSpeed/iPhLength/iPhTime ctors and setters, then the dtor thunks.
#include "game/PhUnits.h"
#include "game/iPhEnv.h"
#include "game/iPhBasicObjParam.h"
#include "game/iPhDynObjParam.h"


float PhUnits::s_mass = 1.0f;
float PhUnits::s_length = 1.0f;
float PhUnits::s_time = 1.0f;
bool PhUnits::s_unitsSet;
TList<PhUnits*>* PhUnits::s_instances;

static inline float Sqr(float x) { return x * x; }

// 0x8013EDD0
PhUnits::PhUnits() {
    if (s_instances == 0) {
        TList<PhUnits*>* list = new TList<PhUnits*>(2);
        s_instances = list;
    }
    s_instances->Add(this);
}

// 0x8013EE54
PhUnits::~PhUnits() {
    s_instances->Remove(this);
    if (s_instances->GetNum() == 0) {
        delete s_instances;
        s_instances = 0;
    }
}

// 0x8013EF50
void PhUnitsManager::UpdateUnits() {}

// 0x8013EF54
void PhUnitsManager::SetUnits(float length, float mass, float time) {
    s_length = length;
    s_mass = mass;
    s_time = time;
    s_unitsSet = true;
}

// 0x8013EF6C
iPhEnv::iPhEnv() {
    m_gravity.x = 0.0f;
    m_gravity.y = -980.0f;
    m_gravity.z = 0.0f;
    UpdateUnits();
}

// 0x8013F034
iPhEnv::~iPhEnv() {}

// 0x8013F0F4
void iPhEnv::UpdateUnits() {
    float scale = 1.0f / Sqr(s_time);
    m_gravityInternal.x = m_gravity.x * scale;
    m_gravityInternal.y = m_gravity.y * scale;
    m_gravityInternal.z = m_gravity.z * scale;
    scale = s_length;
    m_gravityInternal.x = m_gravity.x * scale;
    m_gravityInternal.y = m_gravity.y * scale;
    m_gravityInternal.z = m_gravity.z * scale;
    m_gravityMagnitude = m_gravityInternal.Magnitude();
}

// 0x8013F1A0
void iPhEnv::SetGravity(float x, float y, float z) {
    m_gravity.x = x;
    m_gravity.y = y;
    m_gravity.z = z;
    float scale = s_length / Sqr(s_time);
    m_gravityInternal.x = m_gravity.x * scale;
    m_gravityInternal.y = m_gravity.y * scale;
    m_gravityInternal.z = m_gravity.z * scale;
    m_gravityMagnitude = rmt::Sqrt(m_gravityInternal.x * m_gravityInternal.x +
                                   m_gravityInternal.y * m_gravityInternal.y +
                                   m_gravityInternal.z * m_gravityInternal.z);
}

// 0x8013F230
iPhBasicObjParam::iPhBasicObjParam() {
    m_frictionUser = 0.0f;
    m_restitution = 1.5f;
    m_unk10 = 0.0f;
    m_marginUser = 1.0f;
    UpdateUnits();
}

// 0x8013F300
iPhBasicObjParam::~iPhBasicObjParam() {}

// 0x8013F3C0
void iPhBasicObjParam::UpdateUnits() {
    m_friction = m_frictionUser;
    m_margin = m_marginUser * s_length;
}

// 0x8013F3DC
void iPhBasicObjParam::SetFriction(float value) {
    m_frictionUser = value;
    m_friction = m_frictionUser;
}

// 0x8013F3EC
void iPhBasicObjParam::SetRestitution(float value) {
    m_restitution = value;
}

// 0x8013F3F4
void iPhBasicObjParam::SetMargin(float value) {
    m_marginUser = value;
    m_margin = m_marginUser * s_length;
}

// 0x8013F40C
iPhDynObjParam::iPhDynObjParam(float mass) {
    m_mass = mass;
    UpdateUnits();
}

// 0x8013F4D0
iPhDynObjParam::~iPhDynObjParam() {}

// 0x8013F590
void iPhDynObjParam::UpdateUnits() {
    m_massInternal = m_mass * s_mass;
}

// 0x8013F5A4
void iPhDynObjParam::SetMass(float mass) {
    m_mass = mass;
    UpdateUnits();
}

// Stand-in for the stripped code that instantiated the weak iPhSpeed/iPhLength/iPhTime
// constructors (CW emits weak copies in reverse order of instantiation).
inline iPhSpeed::iPhSpeed(float value) { Set(value); }
inline iPhLength::iPhLength(float value) { Set(value); }
inline iPhTime::iPhTime(float value) { Set(value); }

// @stripped
#pragma dont_inline on
void PhUnits_EmitWeakInlines() {
    new iPhTime(1.0f);
    new iPhLength(1.0f);
    new iPhSpeed(1.0f);
}
#pragma dont_inline reset

inline void iPhSpeed::Set(float value) {
    m_value = value;
    m_internal = m_value * s_length;
    m_internal = m_internal / s_time;
}

inline void iPhLength::Set(float value) {
    m_value = value;
    m_internal = m_value * s_length;
}

inline void iPhTime::Set(float value) {
    m_value = value;
    m_internal = m_value * s_time;
}

// @rename 0x8013EEEC __dt__16TList<P7PhUnits>Fv
// @rename 0x8013F67C Set__8iPhSpeedFf
// @rename 0x8013F74C Set__9iPhLengthFf
// @rename 0x8013F80C Set__7iPhTimeFf
// @rename 0x8013F824 @8@__dt__6iPhEnvFv
// @rename 0x8013F82C @8@__dt__16iPhBasicObjParamFv
// @rename 0x8013F834 @8@__dt__14iPhDynObjParamFv

// (merged from game/TList_PhUnits___.cpp)
// @rename 0x8013EEEC __dt__16TList<P7PhUnits>Fv
// (merged from game/iPhEnv.cpp)
// @rename 0x8013EF50 UpdateUnits__14PhUnitsManagerFv
// @rename 0x8013EF54 SetUnits__14PhUnitsManagerFfff
// @rename 0x8013EF6C __ct__6iPhEnvFv
// @rename 0x8013F034 __dt__6iPhEnvFv
// @rename 0x8013F0F4 UpdateUnits__6iPhEnvFv
// @rename 0x8013F1A0 SetGravity__6iPhEnvFfff
// @rename 0x8013F230 __ct__16iPhBasicObjParamFv
// @rename 0x8013F300 __dt__16iPhBasicObjParamFv
// @rename 0x8013F3C0 UpdateUnits__16iPhBasicObjParamFv
// @rename 0x8013F3DC SetFriction__16iPhBasicObjParamFf
// @rename 0x8013F3EC SetRestitution__16iPhBasicObjParamFf
// @rename 0x8013F3F4 SetMargin__16iPhBasicObjParamFf
// @rename 0x8013F40C __ct__14iPhDynObjParamFf
// @rename 0x8013F4D0 __dt__14iPhDynObjParamFv
// @rename 0x8013F590 UpdateUnits__14iPhDynObjParamFv
// @rename 0x8013F5A4 SetMass__14iPhDynObjParamFf
// @rename 0x8013F5D4 __ct__8iPhSpeedFf
// @rename 0x8013F5D4 __ct__8iPhSpeedFf
// @rename 0x8013F6A4 __ct__9iPhLengthFf
// @rename 0x8013F764 __ct__7iPhTimeFf
// @rename 0x8013F67C Set__8iPhSpeedFf
// @rename 0x8013F6A4 __ct__9iPhLengthFf
// @rename 0x8013F74C Set__9iPhLengthFf
// @rename 0x8013F764 __ct__7iPhTimeFf
// @rename 0x8013F80C Set__7iPhTimeFf
// @rename 0x8013F824 @8@__dt__6iPhEnvFv
// (merged from game/iPhBasicObjParam.cpp)
// @rename 0x8013F82C @8@__dt__16iPhBasicObjParamFv
// (merged from game/iPhDynObjParam.cpp)
// @rename 0x8013F834 @8@__dt__14iPhDynObjParamFv
