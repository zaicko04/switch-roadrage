// UNIT-NOTE: the PhMovObj TU: .text 0x8013263C-0x80132E98 (weak tail: the PhObjState,
// PhBasicObjState and PhMovObjState dtors, PhBasicObj::GetMass/fn_80132E8C/Stop),
// .sdata2 0x802AB6C0-0x802AB6C7. Physics library: GC/1.2.5n, -O4,p, no fused multiply-add.
#define RMT_VECTOR_ASSIGN // float-wise Vector copies (see radmath/vector.hpp)
#include "radmath/vector.hpp"
#include "radmath/matrix.hpp"
#include "game/PhMovObj.h"

// Weak (inline / compiler-generated) functions in this unit's range:
// @rename 0x80132D70 __dt__10PhObjStateFv
// @rename 0x80132DCC __dt__15PhBasicObjStateFv
// @rename 0x80132E18 __dt__13PhMovObjStateFv
// @rename 0x80132E84 GetMass__10PhBasicObjFv
// @rename 0x80132E8C fn_80132E8C__10PhBasicObjFv
// @rename 0x80132E94 Stop__10PhBasicObjFv

// physics helpers (game/unk_80122020.cpp)
void fn_80122210(rmt::Vector* angVel, const rmt::Matrix* from, const rmt::Matrix* to, float dt);

// 0x8013263C
PhMovObj::PhMovObj() {
    m_dt = 0.0f;
    m_unkBC = false;
    m_class = 8;
    m_angVel.Set(0.0f, 0.0f, 0.0f);
    m_velocity.Set(0.0f, 0.0f, 0.0f);
}

// 0x801326A8
PhMovObj::~PhMovObj() {}

// 0x8013270C
PhBasicObj* PhMovObj::Clone() {
    PhMovObj* clone = new PhMovObj();
    clone->SetParam(m_param);
    int id = clone->m_id;
    int refCount = clone->m_refCount;
    *clone = *this;
    clone->m_id = id;
    clone->m_refCount = refCount;
    fn_801328AC(clone);
    return clone;
}

// 0x801328AC
void PhMovObj::fn_801328AC(PhMovObj* clone) {
    PhObj::fn_80133860(clone);
}

// 0x801328CC
void PhMovObj::Translate(const rmt::Vector* delta) {
    m_dt = 0.0f;
    PhObj::Translate(delta);
}

// 0x801328F4
void PhMovObj::Move(const rmt::Vector* delta, const rmt::Matrix* rot) {
    m_dt = 0.0f;
    PhObj::Move(delta, rot);
}

// 0x8013291C
void PhMovObj::Move(const rmt::Vector* delta, const rmt::Matrix* rot, float dt) {
    m_dt = dt;
    if (m_dt > 0.0f) {
        m_velocity.Scale(*delta, 1.0f / dt);
        rmt::Matrix old = m_transform;
        m_unkBC = false;
        PhObj::Move(delta, rot);
        fn_80122210(&m_angVel, &old, &m_transform, dt);
    } else {
        PhObj::Move(delta, rot);
    }
}

// 0x80132A40
void PhMovObj::SetTransform(const rmt::Vector* pos, const rmt::Matrix* rot) {
    m_dt = 0.0f;
    PhObj::SetTransform(pos, rot);
}

// 0x80132A68
void PhMovObj::SetTransform(const rmt::Vector* pos, const rmt::Matrix* rot, float dt) {
    m_dt = dt;
    if (m_dt > 0.0f) {
        m_unkBC = false;
        m_velocity.Sub(*pos, m_position);
        m_velocity.Scale(1.0f / dt);
        rmt::Matrix old = m_transform;
        PhObj::SetTransform(pos, rot);
        fn_80122210(&m_angVel, &old, &m_transform, dt);
    } else {
        PhObj::SetTransform(pos, rot);
    }
}

// 0x80132BBC
void PhMovObj::fn_8012C8EC(rmt::Vector* point, rmt::Vector* velocity) {
    if (0.0f == m_dt) {
        velocity->Set(0.0f, 0.0f, 0.0f);
    } else if (m_unkBC) {
        *velocity = m_velocity;
    } else {
        rmt::Vector r;
        r.Sub(*point, m_position);
        velocity->CrossProduct(m_angVel, r);
        velocity->x += m_velocity.x;
        velocity->y += m_velocity.y;
        velocity->z += m_velocity.z;
    }
}

// 0x80132CA8
void PhMovObj::RestoreState(PhBasicObjState* state) {
    PhObj::RestoreState(state);
}

// 0x80132CC8
void PhMovObj::SaveState(PhBasicObjState* state) {
    PhObj::SaveState(state);
}

// 0x80132CE8
PhBasicObjState* PhMovObj::CreateState() {
    PhMovObjState* state = new PhMovObjState(m_class);
    SaveState(state);
    return state;
}
