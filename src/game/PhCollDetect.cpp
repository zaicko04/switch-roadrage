// The PhCollDetect TU: .text 0x80122EB0-0x80124EB8, .data 0x8024BA18-0x8024BA78 (RTTI names,
// base list, vtable), .sdata 0x802A4E80-0x802A4E98, .sdata2 0x802AB598-0x802AB5C0.
// Built -O4,p, no fused multiply-add, with GC/1.2.5n (see src/game/PhPairEl.cpp).
#include "game/PhPairEl.h"
#include "game/PhCollDetect.h"
#include "game/PhWall.h"
#include "game/PhOBBox.h"
#include "game/PhCyl.h"

#include "game/PhCollData.h"
#include "game/PhContact.h"
#include "game/PhBasicObj.h"
#include "game/iPhBasicObjParam.h"

// @rename 0x8013E794 __ct__13AccessCounterFv
// @rename 0x8013E7AC __dt__13AccessCounterFv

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

static inline float Sign(float x) {
    return x < 0.0f ? -1.0f : (x > 0.0f ? 1.0f : 0.0f);
}

// out = a + dir * s
static inline void AddScaled(rmt::Vector& out, const rmt::Vector& a, const rmt::Vector& dir,
                             float s) {
    out.x = a.x + dir.x * s;
    out.y = a.y + dir.y * s;
    out.z = a.z + dir.z * s;
}

// 0x80122EB0
PhCollDetect::PhCollDetect() : m_unk40(false), m_unk44(0), m_unk48(5.0f) {}

// 0x80122F18
PhCollDetect::~PhCollDetect() {}

// 0x80122F90
void PhCollDetect::fn_80122F90() {
    for (int i = 0; i < m_pairs->GetCount(); i++) {
        m_contactCount = 0;
        PhPairEl* pair = m_pairs->GetPair(i);
        if (!pair->BothStatic() && pair->m_countdown <= 0) {
            if (fn_80124BCC(pair)) {
                fn_80123174(pair->m_a, pair->m_b);
                pair->m_unkC = m_contactCount;
            }
        } else {
            pair->m_countdown--;
        }
    }
    m_contact = 0;
}

static inline bool Involves(PhContact* c, PhCollEl* el) {
    bool r = c->m_el0 == el || c->m_el1 == el;
    return r;
}

// 0x80123068
void PhCollDetect::fn_80123068() {
    PhCollEl* a = 0;
    PhCollEl* b = 0;
    for (int i = 0; i < m_data->m_list18.GetCount(); i++) {
        PhContact* c = m_data->m_list18[i];
        if (!Involves(c, a) || !Involves(c, b)) {
            a = c->m_el0;
            b = c->m_el1;
            fn_8012312C(a, b);
        }
    }
}

// 0x8012312C
void PhCollDetect::fn_8012312C(PhCollEl* a, PhCollEl* b) {
    if (a->m_type > b->m_type) {
        fn_80123174(a, b);
    } else {
        fn_80123174(b, a);
    }
}

// 0x80123174
void PhCollDetect::fn_80123174(PhCollEl* a, PhCollEl* b) {
    if (!fn_80124B00(a, b)) {
        return;
    }
    if (m_unk40) {
        fn_801232F8(a, b);
        return;
    }
    switch (a->m_type) {
    case 6:
        fn_801232F8(a, b);
        break;
    case 5:
        if (b->m_type != 5) {
            fn_8012362C((PhWall*)a, b);
        }
        break;
    case 4:
        switch (b->m_type) {
        case 4:
            fn_80123EF4(a, b);
            break;
        case 2:
            fn_80123FF8(a, b);
            break;
        case 1:
            fn_801241A0(a, b);
            break;
        }
        break;
    case 2:
        switch (b->m_type) {
        case 2:
            fn_80124284((PhCyl*)a, (PhCyl*)b);
            break;
        case 1:
            fn_801245F0(a, b);
            break;
        }
        break;
    default:
        fn_80124724(a, b);
        break;
    }
}

// Normalizes v and returns its old length (inline in the target; costs frame slots)
static inline float NormLen(rmt::Vector& v) {
    float len = v.MagnitudeSqr();
    if (len > 1e-7f) {
        len = rmt::Sqrt(len);
        float inv = 1.0f / len;
        v.x *= inv;
        v.y *= inv;
        v.z *= inv;
    } else {
        len = 0.0f;
        v.x = v.y = v.z = len;
    }
    return len;
}
// 0x801232F8
void PhCollDetect::fn_801232F8(PhCollEl* a, PhCollEl* b) {
    if (IsLeaf(a) && IsLeaf(b)) {
        if (m_unk40) {
            if (a->GetType() == 5) {
                fn_8012348C((PhWall*)a, b);
            } else if (b->GetType() == 5) {
                fn_8012348C((PhWall*)b, a);
            } else {
                m_dist = NormLen(m_delta);
                fn_80127E10(m_data->fn_8012830C(a, &a->m_pos, b, &b->m_pos, &m_delta, m_dist));
            }
        }
    } else {
        fn_801248C8(a, b);
    }
}

// 0x8012348C
void PhCollDetect::fn_8012348C(PhWall* wall, PhCollEl* el) {
    if (el->GetType() == 5) {
        return;
    }
    m_delta.x = el->m_pos.x - wall->m_pos.x;
    m_delta.y = el->m_pos.y - wall->m_pos.y;
    m_delta.z = el->m_pos.z - wall->m_pos.z;
    float extent = rmt::Abs(el->m_extents.DotProduct(wall->m_normal));
    m_dist = m_delta.DotProduct(wall->m_normal);
    if (m_dist < extent + m_tolerance) {
        rmt::Vector p1;
        rmt::Vector p0;
        AddScaled(p0, el->m_pos, wall->m_normal, -extent);
        AddScaled(p1, el->m_pos, wall->m_normal, -m_dist);
        fn_80127E10(m_data->fn_8012830C(el, &p0, wall, &p1, &wall->m_normal, m_dist - extent));
    }
}

// 0x8012362C
// NONMATCHING: frame/stack slots, plus f1/f2 swapped around the flat-cylinder depth test
void PhCollDetect::fn_8012362C(PhWall* wall, PhCollEl* el) {
    rmt::Vector v1;
    rmt::Vector v0;
    m_delta.x = el->m_pos.x - wall->m_pos.x;
    m_delta.y = el->m_pos.y - wall->m_pos.y;
    m_delta.z = el->m_pos.z - wall->m_pos.z;
    float dist = m_delta.DotProduct(wall->m_normal);
    if (dist > el->m_radius + m_tolerance) {
        return;
    }
    if (IsLeaf(el)) {
        switch (el->m_type) {
        case 4: {
            PhOBBox* box = (PhOBBox*)el;
            for (int i = 0; i < 4; i++) {
                box->GetCorner(&v1, i);
                float d = v1.DotProduct(wall->m_normal);
                float depth = dist - rmt::Abs(d);
                if (depth < m_tolerance) {
                    AddScaled(v0, el->m_pos, v1, -Sign(d));
                    AddScaled(v1, v0, wall->m_normal, -depth);
                    fn_80127E10(m_data->fn_8012830C(el, &v0, wall, &v1, &wall->m_normal, depth));
                }
            }
            break;
        }
        case 2: {
            PhCyl* cyl = (PhCyl*)el;
            if (cyl->m_flat) {
                v1.CrossProduct(cyl->m_axis, wall->m_normal);
                v0.CrossProduct(cyl->m_axis, v1);
                v0.Normalize();
                float rn = cyl->m_cylRadius * v0.DotProduct(wall->m_normal);
                float hn = cyl->m_halfLength * cyl->m_axis.DotProduct(wall->m_normal);
                float depth = dist - rmt::Abs(rn) - rmt::Abs(hn);
                if (depth < m_tolerance) {
                    AddScaled(v0, cyl->m_pos, v0, cyl->m_cylRadius * -Sign(rn));
                    AddScaled(v0, v0, cyl->m_axis, cyl->m_halfLength * -Sign(hn));
                    AddScaled(v1, v0, wall->m_normal, -depth);
                    fn_80127E10(m_data->fn_8012830C(el, &v0, wall, &v1, &wall->m_normal, depth));
                }
            } else {
                float an = cyl->m_axis.DotProduct(wall->m_normal);
                float depth = dist - (cyl->m_cylRadius + cyl->m_halfLength * rmt::Abs(an));
                if (depth <= m_tolerance) {
                    AddScaled(v0, cyl->m_pos, cyl->m_axis, cyl->m_halfLength * -Sign(an));
                    AddScaled(v0, v0, wall->m_normal, -cyl->m_cylRadius);
                    AddScaled(v1, v0, wall->m_normal, -depth);
                    fn_80127E10(m_data->fn_8012830C(el, &v0, wall, &v1, &wall->m_normal, depth));
                    depth = dist - (cyl->m_cylRadius - cyl->m_halfLength * rmt::Abs(an));
                    if (depth <= m_tolerance) {
                        AddScaled(v0, cyl->m_pos, cyl->m_axis, cyl->m_halfLength * -Sign(an));
                        AddScaled(v0, v0, wall->m_normal, -cyl->m_cylRadius);
                        AddScaled(v1, v0, wall->m_normal, -depth);
                        fn_80127E10(
                            m_data->fn_8012830C(el, &v0, wall, &v1, &wall->m_normal, depth));
                    }
                }
            }
            break;
        }
        case 0:
        case 1: {
            float r = el->m_radius;
            AddScaled(v0, el->m_pos, wall->m_normal, -r);
            float depth = dist - r;
            if (depth < m_tolerance) {
                AddScaled(v1, v0, wall->m_normal, -depth);
                fn_80127E10(m_data->fn_8012830C(el, &v0, wall, &v1, &wall->m_normal, depth));
            }
            break;
        }
        }
    } else {
        bool recurse = false;
        switch (el->m_type) {
        case 0:
        case 1:
            recurse = true;
            break;
        case 2: {
            PhCyl* cyl = (PhCyl*)el;
            float an = rmt::Abs(cyl->m_axis.DotProduct(wall->m_normal));
            if (dist - (cyl->m_cylRadius + cyl->m_halfLength * an) <= m_tolerance) {
                recurse = true;
            }
            break;
        }
        case 4: {
            PhOBBox* box = (PhOBBox*)el;
            for (int i = 0; i < 4; i++) {
                rmt::Vector corner;
                box->GetCorner(&corner, i);
                if (dist - rmt::Abs(corner.DotProduct(wall->m_normal)) < m_tolerance) {
                    recurse = true;
                    break;
                }
            }
            break;
        }
        }
        if (recurse) {
            fn_801248C8(el, wall);
        }
    }
}

// 0x80123EF4
void PhCollDetect::fn_80123EF4(PhCollEl* a, PhCollEl* b) {
    if (IsLeaf(a) && IsLeaf(b)) {
        fn_80124F30((PhOBBox*)a, (PhOBBox*)b);
        fn_80124F30((PhOBBox*)b, (PhOBBox*)a);
        fn_80125620((PhOBBox*)a, (PhOBBox*)b);
        if (m_contact) {
            fn_80127E10(m_contact);
        }
    } else if (!fn_80125A58((PhOBBox*)a, (PhOBBox*)b)) {
        fn_801248C8(a, b);
    }
}

// 0x80123FF8
void PhCollDetect::fn_80123FF8(PhCollEl* a, PhCollEl* b) {
    PhCyl* cyl = (PhCyl*)b;
    if (IsLeaf(a) && IsLeaf(b)) {
        rmt::Vector end;
        AddScaled(end, cyl->m_pos, cyl->m_axis, cyl->m_halfLength);
        fn_801272D0((PhOBBox*)a, b, &end, cyl->m_cylRadius);
        AddScaled(end, cyl->m_pos, cyl->m_axis, -cyl->m_halfLength);
        fn_801272D0((PhOBBox*)a, b, &end, cyl->m_cylRadius);
        fn_80126614((PhOBBox*)a, cyl);
        fn_80126C14((PhOBBox*)a, cyl);
        if (m_contact) {
            fn_80127E10(m_contact);
        }
    } else if (!fn_80126F84((PhOBBox*)a, cyl)) {
        fn_801248C8(a, b);
    }
}

// 0x801241A0
void PhCollDetect::fn_801241A0(PhCollEl* a, PhCollEl* b) {
    if (IsLeaf(a) && IsLeaf(b)) {
        fn_801272D0((PhOBBox*)a, b, &b->m_pos, b->m_radius);
    } else if (fn_80126074((PhOBBox*)a, &b->m_pos, &m_dist, false, b->m_radius)) {
        fn_801248C8(a, b);
    }
}

// 0x80124284
// NONMATCHING: frame size and float register allocation around the inline sqrt
void PhCollDetect::fn_80124284(PhCyl* a, PhCyl* b) {
    if (IsLeaf(a) && IsLeaf(b)) {
        m_delta.x = b->m_pos.x - a->m_pos.x;
        m_delta.y = b->m_pos.y - a->m_pos.y;
        m_delta.z = b->m_pos.z - a->m_pos.z;
        rmt::Vector n;
        n.CrossProduct(a->m_axis, b->m_axis);
        n.Scale(a->m_halfLength * b->m_halfLength);
        float lsq = n.MagnitudeSqr();
        if (lsq > 1e-6f) {
            float dn = m_delta.DotProduct(n);
            if (rmt::Abs(dn) > 1e-6f) {
                float len = PhSqrt(lsq);
                float d = dn / len;
                float s = Sign(d) / len;
                rmt::Vector pa;
                rmt::Vector pb;
                float sa = s * a->m_cylRadius;
                pa.x = n.x * sa;
                pa.y = n.y * sa;
                pa.z = n.z * sa;
                float sb = -(s * b->m_cylRadius);
                pb.x = n.x * sb;
                pb.y = n.y * sb;
                pb.z = n.z * sb;
                float depth = rmt::Abs(d) - a->m_cylRadius - b->m_cylRadius;
                if (depth < m_tolerance && IsLeaf(a) && IsLeaf(b)) {
                    fn_80125C8C(&pa, &a->m_axis, &pb, &b->m_axis, &n,
                                a->m_halfLength, b->m_halfLength, len, depth,
                                a, b);
                    if (m_contact) {
                        fn_80127E10(m_contact);
                        return;
                    }
                }
            }
        }
        fn_801276CC(a, b, true, true);
        fn_801276CC(b, a, false, true);
    } else if (!fn_80127468(a, b)) {
        fn_801248C8(a, b);
    }
}

// 0x801245F0
void PhCollDetect::fn_801245F0(PhCollEl* a, PhCollEl* b) {
    rmt::Vector normal;
    rmt::Vector p1;
    rmt::Vector p0;
    if (IsLeaf(a) && IsLeaf(b)) {
        if (fn_8012793C((PhCyl*)a, &b->m_pos, &normal, &m_dist, &p0, &p1, true, b->m_radius)) {
            fn_80127E10(m_data->fn_8012830C(a, &p0, b, &p1, &normal, m_dist));
        }
    } else if (fn_8012793C((PhCyl*)a, &b->m_pos, &normal, &m_dist, 0, 0, true, b->m_radius)) {
        fn_801248C8(a, b);
    }
}

// 0x80124724
void PhCollDetect::fn_80124724(PhCollEl* a, PhCollEl* b) {
    if (IsLeaf(a) && IsLeaf(b)) {
        m_dist = rmt::Sqrt(m_dist);
        m_delta.Scale(1.0f / m_dist);
        rmt::Vector p0;
        rmt::Vector p1;
        AddScaled(p0, a->m_pos, m_delta, -a->m_radius);
        AddScaled(p1, b->m_pos, m_delta, b->m_radius);
        fn_80127E10(m_data->fn_8012830C(a, &p0, b, &p1, &m_delta,
                                         m_dist - (a->m_radius + b->m_radius)));
    } else {
        fn_801248C8(a, b);
    }
}

// TODO(header): PhCollElList count accessor (named-result inline, costs frame slots)
static inline int NumOf(PhCollElList* l) { int n = l->GetNum(); return n; }
// end TODO(header)

// 0x801248C8
void PhCollDetect::fn_801248C8(PhCollEl* a, PhCollEl* b) {
    PhCollElList* la = a->GetChildren();
    PhCollElList* lb = b->GetChildren();
    if (la && lb) {
        for (int i = 0; i < la->GetNum(); i++) {
            if (b->Overlaps((*la)[i], 0.0f)) {
                for (int j = 0; j < lb->GetNum(); j++) {
                    if (a->Overlaps((*lb)[j], m_tolerance)) {
                        fn_8012312C((*la)[i], (*lb)[j]);
                    }
                }
            }
        }
    } else if (la) {
        for (int i = 0; i < NumOf(la); i++) {
            if (b->Overlaps((*la)[i], m_tolerance)) {
                fn_8012312C(b, (*la)[i]);
            }
        }
    } else {
        for (int j = 0; j < NumOf(lb); j++) {
            if (a->Overlaps((*lb)[j], m_tolerance)) {
                fn_8012312C(a, (*lb)[j]);
            }
        }
    }
}

// 0x80124B00
bool PhCollDetect::fn_80124B00(PhCollEl* a, PhCollEl* b) {
    m_contact = 0;
    if (a->m_type != 5 && a->m_type != 6) {
        m_delta.x = a->m_pos.x - b->m_pos.x;
        m_delta.y = a->m_pos.y - b->m_pos.y;
        m_delta.z = a->m_pos.z - b->m_pos.z;
        m_dist = m_delta.MagnitudeSqr();
        if (0.0f == m_dist) {
            return false;
        }
        if (m_dist < 1e-6f) {
            return false;
        }
        float r = a->m_radius + b->m_radius + m_tolerance;
        return m_dist < r * r;
    }
    return true;
}

// 0x80124BCC
bool PhCollDetect::fn_80124BCC(PhPairEl* pair) {
    bool result;
    m_tolerance = pair->m_a->GetOwner()->GetParam()->GetMargin() + pair->m_b->GetOwner()->GetParam()->GetMargin();
    if (m_unk44 > 0 && m_tolerance > 0.0f) {
        if (pair->m_a->GetType() == 5) {
            result = fn_80124CF8(pair, (PhWall*)pair->m_a, pair->m_b);
        } else if (pair->m_b->GetType() == 5) {
            result = fn_80124CF8(pair, (PhWall*)pair->m_b, pair->m_a);
        } else {
            result = pair->m_a->Overlaps(pair->m_b, m_tolerance);
            if (!result) {
                fn_80124DC8(pair);
            }
        }
    } else {
        result = pair->m_a->Overlaps(pair->m_b, m_tolerance);
    }
    return result;
}

static inline int Min(int a, int b) {
    return a < b ? a : b;
}

// 0x80124CF8
bool PhCollDetect::fn_80124CF8(PhPairEl* pair, PhWall* wall, PhCollEl* el) {
    bool result = false;
    m_delta.x = el->m_pos.x - wall->m_pos.x;
    m_delta.y = el->m_pos.y - wall->m_pos.y;
    m_delta.z = el->m_pos.z - wall->m_pos.z;
    float gap = m_delta.DotProduct(wall->m_normal) - el->m_radius;
    if (gap <= m_tolerance) {
        result = true;
    } else if (gap > m_tolerance * m_unk48) {
        pair->m_countdown = (int)(gap / (m_tolerance * m_unk48));
        pair->m_countdown = Min(m_unk44, pair->m_countdown);
    }
    return result;
}

// Length of v (inline in the target; costs frame slots)
static inline float Len(const rmt::Vector& v) {
    float len = v.MagnitudeSqr();
    if (len > 1e-7f) {
        len = rmt::Sqrt(len);
    } else {
        len = 0.0f;
    }
    return len;
}
// 0x80124DC8
void PhCollDetect::fn_80124DC8(PhPairEl* pair) {
    rmt::Vector d;
    d.Sub(pair->m_b->m_pos, pair->m_a->m_pos);
    float gap = Len(d) - (pair->m_b->m_radius + pair->m_a->m_radius);
    float limit = m_tolerance * m_unk48;
    if (gap > limit) {
        pair->m_countdown = (int)(gap / limit);
        pair->m_countdown = Min(m_unk44, pair->m_countdown);
    }
}
// @rename 0x80124EB0 @56@__dt__12PhCollDetectFv
