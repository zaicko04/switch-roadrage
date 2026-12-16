// UNIT-NOTE: the PhDOFData TU: .text 0x8012D808-0x8012FD3C, .data 0x8024BF68-0x8024C100,
// .sdata 0x802A4FB0-0x802A4FD7, .sdata2 0x802AB668-0x802AB68F (PhDOFData, PhOneDOFData,
// PhThreeDOFData). Built -O4,p with GC/1.2.5n, no fused multiply-add, no static constructors.

extern "C" float sqrtf(float x);

// TODO(header): PhVector (pure3d physics vector; copies component-wise)
#ifndef GAME_PHVECTOR_TODO
#define GAME_PHVECTOR_TODO
class PhVector {
public:
    PhVector() {}
    PhVector(float x_, float y_, float z_) : x(x_), y(y_), z(z_) {}
    PhVector(const PhVector& v) : x(v.x), y(v.y), z(v.z) {}
    PhVector& operator=(const PhVector& v) {
        x = v.x;
        y = v.y;
        z = v.z;
        return *this;
    }
    float x, y, z;
};
#endif
// end TODO(header)
inline float PhVectorDot(const PhVector& a, const PhVector& b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}
// Square through a local (the extra slot the original's frame has); rmt::Sqr has none.
inline float PhSqr(float f) {
    float r = f * f;
    return r;
}
inline PhVector operator+(const PhVector& a, const PhVector& b) {
    return PhVector(a.x + b.x, a.y + b.y, a.z + b.z);
}
inline PhVector operator-(const PhVector& a, const PhVector& b) {
    return PhVector(a.x - b.x, a.y - b.y, a.z - b.z);
}
inline PhVector operator*(const PhVector& a, float f) {
    return PhVector(a.x * f, a.y * f, a.z * f);
}
inline void operator+=(PhVector& a, const PhVector& b) {
    a.x += b.x;
    a.y += b.y;
    a.z += b.z;
}
inline void operator*=(PhVector& a, float f) {
    a.x *= f;
    a.y *= f;
    a.z *= f;
}
// end TODO(header)


#include "game/PhOneDOFData.h"
#include "msl/math.h" // MSL float math (fn_801034A4 sinf & co.)
#include "game/PhSubSTreeObj.h"

// TODO(header): radmath / physics helpers in other units
void fn_80122020(const rmt::Vector* w, rmt::Matrix* m, float maxStep); // integrate rotation (game/unk_80122020.cpp)
// end TODO(header)

float PhDOFData::s_maxRotStep = 0.5f;
float PhDOFData::s_minMotion = 0.0001f;
float PhDOFData::s_maxTwist = 1.5f;
float PhDOFData::s_maxVel = 20.0f;
float PhDOFData::s_maxVelSqr = 400.0f;
bool PhDOFData::s_correctLimits = true;
float PhDOFData::s_limitGain = 0.01f;
float PhDOFData::s_posSmooth = 0.01f;
float PhDOFData::s_velSmooth = 0.01f;
float PhDOFData::s_minLimit = 0.1f;

inline float PhSign(float v) {
    float sign = 0.0f;
    if (v < 0.0f) {
        sign = -1.0f;
    } else if (v > 0.0f) {
        sign = 1.0f;
    }
    return sign;
}

// Keeps a joint limit away from zero.
inline float PhDOFLimit(float v) {
    float min = PhDOFData::s_minLimit;
    float result = v;
    if (PhAbs(v) < min) {
        result = 2.0f * min * PhSign(v);
    }
    return result;
}

// 0x8012D808
// NONMATCHING: frame 0x28 vs 0x30, PhAbs slots 0x1c/0x20 vs 0x24/0x28 (one more inline slot below them; ~25 helper/local variants tried)
void PhDOFData::SetUpperLimit(float v) {
    m_upper = PhDOFLimit(v);
}

// 0x8012D860
// NONMATCHING: frame 0x28 vs 0x30, PhAbs slots (see SetUpperLimit)
void PhDOFData::SetLowerLimit(float v) {
    m_lower = PhDOFLimit(v);
}

// 0x8012D8B8
// NONMATCHING: frame size / PhAbs slots (see SetUpperLimit)
void PhThreeDOFData::SetLowerLimit(float v) {
    m_lower = PhDOFLimit(v);
    m_lower = PhDOFLimit(v);
    if (m_upper == m_lower && m_upper > 0.0f) {
        m_limited = false;
    }
    m_lower = -m_upper;
}

// 0x8012D990
// NONMATCHING: frame size / PhAbs slots (see SetUpperLimit)
void PhOneDOFData::SetLowerLimit(float v) {
    m_lower = PhDOFLimit(v);
    if (m_upper == m_lower && m_upper > 0.0f) {
        m_limited = false;
        SetAxis(PhVector(0.0f, 0.0f, 1.0f));
        m_lower = -m_upper;
    }
}

// 0x8012DA50
void PhDOFData::Reset() {
    m_resting = true;
    m_angle = 0.0f;
    m_fixed = false;
}

// 0x8012DA6C
void PhDOFData::SetFixed(bool fixed) {
    m_fixed = fixed;
}

// 0x8012DA74
void PhDOFData::Setup(PhSubSTreeObj* link) {
    if (!m_limited) {
        m_angle = GetPosMagnitude();
    } else {
        m_angle = PhVectorDot((PhVector&)link->m_center, (PhVector&)link->GetParentSub()->m_center) /
                  (link->m_centerDist * link->m_parent->m_centerDist);
        m_angle = fn_80102EF4(m_angle);
        if (PhAbs(m_angle) < s_minLimit) {
            m_angle = 0.0f;
        }
    }
}

// 0x8012DB40
PhOneDOFData::PhOneDOFData(const PhVector& axis) {
    m_numDOF = 1;
    Reset();
    SetAxis(axis);
}

// 0x8012DBD0
PhDOFData::~PhDOFData() {}

// 0x8012DC1C
PhDOFData* PhOneDOFData::Clone() {
    PhOneDOFData* copy = new PhOneDOFData(m_localAxis);
    *copy = *this;
    return copy;
}

// 0x8012DD5C
void PhOneDOFData::Reset() {
    PhDOFData::Reset();
    m_pos = 0.0f;
    m_prevPos = 0.0f;
    m_fixedPos = 0.0f;
    m_vel = 0.0f;
    m_prevVel = 0.0f;
}

// 0x8012DD8C
void PhOneDOFData::SetFixed(bool fixed) {
    m_fixed = fixed;
    if (m_fixed) {
        ClearVelocity();
        m_fixedPos = m_pos;
    } else {
        m_fixedPos = 0.0f;
    }
}

// 0x8012DDEC
void PhOneDOFData::ClearVelocity() {
    m_vel = 0.0f;
}

// 0x8012DDF8
void PhOneDOFData::AddImpulse(const PhVector* v) {
    m_vel += PhVectorDot(*v, m_axis);
    m_resting = false;
}

// 0x8012DE3C
void PhOneDOFData::ApplyImpulse() {
    m_vel += m_impulse;
    m_resting = false;
}

// 0x8012DE58
void PhOneDOFData::Update(float damping, float scale) {
    m_vel += s_velSmooth * (m_prevVel - m_vel);
    m_pos += s_posSmooth * (m_prevPos - m_pos);
    m_vel *= scale;
    m_pos -= m_fixedPos;
    static float s_minPos = 0.01f;
    if (s_minPos > (1.0f - damping) * PhAbs(m_pos)) {
        m_pos *= damping;
    } else {
        m_pos *= 1.0f - s_minPos / PhAbs(m_pos);
    }
    m_pos += m_fixedPos;
    m_prevPos = m_pos;
    m_prevVel = m_vel;
}

// 0x8012DF60
void PhOneDOFData::ScaleVelocity(float f, const PhVector* in, PhVector* out) {
    ProjectVelocity(in, out);
    out->x *= f;
    out->y *= f;
    out->z *= f;
}

// 0x8012DFC8
void PhOneDOFData::ProjectVelocity(const PhVector* in, PhVector* out) {
    float d = -PhVectorDot(*in, m_axis);
    out->x = in->x + m_axis.x * d;
    out->y = in->y + m_axis.y * d;
    out->z = in->z + m_axis.z * d;
}

// 0x8012E030
float PhOneDOFData::GetImpulseScale(float dt, PhVector* v) {
    float d = PhVectorDot(*v, m_axis);
    if (0.0f == d) {
        return 1.0f;
    }
    return GetScale(d, dt);
}

// 0x8012E094
float PhOneDOFData::GetScale(float impulse, float dt) {
    float vel = m_resting ? 0.0f : m_vel;
    float newVel = vel + impulse;
    if (!m_resting && ClampToLimits(m_angle + newVel * dt, &impulse)) {
        return 0.0f;
    }
    float scale = 1.0f;
    float max = s_maxVel;
    if (PhAbs(newVel) > max) {
        if (newVel < 0.0f) {
            max = -max;
        }
        scale = (max - vel) / impulse;
        if (scale < 0.0f) {
            scale = 0.0f;
        } else if (scale > 1.0f) {
            scale = 1.0f;
        }
    }
    return scale;
}

// 0x8012E174
void PhOneDOFData::Integrate(float dt, rmt::Matrix* m, PhSubSTreeObj* link) {
    if (m_resting) {
        return;
    }
    m_pos += m_vel * dt;
    if (PhAbs(m_pos) > s_minMotion) {
        if (m_limited) {
            float range = m_upper - m_lower;
            if (m_pos > range || m_pos < -range) {
                m_pos *= 1.0f - s_limitGain;
            }
        } else {
            if (m_pos > m_upper || m_pos < -m_lower) {
                m_pos *= 1.0f - s_limitGain;
            }
        }
        float pos = m_pos;
        PhVector w;
        w.x = m_axis.x * pos;
        w.y = m_axis.y * pos;
        w.z = m_axis.z * pos;
        fn_80122020((const rmt::Vector*)&w, m, s_maxRotStep);
        link->fn_80138F5C(*m);
        Constrain(dt, link);
    } else {
        Reset();
    }
}

// 0x8012E380
void PhOneDOFData::SetAxis(const PhVector& axis) {
    m_localAxis = axis;
    m_axis = axis;
}

// 0x8012E3B4
void PhOneDOFData::Setup(PhSubSTreeObj* link) {
    if (m_limited) {
        PhDOFData::Setup(link);
        PhVector c;
        ((rmt::Vector*)&c)->CrossProduct(link->m_parent->m_center, link->m_center);
        if (PhVectorDot(m_axis, c) <= 0.0f) {
            m_angle = -m_angle;
        }
    } else {
        m_angle = GetPosMagnitude();
    }
}

// 0x8012E508
float PhOneDOFData::GetPosMagnitude() {
    return PhAbs(m_pos);
}

// 0x8012E52C
void PhOneDOFData::Constrain(float dt, PhSubSTreeObj* link) {
    Setup(link);
    float scale = GetScale(0.0f, dt);
    if (scale < 1.0f) {
        m_vel *= scale;
        if (s_correctLimits) {
            if (m_angle > m_upper) {
                m_pos -= s_limitGain * (m_angle - m_upper);
                m_angle = m_upper;
            } else if (m_angle < m_lower) {
                m_pos -= s_limitGain * (m_angle - m_lower);
                m_angle = m_lower;
            }
        }
    }
}

// 0x8012E604
bool PhOneDOFData::ClampToLimits(float angle, float* impulse) {
    bool clamped = false;
    if (angle > m_upper) {
        if (*impulse > 0.0f) {
            *impulse = 0.0f;
        }
        clamped = true;
    } else if (angle < m_lower) {
        if (*impulse < 0.0f) {
            *impulse = 0.0f;
        }
        clamped = true;
    }
    return clamped;
}

// 0x8012E65C
PhThreeDOFData::PhThreeDOFData() {
    m_twist = 0.0f;
    m_numDOF = 3;
    Reset();
}

// 0x8012E6DC
PhDOFData* PhThreeDOFData::Clone() {
    PhThreeDOFData* copy = new PhThreeDOFData();
    *copy = *this;
    return copy;
}

// 0x8012E874
void PhThreeDOFData::Reset() {
    PhDOFData::Reset();
    m_pos.x = 0.0f;
    m_pos.y = 0.0f;
    m_pos.z = 0.0f;
    m_prevPos.x = 0.0f;
    m_prevPos.y = 0.0f;
    m_prevPos.z = 0.0f;
    m_fixedPos.x = 0.0f;
    m_fixedPos.y = 0.0f;
    m_fixedPos.z = 0.0f;
    m_vel.x = 0.0f;
    m_vel.y = 0.0f;
    m_vel.z = 0.0f;
    m_prevVel.x = 0.0f;
    m_prevVel.y = 0.0f;
    m_prevVel.z = 0.0f;
    m_bendAxis.x = 0.0f;
    m_bendAxis.y = 0.0f;
    m_bendAxis.z = 0.0f;
    m_twistAxis.x = 0.0f;
    m_twistAxis.y = 0.0f;
    m_twistAxis.z = 0.0f;
    m_twist = 0.0f;
}

// 0x8012E8E8
void PhThreeDOFData::SetFixed(bool fixed) {
    m_fixed = fixed;
    if (m_fixed) {
        m_fixedPos = m_pos;
        ClearVelocity();
    } else {
        m_fixedPos.x = 0.0f;
        m_fixedPos.y = 0.0f;
        m_fixedPos.z = 0.0f;
    }
}

// 0x8012E950
void PhThreeDOFData::ClearVelocity() {
    m_vel.x = 0.0f;
    m_vel.y = 0.0f;
    m_vel.z = 0.0f;
}

// 0x8012E964
void PhThreeDOFData::AddImpulse(const PhVector* v) {
    m_vel.x += v->x;
    m_vel.y += v->y;
    m_vel.z += v->z;
    m_resting = false;
}

// 0x8012E9A0
void PhThreeDOFData::GetAxis(PhVector* out, const PhVector* a, PhSubSTreeObj* link) {
    ((rmt::Vector*)out)->CrossProduct(*(const rmt::Vector*)a, link->m_center);
    ((rmt::Vector*)out)->Normalize();
}

// 0x8012E9E0
void PhThreeDOFData::ApplyImpulse() {
    m_vel.x += m_impulse.x;
    m_vel.y += m_impulse.y;
    m_vel.z += m_impulse.z;
    m_resting = false;
}

// 0x8012EA1C
// NONMATCHING: float scheduling/regalloc in the smoothing block (frame now right, 93.7%)
void PhThreeDOFData::Update(float damping, float scale) {
    PhVector d;
    d.x = m_prevVel.x - m_vel.x;
    d.y = m_prevVel.y - m_vel.y;
    d.z = m_prevVel.z - m_vel.z;
    float k = s_velSmooth;
    m_vel.x += d.x * k;
    m_vel.y += d.y * k;
    m_vel.z += d.z * k;
    d.x = m_prevPos.x - m_pos.x;
    d.y = m_prevPos.y - m_pos.y;
    d.z = m_prevPos.z - m_pos.z;
    k = s_posSmooth;
    m_pos.x += d.x * k;
    m_pos.y += d.y * k;
    m_pos.z += d.z * k;
    m_vel.x *= scale;
    m_vel.y *= scale;
    m_vel.z *= scale;
    m_pos.x -= m_fixedPos.x;
    m_pos.y -= m_fixedPos.y;
    m_pos.z -= m_fixedPos.z;
    static float s_minPosSqr = 0.0001f;
    float magSqr = m_pos.x * m_pos.x + m_pos.y * m_pos.y + m_pos.z * m_pos.z;
    float keep = 1.0f - damping;
    if (s_minPosSqr > magSqr * (keep * keep)) {
        m_pos.x *= damping;
        m_pos.y *= damping;
        m_pos.z *= damping;
    } else {
        float f = 1.0f - sqrtf(s_minPosSqr / magSqr);
        m_pos.x *= f;
        m_pos.y *= f;
        m_pos.z *= f;
    }
    m_pos.x += m_fixedPos.x;
    m_pos.y += m_fixedPos.y;
    m_pos.z += m_fixedPos.z;
    m_prevPos = m_pos;
    m_prevVel = m_vel;
}

// 0x8012EC54
// NONMATCHING: frame 0x80 vs 0x88 (8 bytes of inline slots missing) and the two dot products interleave in the target (90.6%)
float PhThreeDOFData::GetImpulseScale(float dt, PhVector* v) {
    PhVector total = *v;
    PhVector vel;
    if (m_resting) {
        vel.x = 0.0f;
        vel.y = vel.x;
        vel.z = vel.x;
    } else {
        vel = m_vel;
        total.x += vel.x;
        total.y += vel.y;
        total.z += vel.z;
    }
    float twist = PhVectorDot(total, m_twistAxis);
    float bend = PhVectorDot(*v, m_bendAxis);
    if (ClampToLimits(m_angle + bend * dt, m_twist + dt * twist, v)) {
        if (PhVectorDot(*v, *v) < 0.000001f) {
            return 0.0f;
        }
    }
    float scale = 1.0f;
    float max = s_maxVelSqr;
    if (PhVectorDot(total, total) > max && bend > 0.000001f) {
        GetScale(v, PhVectorDot(vel, *v), PhVectorDot(vel, vel), max, &scale);
    }
    return scale;
}

// 0x8012EE30
// NONMATCHING: float regalloc: (bb - maxSqr) gets f5 in the target, f0 here (frame right, 98.4%)
void PhThreeDOFData::GetScale(const PhVector* v, float vb, float bb, float maxSqr, float* out) {
    if (bb > maxSqr && vb > 0.0f) {
        *out = 0.0f;
        return;
    }
    float b = 2.0f * vb;
    float vv = PhVectorDot(*v, *v);
    *out = PhSqr(b) - 4.0f * vv * (bb - maxSqr);
    if (*out >= 0.0f) {
        *out = sqrtf(*out);
        *out = *out > 0.0f ? *out - b : -*out - b;
        if (*out < 0.0f) {
            *out = 0.0f;
        } else {
            *out = *out / (2.0f * vv);
        }
        if (*out > 1.0f) {
            *out = 1.0f;
        }
    } else {
        *out = 0.0f;
    }
}

// 0x8012EF4C
void PhThreeDOFData::Transform(rmt::Matrix* m) {
    if (!m_resting) {
        m->Rotate(*(const rmt::Vector*)&m_pos, (rmt::Vector*)&m_pos);
        m->Rotate(*(const rmt::Vector*)&m_vel, (rmt::Vector*)&m_vel);
        if (m_fixed) {
            m->Rotate(*(const rmt::Vector*)&m_fixedPos, (rmt::Vector*)&m_fixedPos);
        }
    }
}

// 0x8012EFC8
void PhThreeDOFData::Integrate(float dt, rmt::Matrix* m, PhSubSTreeObj* link) {
    if (m_resting) {
        return;
    }
    m_pos.x += m_vel.x * dt;
    m_pos.y += m_vel.y * dt;
    m_pos.z += m_vel.z * dt;
    float magSqr = PhVectorDot(m_pos, m_pos);
    if (magSqr > PhSqr(s_minMotion)) {
        float range = m_upper - m_lower;
        if (magSqr > rmt::Sqr(range)) {
            m_pos *= 1.0f - s_limitGain;
        }
        fn_80122020((const rmt::Vector*)&m_pos, m, s_maxRotStep);
        link->fn_80138F5C(*m);
        Constrain(dt, link);
    } else {
        Reset();
    }
}

// 0x8012F1A4
void PhThreeDOFData::Setup(PhSubSTreeObj* link) {
    PhDOFData::Setup(link);
    if (m_limited) {
        static PhVector s_up(0.0f, 1.0f, 0.0f);
        PhSubSTreeObj* parent = link->m_parent;
        float inv = 1.0f / parent->m_centerDist;
        PhVector& dir = (PhVector&)parent->m_center;
        m_twistAxis.x = dir.x * inv;
        m_twistAxis.y = dir.y * inv;
        m_twistAxis.z = dir.z * inv;
        m_twist = PhVectorDot(m_pos, m_twistAxis);
        ((rmt::Vector*)&m_bendAxis)->CrossProduct(link->m_parent->m_center, link->m_center);
        ((rmt::Vector*)&m_bendAxis)->Normalize();
        PhVector up;
        link->m_parent->m_matrix.Rotate(*(const rmt::Vector*)&s_up, (rmt::Vector*)&up);
        if (PhVectorDot(up, m_bendAxis) < 0.0f) {
            m_bendAxis.x *= -1.0f;
            m_bendAxis.y *= -1.0f;
            m_bendAxis.z *= -1.0f;
        }
        if (PhVectorDot(m_pos, m_bendAxis) < 0.0f) {
            m_angle = -m_angle;
        }
    } else {
        float inv = 1.0f / link->m_centerDist;
        m_twistAxis.x = link->m_center.x * inv;
        m_twistAxis.y = link->m_center.y * inv;
        m_twistAxis.z = link->m_center.z * inv;
        m_twist = PhVectorDot(m_pos, m_twistAxis);
        float d = -m_twist;
        m_bendAxis.x = m_pos.x + m_twistAxis.x * d;
        m_bendAxis.y = m_pos.y + m_twistAxis.y * d;
        m_bendAxis.z = m_pos.z + m_twistAxis.z * d;
        ((rmt::Vector*)&m_bendAxis)->Normalize();
    }
}

// 0x8012F4A8
void PhThreeDOFData::Constrain(float dt, PhSubSTreeObj* link) {
    Setup(link);
    PhVector zero(0.0f, 0.0f, 0.0f);
    float scale = GetImpulseScale(dt, &zero);
    if (scale < 1.0f) {
        m_vel.x *= scale;
        m_vel.y *= scale;
        m_vel.z *= scale;
        if (s_correctLimits) {
            float max = s_maxTwist;
            if (PhAbs(m_twist) > max) {
                float over = m_twist;
                if (over > 0.0f) {
                    over -= max;
                } else {
                    over += max;
                }
                float c = over * s_limitGain;
                over = -c;
                m_pos.x += m_twistAxis.x * over;
                m_pos.y += m_twistAxis.y * over;
                m_pos.z += m_twistAxis.z * over;
                m_twist -= c;
            }
            if (PhAbs(m_angle) > m_upper) {
                max = m_upper;
                float over = m_angle;
                if (over > 0.0f) {
                    over -= max;
                } else {
                    over += max;
                }
                float c = over * s_limitGain;
                over = -c;
                m_pos.x += m_bendAxis.x * over;
                m_pos.y += m_bendAxis.y * over;
                m_pos.z += m_bendAxis.z * over;
                m_angle -= c;
            }
        }
    }
}

// 0x8012F67C
bool PhThreeDOFData::ClampToLimits(float bend, float twist, PhVector* v) {
    bool clamped = false;
    if (PhAbs(twist) > s_maxTwist || bend >= m_upper || bend <= m_lower) {
        bool twistHit = false;
        bool bendHit = false;
        float vt = PhVectorDot(*v, m_twistAxis);
        float vb = PhVectorDot(*v, m_bendAxis);
        if (PhAbs(twist) > s_maxTwist && vt * twist >= 0.0f) {
            clamped = true;
            twistHit = true;
        }
        if (bend >= m_upper && vb >= 0.0f) {
            clamped = true;
            bendHit = true;
        } else if (bend <= m_lower && vb <= 0.0f) {
            clamped = true;
            bendHit = true;
        }
        static float s_bounce = 0.5f;
        if (twistHit && bendHit) {
            v->x = 0.0f;
            v->y = 0.0f;
            v->z = 0.0f;
        } else if (twistHit) {
            float d = -vt * s_bounce;
            v->x += m_twistAxis.x * d;
            v->y += m_twistAxis.y * d;
            v->z += m_twistAxis.z * d;
        } else if (bendHit) {
            float d = -vb * s_bounce;
            v->x += m_bendAxis.x * d;
            v->y += m_bendAxis.y * d;
            v->z += m_bendAxis.z * d;
        }
    }
    return clamped;
}

// 0x8012F894
void PhOneDOFData::Write(float** p) {
    **p = m_pos;
    (*p)++;
}

// fabs that masks its own argument slot (PhAbs uses a second one)
inline float PhAbsInPlace(float f) {
    *(int*)&f &= 0x7FFFFFFF;
    return f;
}

// 0x8012F8B0
void PhOneDOFData::Read(rmt::Matrix* m, rmt::Matrix* out, float** p) {
    float angle = **p;
    (*p)++;
    if (PhAbsInPlace(angle) > s_minMotion) {
        PhVector w;
        m->Rotate(*(const rmt::Vector*)&m_localAxis, (rmt::Vector*)&w);
        w.x *= angle;
        w.y *= angle;
        w.z *= angle;
        fn_80122020((const rmt::Vector*)&w, out, s_maxRotStep);
    }
}

// 0x8012F958
void PhThreeDOFData::Write(float** p) {
    **p = m_pos.x;
    (*p)++;
    **p = m_pos.y;
    (*p)++;
    **p = m_pos.z;
    (*p)++;
}

// 0x8012F9A4
void PhThreeDOFData::Read(rmt::Matrix* m, rmt::Matrix* out, float** p) {
    PhVector w;
    w.x = **p;
    (*p)++;
    w.y = **p;
    (*p)++;
    w.z = **p;
    (*p)++;
    if (PhVectorDot(w, w) > rmt::Sqr(s_minMotion)) {
        fn_80122020((const rmt::Vector*)&w, out, s_maxRotStep);
    }
}

// Inline virtuals emitted weak at the end of the TU, in vtable order.
// @rename 0x8012FA48 __dt__14PhThreeDOFDataFv
// @rename 0x8012FAA4 ClearImpulse__14PhThreeDOFDataFv
// @rename 0x8012FAB8 GetVelocity__14PhThreeDOFDataFP8PhVector
// @rename 0x8012FAD4 SetImpulse__14PhThreeDOFDataFPC8PhVector
// @rename 0x8012FAF0 GetImpulse__14PhThreeDOFDataFP8PhVector
// @rename 0x8012FB0C ScaleVelocity__14PhThreeDOFDataFfPC8PhVectorP8PhVector
// @rename 0x8012FB34 ProjectVelocity__14PhThreeDOFDataFPC8PhVectorP8PhVector
// @rename 0x8012FB50 TransformAxis__14PhThreeDOFDataFPQ23rmt6Matrix
// @rename 0x8012FB54 GetPosMagnitude__14PhThreeDOFDataFv
// @rename 0x8012FB94 GetVelMagnitude__14PhThreeDOFDataFv
// @rename 0x8012FBD4 __dt__12PhOneDOFDataFv
// @rename 0x8012FC30 ClearImpulse__12PhOneDOFDataFv
// @rename 0x8012FC3C GetVelocity__12PhOneDOFDataFP8PhVector
// @rename 0x8012FC68 SetImpulse__12PhOneDOFDataFPC8PhVector
// @rename 0x8012FC9C GetImpulse__12PhOneDOFDataFP8PhVector
// @rename 0x8012FCC8 GetAxis__12PhOneDOFDataFP8PhVectorPC8PhVectorP13PhSubSTreeObj
// @rename 0x8012FCE4 Transform__12PhOneDOFDataFPQ23rmt6Matrix
// @rename 0x8012FCE8 TransformAxis__12PhOneDOFDataFPQ23rmt6Matrix
// @rename 0x8012FD18 GetVelMagnitude__12PhOneDOFDataFv
