// UNIT-NOTE: one TU, PhCollDetectSub.cpp + PhCollData.cpp: .text 0x80124EB8-0x80128404
// (PhCollDetectSub, then PhCollData from its ctor at 0x80127F44 and the weak ~PhCollisionList at
// 0x80127FC8), .data 0x8024BA78-0x8024BAFB, .sdata 0x802A4E98-0x802A4EB7, .sbss
// 0x802A9848-0x802A9857, .sdata2 0x802AB5C0-0x802AB5EF. The .data/.sdata RTTI blocks list
// PhCollData, VoidPList and PhCollisionList before PhCollDetectSub (reverse key-function order),
// so the two provisional units are one file.

#define RMT_VECTOR_COPY_CTOR
#define RMT_VECTOR_ASSIGN
#include "game/PhCollDetectSub.h"
#include "game/PhCollData.h"

#include "game/PhOBBox.h"
#include "game/PhCyl.h"
#include "game/PhContact.h"
#include "game/PhSymMat.h"

// @rename 0x8013BE34 __dt__8PhSymMatFv
// @rename 0x801224EC __ct__9PhContactFP8PhCollElPQ23rmt6VectorP8PhCollElPQ23rmt6VectorPQ23rmt6Vectorf

// @rename 0x8013F83C __ct__9VoidPListFi
// @rename 0x8013F894 __dt__9VoidPListFv


// @data 0x802A9848 s_allContacts__15PhCollDetectSub
// @data 0x802A9854 s_freeContacts__10PhCollData
bool PhCollDetectSub::s_allContacts;

inline float Sign(float f) {
    float s = f < 0.0f ? -1.0f : (f > 0.0f ? 1.0f : 0.0f);
    return s;
}

inline float Max(float a, float b) {
    return a < b ? b : a;
}

inline float Min(float a, float b) {
    return a < b ? a : b;
}

// Normalizes v; returns its former length (0 for a null vector).
inline float Normalize(rmt::Vector& v) {
    float len = v.x * v.x + v.y * v.y + v.z * v.z;
    if (len > 1e-7f) {
        len = sqrtf(len);
        float inv = 1.0f / len;
        v.x *= inv;
        v.y *= inv;
        v.z *= inv;
    } else {
        v.x = v.y = v.z = len = 0.0f;
    }
    return len;
}

// out = a + b * s
inline void ScaleAdd(rmt::Vector& out, const rmt::Vector& a, float s, const rmt::Vector& b) {
    out.x = a.x + b.x * s;
    out.y = a.y + b.y * s;
    out.z = a.z + b.z * s;
}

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

inline bool IsMax(float a, float b, float c) {
    return a >= b && a >= c;
}

inline bool IsMin(float a, float b, float c) {
    return a < b && a < c;
}

inline int NextAxis(int axis) {
    return axis >= 2 ? 0 : axis + 1;
}

// 0x80124EB8
PhCollDetectSub::PhCollDetectSub() {
    m_unk4 = 0;
    m_data = 0;
    m_unk10 = 10000;
    m_tolerance = 0.0f;
}

// 0x80124EE4
PhCollDetectSub::~PhCollDetectSub() {}

// 0x80124F30
// NONMATCHING: frame 0x1e0 vs 0x1c8, one fewer saved FPR; target keeps &proj in a register and allocates arrays differently (94.8% under 1.2.5n)
void PhCollDetectSub::fn_80124F30(PhOBBox* a, PhOBBox* b) {
    float proj[3];
    float dots[4][3];
    float sep[4][3];
    int order[3];
    rmt::Vector corner;
    rmt::Vector point;
    rmt::Vector normal;
    int i;

    m_delta.Sub(b->m_pos, a->m_pos);
    proj[0] = m_delta.DotProduct(a->m_axes[0]);
    proj[1] = m_delta.DotProduct(a->m_axes[1]);
    proj[2] = m_delta.DotProduct(a->m_axes[2]);
    for (i = 0; i < 4; i++) {
        b->GetCorner(&corner, i);
        for (int k = 0; k < 3; k++) {
            dots[i][k] = corner.DotProduct(a->m_axes[k]);
            sep[i][k] = rmt::Abs(proj[k]) - (a->m_halfExtents[k] + rmt::Abs(dots[i][k]));
        }
    }
    for (i = 0; i < 4; i++) {
        fn_801264C0(sep[i][0], sep[i][1], sep[i][2], order);
        for (int j = 0; j < 3; j++) {
            int k = order[j];
            if (rmt::Abs(proj[k]) > a->m_halfExtents[k]) {
                float s = sep[i][k];
                if (s <= m_tolerance && s > -a->m_halfExtents[k]) {
                    float sign = Sign(-proj[k] * dots[i][k]);
                    int k1 = NextAxis(k);
                    float e1 = rmt::Abs(proj[k1] + sign * dots[i][k1]) - a->m_halfExtents[k1];
                    if (e1 <= (s > 0.0f ? m_tolerance : 0.0f)) {
                        int k2 = NextAxis(k1);
                        float e2 = rmt::Abs(proj[k2] + sign * dots[i][k2]) - a->m_halfExtents[k2];
                        if (e2 <= (s > 0.0f ? m_tolerance : 0.0f)) {
                            b->GetCorner(&corner, i);
                            corner.x = b->m_pos.x + corner.x * sign;
                            corner.y = b->m_pos.y + corner.y * sign;
                            corner.z = b->m_pos.z + corner.z * sign;
                            float t = s * -Sign(proj[k]);
                            ScaleAdd(point, corner, t, a->m_axes[k]);
                            if (s > 0.0f && (e1 > 0.0f || e2 > 0.0f)) {
                                fn_8012561C(a, &point, k, e1, e2);
                                normal.Sub(point, corner);
                                s = Normalize(normal) * Sign(s);
                                if (s < 0.0f) {
                                    normal.Scale(-1.0f);
                                }
                            } else {
                                normal = a->m_axes[k];
                                normal.Scale(-Sign(proj[k]));
                            }
                            fn_80127E44(a, &point, b, &corner, &normal, s);
                            break;
                        }
                    }
                }
            }
        }
    }
}

// 0x8012561C
void PhCollDetectSub::fn_8012561C(PhOBBox* box, rmt::Vector* point, int axis, float e1, float e2) {}

// 0x80125620
// NONMATCHING: register/stack-slot allocation differences (99.1% under 1.2.5n)
void PhCollDetectSub::fn_80125620(PhOBBox* a, PhOBBox* b) {
    rmt::Vector cross;
    rmt::Vector edgeA;
    rmt::Vector edgeB;

    m_delta.Sub(b->m_pos, a->m_pos);
    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 3; j++) {
            cross.CrossProduct(a->m_axes[i], b->m_axes[j]);
            cross.Scale(a->m_halfExtents[i] * b->m_halfExtents[j]);
            float len = cross.MagnitudeSqr();
            if (len > 1e-6f) {
                float d = m_delta.DotProduct(cross);
                if (rmt::Abs(d) > 1e-6f) {
                    len = PhSqrt(len);
                    float inv = 1.0f / len;
                    float dist = d * inv;
                    for (int k = 0; k < 2; k++) {
                        a->GetEdge(&edgeA, i, k);
                        float pa = inv * edgeA.DotProduct(cross);
                        for (int l = 0; l < 2; l++) {
                            b->GetEdge(&edgeB, j, l);
                            float pb = inv * edgeB.DotProduct(cross);
                            float sep = rmt::Abs(dist) - (rmt::Abs(pa) + rmt::Abs(pb));
                            float m = Max(rmt::Abs(pa), rmt::Abs(pb));
                            if (rmt::Abs(pa) > 1e-6f && rmt::Abs(pb) > 1e-6f &&
                                sep < m_tolerance && sep > -m) {
                                if (dist * pa < 0.0f) {
                                    edgeA.Scale(-1.0f);
                                }
                                if (-dist * pb < 0.0f) {
                                    edgeB.Scale(-1.0f);
                                }
                                fn_80125C8C(&edgeA, &a->m_axes[i], &edgeB, &b->m_axes[j], &cross,
                                            a->m_halfExtents[i], b->m_halfExtents[j], len, sep, a, b);
                            }
                        }
                    }
                }
            }
        }
    }
}

// 0x80125A58
bool PhCollDetectSub::fn_80125A58(PhOBBox* a, PhOBBox* b) {
    rmt::Vector cross;
    int i;

    for (i = 0; i < 3; i++) {
        float r = a->m_halfExtents[i] + b->ProjectedRadius(a->m_axes[i]);
        if (rmt::Abs(m_delta.DotProduct(a->m_axes[i])) > m_tolerance + r) {
            return true;
        }
        r = b->m_halfExtents[i] + a->ProjectedRadius(b->m_axes[i]);
        if (rmt::Abs(m_delta.DotProduct(b->m_axes[i])) > m_tolerance + r) {
            return true;
        }
    }
    for (i = 0; i < 3; i++) {
        for (int j = 0; j < 3; j++) {
            cross.CrossProduct(a->m_axes[i], b->m_axes[j]);
            if (m_tolerance > 0.0f) {
                cross.Normalize();
            }
            float rb = b->ProjectedRadius(cross, j);
            float r = a->ProjectedRadius(cross, i);
            r += rb;
            if (rmt::Abs(m_delta.DotProduct(cross)) > m_tolerance + r) {
                return true;
            }
        }
    }
    return false;
}

// 0x80125C8C
// NONMATCHING: fneg order, Normalize load order and Abs slot offsets (98.7% under 1.2.5n)
bool PhCollDetectSub::fn_80125C8C(rmt::Vector* pointA, rmt::Vector* dirA, rmt::Vector* pointB,
                                  rmt::Vector* dirB, rmt::Vector* axis, float extentA,
                                  float extentB, float length, float separation, PhCollEl* elA,
                                  PhCollEl* elB) {
    rmt::Vector w;
    rmt::Vector c;

    w.Sub(*pointB, *pointA);
    w.x += m_delta.x;
    w.y += m_delta.y;
    w.z += m_delta.z;
    c.CrossProduct(w, *axis);
    length = 1.0f / (length * length);
    float ta = length * (extentA * c.DotProduct(*dirA));
    if (rmt::Abs(ta) <= 1.0f) {
        float tb = length * (extentB * c.DotProduct(*dirB));
        if (rmt::Abs(tb) <= 1.0f) {
            if (elA != 0 && elB != 0) {
                pointA->x += elA->m_pos.x;
                pointA->y += elA->m_pos.y;
                pointA->z += elA->m_pos.z;
                pointB->x += elB->m_pos.x;
                pointB->y += elB->m_pos.y;
                pointB->z += elB->m_pos.z;
                float sa = -tb * extentA;
                float sb = -ta * extentB;
                pointA->x += dirA->x * sa;
                pointA->y += dirA->y * sa;
                pointA->z += dirA->z * sa;
                pointB->x += dirB->x * sb;
                pointB->y += dirB->y * sb;
                pointB->z += dirB->z * sb;
                w.Sub(*pointA, *pointB);
                float depth = Normalize(w) * Sign(separation);
                static float s_scale = 50.0f;
                if (rmt::Abs(depth) > m_tolerance * s_scale) {
                    return false;
                }
                if (separation < 0.0f) {
                    w.Scale(-1.0f);
                }
                fn_80127E44(elA, pointA, elB, pointB, &w, depth);
            }
            return true;
        }
    }
    return false;
}

// 0x80126074
// NONMATCHING: stack-slot / scheduling differences (98.5% under 1.2.5n)
bool PhCollDetectSub::fn_80126074(PhOBBox* box, rmt::Vector* point, float* depth, bool push,
                                  float radius) {
    float proj[3];
    float sep[3];
    int order[3];

    float limit = radius + m_tolerance;
    rmt::Vector d = *point - box->m_pos;
    for (int k = 0; k < 3; k++) {
        proj[k] = d.DotProduct(box->m_axes[k]);
        sep[k] = rmt::Abs(proj[k]) - radius - box->m_halfExtents[k];
    }
    fn_801264C0(sep[0], sep[1], sep[2], order);
    float m = Min(radius, box->m_halfExtents[order[0]]);
    if (sep[order[0]] < m_tolerance && sep[order[0]] < -m) {
        if (push) {
            float t = (radius + sep[order[0]]) * -Sign(proj[order[0]]);
            point->x += box->m_axes[order[0]].x * t;
            point->y += box->m_axes[order[0]].y * t;
            point->z += box->m_axes[order[0]].z * t;
        }
        return true;
    }
    for (int j = 0; j < 3; j++) {
        int k = order[j];
        *depth = sep[k];
        m = Min(radius, box->m_halfExtents[k]);
        if (*depth < m_tolerance && *depth > -m) {
            int k1 = NextAxis(k);
            float e1 = Max(0.0f, rmt::Abs(proj[k1]) - box->m_halfExtents[k1]);
            if (e1 <= limit) {
                int k2 = NextAxis(k1);
                float e2 = Max(0.0f, rmt::Abs(proj[k2]) - box->m_halfExtents[k2]);
                if (e2 <= limit) {
                    if (e1 > 0.0f || e2 > 0.0f) {
                        float a = *depth + radius;
                        *depth = sqrtf(a * a + e1 * e1 + e2 * e2) - radius;
                    }
                    if (*depth < m_tolerance) {
                        if (push) {
                            float t = (radius + sep[k]) * -Sign(proj[k]);
                            point->x += box->m_axes[k].x * t;
                            point->y += box->m_axes[k].y * t;
                            point->z += box->m_axes[k].z * t;
                        }
                        return true;
                    }
                }
            }
        }
    }
    return false;
}

// 0x801264C0
void PhCollDetectSub::fn_801264C0(float a, float b, float c, int* order) {
    if (a == b && a == c) {
        order[0] = 0;
        order[1] = 1;
        order[2] = 2;
        return;
    }
    order[0] = IsMax(a, b, c) ? 0 : (IsMax(b, c, a) ? 1 : 2);
    order[2] = IsMin(a, b, c) ? 0 : (IsMin(b, c, a) ? 1 : 2);
    order[1] = (order[0] != 0 && order[2] != 0) ? 0 : ((order[0] != 1 && order[2] != 1) ? 1 : 2);
}

// 0x80126614
// NONMATCHING: target hoists cyl->m_cylRadius and three copies of 0.0f into FPRs (3 more saved FPRs) and has an unused 12-byte slot (94.6% under 1.2.5n)
void PhCollDetectSub::fn_80126614(PhOBBox* box, PhCyl* cyl) {
    rmt::Vector corner;
    rmt::Vector point;
    bool found = false;

    for (int i = 0; i < 4; i++) {
        box->GetCorner(&corner, i);
        float d = corner.DotProduct(m_delta);
        if (rmt::Abs(d) > 1e-6f) {
            if (d > 0.0f) {
                corner.Scale(-1.0f);
            }
            float qx = m_delta.x + corner.x;
            float qy = m_delta.y + corner.y;
            float qz = m_delta.z + corner.z;
            float h = qx * cyl->m_axis.x + qy * cyl->m_axis.y + qz * cyl->m_axis.z;
            float over = rmt::Abs(h) - cyl->m_halfLength;
            if (over - cyl->m_cylRadius <= m_tolerance) {
                float t = -h;
                m_normal.x = cyl->m_axis.x * t;
                m_normal.y = cyl->m_axis.y * t;
                m_normal.z = cyl->m_axis.z * t;
                m_normal.x += qx;
                m_normal.y += qy;
                m_normal.z += qz;
                float depth = m_normal.Magnitude() - cyl->m_cylRadius;
                if (depth <= m_tolerance) {
                    if (rmt::Abs(h) >= cyl->m_halfLength) {
                        t = cyl->m_halfLength * -Sign(h);
                        m_normal.x = cyl->m_axis.x * t;
                        m_normal.y = cyl->m_axis.y * t;
                        m_normal.z = cyl->m_axis.z * t;
                        m_normal.x += qx;
                        m_normal.y += qy;
                        m_normal.z += qz;
                        depth = Normalize(m_normal) - cyl->m_cylRadius;
                        if (depth <= m_tolerance) {
                            found = true;
                            corner.x += box->m_pos.x;
                            corner.y += box->m_pos.y;
                            corner.z += box->m_pos.z;
                            point.x = m_normal.x * depth;
                            point.y = m_normal.y * depth;
                            point.z = m_normal.z * depth;
                            point.x += corner.x;
                            point.y += corner.y;
                            point.z += corner.z;
                        }
                    } else {
                        corner.x += box->m_pos.x;
                        corner.y += box->m_pos.y;
                        corner.z += box->m_pos.z;
                        if (depth != -cyl->m_cylRadius) {
                            found = true;
                            m_normal.Scale(-1.0f / (depth + cyl->m_cylRadius));
                            point.x = m_normal.x * depth;
                            point.y = m_normal.y * depth;
                            point.z = m_normal.z * depth;
                            point.x += corner.x;
                            point.y += corner.y;
                            point.z += corner.z;
                            if (over > 0.0f) {
                                ScaleAdd(point, point, over * -Sign(h), cyl->m_axis);
                                m_normal.Sub(corner, point);
                                depth = Normalize(m_normal);
                            } else {
                                m_normal.Scale(-1.0f);
                            }
                        }
                    }
                    if (found) {
                        fn_80127E44(box, &corner, cyl, &point, &m_normal, depth);
                        found = false;
                    }
                }
            }
        }
    }
}

// 0x80126C14
// NONMATCHING: register allocation (97.7% under 1.2.5n)
void PhCollDetectSub::fn_80126C14(PhOBBox* box, PhCyl* cyl) {
    rmt::Vector cross;
    rmt::Vector edge;

    m_delta.Sub(cyl->m_pos, box->m_pos);
    for (int i = 0; i < 3; i++) {
        cross.CrossProduct(box->m_axes[i], cyl->m_axis);
        cross.Scale(box->m_halfExtents[i] * cyl->m_halfLength);
        float len = cross.MagnitudeSqr();
        if (len > 1e-6f) {
            float d = m_delta.DotProduct(cross);
            if (rmt::Abs(d) > 1e-6f) {
                len = PhSqrt(len);
                float inv = 1.0f / len;
                float dist = d * inv;
                for (int k = 0; k < 2; k++) {
                    box->GetEdge(&edge, i, k);
                    float pa = inv * edge.DotProduct(cross);
                    float sep = rmt::Abs(dist) - (cyl->m_cylRadius + rmt::Abs(pa));
                    float m = Max(rmt::Abs(pa), cyl->m_cylRadius);
                    if (rmt::Abs(pa) > 1e-6f && sep < m_tolerance && sep > -m) {
                        if (dist * pa < 0.0f) {
                            edge.Scale(-1.0f);
                        }
                        float t;
                        if (dist > 0.0f) {
                            t = -cyl->m_cylRadius * inv;
                        } else {
                            t = cyl->m_cylRadius * inv;
                        }
                        rmt::Vector p = cross * t;
                        fn_80125C8C(&edge, &box->m_axes[i], &p, &cyl->m_axis, &cross,
                                    box->m_halfExtents[i], cyl->m_halfLength, len, sep, box, cyl);
                    }
                }
            }
        }
    }
}

// 0x80126F84
// NONMATCHING: stack-slot layout only: p sits 4 bytes higher in target (99.8% under 1.2.5n)
bool PhCollDetectSub::fn_80126F84(PhOBBox* box, PhCyl* cyl) {
    rmt::Vector p;
    float depth;
    float h;
    rmt::Vector cross;
    int i;

    h = cyl->m_halfLength;
    p.x = cyl->m_axis.x * h;
    p.y = cyl->m_axis.y * h;
    p.z = cyl->m_axis.z * h;
    p.x += cyl->m_pos.x;
    p.y += cyl->m_pos.y;
    p.z += cyl->m_pos.z;
    if (fn_80126074(box, &p, &depth, false, cyl->m_cylRadius)) {
        return false;
    }
    h = -cyl->m_halfLength;
    p.x = cyl->m_axis.x * h;
    p.y = cyl->m_axis.y * h;
    p.z = cyl->m_axis.z * h;
    p.x += cyl->m_pos.x;
    p.y += cyl->m_pos.y;
    p.z += cyl->m_pos.z;
    if (fn_80126074(box, &p, &depth, false, cyl->m_cylRadius)) {
        return false;
    }
    float r = box->ProjectedRadius(cyl->m_axis);
    float d = m_delta.DotProduct(cyl->m_axis);
    r = cyl->m_halfLength + r;
    if (rmt::Abs(d) > m_tolerance + r) {
        return true;
    }
    for (i = 0; i < 3; i++) {
        float c = rmt::Abs(box->m_axes[i].DotProduct(cyl->m_axis));
        float s = rmt::Sqrt(1.0f - c * c);
        d = m_delta.DotProduct(box->m_axes[i]);
        r = box->m_halfExtents[i] + (c * cyl->m_halfLength + cyl->m_cylRadius * s);
        if (rmt::Abs(d) > m_tolerance + r) {
            return true;
        }
    }
    for (i = 0; i < 3; i++) {
        cross.CrossProduct(box->m_axes[i], cyl->m_axis);
        if (m_tolerance > 0.0f) {
            cross.Normalize();
        }
        float rb = box->ProjectedRadius(cross, i);
        d = m_delta.DotProduct(cross);
        r = cyl->m_cylRadius + rb;
        if (rmt::Abs(d) > m_tolerance + r) {
            return true;
        }
    }
    return false;
}

// 0x801272D0
void PhCollDetectSub::fn_801272D0(PhOBBox* box, PhCollEl* sphere, rmt::Vector* centre,
                                  float radius) {
    rmt::Vector p(*centre);
    float depth;

    if (fn_80126074(box, &p, &depth, true, radius)) {
        rmt::Vector n;
        n.Sub(p, *centre);
        rmt::Vector q;
        float len = Normalize(n);
        depth = len - radius;
        ScaleAdd(q, *centre, radius, n);
        fn_80127E10(m_data->fn_8012830C(box, &p, sphere, &q, &n, depth));
    }
}

// 0x80127468
// NONMATCHING: stack-slot layout only: the four Abs temps sit 4 bytes lower in target (one 4-byte slot is below them, ours above); frame and code identical
bool PhCollDetectSub::fn_80127468(PhCyl* a, PhCyl* b) {
    if (fn_801276CC(a, b, true, false)) {
        return false;
    }
    if (fn_801276CC(b, a, false, false)) {
        return false;
    }
    float c = rmt::Abs(a->m_axis.DotProduct(b->m_axis));
    float s = rmt::Sqrt(1.0f - c * c);
    float d = m_delta.DotProduct(a->m_axis);
    float r = a->m_halfLength + (c * b->m_halfLength + s * b->m_cylRadius);
    if (rmt::Abs(d) > m_tolerance + r) {
        return true;
    }
    d = m_delta.DotProduct(b->m_axis);
    r = b->m_halfLength + (c * a->m_halfLength + s * a->m_cylRadius);
    if (rmt::Abs(d) > m_tolerance + r) {
        return true;
    }
    rmt::Vector cross;
    cross.CrossProduct(a->m_axis, b->m_axis);
    float len = cross.Magnitude();
    d = m_delta.DotProduct(cross);
    r = a->m_cylRadius + b->m_cylRadius;
    if (rmt::Abs(d) > len * (m_tolerance + r)) {
        return true;
    }
    return false;
}

// 0x801276CC
bool PhCollDetectSub::fn_801276CC(PhCyl* a, PhCyl* b, bool flag, bool add) {
    rmt::Vector point1;
    rmt::Vector point0;
    rmt::Vector* p0;
    rmt::Vector* p1;
    rmt::Vector end;
    float distSq;
    bool found = false;

    if (add) {
        p0 = &point0;
        p1 = &point1;
    } else {
        p1 = 0;
        p0 = 0;
    }
    ScaleAdd(end, b->m_pos, b->m_halfLength, b->m_axis);
    m_delta.Sub(a->m_pos, end);
    distSq = m_delta.MagnitudeSqr();
    if (fn_8012793C(a, &end, &m_normal, &distSq, p0, p1, flag, b->m_cylRadius)) {
        found = true;
        if (add) {
            fn_80127E10(m_data->fn_8012830C(a, &point0, b, &point1, &m_normal, distSq));
        } else {
            return true;
        }
    }
    ScaleAdd(end, b->m_pos, -b->m_halfLength, b->m_axis);
    m_delta.Sub(a->m_pos, end);
    distSq = m_delta.MagnitudeSqr();
    if (fn_8012793C(a, &end, &m_normal, &distSq, p0, p1, flag, b->m_cylRadius)) {
        found = true;
        if (add) {
            fn_80127E10(m_data->fn_8012830C(a, &point0, b, &point1, &m_normal, distSq));
        } else {
            return true;
        }
    }
    return found;
}

// 0x8012793C
// NONMATCHING: frame 8 bytes larger in target, cyl->m_cylRadius cached early, *normal Normalize loads x,y,z (93.4% under 1.2.5n)
bool PhCollDetectSub::fn_8012793C(PhCyl* cyl, rmt::Vector* centre, rmt::Vector* normal,
                                  float* depth, rmt::Vector* point0, rmt::Vector* point1,
                                  bool flag, float radius) {
    bool result = false;
    float h = m_delta.DotProduct(cyl->m_axis);
    float r = *depth - h * h;
    if (rmt::Abs(h) < m_tolerance + (cyl->m_halfLength + radius) + cyl->m_cylRadius &&
        r < (m_tolerance + (cyl->m_cylRadius + radius)) * (m_tolerance + (cyl->m_cylRadius + radius))) {
        if (point0 == 0 || point1 == 0) {
            return true;
        }
        r = PhSqrt(r);
        if (!cyl->m_flat && rmt::Abs(h) >= cyl->m_halfLength) {
            if (!flag) {
                return false;
            }
            float t = -cyl->m_halfLength * Sign(h);
            ScaleAdd(*point0, cyl->m_pos, t, cyl->m_axis);
            normal->Sub(*point0, *centre);
            *depth = Normalize(*normal) - cyl->m_cylRadius - radius;
            if (*depth < m_tolerance) {
                result = true;
                ScaleAdd(*point0, *point0, -cyl->m_cylRadius, *normal);
                ScaleAdd(*point1, *point0, -*depth, *normal);
            }
        } else if (r > 1e-6f) {
            float s = -h;
            float ax = cyl->m_axis.x * s;
            float ay = cyl->m_axis.y * s;
            float az = cyl->m_axis.z * s;
            float d = r - cyl->m_cylRadius - radius;
            normal->x = m_delta.x + ax;
            normal->y = m_delta.y + ay;
            normal->z = m_delta.z + az;
            *depth = d;
            normal->Scale(1.0f / r);
            if (rmt::Abs(h) > cyl->m_halfLength) {
                float scale = cyl->m_halfLength / rmt::Abs(h);
                ax *= scale;
                ay *= scale;
                az *= scale;
            }
            float m = -cyl->m_cylRadius;
            point0->x = ax + normal->x * m;
            point0->y = ay + normal->y * m;
            point0->z = az + normal->z * m;
            *point0 += cyl->m_pos;
            if (rmt::Abs(h) <= cyl->m_halfLength) {
                result = true;
                ScaleAdd(*point1, *centre, radius, *normal);
            }
        }
    }
    return result;
}

// 0x80127E10
void PhCollDetectSub::fn_80127E10(PhContact* contact) {
    m_contactCount++;
    m_data->m_list4.Add(contact);
}

// 0x80127E44
void PhCollDetectSub::fn_80127E44(PhCollEl* el0, rmt::Vector* point0, PhCollEl* el1,
                                  rmt::Vector* point1, rmt::Vector* normal, float depth) {
    if (s_allContacts) {
        fn_80127E10(m_data->fn_8012830C(el0, point0, el1, point1, normal, depth));
    } else if (m_contact == 0) {
        m_contact = m_data->fn_8012830C(el0, point0, el1, point1, normal, depth);
    } else if (rmt::Abs(m_contact->m_normal.DotProduct(*normal)) < 0.7f) {
        if (m_contact->m_depth < depth) {
            m_contact->Set(el0, point0, el1, point1, normal, depth);
        }
    } else {
        fn_80127E10(m_data->fn_8012830C(el0, point0, el1, point1, normal, depth));
    }
}

PhCollisionList* PhCollData::s_freeContacts;

// 0x80127F44
PhCollData::PhCollData() : m_list4(2), m_list18(2) {}

// @rename 0x80127FC8 __dt__15PhCollisionListFv

// 0x8012802C
// NONMATCHING: frame 0x60 vs 0x70 (four 4-byte slots missing; Get(i)/operator[] swaps change code, not the frame); code otherwise identical
PhCollData::~PhCollData() {
    if (m_list18.GetCount() > 0) {
        for (int i = 0; i < m_list18.GetCount(); i++) {
            delete m_list18[i];
        }
        m_list18.Clear();
    }
    if (m_list4.GetCount() > 0) {
        for (int i = 0; i < m_list4.GetCount(); i++) {
            delete m_list4[i];
        }
        m_list4.Clear();
    }
    if (s_freeContacts != 0 && s_freeContacts->GetCount() > 0) {
        for (int i = 0; i < s_freeContacts->GetCount(); i++) {
            delete (*s_freeContacts)[i];
        }
        s_freeContacts->Clear();
        delete s_freeContacts;
        s_freeContacts = 0;
    }
}

// 0x80128240
void PhCollData::fn_80128240() {
    m_list18.Append(&m_list4);
    m_list4.Clear();
}

// 0x8012827C
void PhCollData::fn_8012827C() {
    if (m_list18.m_count > 0) {
        s_freeContacts->Append(&m_list18);
        m_list18.Clear();
    }
}

// 0x801282C4
void PhCollData::fn_801282C4() {
    if (m_list4.m_count > 0) {
        s_freeContacts->Append(&m_list4);
        m_list4.Clear();
    }
}

// 0x8012830C
PhContact* PhCollData::fn_8012830C(PhCollEl* el0, rmt::Vector* point0, PhCollEl* el1,
                                   rmt::Vector* point1, rmt::Vector* normal, float depth) {
    PhContact* contact;
    rmt::Vector unused[4]; // never touched; the original frame has these 0x30 bytes (see DECOMP.md: unused arrays stay in the frame)
    if (s_freeContacts == 0) {
        s_freeContacts = new PhCollisionList(10);
    }
    if (s_freeContacts->m_count > 0) {
        int last = s_freeContacts->m_count - 1;
        contact = (PhContact*)s_freeContacts->m_data[last];
        s_freeContacts->RemoveAt(last);
        contact->Set(el0, point0, el1, point1, normal, depth);
    } else {
        contact = new PhContact(el0, point0, el1, point1, normal, depth);
    }
    return contact;
}

// (merged from game/PhCollData.cpp)
// @rename 0x8012802C __dt__10PhCollDataFv
// @rename 0x80128240 fn_80128240__10PhCollDataFv
// @rename 0x8012827C fn_8012827C__10PhCollDataFv
// @rename 0x801282C4 fn_801282C4__10PhCollDataFv
// @rename 0x8012830C fn_8012830C__10PhCollDataFP8PhCollElPQ23rmt6VectorP8PhCollElPQ23rmt6VectorPQ23rmt6Vectorf
// @rename 0x8013BE34 __dt__8PhSymMatFv
// @rename 0x8013F83C __ct__9VoidPListFi
// @rename 0x8013F894 __dt__9VoidPListFv
// @data 0x802A9854 s_freeContacts__10PhCollData
