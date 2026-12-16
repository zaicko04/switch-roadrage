// UNIT-NOTE: the collision solver TU: .text 0x8012BA5C-0x8012C930, .data 0x8024BCC0-0x8024BD10,
// .sdata 0x802A4F18-0x802A4F3F, .sbss 0x802A9858-0x802A985F, .sdata2 0x802AB648-0x802AB65F
// (PhCollSolver plus the default PhBasicObj collision virtuals, slots 13-17). Built -O4,p with
// GC/1.2.5n, no fused multiply-add, no static constructors.

#define RMT_VECTOR_COPY_CTOR
#define RMT_VECTOR_ASSIGN
#include "game/PhCollSolver.h"
#include "game/PhCollData.h"
#include "game/PhContact.h"
#include "game/PhBasicObj.h"
#include "game/PhSymMat.h"
#include "game/iPhBasicObjParam.h"
#include "game/iPhEnv.h"

// @rename 0x8013BE24 __ct__8PhSymMatFv
// @rename 0x8013BE34 __dt__8PhSymMatFv
// @rename 0x8013E794 __ct__13AccessCounterFv
// @rename 0x8013E7AC __dt__13AccessCounterFv

// TODO(header): PhBasicObj inline accessors (game/PhBasicObj.h has none yet; called through a
// pointer, each adds the 8-byte frame slot the original has)
static inline short GetClass(PhBasicObj* obj) { return obj->m_class; }
static inline float GetInvMass(PhBasicObj* obj) { return obj->GetInvMass(); }
// end TODO(header)

int PhCollSolver::s_maxPasses = 3;
float PhCollSolver::s_unk4F1C = 2.0f;
float PhCollSolver::s_unk4F20 = 50.0f;
float PhCollSolver::s_unk4F24 = 1.0f;
float PhCollSolver::s_unk4F28 = 1.1f;
float PhCollSolver::s_unk4F2C = 0.1f;

// 0x8012BA5C
PhCollSolver::PhCollSolver() {
    m_list = 0;
    m_unk5C = 0;
}

// 0x8012BAA4
PhCollSolver::~PhCollSolver() {}

// 0x8012BB08
void PhCollSolver::Solve(iPhEnv* env, PhCollisionList* list) {
    VoidPListLock lock(list);
    char unused[0x1c]; // frame filler (the original reserves 0x1C bytes here; source unknown)
    if (list->GetCount() == 0) {
        return;
    }
    int pass;
    int i;
    m_env = env;
    m_list = list;
    m_firstPass = true;
    pass = 0;
    do {
        m_done = true;
        for (i = 0; i < m_list->GetCount(); i++) {
            PhContact** p = (PhContact**)&m_list->m_data[i];
            if ((*p)->m_active) {
                m_contact = *p;
                SolveContact();
            }
        }
        m_firstPass = false;
        pass++;
    } while (!m_done && pass < s_maxPasses);
}

// 0x8012BC18
// NONMATCHING: one register swap in the contact loop (99.3%)
void PhCollSolver::SolveContact() {
    if (!m_contact->m_valid) {
        return;
    }
    m_point0 = m_contact->GetPoint0();
    m_point1 = m_contact->GetPoint1();
    bool sameGroup = false;
    bool grouped = sameGroup;
    bool bodies = sameGroup;
    if (m_contact->m_obj0 && m_contact->m_obj1) {
        bodies = true;
    }
    if (bodies && m_contact->m_obj0->GetParent()) {
        grouped = true;
    }
    if (grouped) {
        PhBasicObj* group = m_contact->m_obj1->GetParent();
        if (m_contact->m_obj0->GetParent() == group) {
            sameGroup = true;
        }
    }
    m_sameGroup = sameGroup;
    m_vel0 = fn_8012C874(m_contact->m_obj0, &m_point0);
    m_vel1 = fn_8012C874(m_contact->m_obj1, &m_point1);
    m_relVel.x = m_vel0.x - m_vel1.x;
    m_relVel.y = m_vel0.y - m_vel1.y;
    m_relVel.z = m_vel0.z - m_vel1.z;
    m_normalVel = m_relVel.DotProduct(m_contact->m_normal);
    if (m_normalVel >= -0.000001f) {
        return;
    }

    fn_8012C030(m_contact->m_obj0, m_contact->m_obj1, &m_point0, &m_contact->m_mat1);
    fn_8012C030(m_contact->m_obj1, m_contact->m_obj0, &m_point1, &m_contact->m_mat2);
    m_unk54 = fn_8012C850();
    m_done = false;
    bool done1 = false;
    bool done0;
    do {
        rmt::Vector impulse;
        fn_8012C108(&impulse, &m_contact->m_depth);
        done0 = fn_8012BF64(m_contact->m_obj0, m_contact->m_obj1, &m_point0, &m_contact->m_mat1,
                            &impulse);
        if (done0) {
            impulse.x *= -1.0f;
            impulse.y *= -1.0f;
            impulse.z *= -1.0f;
            done1 = fn_8012BF64(m_contact->m_obj1, m_contact->m_obj0, &m_point1,
                                &m_contact->m_mat2, &impulse);
        }
    } while (!done0 || !done1);
    fn_8012C0D0(m_contact->m_obj0, m_unk5A);
    fn_8012C0D0(m_contact->m_obj1, m_unk5A);
}

// 0x8012BF64
bool PhCollSolver::fn_8012BF64(PhBasicObj* a, PhBasicObj* b, rmt::Vector* point, PhSymMat* mat,
                               rmt::Vector* impulse) {
    bool done = true;
    short type = GetClass(a);
    if (type == 0x208 || (type & 0x10)) {
        if (!a->fn_8012C028(point, impulse, mat, b)) {
            a->fn_8012C004(point, mat, b);
            done = false;
        }
    }
    return done;
}

// 0x8012C004
void PhBasicObj::fn_8012C004(rmt::Vector* point, PhSymMat* mat, PhBasicObj* other) {
    mat->Zero();
}

// 0x8012C028
bool PhBasicObj::fn_8012C028(rmt::Vector* point, rmt::Vector* impulse, PhSymMat* mat,
                             PhBasicObj* other) {
    return true;
}

// 0x8012C030
void PhCollSolver::fn_8012C030(PhBasicObj* a, PhBasicObj* b, rmt::Vector* point, PhSymMat* mat) {
    a->fn_8012C0C4(point, &m_contact->m_normal, b);
    a->fn_8012C004(point, mat, b);
}

// 0x8012C0C4
void PhBasicObj::fn_8012C0C4(rmt::Vector* point, rmt::Vector* normal, PhBasicObj* other) {
    m_marked = true;
}

// 0x8012C0D0
void PhCollSolver::fn_8012C0D0(PhBasicObj* body, unsigned char flag) {
    body->fn_8012C104(flag);
}

// 0x8012C104
void PhBasicObj::fn_8012C104(unsigned char flag) {}

// 0x8012C108
// NONMATCHING: register allocation and frame layout of the friction solve (85.8%)
void PhCollSolver::fn_8012C108(rmt::Vector* impulse, float* depth) {
    fn_8012C900();
    if (0.0f == m_contact->m_mat0.m_xx) {
        m_contact->m_valid = false;
        return;
    }
    float e = fn_8012C618(*depth, m_normalVel) - 1.0f;
    float friction = fn_8012C76C();
    float f31 = fn_8012C7AC();
    rmt::Vector n = m_contact->m_normal;
    PhSymMat inv;
    inv.Invert(m_contact->m_mat0);
    rmt::Vector kn;
    m_contact->m_mat0.Transform(&n, &kn);
    float j = -m_normalVel / (n.x * kn.x + n.y * kn.y + n.z * kn.z);
    float jx = n.x * j;
    float jy = n.y * j;
    float jz = n.z * j;
    if (m_unk5C || m_contact->m_unk24) {
        if (0.0f == friction) {
            impulse->x = jx;
            impulse->y = jy;
            impulse->z = jz;
            return;
        }
        rmt::Vector rv;
        inv.Transform(&m_relVel, &rv);
        impulse->x = rv.x + jx;
        impulse->y = rv.y + jy;
        impulse->z = rv.z + jz;
        impulse->x *= -1.0f;
        impulse->y *= -1.0f;
        impulse->z *= -1.0f;
        float s = 1.0f + e;
        impulse->x += jx * s;
        impulse->y += jy * s;
        impulse->z += jz * s;
        return;
    }
    rmt::Vector rv;
    inv.Transform(&m_relVel, &rv);
    impulse->x = rv.x + jx;
    impulse->y = rv.y + jy;
    impulse->z = rv.z + jz;
    float k = 1.0f + f31;
    float s = 1.0f + e;
    float rx = jx * s;
    float ry = jy * s;
    float rz = jz * s;
    impulse->x *= -k;
    impulse->y *= -k;
    impulse->z *= -k;
    impulse->x += rx;
    impulse->y += ry;
    impulse->z += rz;
    float d = -(n.x * impulse->x + n.y * impulse->y + n.z * impulse->z);
    rmt::Vector t;
    t.x = impulse->x + n.x * d;
    t.y = impulse->y + n.y * d;
    t.z = impulse->z + n.z * d;
    float dn = friction * (n.x * impulse->x + n.y * impulse->y + n.z * impulse->z);
    if (t.x * t.x + t.y * t.y + t.z * t.z > dn * dn) {
        float d2 = n.x * rv.x + n.y * rv.y + n.z * rv.z;
        t.x = rv.x + n.x * d2;
        t.y = rv.y + n.y * d2;
        t.z = rv.z + n.z * d2;
        float len = sqrtf(t.x * t.x + t.y * t.y + t.z * t.z);
        t.x = rv.x + jx;
        t.y = rv.y + jy;
        t.z = rv.z + jz;
        k = (friction * s * (n.x * jx + n.y * jy + n.z * jz)) /
            (len + friction * (n.x * t.x + n.y * t.y + n.z * t.z));
    }
    rv.x += jx;
    rv.y += jy;
    rv.z += jz;
    *impulse = rv;
    impulse->x *= -k;
    impulse->y *= -k;
    impulse->z *= -k;
    impulse->x += rx;
    impulse->y += ry;
    impulse->z += rz;
}

// 0x8012C618
// NONMATCHING: 99.5%: d = m_unk54 - depth lands in f1 (target f3) and the frame is 0x38 smaller (the |normalVel| temp sits at 0x7C in the target)
float PhCollSolver::fn_8012C618(float depth, float normalVel) {
    static bool s_unk = true;
    if (m_env && depth < m_unk54) {
        float nv2 = normalVel * normalVel;
        if (nv2 <= 2.0f * s_unk4F1C * m_unk54 * m_env->GetGravity()) {
        m_unk5A = s_unk;
        float d = m_unk54 - depth;
        float scale;
        if (d > m_unk54) {
            scale = s_unk4F28;
        } else {
            scale = s_unk4F2C + d * (s_unk4F28 - s_unk4F2C) / m_unk54;
        }
        float r = rmt::Sqrt(2.0f * m_unk54 * m_env->GetGravity());
        r *= scale;
        return rmt::Max(s_unk4F24, rmt::Min(s_unk4F20, r / rmt::Abs(normalVel)));
        }
    }
    m_unk5A = 1;
    return rmt::Min(m_contact->m_obj0->m_param->m_unkC, m_contact->m_obj1->m_param->m_unkC);
}

// 0x8012C76C
float PhCollSolver::fn_8012C76C() {
    if (m_sameGroup) {
        return 0.0f;
    }
    return (m_contact->m_obj0->m_param->GetFriction() + m_contact->m_obj1->m_param->GetFriction()) / 2.0f;
}

// 0x8012C7AC
float PhCollSolver::fn_8012C7AC() {
    if (m_sameGroup) {
        return 0.0f;
    }
    float v1 = GetInvMass(m_contact->m_obj1);
    float v0 = GetInvMass(m_contact->m_obj0);
    if (v0 < v1) {
        return m_contact->m_obj1->m_param->m_unk10;
    }
    return m_contact->m_obj0->m_param->m_unk10;
}

// 0x8012C850
float PhCollSolver::fn_8012C850() {
    return m_contact->m_obj0->m_param->GetMargin() + m_contact->m_obj1->m_param->GetMargin();
}

// 0x8012C874
rmt::Vector PhCollSolver::fn_8012C874(PhBasicObj* body, rmt::Vector* point) {
    rmt::Vector v;
    if (body) {
        body->fn_8012C8EC(point, &v);
    } else {
        v.x = 0.0f;
        v.y = 0.0f;
        v.z = 0.0f;
    }
    return v;
}

// 0x8012C8EC
void PhBasicObj::fn_8012C8EC(rmt::Vector* point, rmt::Vector* out) {
    out->x = 0.0f;
    out->y = 0.0f;
    out->z = 0.0f;
}

// 0x8012C900
void PhCollSolver::fn_8012C900() {
    m_contact->m_mat0.Add(m_contact->m_mat1, m_contact->m_mat2);
}
