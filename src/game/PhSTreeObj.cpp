// UNIT-NOTE: the PhSTreeObj TU: .text 0x80139708-0x8013BE24, .data 0x8024D010-0x8024D3A8,
// .sdata 0x802A5348-0x802A5418 (statics + RTTI), .sdata2 0x802AB768-0x802AB798,
// .sbss 0x802A98C0-0x802A98C8 (PhSTreeObj, PhSTreeState, PhBasicObjList, weak PhSpeed).
// Built -O4,p, no fused multiply-add, with GC/1.2.5n (physics library, see PhPairEl.cpp).
#define RMT_VECTOR_ASSIGN // float-wise Vector copies (see radmath/vector.hpp)
#include "radmath/vector.hpp"
#include "radmath/matrix.hpp"
#include "game/PhSTreeObj.h"

extern "C" float sqrtf(float x);
extern "C" void fn_801A2BE0(rmt::Matrix* m); // radmath: orthonormalise the rotation

// ---------------------------------------------------------------------------------------------
// TU 1: PhSTreeObj.cpp
// ---------------------------------------------------------------------------------------------

bool PhSTreeObj::s_unk5348 = true;
float PhSTreeObj::s_maxScale = 15.0f;
float PhSTreeObj::s_dampScale = 0.5f;
float PhSTreeObj::s_minSpeed;

// 0x80139708
// NONMATCHING: register allocation in the PhTime/PhSpeed member construction
PhSTreeObj::PhSTreeObj(float mass, float scale, PhSubSTreeObj* nodes, int count)
    : PhRgdBody(mass, scale), m_env(0), m_pose(0), m_nodes(0), m_count(count), m_dt(0.0f),
      m_updated(false), m_sleepTime(1.0e9f), m_sleepDelay(0.0f), m_time(0.0f), m_grabbed(0),
      m_common(0), m_hasCommon(false), m_pairs(0), m_first(0) {
    m_class = 0x150;
    PhTime time(0.1f);
    m_sleepDelay = time.Get();
    time.Set(0.333f);
    m_damp1B0 = 1.0f / time.Get();
    time.Set(0.05f);
    m_damp1B4 = 1.0f / time.Get();
    time.Set(0.25f);
    m_damp1B8 = 1.0f / time.Get();
    PhSpeed speed(5000.0f);
    m_maxSpeedSqr = speed.Get() * speed.Get();
    speed.Set(5.0f);
    s_minSpeed = speed.Get();
    SetNodes(nodes);
    ClearImpulse();
}

// @rename 0x801398A0 __dt__7PhSpeedFv
// @rename 0x80139914 __dt__8iPhSpeedFv

// 0x80139978
PhSTreeObj::~PhSTreeObj() {
    int i;
    for (i = 1; i < m_count; i++) {
        m_nodes[i].SetParent(0);
    }
    delete[] m_nodes;
    m_collEl = 0;
    if (m_env != 0) {
        m_env->Release();
    }
    if (m_pairs != 0) {
        for (i = 0; i < m_pairs->GetCount(); i++) {
            delete m_pairs->GetPair(i);
        }
        delete m_pairs;
    }
    if (m_pose != 0) {
        fn_8015A4C0(m_pose);
    }
}

// 0x80139AC4
// NONMATCHING: register allocation
void PhSTreeObj::SetNodes(PhSubSTreeObj* nodes) {
    m_nodes = nodes;
    if (m_nodes != 0) {
        m_nodes->m_tree = this;
        m_nodes->SetParam(m_param);
        m_nodes->ComputeInvInertia();
        for (int i = 1; i < m_count; i++) {
            m_nodes[i].m_tree = this;
            m_nodes[i].SetParent(&m_nodes[m_nodes[i].m_parentIndex]);
            m_nodes[i].SetParam(m_param);
            m_nodes[i].ComputeInvInertia();
        }
        int i;
        for (i = 0; m_nodes[i].m_collEl == 0 ||
                    (m_nodes[i].m_collEl->m_children != 0 &&
                     m_nodes[i].m_collEl->m_children->m_count == 1);
             i++) {
        }
        m_collEl = m_nodes[i].m_collEl;
        for (i = 0; i < m_count; i++) {
            m_nodes[i].m_hasColl = false;
        }
        for (i = 0; i < m_count; i++) {
            PhSubSTreeObj* node = &m_nodes[i];
            if (node->m_collEl != 0 && node->m_parent != 0) {
                for (PhSubSTreeObj* p = node->m_parent; p != 0 && !p->m_hasColl; p = p->m_parent) {
                    p->m_hasColl = true;
                }
                m_nodes[i].m_hasColl = true;
            }
        }
    }
}

// 0x80139CA0
void PhSTreeObj::SetCollEl(PhCollEl* el) {
    m_collEl = el;
    m_unk40 = false;
}

static inline PhCollEl* MapCollEl(PhSubSTreeObj* from, PhSubSTreeObj* to, PhCollEl* el) {
    int group = el->m_group;
    if (from[group].m_collEl == el) {
        return to[group].m_collEl;
    }
    return to[group].m_collEl->fn_80128674();
}

// 0x80139CB0
// NONMATCHING: register allocation / scheduling in the node copy loop
PhBasicObj* PhSTreeObj::Clone() {
    PhSubSTreeObj* nodes = new PhSubSTreeObj[m_count];
    PhBasicObjList list;
    int i;
    for (i = 0; i < m_count; i++) {
        nodes[i].SetParam(m_param);
        nodes[i] = m_nodes[i];
        list.Add(&nodes[i]);
        nodes[i].m_tree = 0;
        nodes[i].m_parent = 0;
        nodes[i].m_children = 0;
        nodes[i].m_collEl = 0;
        if (m_nodes[i].m_dof != 0) {
            nodes[i].m_dof = m_nodes[i].m_dof->Clone();
        }
    }
    PhSTreeObj* clone = new PhSTreeObj(1.0f, 1.0f, 0, 0);
    clone->SetParam(m_param);
    clone->SetDynParam(m_dynParam);
    int save50 = clone->m_id;
    int save4 = clone->m_refCount;
    *clone = *this;
    clone->m_id = save50;
    clone->m_refCount = save4;
    if (m_env != 0) {
        clone->m_env->AddRef();
    }
    for (i = 0; m_nodes[i].m_collEl == 0; i++) {
    }
    nodes[i].m_collEl = m_nodes[i].m_collEl->Clone();
    nodes[i].m_collEl->fn_80129380(&list);
    clone->m_collEl = nodes[m_collEl->m_owner->GetGroup()].m_collEl;
    clone->SetNodes(nodes);
    CopyTo(clone);
    if (m_pairs != 0) {
        clone->m_pairs = new PhPairElList(2);
        for (i = 0; i < m_pairs->GetCount(); i++) {
            PhPairEl* pair = m_pairs->GetPair(i);
            PhCollEl* a = MapCollEl(m_nodes, nodes, pair->m_a);
            PhCollEl* b = MapCollEl(m_nodes, nodes, pair->m_b);
            clone->m_pairs->Add(new PhPairEl(a, b));
        }
    }
    return clone;
}

// @rename 0x8013A25C __dt__14PhBasicObjListFv

// 0x8013A2C0
void PhSTreeObj::CopyTo(PhSTreeObj* to) {
    fn_80134F0C(to);
}

// 0x8013A2E0
void PhSTreeObj::SetParam(iPhBasicObjParam* param) {
    PhBasicObj::SetParam(param);
    for (int i = 0; i < m_count; i++) {
        m_nodes[i].SetParam(param);
    }
}

// 0x8013A364
void PhSTreeObj::SetPairs(PhPairElList* pairs) {
    if (m_pairs != 0) {
        for (int i = 0; i < m_pairs->GetCount(); i++) {
            delete m_pairs->GetPair(i);
        }
        delete m_pairs;
    }
    m_pairs = pairs;
}

// 0x8013A41C
// NONMATCHING: stack layout (the target keeps fewer Matrix temporaries) and f28/f30 accumulator swap
void PhSTreeObj::UpdateInertia() {
    if (!(m_sleepTime < m_sleepDelay)) {
        float zero = 0.0f;
        float x, y, z;
        m_sleepTime = zero;
        x = y = z = zero;
        for (int i = m_first; i < m_count; i++) {
            PhSubSTreeObj* node = &m_nodes[i];
            if (node->m_mass > zero) {
                node->m_matrix.Rotate(node->m_localCenter, &node->m_center);
                rmt::Vector c = m_nodes[i].m_position + m_nodes[i].m_center;
                c = c * m_nodes[i].m_mass;
                x += c.x;
                y += c.y;
                z += c.z;
            }
        }
        float inv = 1.0f / m_volume;
        x *= inv;
        y *= inv;
        z *= inv;
        rmt::Vector d;
        d.x = x - m_position.x;
        d.y = y - m_position.y;
        d.z = z - m_position.z;
        if (d.x * d.x + d.y * d.y + d.z * d.z > 1.0e-6f) {
            m_centre.x = x;
            m_centre.y = y;
            m_centre.z = z;
            rmt::Matrix m = m_transform;
            m.Transpose();
            m.Rotate(d, &m_centreOffset);
            m_hasOffset = true;
        }
        PhSymMat inertia;
        m_worldInertia.Zero();
        for (int i = 1; i < m_count; i++) {
            PhSubSTreeObj* node = &m_nodes[i];
            if (node->m_mass > zero) {
                rmt::Matrix m = node->m_matrix;
                m.Transpose();
                inertia = m_nodes[i].m_inertia;
                inertia.Rotate(m_transform);
                m_worldInertia.Add(inertia);
                rmt::Vector r;
                r.x = m_nodes[i].m_position.x + m_nodes[i].m_center.x;
                r.y = m_nodes[i].m_position.y + m_nodes[i].m_center.y;
                r.z = m_nodes[i].m_position.z + m_nodes[i].m_center.z;
                r.x -= x;
                r.y -= y;
                r.z -= z;
                ParallelAxis(&inertia, &r, m_nodes[i].m_mass * m_dynParam->m_massInternal);
                m_worldInertia.Add(inertia);
            }
        }
        m_inertia = m_worldInertia;
        rmt::Matrix m = m_transform;
        m.Transpose();
        m_inertia.Rotate(m);
        m_invWorldInertia.Invert(m_worldInertia);
    }
}

// 0x8013A8F4
void PhSTreeObj::Update(float dt) {
    PhParticle::Update(dt);
    Step(dt);
}

// Step's body; RestoreState inlines it too.
inline void PhSTreeStep(PhSTreeObj* t, float dt) {
    t->m_dt = dt;
    t->m_time += dt;
    if (t->m_dt > 0.0f && (t->GetType() & 8)) {
        t->m_sleepTime += t->m_dt;
        t->UpdatePose();
        t->Damp();
    } else {
        t->m_dt = 0.0f;
        for (int i = 0; i < t->m_count; i++) {
            t->m_nodes[i].Reset();
        }
        t->UpdatePose();
    }
}

// 0x8013A938
void PhSTreeObj::Step(float dt) {
    PhSTreeStep(this, dt);
}

// 0x8013AA0C
void PhSTreeObj::Translate(const rmt::Vector* d) {
    m_updated = false;
    PhRgdBody::Translate(d);
}

// 0x8013AA34
void PhSTreeObj::Move(const rmt::Vector* d, const rmt::Matrix* rot) {
    m_updated = false;
    PhRgdBody::Move(d, rot);
}

// 0x8013AA5C
void PhSTreeObj::SetTransform(const rmt::Vector* pos, const rmt::Matrix* m) {
    m_updated = false;
    PhRgdBody::SetTransform(pos, m);
}

// 0x8013AA84
// NONMATCHING: register allocation / scheduling
void PhSTreeObj::Scale(float scale) {
    float old = m_scale;
    if (old != scale) {
        float zero = 0.0f;
        if (!(scale <= zero)) {
            float k = scale / old;
            float k3 = (scale * (scale * scale)) / (old * (old * old));
            float k5 = k3 * (k * k);
            for (int i = m_first; i < m_count; i++) {
                float* mass = &m_nodes[i].m_mass;
                if (*mass > zero) {
                    *mass = k3 * *mass;
                    rmt::Vector* v = &m_nodes[i].m_localCenter;
                    v->x *= k;
                    v->y *= k;
                    v->z *= k;
                    v = &m_nodes[i].m_center;
                    v->x *= k;
                    v->y *= k;
                    v->z *= k;
                    m_nodes[i].m_inertia.Scale(k5);
                    m_nodes[i].m_centerDist *= k;
                    m_nodes[i].m_unkB0 *= k;
                    m_nodes[i].ComputeInvInertia();
                }
            }
            m_updated = false;
            PhRgdBody::Scale(scale);
            m_dt = 0.0f;
            for (int i = 0; i < m_count; i++) {
                m_nodes[i].Reset();
            }
        }
    }
}

// 0x8013AC58
void PhSTreeObj::fn_8012C104(unsigned char flag) {
    if (!s_unk5348) {
        if (m_common == 0) {
            if (!m_marked && !(GetType() & 2)) {
                PhParticle::fn_8012C104(flag);
                m_angMomentum.x += m_angImpulse.x;
                m_angMomentum.y += m_angImpulse.y;
                m_angMomentum.z += m_angImpulse.z;
                m_angVelocity.x += m_impulseAng.x;
                m_angVelocity.y += m_impulseAng.y;
                m_angVelocity.z += m_impulseAng.z;
                m_nodes->fn_80136A74(m_impulse, m_impulseAng);
            } else {
                m_nodes->fn_8013691C();
            }
        } else if (!m_hasCommon) {
            m_common->fn_8013691C();
            m_common = 0;
        }
    } else {
        if (m_common == 0) {
            if (!m_marked && !(GetType() & 2)) {
                PhParticle::fn_8012C104(flag);
                m_angMomentum.x += m_angImpulse.x;
                m_angMomentum.y += m_angImpulse.y;
                m_angMomentum.z += m_angImpulse.z;
                m_angVelocity.x += m_impulseAng.x;
                m_angVelocity.y += m_impulseAng.y;
                m_angVelocity.z += m_impulseAng.z;
            }
            if (flag) {
                m_nodes->fn_80136CA4(m_impulse, m_impulseAng, true);
            } else {
                m_nodes->fn_8013691C();
            }
        } else if (!m_hasCommon) {
            m_common->fn_8013691C();
            m_common = 0;
        }
    }
    if (!m_marked) {
        ClearImpulse();
    }
}

// 0x8013AECC
void PhSTreeObj::ClearImpulse() {
    m_marked = true;
    m_impulse.Set(0.0f, 0.0f, 0.0f);
    m_impulseAng.Set(0.0f, 0.0f, 0.0f);
    m_angImpulse.Set(0.0f, 0.0f, 0.0f);
}

// 0x8013AF00
bool PhSTreeObj::fn_801358DC(rmt::Vector* impulse, rmt::Vector* angular) {
    if (m_marked) {
        return false;
    }
    impulse->x = m_impulse.x;
    impulse->y = m_impulse.y;
    impulse->z = m_impulse.z;
    angular->x = m_impulseAng.x;
    angular->y = m_impulseAng.y;
    angular->z = m_impulseAng.z;
    return true;
}

// 0x8013AF4C
// NONMATCHING: register allocation / scheduling
bool PhSTreeObj::fn_8012C028(rmt::Vector* point, rmt::Vector* impulse, PhSymMat* mat,
                             PhBasicObj* other) {
    rmt::Vector dir;
    mat->Transform(impulse, &dir);
    float len;
    if (dir.x * dir.x + dir.y * dir.y + dir.z * dir.z > 1.0e-7f) {
        len = sqrtf(dir.x * dir.x + dir.y * dir.y + dir.z * dir.z);
        float inv = 1.0f / len;
        dir.x *= inv;
        dir.y *= inv;
        dir.z *= inv;
    } else {
        len = 0.0f;
        dir.z = len;
        dir.y = len;
        dir.x = len;
    }
    if (len > s_minSpeed) {
        float invMass = m_invMass;
        m_impulse.x = impulse->x * invMass;
        m_impulse.y = impulse->y * invMass;
        m_impulse.z = impulse->z * invMass;
        rmt::Vector r;
        r.x = point->x - m_centre.x;
        r.y = point->y - m_centre.y;
        r.z = point->z - m_centre.z;
        m_angImpulse.CrossProduct(r, *impulse);
        m_invWorldInertia.Transform(&m_angImpulse, &m_impulseAng);
        rmt::Vector w;
        w.CrossProduct(m_impulseAng, r);
        float v = ((w.x + m_impulse.x) * dir.x + (w.y + m_impulse.y) * dir.y +
                   (w.z + m_impulse.z) * dir.z) /
                  len;
        if (v > 1.0e-6f) {
            float s = 1.0f / v;
            if (s > s_maxScale) {
                s = s_maxScale;
            }
            m_impulse.x *= s;
            m_impulse.y *= s;
            m_impulse.z *= s;
            m_impulseAng.x *= s;
            m_impulseAng.y *= s;
            m_impulseAng.z *= s;
            m_angImpulse.x *= s;
            m_angImpulse.y *= s;
            m_angImpulse.z *= s;
            m_marked = false;
        } else {
            ClearImpulse();
        }
    } else {
        ClearImpulse();
    }
    return true;
}

#pragma auto_inline off
// 0x8013B1F8
void PhSTreeObj::SetEnv(AccessCounter* env) {
    if (env != m_env) {
        if (m_env != 0) {
            m_env->Release();
        }
        m_env = (iPhEnv*)env;
        if (m_env != 0) {
            m_env->AddRef();
        }
    }
}
#pragma auto_inline reset

static inline float ClampLow(float x) {
    return 0.0f < x ? x : 0.0f;
}

// 0x8013B260
void PhSTreeObj::Damp() {
    float a;
    float b;
    switch (GetType()) {
    case 0x1C: {
        float dt = m_dt * s_dampScale;
        a = ClampLow(1.0f - m_damp1B0 * dt);
        b = ClampLow(1.0f - m_damp1B4 * dt);
        float c = ClampLow(1.0f - m_dt * m_damp1B8);
        m_angMomentum.x *= c;
        m_angMomentum.y *= c;
        m_angMomentum.z *= c;
        m_angVelocity.x *= c;
        m_angVelocity.y *= c;
        m_angVelocity.z *= c;
        break;
    }
    default:
        a = ClampLow(1.0f - m_dt * m_damp1B0);
        b = ClampLow(1.0f - m_dt * m_damp1B4);
        break;
    }
    for (int i = 1; i < m_count; i++) {
        m_nodes[i].UpdateDOF(a, b);
    }
}

inline int PhMinInt(int a, int b) { return a < b ? a : b; }

// 0x8013B41C
bool PhSTreeObj::Grab(PhSubSTreeObj* node, PhBasicObj* other) {
    if (m_grabbed == 0) {
        m_grabbed = node;
        m_time = 0.0f;
        m_hasCommon = false;
        if (!m_hasCommon && other != 0 && m_common == 0) {
            if (other->m_class == 0x208) {
                if (node->m_tree == ((PhSubSTreeObj*)other)->m_tree) {
                    FindCommon(node, (PhSubSTreeObj*)other);
                    m_hasCommon = true;
                }
            } else if (other->m_class == 0x70) {
                other = ((PhLRgdBody*)other)->m_link0;
                if (other != 0 && node->m_tree == ((PhSubSTreeObj*)other)->m_tree) {
                    FindCommon(node, (PhSubSTreeObj*)other);
                    m_hasCommon = true;
                }
            }
        }
        return true;
    }
    if (m_grabbed == node) {
        return true;
    }
    return false;
}

// 0x8013B504
void PhSTreeObj::FindCommon(PhSubSTreeObj* a, PhSubSTreeObj* b) {
    int i = PhMinInt(a->m_index, b->m_index);
    do {
        if (m_nodes[i].IsAncestorOf(a) && m_nodes[i].IsAncestorOf(b)) {
            m_common = &m_nodes[i];
        } else {
            i--;
        }
    } while (i > 0 && m_common == 0);
}

// 0x8013B5B0
void PhSTreeObj::Release(PhSubSTreeObj* node) {
    if (m_grabbed == node) {
        m_grabbed = 0;
    }
}

// 0x8013B5C8
void PhSTreeObj::RestoreState(PhBasicObjState* state) {
    PhRgdBody::RestoreState(state);
    PhSTreeState* s = (PhSTreeState*)state;
    m_dt = s->m_dt;
    m_time = 0.0f;
    m_updated = false;
    m_sleepTime = m_sleepDelay;
    int i;
    for (i = 0; i < m_count; i++) {
        m_nodes[i].RestoreState(s->m_states[i]);
    }
    m_centre.x = m_position.x;
    m_centre.y = m_position.y;
    m_centre.z = m_position.z;
    PhSTreeStep(this, 0.0f);
    for (i = 0; i < m_count; i++) {
        m_nodes[i].m_matrix.Rotate(m_nodes[i].m_localCenter, &m_nodes[i].m_center);
    }
    UpdateInertia();
}

// 0x8013B754
void PhSTreeObj::SaveState(PhBasicObjState* state) {
    PhRgdBody::SaveState(state);
    PhSTreeState* s = (PhSTreeState*)state;
    s->m_dt = m_dt;
    s->m_count = m_count;
    s->m_states = new PhBasicObjState*[m_count];
    for (int i = 0; i < m_count; i++) {
        s->m_states[i] = m_nodes[i].CreateState();
    }
}

inline rmt::Vector* PhElPos(PhCollEl* e) { return &e->m_pos; }

// 0x8013B7EC
// NONMATCHING: frame 0x48 vs 0x60 only (target has 0x18 more inline slots below the colour temp)
void PhSTreeObj::DebugDraw(int mode) {
    float zero = 0.0f;
    int i;
    for (i = m_first; i < m_count; i++) {
        PhSubSTreeObj* node = &m_nodes[i];
        if (node->m_mass > zero) {
            node->DebugDraw(mode);
        }
    }
    if (mode == 3 && m_pairs != 0) {
        for (i = 0; i < m_pairs->m_count; i++) {
            pddiColour colour(0xFFFF0000);
            PhCollEl* b = m_pairs->GetPair(i)->m_b;
            fn_8013E848(m_pairs->GetPair(i)->m_a->m_pos, b->m_pos, colour, colour);
        }
    }
    PhRgdBody::DebugDraw(mode);
}

// 0x8013B8E8
PhBasicObjState* PhSTreeObj::CreateState() {
    PhSTreeState* state = new PhSTreeState(m_class);
    SaveState(state);
    return state;
}

// 0x8013B950
PhSTreeState::PhSTreeState(short type) : PhRgdBodyState(type) {
    m_states = 0;
    m_count = 0;
}

// 0x8013B9A0
PhSTreeState::~PhSTreeState() {
    if (m_states != 0) {
        for (int i = 0; i < m_count; i++) {
            delete m_states[i];
        }
        delete m_states;
    }
}

// 0x8013BAA0
void ParallelAxis(PhSymMat* m, const rmt::Vector* r, float mass) {
    m->m_xx = rmt::Sqr(r->y) + rmt::Sqr(r->z);
    m->m_xy = -r->x * r->y;
    m->m_xz = -r->x * r->z;
    m->m_yy = rmt::Sqr(r->x) + rmt::Sqr(r->z);
    m->m_yz = -r->y * r->z;
    m->m_zz = rmt::Sqr(r->x) + rmt::Sqr(r->y);
    m->Scale(mass);
}

// 0x8013BB44
void PhSTreeObj::SetType(short type) {
    m_time = 0.0f;
    m_type = type;
}

// 0x8013BB54
// NONMATCHING: register allocation and stack layout
void PhSTreeObj::UpdatePose() {
    if (!m_updated) {
        float inv = 1.0f / m_scale;
        rmt::Vector p;
        p.x = m_position.x * inv;
        p.y = m_position.y * inv;
        p.z = m_position.z * inv;
        fn_801A2BE0(&m_transform);
        m_transform.IdentityProjection();
        rmt::Matrix m = m_transform;
        m.FillTranslate(p);
        m_pose->m_joints[0].m_world.Mult(m_pose->m_joints[0].m_local, m);
        if (m_first == 0) {
            m_nodes[0].m_position.x = m_position.x;
            m_nodes[0].m_position.y = m_position.y;
            m_nodes[0].m_position.z = m_position.z;
            m_nodes[0].m_matrix = m_transform;
        }
        bool moving = false;
        if (m_dt > 0.0f && (GetType() & 8)) {
            moving = true;
        }
        for (int i = 1; i < m_count; i++) {
            tPoseJoint* joint = &m_pose->m_joints[i];
            joint->m_world.Mult(joint->m_local, joint->m_parent->m_world);
            m_nodes[i].SetMatrix(&joint->m_world, m_scale, moving);
        }
        m_unk40 = false;
        m_updated = true;
        if (moving) {
            UpdateInertia();
        }
        for (int i = 1; i < m_count; i++) {
            m_nodes[i].GetScaledTransform(&m_pose->m_joints[i].m_world);
        }
        m_pose->m_dirty = true;
    }
}

