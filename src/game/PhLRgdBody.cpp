// UNIT-NOTE: the PhLRgdBody TU, .text 0x80131B9C-0x8013263C: PhLRgdBody's code, then the weak
// inline virtuals its vtable references (PhRgdBody::ClearForce 0x801325A8, PhParticle::GetInvMass
// 0x801325C8, PhBasicObj::fn_801325D0 0x801325D0). The weak PhSubSTreeObj::GetParentJoint
// (0x8013222C) is emitted right after its first user, IsNear.
// .data 0x8024C560-0x8024C710 (RTTI, vtable 0x8024C65C), .sdata2 0x802AB6B8-0x802AB6C0
// (1.0f, 0.0f). Built with GC/1.2.5n (the physics library range).
#define RMT_VECTOR_ASSIGN
#include "game/PhLRgdBody.h"

// 0x80131B9C
PhLRgdBody::PhLRgdBody(const rmt::Vector& centre, const PhSymMat& inertia, float mass,
                       float radius)
    : PhRgdBody(centre, inertia, mass, radius), m_link0(0), m_link1(0), m_collideSkeleton(false),
      m_maxDepth(4) {
    m_class = 0x70;
}

// 0x80131C18
PhLRgdBody::~PhLRgdBody() {}

// 0x80131C94
PhBasicObj* PhLRgdBody::Clone() {
    PhLRgdBody* copy = new PhLRgdBody;
    copy->SetParam(m_param);
    copy->SetDynParam(m_dynParam);
    int id = copy->m_id;
    int refCount = copy->m_refCount;
    *copy = *this;
    copy->m_id = id;
    copy->m_refCount = refCount;
    fn_80134F0C(copy);
    return copy;
}

// @rename 0x80131DF4 __as__9PhRgdBodyFRC9PhRgdBody

// 0x80132070
bool PhLRgdBody::CanCollide(PhBasicObj* link, PhBasicObj* other) {
    bool result = true;
    if (link == other) {
        result = false;
    } else if (!m_collideSkeleton && other->m_class == 0x208 &&
               other->GetParent() == link->GetParent()) {
        result = false;
    } else if (other->m_class == 0x208 && other->GetParent() == link->GetParent()) {
        if (((PhSubSTreeObj*)link)->IsAncestorOf((PhSubSTreeObj*)other)) {
            result = IsNear((PhSubSTreeObj*)link, (PhSubSTreeObj*)other);
        } else if (((PhSubSTreeObj*)other)->IsAncestorOf((PhSubSTreeObj*)link)) {
            result = IsNear((PhSubSTreeObj*)other, (PhSubSTreeObj*)link);
        }
    }
    return result;
}

// 0x801321A0
bool PhLRgdBody::IsNear(PhSubSTreeObj* ancestor, PhSubSTreeObj* joint) {
    bool result = true;
    for (int i = 0; i < m_maxDepth; i++) {
        joint = joint->GetParentJoint();
        if (joint == ancestor) {
            result = false;
            break;
        }
    }
    return result;
}

// @rename 0x8013222C GetParentJoint__13PhSubSTreeObjFv

// 0x80132234
bool PhLRgdBody::CanCollide(PhBasicObj* other) {
    bool result = true;
    if (m_link0) {
        result = CanCollide(m_link0, other);
    } else if (m_link1) {
        result = CanCollide(m_link1, other);
    }
    return result;
}

// 0x8013228C
void PhLRgdBody::fn_8012C8EC(rmt::Vector* point, rmt::Vector* velocity) {
    if (!m_link0) {
        PhRgdBody::fn_8012C8EC(point, velocity);
    } else {
        m_link0->fn_8012C8EC(point, velocity);
    }
}

// 0x801322D0
void PhLRgdBody::fn_8012C0C4(rmt::Vector* point, rmt::Vector* normal, PhBasicObj* other) {
    if (!m_link0) {
        m_marked = true;
    } else if (!m_link1) {
        m_link0->fn_8012C0C4(point, normal, other);
    } else {
        m_link0->fn_8012C0C4(point, normal, m_link1);
        m_link1->fn_8012C0C4(point, normal, m_link0);
    }
}

// 0x8013238C
void PhLRgdBody::fn_8012C004(rmt::Vector* point, PhSymMat* invInertia, PhBasicObj* other) {
    PhRgdBody::fn_8012C004(point, invInertia, other);
    if (m_link0) {
        if (!m_link1) {
            m_link0->fn_8012C004(point, &m_inertia0, other);
            invInertia->Add(m_inertia0);
        } else {
            m_link0->fn_8012C004(point, &m_inertia0, m_link1);
            invInertia->Add(m_inertia0);
            m_link1->fn_8012C004(point, &m_inertia0, m_link0);
            invInertia->Add(m_inertia1);
            PhBasicObj* link = m_link0;
            link->GetParent()->fn_8012C004(point, &m_inertia0, link);
            invInertia->Add(m_inertia0);
        }
    }
}

// 0x801324B0
bool PhLRgdBody::fn_8012C028(rmt::Vector* point, rmt::Vector* impulse, PhSymMat* invInertia,
                             PhBasicObj* other) {
    if (!m_link0) {
        return PhRgdBody::fn_8012C028(point, impulse, invInertia, other);
    }
    if (!m_link1) {
        return m_link0->fn_8012C028(point, impulse, invInertia, other);
    }
    return false;
}

// 0x80132508
void PhLRgdBody::fn_8012C104(unsigned char flag) {
    if (!m_link0) {
        PhRgdBody::fn_8012C104(flag);
    } else if (!m_link1) {
        m_link0->fn_8012C104(0);
    }
}

// 0x8013255C
void PhLRgdBody::SetType(short type) {
    if (type == 0xC) {
        m_link0 = 0;
        m_link1 = 0;
    }
    m_type = type;
}

// 0x8013257C
void PhLRgdBody::Integrate(float dt) {
    if (!m_link0) {
        PhRgdBody::Integrate(dt);
    }
}

// @rename 0x801325A8 ClearForce__9PhRgdBodyFv
// @rename 0x801325C8 GetInvMass__10PhParticleFv
// @rename 0x801325D0 fn_801325D0__10PhBasicObjFv
