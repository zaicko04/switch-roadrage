// UNIT-NOTE: one TU, .text 0x80136414-0x80139624 (the three weak inline virtuals GetType,
// GetTransform, CanCollide are emitted at the TU end).
// .data 0x8024CE70-0x8024CFF4 (RTTI names, base lists, vtables of PhSubSTreeState,
// PhSubSTreeObjList, PhSubSTreeObj), .sdata 0x802A52C0-0x802A533F (class statics + RTTI),
// .sbss 0x802A9898-0x802A98BF (guarded function-local statics), .sdata2 0x802AB708-0x802AB75F.
// Built with GC/1.2.5n (physics library). No static constructors.
#define RMT_VECTOR_ASSIGN
#include "game/PhSubSTreeObj.h"
#include "game/PhSTreeObj.h"
#include "game/PhBBox.h"


// PhBasicObj ctor/dtor are unnamed in symbols.txt
// @rename 0x80132E98 __ct__10PhBasicObjFv
// @rename 0x80133070 __dt__10PhBasicObjFv
// @rename 0x8013F8F4 Remove__9VoidPListFPv
// @rename 0x8013FB14 Set__9VoidPListFiPv
// @rename 0x8013FB24 Compact__9VoidPListFv
// @rename 0x8013BF48 Scale__8PhSymMatFf
// @rename 0x8013C35C Transform__8PhSymMatCFPCQ23rmt6VectorPQ23rmt6Vector
// @rename 0x8013C3F0 Invert__8PhSymMatFRC8PhSymMat
// @rename 0x8013C63C Zero__8PhSymMatFv

// TODO(header): radmath out-of-line (game/pddiObject.cpp)
// @rename 0x801A1FE4 IdentityTranslation__Q23rmt6MatrixFv
// @rename 0x801A24CC FillTranslate__Q23rmt6MatrixFRCQ23rmt6Vector
// @rename 0x801A2700 Transpose__Q23rmt6MatrixFv
// @rename 0x801A2D70 Rotate__Q23rmt6MatrixCFRCQ23rmt6VectorPQ23rmt6Vector
// @rename 0x801A3D30 Mult__Q23rmt6MatrixFRCQ23rmt6MatrixRCQ23rmt6Matrix
// @rename 0x801A3E64 CrossProduct__Q23rmt6VectorFRCQ23rmt6VectorRCQ23rmt6Vector
// @rename 0x801A3EA0 Normalize__Q23rmt6VectorFv
void fn_801222D0(const rmt::Matrix* a, float s, rmt::Matrix* out); // game/unk_80122020.cpp
// end TODO(header)

// TODO(header): a PhSubSTreeObjList accessor returning the value
static inline PhSubSTreeObj* GetChild(PhSubSTreeObjList* l, int i) { return (PhSubSTreeObj*)l->m_data[i]; }
// end TODO(header)

// TODO(header): PhCollEl child-count accessor (named-result inline, costs the frame slot)
static inline int NumChildren(PhCollEl* e) {
    int n = e->GetChildren()->GetNum();
    return n;
}
// Named-result inline (costs a 4-byte frame slot, as in the target's AddCollEl)
static inline PhSubSTreeObj* ParentOf(PhSubSTreeObj* o) {
    PhSubSTreeObj* parent = o->GetParentSub();
    return parent;
}
// end TODO(header)

extern "C" float lbl_802A9880; // PhBasicObj: minimum speed

// MSL math.h's inline sqrtf
inline float PhSqrt(float x) {
    static const double _half = .5;
    static const double _three = 3.0;
    volatile float y;
    if (x > 0.0f) {
        double guess = __frsqrte((double)x);
        guess = _half * guess * (_three - guess * guess * x);
        guess = _half * guess * (_three - guess * guess * x);
        guess = _half * guess * (_three - guess * guess * x);
        y = (float)(x * guess);
        return y;
    }
    return x;
}

static inline float PhMax(float a, float b) { return a < b ? b : a; }
static inline float PhMax2(float a, float b) {
    if (a < b) {
        a = b;
    }
    return a;
}

static inline void PhMaxRef(float& a, float b) { a = PhMax2(a, b); }

static inline float NormalizeLength(rmt::Vector& v) {
    float len = v.MagnitudeSqr();
    if (len > 1e-7f) {
        len = rmt::Sqrt(len);
        float inv = 1.0f / len;
        v.x *= inv;
        v.y *= inv;
        v.z *= inv;
    } else {
        len = v.x = v.y = v.z = 0.0f;
    }
    return len;
}

float PhSubSTreeObj::s_unkC0 = 10000.0f;
float PhSubSTreeObj::s_unkC4 = 0.5f;
float PhSubSTreeObj::s_unkC8 = 5.0f;
float PhSubSTreeObj::s_unkCC = 0.5f;
float PhSubSTreeObj::s_unkD0 = 0.5f;
float PhSubSTreeObj::s_unkD4 = 0.999f;
float PhSubSTreeObj::s_unkD8 = 0.99f;
float PhSubSTreeObj::s_unkDC = 0.9f;
float PhSubSTreeObj::s_unkE0 = 1.0f;
float PhSubSTreeObj::s_unkE4 = 0.4f;
float PhSubSTreeObj::s_unkE8 = 0.99f;
bool PhSubSTreeObj::s_unkEC = true;
float PhSubSTreeObj::s_unkF0 = 1.5f;

inline short PhSubSTreeObj::GetType() { return m_tree->GetType(); }
inline bool PhSubSTreeObj::CanCollide(PhBasicObj* other) { return m_tree->CanCollide(other); }

// 0x80136414
PhSubSTreeObj::PhSubSTreeObj()
    : m_index(0), m_parentIndex(0), m_parent(0), m_tree(0), m_children(0), m_hasColl(true),
      m_centerDist(1.0f), m_unkAC(0.0f), m_unkB0(0.0f), m_unkB4(0.0f), m_dof(0), m_unk120(0.0f),
      m_invInertia(0.0f), m_unk12C(0.0f) {
    m_class = 0x208;
    m_matrix.Identity();
    Reset();
}

// 0x801364C8
PhSubSTreeObj::~PhSubSTreeObj() {
    if (m_dof) {
        delete m_dof;
    }
    if (m_children) {
        m_children->Clear();
        delete m_children;
    }
}

// 0x8013658C
PhSubSTreeObjList::~PhSubSTreeObjList() {}

// 0x801365F0
void PhSubSTreeObj::Reset() {
    if (m_dof) {
        m_dof->Reset();
    }
    m_angVel.x = 0.0f;
    m_angVel.y = 0.0f;
    m_angVel.z = 0.0f;
    m_vel.x = 0.0f;
    m_vel.y = 0.0f;
    m_vel.z = 0.0f;
    m_accel.x = 0.0f;
    m_accel.y = 0.0f;
    m_accel.z = 0.0f;
    m_unk120 = 0.0f;
    if (m_dof) {
        m_dof->Reset();
    }
}

// 0x8013667C
void PhSubSTreeObj::SetDOF(PhDOFData* dof) {
    m_dof = dof;
}

// 0x80136684
void PhSubSTreeObj::SetUnkAC(float v) {
    m_unkAC = v;
}

// 0x8013668C
float PhSubSTreeObj::GetInvMass() {
    return m_tree->GetInvMass();
}

// 0x801366BC
float PhSubSTreeObj::GetMass() {
    return m_tree->GetMass();
}

// 0x801366EC
void PhSubSTreeObj::SetParent(PhSubSTreeObj* parent) {
    if (m_parent) {
        if (m_collEl) {
            PhSubSTreeObj* p = m_parent;
            while (p && !p->m_collEl && p->m_index != p->m_parentIndex) {
                p = m_tree->GetNode(p->m_parentIndex);
            }
            if (p && p->m_collEl) {
                p->m_collEl->RemoveChild(m_collEl);
            }
        }
        m_parent->m_children->Remove(this);
    }
    if (parent) {
        if (m_collEl && parent->m_collEl) {
            parent->m_collEl->AddChild(m_collEl);
        }
        if (!parent->m_children) {
            parent->m_children = new PhSubSTreeObjList;
        }
        parent->m_children->Add(this);
    }
    m_parent = parent;
    m_unkB4 = 1.0f;
    m_unkB0 = 2.0f * m_centerDist;
    PhSubSTreeObj* obj = this;
    while (obj->m_parent) {
        PhMaxRef(obj->m_parent->m_unkB0, obj->m_unkB0 + 2.0f * obj->m_parent->m_centerDist);
        obj = obj->m_parent;
        if (obj->m_unkAC > 0.0f) {
            m_unkB4 += 1.0f;
        }
    }
    m_unkB4 = 1.0f / m_unkB4;
    m_unkB4 = PhMax(s_unkE4, m_unkB4);
}

// 0x801368AC
void PhSubSTreeObj::ComputeInvInertia() {
    m_invInertia = m_mass * m_tree->GetDynParam()->GetDensity();
    m_invInertia = 1.0f / (m_invInertia * (m_centerDist * m_centerDist));
}

// 0x801368E4
void PhSubSTreeObj::UpdateDOF(float damping, float scale) {
    if (m_dof) {
        m_dof->Update(damping, scale);
    }
}

// 0x8013691C
void PhSubSTreeObj::fn_8013691C() {
    if (m_children) {
        rmt::Vector b;
        rmt::Vector a(0.0f, 0.0f, 0.0f);
        if (m_unk120 != 0.0f) {
            m_dof->GetImpulse((PhVector*)&b);
            m_dof->ApplyImpulse();
            m_unk120 = 0.0f;
            m_angVel.x = m_angVel.x + b.x;
            m_angVel.y = m_angVel.y + b.y;
            m_angVel.z = m_angVel.z + b.z;
        } else {
            b.x = 0.0f;
            b.y = 0.0f;
            b.z = 0.0f;
            if (m_dof) {
                m_dof->ClearImpulse();
            }
        }
        for (int i = 0; i < m_children->GetNum(); i++) {
            m_children->Get(i)->fn_80136A74(a, b);
        }
    }
}

// 0x80136A74
void PhSubSTreeObj::fn_80136A74(rmt::Vector a, rmt::Vector b) {
    if (m_hasColl) {
        rmt::Vector t;
        rmt::Vector d;
        rmt::Vector imp;
        rmt::Vector pivot;
        pivot = m_parent ? m_parent->m_position : *m_tree->GetCentre();
        d.x = m_position.x - pivot.x;
        d.y = m_position.y - pivot.y;
        d.z = m_position.z - pivot.z;
        t.CrossProduct(b, d);
        a.x = a.x + t.x;
        a.y = a.y + t.y;
        a.z = a.z + t.z;
        m_vel.x = m_vel.x + a.x;
        m_vel.y = m_vel.y + a.y;
        m_vel.z = m_vel.z + a.z;
        if (m_unk120 != 0.0f) {
            m_dof->GetImpulse((PhVector*)&imp);
            m_dof->ApplyImpulse();
            b.x = b.x + imp.x;
            b.y = b.y + imp.y;
            b.z = b.z + imp.z;
            m_unk120 = 0.0f;
        }
        m_angVel.x = m_angVel.x + b.x;
        m_angVel.y = m_angVel.y + b.y;
        m_angVel.z = m_angVel.z + b.z;
        if (m_children) {
            for (int i = 0; i < m_children->GetNum(); i++) {
                m_children->Get(i)->fn_80136A74(a, b);
            }
        }
    }
}

// 0x80136CA4
void PhSubSTreeObj::fn_80136CA4(rmt::Vector a, rmt::Vector b, bool flag) {
    if (m_hasColl) {
        rmt::Vector t;
        rmt::Vector d;
        rmt::Vector pivot;
        rmt::Vector imp;
        rmt::Vector imp2;
        pivot = m_parent ? m_parent->m_position : *m_tree->GetCentre();
        d.x = m_position.x - pivot.x;
        d.y = m_position.y - pivot.y;
        d.z = m_position.z - pivot.z;
        t.CrossProduct(b, d);
        a.x = a.x + t.x;
        a.y = a.y + t.y;
        a.z = a.z + t.z;
        m_vel.x = m_vel.x + a.x;
        m_vel.y = m_vel.y + a.y;
        m_vel.z = m_vel.z + a.z;
        if (flag == true) {
            flag = IsAncestorOf(m_tree->GetGrabbed());
        }
        if (m_unkAC > 0.0f && !flag) {
            t.CrossProduct(b, m_center);
            t.x = t.x + a.x;
            t.y = t.y + a.y;
            t.z = t.z + a.z;
            t.Scale(m_unkAC * m_unkB4);
            float lim = s_unkE0 * m_tree->GetGravityStep();
            if (t.MagnitudeSqr() > lim * lim) {
                if (fn_8013703C(&t, &imp)) {
                    b.x = b.x + imp.x;
                    b.y = b.y + imp.y;
                    b.z = b.z + imp.z;
                    m_dof->AddImpulse((PhVector*)&imp);
                }
            }
        }
        if (m_unk120 != 0.0f) {
            m_dof->GetImpulse((PhVector*)&imp2);
            m_dof->ApplyImpulse();
            b.x = b.x + imp2.x;
            b.y = b.y + imp2.y;
            b.z = b.z + imp2.z;
            m_unk120 = 0.0f;
        }
        m_angVel.x = m_angVel.x + b.x;
        m_angVel.y = m_angVel.y + b.y;
        m_angVel.z = m_angVel.z + b.z;
        if (m_children) {
            for (int i = 0; i < m_children->GetNum(); i++) {
                m_children->Get(i)->fn_80136CA4(a, b, flag);
            }
        }
    }
}

// 0x8013703C
bool PhSubSTreeObj::fn_8013703C(rmt::Vector* v, rmt::Vector* out) {
    rmt::Vector c;
    rmt::Vector rel;
    bool result;
    if (s_unkEC) {
        rel.Sub(m_angVel, m_parent->m_angVel);
        c.CrossProduct(rel, m_center);
        float dot = v->DotProduct(c);
        if (dot < 0.0f) {
            dot /= v->MagnitudeSqr();
            if (dot <= -s_unkF0) {
                return false;
            }
            v->Scale(s_unkF0 + dot);
        }
    }
    result = false;
    m_dof->GetAxis((PhVector*)out, (PhVector*)v, this);
    c.CrossProduct(*out, m_center);
    rel = *v;
    float len = NormalizeLength(rel);
    float k = -c.DotProduct(rel) / m_centerDist;
    k *= len;
    if (PhAbs(k) > lbl_802A9880) {
        out->Scale(k / m_centerDist);
        float scale = m_dof->GetImpulseScale(m_tree->GetDt(), (PhVector*)out);
        if (scale > 0.0f) {
            result = true;
            out->Scale(scale);
        }
    }
    return result;
}

// 0x80137308
void PhSubSTreeObj::fn_8012C8EC(rmt::Vector* point, rmt::Vector* out) {
    if (m_tree->GetType() == 0x1C) {
        m_tree->fn_8012C8EC(point, out);
        return;
    }
    if (m_unk124) {
        if (m_parent) {
            m_parent->fn_8012C8EC(point, out);
        } else {
            m_tree->fn_8012C8EC(point, out);
        }
        return;
    }
    rmt::Vector d;
    d.x = point->x - m_position.x;
    d.y = point->y - m_position.y;
    d.z = point->z - m_position.z;
    if (m_mass > 0.0f &&
        d.DotProduct(m_center) > 1e-5f * m_centerDist) {
        *out = m_vel;
        if (0.0f != m_angVel.x || 0.0f != m_angVel.z || 0.0f != m_angVel.y) {
            rmt::Vector w;
            w.CrossProduct(m_angVel, d);
            out->x = out->x + w.x;
            out->y = out->y + w.y;
            out->z = out->z + w.z;
        }
        return;
    }
    if (m_parent) {
        m_parent->fn_8012C8EC(point, out);
    } else {
        m_tree->fn_8012C8EC(point, out);
    }
}

// 0x80137520
// NONMATCHING: frame matches; f29-f31 allocation differs (target gives total f31, the hoisted 1.0f/1e-6f f30/f29)
void PhSubSTreeObj::fn_8012C004(rmt::Vector* point, PhSymMat* mat, PhBasicObj* other) {
    m_tree->Grab(this, other);
    static bool s_useTree = true;
    if (s_useTree) {
        mat->Zero();
        fn_80137774(point, mat);
        if (mat->m_xx * mat->m_yy * mat->m_zz != 0.0f) {
            mat->Invert(*mat);
        }
    } else {
        PhSubSTreeObj* obj = this;
        float total = 0.0f;
        float weight = 1.0f;
        if (!m_tree->GetCommon()) {
            while (obj->m_parent && weight > 1e-6f) {
                float mass = obj->GetJointMass();
                float k = obj->m_unk120;
                obj = obj->m_parent;
                float m = weight * (k * mass);
                total += m;
                weight *= 1.0f - k;
            }
            if (weight > 1e-6f) {
                total += weight * m_tree->GetMass();
                m_tree->fn_80135A44(point, mat);
                mat->Scale(weight);
                float inv = 1.0f / total;
                mat->m_xx += inv;
                mat->m_yy += inv;
                mat->m_zz += inv;
            } else {
                mat->m_zz = mat->m_yy = mat->m_xx = 1.0f / total;
                mat->m_xy = mat->m_xz = mat->m_yz = 0.0f;
            }
        } else {
            while (obj->m_parent && weight > 1e-6f) {
                float mass = obj->GetJointMass();
                float k = obj->m_unk120;
                obj = obj->m_parent;
                float m = weight * (k * mass);
                total += m;
                weight *= 1.0f - k;
            }
            mat->m_zz = mat->m_yy = mat->m_xx = 1.0f / total;
            mat->m_xy = mat->m_xz = mat->m_yz = 0.0f;
        }
    }
    m_tree->Release(this);
}

// 0x80137774
void PhSubSTreeObj::fn_80137774(rmt::Vector* point, PhSymMat* mat) {
    if (this != m_tree->GetCommon()) {
        if (m_parent) {
            m_parent->fn_80137774(point, mat);
        } else {
            m_tree->fn_8012C004(point, mat, 0);
            mat->Invert(*mat);
        }
        if (m_unk120 > 1e-5f) {
            mat->Scale(1.0f - m_unk120);
            float k = m_unk120 * GetJointMass();
            mat->m_xx += k;
            mat->m_yy += k;
            mat->m_zz += k;
        }
    }
}

// 0x801378EC
void PhSubSTreeObj::fn_8012C0C4(rmt::Vector* point, rmt::Vector* normal, PhBasicObj* other) {
    m_tree->Grab(this, other);
    if (!m_tree->GetCommon()) {
        m_tree->fn_8012C0C4(point, normal, other);
    }
    for (PhSubSTreeObj* obj = this; obj; obj = obj->m_parent) {
        obj->fn_801379A4(point, normal);
    }
    m_tree->Release(this);
}

static inline float PhSqr(float x) { return x * x; }

// 0x801379A4
void PhSubSTreeObj::fn_801379A4(rmt::Vector* point, rmt::Vector* normal) {
    rmt::Vector d;
    m_unk120 = 0.0f;
    m_unk130 = false;
    if (this != m_tree->GetCommon() && m_unkAC > 0.0f && m_mass > 0.0f) {
        d.Sub(*point, m_position);
        if (!m_tree->Grab(this, 0) ||
            (d.DotProduct(m_center) > s_unkD0 * PhSqr(m_centerDist) &&
             d.MagnitudeSqr() > PhSqr(s_unkCC * m_centerDist))) {
            d.Normalize();
            if (m_parent && m_parent == m_tree->GetCommon()) {
                m_unk120 = 1.0f;
            } else if (PhAbs(d.DotProduct(*normal)) >= s_unkD4) {
                m_unk120 = 0.0f;
            } else {
                m_unk120 = m_unkAC;
            }
        }
    }
    m_unk131 = m_unk120 == 0.0f;
}

// 0x80137B70
void PhSubSTreeObj::fn_8012C104(unsigned char flag) {
    m_tree->Grab(this, 0);
    m_tree->fn_8012C104(flag);
    m_tree->Release(this);
}

// 0x80137BD8
bool PhSubSTreeObj::fn_8012C028(rmt::Vector* point, rmt::Vector* impulse, PhSymMat* mat,
                                PhBasicObj* other) {
    m_tree->Grab(this, other);
    rmt::Vector imp = *impulse;
    bool result = fn_80137C68(point, &imp, mat, other);
    m_tree->Release(this);
    return result;
}

// 0x80137C68
bool PhSubSTreeObj::fn_80137C68(rmt::Vector* point, rmt::Vector* impulse, PhSymMat* mat,
                                PhBasicObj* other) {
    if (this == m_tree->GetCommon()) {
        return true;
    }
    if (m_unk120 > 0.0f && !m_unk131) {
        rmt::Vector v;
        rmt::Vector d;
        rmt::Vector dir;
        rmt::Vector w;
        rmt::Vector e;
        d.x = point->x - m_position.x;
        d.y = point->y - m_position.y;
        d.z = point->z - m_position.z;
        mat->Transform(impulse, &w);
        w.Scale(m_unk120);
        m_dof->ProjectVelocity((PhVector*)&d, (PhVector*)&d);
        m_dof->ProjectVelocity((PhVector*)&w, (PhVector*)&w);
        dir = d;
        float dlen = NormalizeLength(dir);
        float wlen = NormalizeLength(w);
        rmt::Vector c;
        if (!fn_80138238(dir.DotProduct(w))) {
            return false;
        }
        dlen = PhMax(m_unkB0, dlen);
        float dt = m_tree->GetDt();
        float lim = s_unkC4 * dlen / dt;
        if (wlen > lim) {
            m_unk120 = 0.99f * m_unk120 * lim / wlen;
            m_unk130 = true;
            return false;
        }
        if (wlen > lbl_802A9880) {
            m_dof->ScaleVelocity(m_unk120, (PhVector*)impulse, (PhVector*)&v);
            c.CrossProduct(d, v);
            c.Scale(m_invInertia);
            e.CrossProduct(c, d);
            float s = wlen / e.DotProduct(w);
            if (s <= 1e-6f || s > s_unkC8) {
                m_unk120 = 0.0f;
                return false;
            }
            if (s > s_unkC8) {
                m_unk120 = 0.0f;
                m_unk130 = true;
                return false;
            }
            float elen = s * s * e.MagnitudeSqr();
            if (elen > PhSqr(lim)) {
                float q = PhSqrt(lim * lim / elen);
                m_unk120 = 0.99f * m_unk120 * q;
                m_unk130 = true;
                return false;
            }
            c.x *= s;
            c.y *= s;
            c.z *= s;
            float scale = m_dof->GetImpulseScale(m_tree->GetDt(), (PhVector*)&c);
            if (scale < s_unkE8) {
                m_unk120 *= scale;
                return false;
            }
            float k = 1.0f - m_unk120;
            impulse->x *= k;
            impulse->y *= k;
            impulse->z *= k;
            m_dof->SetImpulse((PhVector*)&c);
        } else {
            m_unk120 = 0.0f;
            return false;
        }
        m_unk131 = true;
    } else if (m_unk120 > 0.0f) {
        float k = 1.0f - m_unk120;
        impulse->x *= k;
        impulse->y *= k;
        impulse->z *= k;
    }
    if (impulse->MagnitudeSqr() > 1e-5f) {
        if (m_parent) {
            return m_parent->fn_80137C68(point, impulse, mat, other);
        }
        return m_tree->fn_8012C028(point, impulse, mat, other);
    }
    if (m_parent) {
        m_parent->fn_80138310();
    } else {
        m_tree->ClearImpulse();
    }
    return true;
}

// 0x80138238
bool PhSubSTreeObj::fn_80138238(float dot) {
    bool result = true;
    if (-dot > s_unkD4) {
        m_unk120 = 0.0f;
        result = false;
    } else if (dot > s_unkDC) {
        if (m_dof) {
            m_dof->ClearVelocity();
        }
        if (dot > s_unkD8) {
            m_unk120 = 0.0f;
            result = false;
        } else if (m_unk120 == m_unkAC) {
            result = false;
            m_unk120 = m_unkAC * PhSqr((s_unkD8 - dot) / (s_unkD8 - s_unkDC));
        }
    }
    return result;
}

// 0x80138310
void PhSubSTreeObj::fn_80138310() {
    m_unk120 = 0.0f;
    if (m_parent) {
        m_parent->fn_80138310();
    } else {
        m_tree->ClearImpulse();
    }
}

// 0x80138388
float PhSubSTreeObj::fn_80132E8C() {
    float e = 0.0f;
    for (PhSubSTreeObj* obj = this; obj; obj = obj->GetParentSub()) {
        e += m_mass * (m_vel.x * m_vel.x + m_vel.y * m_vel.y + m_vel.z * m_vel.z);
    }
    e *= m_tree->GetDynParam()->GetDensity();
    e += m_tree->fn_80132E8C();
    return e;
}

// 0x80138418
float PhSubSTreeObj::GetJointMass() {
    return m_mass * m_tree->GetDynParam()->GetDensity();
}

// TODO(header): rmt::Vector -- radmath's ScaleAdd (out = a + b * s) is not in vector.hpp yet
static inline void ScaleVec(rmt::Vector& out, const rmt::Vector& v, float s) {
    out.x = v.x * s;
    out.y = v.y * s;
    out.z = v.z * s;
}
static inline void ScaleAdd(rmt::Vector& out, const rmt::Vector& a, const rmt::Vector& b, float s) {
    out.x = a.x + b.x * s;
    out.y = a.y + b.y * s;
    out.z = a.z + b.z * s;
}

// 0x80138430
void PhSubSTreeObj::DebugDraw(int mode) {
    if (mode == 2) {
        rmt::Vector ext;
        rmt::Vector p;
        rmt::Vector tip;
        tip.x = m_position.x + m_center.x;
        tip.y = m_position.y + m_center.y;
        tip.z = m_position.z + m_center.z;
        ScaleVec(ext, *m_collEl->GetExtents(), 0.05f);
        static float s_rowHeight = 0.3f;
        static float s_barHeight = 0.15f;
        int depth = 0;
        for (PhSubSTreeObj* j = m_parent; j; j = j->GetParentSub()) {
            depth++;
        }
        rmt::Vector u(0.0f, 0.0f, 0.0f);
        rmt::Vector v(0.0f, 0.0f, 0.0f);
        pddiColour c74(0xFF00C832);
        pddiColour c70(0xFF004B7D);
        pddiColour c6C(0xFF00197D);
        pddiColour c68(0xFFC80064);
        pddiColour c64(0xFF00197D);
        pddiColour c60(0xFF969696);
        pddiColour c5C(0xFFFAF050);
        pddiColour c58(0xFF64FF96);
        if (m_unkAC > 0.0f) {
            fn_8013EA64(m_position, ext, c74);
            fn_8013EC40(tip, ext.x, c70);
            if (m_dof->m_numDOF == 1) {
                m_dof->GetAxis((PhVector*)&p, (PhVector*)&p, this);
                float k = 100.0f * ext.x;
                p.x = m_position.x + p.x * k;
                p.y = m_position.y + p.y * k;
                p.z = m_position.z + p.z * k;
                fn_8013E848(m_position, p, c5C, c5C);
            }
            static float s_posScale = 0.1f;
            static float s_velScale = 6.0f;
            m_tree->GetPosition(&tip);
            tip.y += m_tree->GetCollEl()->m_extents.y +
                     s_rowHeight * (float)(m_tree->GetCount() - m_index);
            p = tip;
            p.x += s_barHeight * (float)depth;
            u.x = 2.0f * s_barHeight;
            v.y = 2.0f * s_barHeight;
            fn_8013EA0C(p, u, v, c6C);
            tip.x += 12.0f * s_barHeight;
            p = tip;
            u.x = s_posScale * m_dof->GetVelMagnitude(); // slot 0x5C
            v.y = s_barHeight;
            fn_8013EA0C(tip, u, v, c68);
            tip.y += s_barHeight;
            u.x = s_velScale * m_dof->GetPosMagnitude(); // slot 0x58
            fn_8013EA0C(tip, u, v, c64);
        } else {
            fn_8013EA64(m_position, ext, c60);
            fn_8013EC40(tip, ext.x, c60);
            m_tree->GetPosition(&tip);
            tip.y += m_tree->GetCollEl()->m_extents.y +
                     s_rowHeight * (float)(m_tree->GetCount() - m_index);
            p = tip;
            p.x += s_barHeight * (float)depth;
            u.x = 2.0f * s_barHeight;
            v.y = 2.0f * s_barHeight;
            fn_8013EA0C(p, u, v, c60);
        }
        if (m_children) {
            for (int i = 0; i < m_children->GetNum(); i++) {
                fn_8013E848(m_position, GetChild(m_children, i)->m_position, c58, c58);
            }
        } else {
            ScaleAdd(p, m_position, m_center, 2.0f);
            fn_8013E848(m_position, p, c58, c58);
        }
    }
}

// 0x80138984
void PhSubSTreeObj::RestoreState(PhBasicObjState* state) {
    PhSubSTreeState* s = (PhSubSTreeState*)state;
    if (m_dof) {
        m_dof->Reset();
    }
    m_unk120 = 0.0f;
}

// 0x801389D0
void PhSubSTreeObj::SaveState(PhBasicObjState* state) {}

// 0x801389D4
PhBasicObjState* PhSubSTreeObj::CreateState() {
    PhSubSTreeState* state = new PhSubSTreeState(this);
    SaveState(state);
    return state;
}

// 0x80138A50
bool PhSubSTreeObj::IsAncestorOf(PhSubSTreeObj* obj) {
    do {
        if (obj == this) {
            return true;
        }
        obj = obj->m_parent;
    } while (obj);
    return false;
}

// 0x80138A74
void PhSubSTreeObj::GetScaledTransform(rmt::Matrix* out) {
    fn_801222D0(&m_matrix, m_tree->GetScale(), out);
    out->FillTranslate(m_position);
}

// 0x80138AC4
// NONMATCHING: f3/f4 swapped for 1/dt and 0.5f in the angular-velocity scale
void PhSubSTreeObj::SetMatrix(rmt::Matrix* m, float scale, bool integrate) {
    if (!integrate || !m_hasColl) {
        m_matrix = *m;
        m_matrix.IdentityTranslation();
        m_position.x = m->m[3][0] * scale;
        m_position.y = m->m[3][1] * scale;
        m_position.z = m->m[3][2] * scale;
        m_unk124 = true;
        return;
    }
    rmt::Vector oldCenter = m_center;
    if (m_unkAC != 0.0f) {
        m_dof->Integrate(m_tree->GetDt(), m, this);
    }
    rmt::Matrix old = m_matrix;
    old.Transpose();
    m_matrix = *m;
    m_matrix.IdentityTranslation();
    rmt::Matrix rel;
    rel.Mult(old, m_matrix);
    float k = 1.0f / m_tree->GetDt() * 0.5f;
    m_angVel.z = k * (rel.m[0][1] - rel.m[1][0]);
    m_angVel.y = k * -(rel.m[0][2] - rel.m[2][0]);
    m_angVel.x = k * (rel.m[1][2] - rel.m[2][1]);
    m_accel = m_vel;
    m_vel = m_position;
    m_position.x = m->m[3][0] * scale;
    m_position.y = m->m[3][1] * scale;
    m_position.z = m->m[3][2] * scale;
    m_vel.x = m_position.x - m_vel.x;
    m_vel.y = m_position.y - m_vel.y;
    m_vel.z = m_position.z - m_vel.z;
    float inv = 1.0f / m_tree->GetDt();
    m_vel.x *= inv;
    m_vel.y *= inv;
    m_vel.z *= inv;
    m_accel.x = m_vel.x - m_accel.x;
    m_accel.y = m_vel.y - m_accel.y;
    m_accel.z = m_vel.z - m_accel.z;
    if (m_children) {
        for (int i = 0; i < m_children->GetNum(); i++) {
            PhSubSTreeObj* child = m_children->Get(i);
            if (child->m_unkAC != 0.0f) {
                child->m_dof->Transform(&rel);
                child->m_dof->TransformAxis(&m_matrix);
            }
        }
    }
    if (m_mass > 0.0f) {
        m_matrix.Rotate(m_localCenter, &m_center);
        fn_80138FA8(&oldCenter);
        if (m_dof) {
            m_dof->TransformAxis(&m_parent->m_matrix);
        }
    } else {
        m_unk124 = true;
    }
}

// 0x80138F5C
void PhSubSTreeObj::fn_80138F5C(rmt::Matrix m) {
    m.IdentityTranslation();
    m.Rotate(m_localCenter, &m_center);
}

// 0x80138FA8
void PhSubSTreeObj::fn_80138FA8(rmt::Vector* unused) {
    m_unk124 = false;
    bool moving = m_vel.x * m_vel.x + m_vel.y * m_vel.y + m_vel.z * m_vel.z > m_tree->m_maxSpeedSqr;
    if (m_angVel.x * m_angVel.x + m_angVel.y * m_angVel.y + m_angVel.z * m_angVel.z > s_unkC0 ||
        moving) {
        m_unk124 = true;
    }
}

// 0x80139024
// NONMATCHING: frame size matches, but both VoidPListLock slots sit 8 bytes higher (0xCC/0xC8 vs 0xC4/0xC0)
void PhSubSTreeObj::RemoveCollEl(PhCollEl* el) {
    if (m_collEl && el) {
        if (m_collEl == el) {
            m_collEl = 0;
            PhSubSTreeObj* p = m_parent;
            while (p && !p->m_collEl) {
                p = p->GetParentSub();
            }
            if (p) {
                p->m_collEl->RemoveChild(el);
            } else {
                p = this;
            }
            if (el->GetChildren()) {
                for (int i = 0; i < el->GetChildren()->GetNum(); i++) {
                    PhCollEl* child = (*el->GetChildren())[i];
                    if (child->GetOwner() != el->GetOwner()) {
                        if (!p->m_collEl) {
                            p->AddCollEl(new PhBBox, true);
                        }
                        el->GetChildren()->Set(i, 0);
                        p->m_collEl->AddChild(child);
                    }
                }
                el->GetChildren()->Compact();
            }
        } else if (m_collEl->GetChildren()) {
            {
                VoidPListLock lock((PhCollisionList*)m_collEl->GetChildren());
                for (int i = 0; i < NumChildren(m_collEl); i++) {
                    if ((*m_collEl->GetChildren())[i] == el) {
                        m_collEl->GetChildren()->Set(i, 0);
                        break;
                    }
                }
            }
            m_collEl->GetChildren()->Compact();
            if (el->GetChildren()) {
                {
                    VoidPListLock lock((PhCollisionList*)el->GetChildren());
                    for (int i = 0; i < NumChildren(el); i++) {
                        PhCollEl* child = (*el->GetChildren())[i];
                        if (child->GetOwner() != el->GetOwner()) {
                            el->GetChildren()->Set(i, 0);
                            m_collEl->AddChild(child);
                        }
                    }
                }
                el->GetChildren()->Compact();
            }
        }
    }
}

// 0x80139244
void PhSubSTreeObj::AddCollEl(PhCollEl* el, bool setOwner) {
    if (!m_collEl) {
        m_collEl = el;
        m_collEl->SetOwner(this, false);
        if (m_parent) {
            PhSubSTreeObj* p = m_parent;
            while (ParentOf(p) && !p->m_collEl) {
                p = p->GetParentSub();
            }
            if (p->m_collEl) {
                PhCollElList* list = p->m_collEl->GetChildren();
                if (list) {
                    {
                        VoidPListLock lock((PhCollisionList*)list);
                        for (int i = 0; i < list->GetNum(); i++) {
                            PhCollEl* child = (PhCollEl*)list->m_data[i];
                            if (child->GetOwner()->GetGroup() > m_index &&
                                IsAncestorOf((PhSubSTreeObj*)child->GetOwner())) {
                                list->Set(i, 0);
                                m_collEl->AddChild(child);
                            }
                        }
                    }
                    list->Compact();
                }
                p->m_collEl->AddChild(m_collEl);
            }
        }
        return;
    }
    if (setOwner) {
        el->SetOwner(this, false);
    }
    if (m_collEl->GetChildren() || m_collEl->GetType() == 6) {
        m_collEl->AddChild(el);
        return;
    }
    PhBBox* box = new PhBBox;
    box->SetGroup(m_index);
    box->SetOwner(this, false);
    box->AddChild(el);
    box->AddChild(m_collEl);
    if (m_parent && m_parent->m_collEl) {
        m_parent->m_collEl->RemoveChild(m_collEl);
        m_parent->m_collEl->AddChild(box);
    }
    m_collEl = box;
}

// 0x8013945C
PhCollEl* PhSubSTreeObj::CloneCollEl() {
    if (!m_collEl) {
        return 0;
    }
    if (!m_collEl->GetChildren()) {
        return m_collEl->Clone();
    }
    PhBBox* box = new PhBBox;
    for (int i = 0; i < NumChildren(m_collEl); i++) {
        PhCollEl* child = (*m_collEl->GetChildren())[i];
        if (child->GetOwner() == this) {
            box->AddChild(child->Clone());
        }
    }
    if (!box->GetChildren()) {
        delete box;
        return 0;
    }
    return box;
}

// 0x80139560
PhSubSTreeState::~PhSubSTreeState() {}

// the weak inline virtuals
// 0x801395BC
// @rename 0x801395BC GetType__13PhSubSTreeObjFv
// 0x801395EC
// @rename 0x801395EC GetTransform__13PhSubSTreeObjFv
// 0x801395F4
// @rename 0x801395F4 CanCollide__13PhSubSTreeObjFP10PhBasicObj
