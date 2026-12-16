// UNIT-NOTE: the PhParticle TU: .text 0x80133F54-0x801348B8 (weak tail: the PhParticleState dtor
// and PhParticle::fn_80132E8C), .sdata2 0x802AB6D8-0x802AB6E7. Physics library: GC/1.2.5n,
// -O4,p, no fused multiply-add.
#define RMT_VECTOR_ASSIGN // float-wise Vector copies (see radmath/vector.hpp)
#include "radmath/vector.hpp"
#include "radmath/matrix.hpp"
#include "game/PhParticle.h"
#include "game/PhSymMat.h"
#include "game/iPhDynObjParam.h"
#include "game/PhWorld.h"

// Weak (inline / compiler-generated) functions in this unit's range:
// @rename 0x8013480C __dt__15PhParticleStateFv
// @rename 0x80134878 fn_80132E8C__10PhParticleFv


// 0x80133F54
PhParticle::PhParticle(float volume, float density) {
    m_baseVolume = volume;
    m_volume = volume;
    m_dynParam = 0;
    m_class = 0x10;
    m_type = 0xC;
    m_velocity.Set(0.0f, 0.0f, 0.0f);
    ClearForce();
    m_dynParam = new iPhDynObjParam(density);
    m_dynParam->AddRef();
    UpdateMass();
}

// 0x80134040
void PhParticle::ClearForce() {
    m_force.Set(0.0f, 0.0f, 0.0f);
}

// 0x80134054
PhParticle::~PhParticle() {
    m_dynParam->Release();
}

// 0x801340C0
PhBasicObj* PhParticle::Clone() {
    PhParticle* clone = new PhParticle(1.0f, 1.0f);
    clone->SetParam(m_param);
    clone->SetDynParam(m_dynParam);
    int id = clone->m_id;
    int refCount = clone->m_refCount;
    *clone = *this;
    clone->m_id = id;
    clone->m_refCount = refCount;
    fn_80134274(clone);
    return clone;
}

// 0x80134274
void PhParticle::fn_80134274(PhParticle* clone) {
    PhObj::fn_80133860(clone);
}

// 0x80134294
void PhParticle::Stop() {
    m_velocity.Set(0.0f, 0.0f, 0.0f);
}

// 0x801342A8
void PhParticle::SetDynParam(iPhDynObjParam* param) {
    if (m_dynParam) {
        m_dynParam->Release();
    }
    if (param == 0) {
        param = new iPhDynObjParam(1.0f);
    }
    m_dynParam = param;
    m_dynParam->AddRef();
    UpdateMass();
}

// 0x80134338
void PhParticle::Integrate(float dt) {
    if (0.0f != dt) {
        rmt::Vector delta = m_velocity;
        float k = dt * m_invMass;
        m_velocity.x += m_force.x * k;
        m_velocity.y += m_force.y * k;
        m_velocity.z += m_force.z * k;
        delta.x += m_velocity.x;
        delta.y += m_velocity.y;
        delta.z += m_velocity.z;
        delta.Scale(0.5f * dt);
        PhObj::Translate(&delta);
    }
}

// 0x80134420
void PhParticle::Update(float dt) {
    if (GetType() == 0xC && dt > 0.0f) {
        if (m_world) {
            m_world->ApplyGravity(this);
        }
        Integrate(dt);
        ClearForce();
    }
}

// 0x801344BC
void PhParticle::SetTransform(const rmt::Vector* pos, const rmt::Matrix* rot) {
    ClearForce();
    m_velocity.Set(0.0f, 0.0f, 0.0f);
    PhObj::SetTransform(pos, rot);
}

// 0x8013452C
void PhParticle::fn_8012C004(rmt::Vector* point, PhSymMat* invInertia, PhBasicObj* other) {
    invInertia->m_xx = invInertia->m_yy = invInertia->m_zz = m_invMass;
    invInertia->m_xy = invInertia->m_xz = invInertia->m_yz = 0.0f;
}

// 0x80134550
bool PhParticle::fn_8012C028(rmt::Vector* point, rmt::Vector* impulse, PhSymMat* invInertia,
                             PhBasicObj* other) {
    m_marked = false;
    float invMass = m_invMass;
    m_impulse.x = impulse->x * invMass;
    m_impulse.y = impulse->y * invMass;
    m_impulse.z = impulse->z * invMass;
    return true;
}

// 0x80134588
void PhParticle::fn_8012C104(unsigned char flag) {
    if (!m_marked && !(GetType() & 2)) {
        m_velocity.x += m_impulse.x;
        m_velocity.y += m_impulse.y;
        m_velocity.z += m_impulse.z;
    }
    m_marked = true;
}

// 0x80134610
void PhParticle::Scale(float scale) {
    PhObj::Scale(scale);
    m_volume = m_baseVolume * (scale * rmt::Sqr(scale));
    UpdateMass();
}

// 0x80134670
void PhParticle::GetScaledTransform(rmt::Matrix* out) {
    PhObj::GetScaledTransform(out);
}

// 0x80134690
void PhParticle::UpdateMass() {
    m_mass = m_volume * m_dynParam->m_massInternal;
    m_invMass = 1.0f / m_mass;
}

// 0x801346B8
void PhParticle::fn_8012C8EC(rmt::Vector* point, rmt::Vector* velocity) {
    *velocity = m_velocity;
}

// 0x801346D4
void PhParticle::RestoreState(PhBasicObjState* state) {
    PhObj::RestoreState(state);
    PhParticleState* s = (PhParticleState*)state;
    m_velocity.Set(s->m_velocity.x, s->m_velocity.y, s->m_velocity.z);
    m_type = s->m_type;
}

// 0x8013472C
void PhParticle::SaveState(PhBasicObjState* state) {
    PhObj::SaveState(state);
    PhParticleState* s = (PhParticleState*)state;
    s->m_velocity = m_velocity;
    s->m_type = m_type;
}

// 0x80134784
PhBasicObjState* PhParticle::CreateState() {
    PhParticleState* state = new PhParticleState(m_class);
    SaveState(state);
    return state;
}
