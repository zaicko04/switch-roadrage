#ifndef GAME_PHONEDOFDATA_H
#define GAME_PHONEDOFDATA_H

// Joint degrees of freedom of the physics skeleton (game/PhOneDOFData.cpp, TU 0x8012D808-
// 0x8012FD3C). PhOneDOFData is a hinge (an angle about one axis), PhThreeDOFData a ball joint
// (a rotation vector). Slot names are from behaviour.

#include "radmath/matrix.hpp"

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

// TODO(header): PhAbs (pure3d physics maths: fabs by masking the sign bit)
#ifndef GAME_PHABS_TODO
#define GAME_PHABS_TODO
inline float PhAbs(float f) {
    int bits = *(int*)&f & 0x7FFFFFFF;
    return *(float*)&bits;
}
#endif
// end TODO(header)

// The skeleton link a DOF joins to its parent is the joint itself (game/PhSubSTreeObj.h, which
// includes this header).
class PhSubSTreeObj;
typedef PhSubSTreeObj PhDOFLink; // old name, still used by game/PhSubSTreeObj.cpp: remove

// vtable 0x8024C08C (pure virtuals are null slots)
class PhDOFData {
public:
    PhDOFData() : m_angle(0.0f), m_numDOF(0), m_limited(true) {}
    virtual ~PhDOFData();                                                        // 0x08
    virtual PhDOFData* Clone() = 0;                                              // 0x0C
    virtual void Write(float** p) = 0;                                           // 0x10
    virtual void Read(rmt::Matrix* m, rmt::Matrix* out, float** p) = 0;          // 0x14
    virtual void Reset();                                                        // 0x18
    virtual void Update(float damping, float scale) = 0;                         // 0x1C
    virtual void ApplyImpulse() = 0;                                             // 0x20
    virtual void ClearImpulse() = 0;                                             // 0x24
    virtual void ClearVelocity() = 0;                                            // 0x28
    virtual void GetVelocity(PhVector* out) = 0;                                 // 0x2C
    virtual void SetImpulse(const PhVector* v) = 0;                              // 0x30
    virtual void GetImpulse(PhVector* out) = 0;                                  // 0x34
    virtual void GetAxis(PhVector* out, const PhVector* a, PhSubSTreeObj* link) = 0; // 0x38
    virtual void ScaleVelocity(float f, const PhVector* in, PhVector* out) = 0;  // 0x3C
    virtual void ProjectVelocity(const PhVector* in, PhVector* out) = 0;         // 0x40
    virtual float GetImpulseScale(float dt, PhVector* v) = 0;                    // 0x44
    virtual void Transform(rmt::Matrix* m) = 0;                                  // 0x48
    virtual void TransformAxis(rmt::Matrix* m) = 0;                              // 0x4C
    virtual void Integrate(float dt, rmt::Matrix* m, PhSubSTreeObj* link) = 0;       // 0x50
    virtual void AddImpulse(const PhVector* v) = 0;                              // 0x54
    virtual float GetPosMagnitude() = 0;                                         // 0x58
    virtual float GetVelMagnitude() = 0;                                         // 0x5C
    virtual void SetLowerLimit(float v);                                         // 0x60
    virtual void Setup(PhSubSTreeObj* link);                                         // 0x64
    virtual void Constrain(float dt, PhSubSTreeObj* link) = 0;                       // 0x68
    virtual void SetFixed(bool fixed);                                           // 0x6C

    void SetUpperLimit(float v);

    static float s_maxRotStep;   // 0x802A4FB0
    static float s_minMotion;    // 0x802A4FB4
    static float s_maxTwist;     // 0x802A4FB8
    static float s_maxVel;       // 0x802A4FBC
    static float s_maxVelSqr;    // 0x802A4FC0
    static bool s_correctLimits; // 0x802A4FC4
    static float s_limitGain;    // 0x802A4FC8
    static float s_posSmooth;    // 0x802A4FCC
    static float s_velSmooth;    // 0x802A4FD0
    static float s_minLimit;     // 0x802A4FD4

    float m_upper;      // 0x04
    float m_lower;      // 0x08
    float m_angle;      // 0x0C
    int m_numDOF;       // 0x10
    bool m_resting;     // 0x14
    bool m_limited;     // 0x15
    bool m_fixed;       // 0x16
#ifdef PORT
    // 0x17-0x18 is tail padding: CodeWarrior never reuses it, GCC would.
    unsigned char port_tail17[1];
#endif
};

// vtable 0x8024C01C, size 0x48
class PhOneDOFData : public PhDOFData {
public:
    PhOneDOFData(const PhVector& axis);
    virtual ~PhOneDOFData() {}
    virtual PhDOFData* Clone();
    virtual void Write(float** p);
    virtual void Read(rmt::Matrix* m, rmt::Matrix* out, float** p);
    virtual void Reset();
    virtual void Update(float damping, float scale);
    virtual void ApplyImpulse();
    virtual void ClearImpulse() { m_impulse = 0.0f; }
    virtual void ClearVelocity();
    virtual void GetVelocity(PhVector* out) {
        float v = m_vel;
        out->x = m_axis.x * v;
        out->y = m_axis.y * v;
        out->z = m_axis.z * v;
    }
    virtual void SetImpulse(const PhVector* v) {
        m_impulse = v->x * m_axis.x + v->y * m_axis.y + v->z * m_axis.z;
    }
    virtual void GetImpulse(PhVector* out) {
        float v = m_impulse;
        out->x = m_axis.x * v;
        out->y = m_axis.y * v;
        out->z = m_axis.z * v;
    }
    virtual void GetAxis(PhVector* out, const PhVector* a, PhSubSTreeObj* link) { *out = m_axis; }
    virtual void ScaleVelocity(float f, const PhVector* in, PhVector* out);
    virtual void ProjectVelocity(const PhVector* in, PhVector* out);
    virtual float GetImpulseScale(float dt, PhVector* v);
    virtual void Transform(rmt::Matrix* m) {}
    virtual void TransformAxis(rmt::Matrix* m) { m->Rotate(*(const rmt::Vector*)&m_localAxis, (rmt::Vector*)&m_axis); }
    virtual void Integrate(float dt, rmt::Matrix* m, PhSubSTreeObj* link);
    virtual void AddImpulse(const PhVector* v);
    virtual float GetPosMagnitude();
    virtual float GetVelMagnitude() { return PhAbs(m_vel); }
    virtual void SetLowerLimit(float v);
    virtual void Setup(PhSubSTreeObj* link);
    virtual void Constrain(float dt, PhSubSTreeObj* link);
    virtual void SetFixed(bool fixed);

    float GetScale(float impulse, float dt);
    void SetAxis(const PhVector& axis);
    bool ClampToLimits(float angle, float* impulse);

    float m_pos;          // 0x18
    float m_prevPos;      // 0x1C
    float m_fixedPos;     // 0x20
    float m_vel;          // 0x24
    float m_prevVel;      // 0x28
    float m_impulse;      // 0x2C
    PhVector m_axis;      // 0x30
    PhVector m_localAxis; // 0x3C
};

// vtable 0x8024BF90, size 0x7C
class PhThreeDOFData : public PhDOFData {
public:
    PhThreeDOFData();
    virtual ~PhThreeDOFData() {}
    virtual PhDOFData* Clone();
    virtual void Write(float** p);
    virtual void Read(rmt::Matrix* m, rmt::Matrix* out, float** p);
    virtual void Reset();
    virtual void Update(float damping, float scale);
    virtual void ApplyImpulse();
    virtual void ClearImpulse() {
        m_impulse.x = 0.0f;
        m_impulse.y = 0.0f;
        m_impulse.z = 0.0f;
    }
    virtual void ClearVelocity();
    virtual void GetVelocity(PhVector* out) { *out = m_vel; }
    virtual void SetImpulse(const PhVector* v) { m_impulse = *v; }
    virtual void GetImpulse(PhVector* out) { *out = m_impulse; }
    virtual void GetAxis(PhVector* out, const PhVector* a, PhSubSTreeObj* link);
    virtual void ScaleVelocity(float f, const PhVector* in, PhVector* out) {
        out->x = in->x * f;
        out->y = in->y * f;
        out->z = in->z * f;
    }
    virtual void ProjectVelocity(const PhVector* in, PhVector* out) { *out = *in; }
    virtual float GetImpulseScale(float dt, PhVector* v);
    virtual void Transform(rmt::Matrix* m);
    virtual void TransformAxis(rmt::Matrix* m) {}
    virtual void Integrate(float dt, rmt::Matrix* m, PhSubSTreeObj* link);
    virtual void AddImpulse(const PhVector* v);
    virtual float GetPosMagnitude() { return sqrtf(m_pos.x * m_pos.x + m_pos.y * m_pos.y + m_pos.z * m_pos.z); }
    virtual float GetVelMagnitude() { return sqrtf(m_vel.x * m_vel.x + m_vel.y * m_vel.y + m_vel.z * m_vel.z); }
    virtual void SetLowerLimit(float v);
    virtual void Setup(PhSubSTreeObj* link);
    virtual void Constrain(float dt, PhSubSTreeObj* link);
    virtual void SetFixed(bool fixed);

    void GetScale(const PhVector* v, float vb, float bb, float maxSqr, float* out);
    bool ClampToLimits(float bend, float twist, PhVector* v);

    PhVector m_pos;       // 0x18 (rotation vector)
    PhVector m_prevPos;   // 0x24
    PhVector m_fixedPos;  // 0x30
    PhVector m_vel;       // 0x3C
    PhVector m_prevVel;   // 0x48
    PhVector m_impulse;   // 0x54
    float m_twist;        // 0x60
    PhVector m_bendAxis;  // 0x64
    PhVector m_twistAxis; // 0x70
};

#endif
