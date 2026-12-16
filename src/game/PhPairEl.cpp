// UNIT-NOTE: the real PhPairEl TU is .text 0x801224EC-0x80122EB0 (PhContact, PhPairEl and
// PhPairElList), .data 0x8024B9C8-0x8024BA18, .sdata 0x802A4E68-0x802A4E80 (RTTI),
// .sdata2 0x802AB590-0x802AB598 (its own 0.0f), .sbss 0x802A9840-0x802A9848. All but its last
// function (the weak ~PhPairEl 0x80122E64) sit in the provisional game/Console_ObjectScripter.cpp
// range, which #includes this file at its end; this unit itself only checks 0x80122E64.
// Built -O4,p, no fused multiply-add, and with GC/1.2.5n rather than the game's GC/1.2.5: only
// 1.2.5n schedules the epilogue `mr r3,r31` before `lwz r0` as the target does (the weak
// ~PhPairEl and ~PhPairElList match only with it), so this unit needs mw_version GC/1.2.5n.
#include "game/PhContact.h"
#include "game/PhPairEl.h"

#include "game/PhBasicObj.h"

// @rename 0x8013BE24 __ct__8PhSymMatFv
// @rename 0x8013F83C __ct__9VoidPListFi
// @rename 0x8013F894 __dt__9VoidPListFv
// @rename 0x8013F9B4 Add__9VoidPListFPv
// @rename 0x8013FAC4 Clear__9VoidPListFv
// @data 0x802A9840 s_skipStatic__8PhPairEl
// @data 0x802A9844 s_pool__8PhPairEl

bool PhPairEl::s_skipStatic;
PhPairElList* PhPairEl::s_pool;
#ifdef PORT
// PhizSim sets s_skipStatic through its GameCube name (extern "C" lbl_802A9840).
PORT_ALIAS("lbl_802A9840", "_ZN8PhPairEl12s_skipStaticE");
#endif

// 0x801224EC
PhContact::PhContact(PhCollEl* el0, rmt::Vector* point0, PhCollEl* el1, rmt::Vector* point1,
                     rmt::Vector* normal, float depth)
    : m_unk24(true) {
    Set(el0, point0, el1, point1, normal, depth);
}

// 0x8012257C
void PhContact::Set(PhCollEl* el0, rmt::Vector* point0, PhCollEl* el1, rmt::Vector* point1,
                    rmt::Vector* normal, float depth) {
    m_el0 = el0;
    m_el1 = el1;
    m_point0.x = point0->x;
    m_point0.y = point0->y;
    m_point0.z = point0->z;
    m_point1.x = point1->x;
    m_point1.y = point1->y;
    m_point1.z = point1->z;
    m_depth = depth;
    m_normal.x = normal->x;
    m_normal.y = normal->y;
    m_normal.z = normal->z;
    m_active = false;
    m_unk19 = true;
    m_valid = false;
    m_obj0 = m_el0->GetOwner();
    AddBody(m_obj0, &m_point0);
    m_obj1 = !m_el1 ? 0 : m_el1->GetOwner();
    AddBody(m_obj1, &m_point1);
    if (m_obj0) {
        m_valid = m_obj0->CanCollide(m_obj1);
        if (m_valid && m_obj1) {
            m_valid = m_obj1->CanCollide(m_obj0);
            if (m_valid && m_obj0->GetType() == 2 && m_obj1->GetType() == 2) {
                m_valid = false;
            }
        }
    }
}
// @rename 0x801226FC CanCollide__10PhBasicObjFP10PhBasicObj

// 0x80122704
void PhContact::AddBody(PhBasicObj* obj, rmt::Vector* point) {
    if (obj) {
        obj->m_unk54 = true;
        if (obj->GetInvMass() > 0.0f) {
            m_active = true;
            rmt::Vector* centre = obj->GetCentre();
            point->x -= centre->x;
            point->y -= centre->y;
            point->z -= centre->z;
            if ((obj->m_class & 0x50) || (obj->m_class & 0x208)) {
                m_unk24 = false;
            }
            if (obj->GetType() == 0) {
                m_valid = false;
            }
        }
    }
}
// @rename 0x80122800 GetCentre__10PhBasicObjFv
// @rename 0x80122808 GetInvMass__10PhBasicObjFv

// 0x80122810
rmt::Vector PhContact::GetPoint0() {
    if (m_obj0 && m_obj0->GetInvMass() > 0.0f) {
        rmt::Vector r = *m_obj0->GetCentre();
        r.x += m_point0.x;
        r.y += m_point0.y;
        r.z += m_point0.z;
        return r;
    }
    return m_point0;
}

// 0x801228D0
rmt::Vector PhContact::GetPoint1() {
    if (m_obj1 && m_obj1->GetInvMass() > 0.0f) {
        rmt::Vector r = *m_obj1->GetCentre();
        r.x += m_point1.x;
        r.y += m_point1.y;
        r.z += m_point1.z;
        return r;
    }
    return m_point1;
}

// 0x80122990
PhPairEl::PhPairEl(PhCollEl* a, PhCollEl* b) {
    Set(a, b);
}

// 0x801229CC
void PhPairEl::Set(PhCollEl* a, PhCollEl* b) {
    if (a->m_type >= b->m_type) {
        m_a = a;
        m_b = b;
        m_unkC = 0;
        m_countdown = 0;
    } else {
        Set(b, a);
    }
}

static inline bool IsStatic(PhBasicObj* obj) {
    if (!obj) {
        return true;
    }
    if (obj->GetParent()) {
        return obj->GetParent()->GetType() == 2;
    }
    return obj->GetType() == 2;
}

// 0x80122A60
bool PhPairEl::BothStatic() {
    if (s_skipStatic) {
        bool r = IsStatic(m_a->GetOwner());
        if (r) {
            r = IsStatic(m_b->GetOwner());
        }
        return r;
    }
    return false;
}

// 0x80122BD0
PhPairEl* PhPairEl::Create(PhCollEl* a, PhCollEl* b) {
    if (!s_pool) {
        s_pool = new PhPairElList(10);
    }
    PhPairEl* pair;
    if (s_pool->GetNum() > 0) {
        int last = s_pool->GetNum() - 1;
        pair = s_pool->GetPair(last);
        s_pool->RemoveAt(last);
        char unused[0x28]; // frame filler (the original's frame is 0x28 larger; source unknown)
        pair->Set(a, b);
    } else {
        pair = new PhPairEl(a, b);
    }
    return pair;
}

// 0x80122D1C
void PhPairEl::Release(PhPairEl* pair) {
    PhPairElList* pool = s_pool;
    pool->Add(pair);
}

// 0x80122D48
void PhPairEl::ClearPool() {
    if (s_pool && s_pool->GetNum() > 0) {
        for (int i = 0; i < s_pool->GetNum(); i++) {
            void*& el = s_pool->Get(i);
            delete (PhPairEl*)el;
        }
        s_pool->Clear();
        delete s_pool;
        s_pool = 0;
    }
}

// @rename 0x80122E00 __dt__12PhPairElListFv
// 0x80122E64 (weak)
// @rename 0x80122E64 __dt__8PhPairElFv
