// UNIT-NOTE: this unit was provisionally pure3d/tSafeEntityCaster_tPoseAnimation_.cpp (0x800AE3B8-0x800B0D1C).
// - 0x800AE3B8-0x800AE3EC is tSafeEntityCaster<tPoseAnimation>::Cast (weak), the weak tail of
//   the DriverDialogCallback TU (its vtable 0x80216054 is in that TU's .data). It is not emitted
//   here: CW puts a TU's weak functions after its __sinit, so it can only be reproduced from the
//   DriverDialogCallback TU. It was moved into that unit.
// - 0x800AE3EC-0x800B0D1C is a TU of its own: the Vehicle handling members (tyre, drive, brake and
//   drag forces), __sinit 0x800B0CE0, .ctors 0x801FC4DC. It has no strings, so its real file name
//   is unknown. The tuning floats lbl_802A3650/lbl_802A3654 it reads are defined in the Vehicle TU.

#include "game/CGameSettings.h"
#include "game/UnkCarEngine.h"
#include "game/Vehicle.h"

extern "C" float sqrtf(float x);

// TODO(header): radmath helpers
extern "C" void fn_801A1FE4(rmt::Matrix* m);                                 // Matrix::Invert?
extern "C" void fn_801A2094(rmt::Matrix* m, float angle);                    // Matrix::FillRotateY
// @rename 0x801A3BC4 Transform__Q23rmt6VectorFRCQ23rmt6Matrix
extern "C" void fn_801A3EA0(rmt::Vector* v);                                 // Vector::Normalize
inline float Abs(float x) {
    int i = *(int*)&x & 0x7FFFFFFF;
    return *(float*)&i;
}
// end TODO(header)

// TODO(header): physics objects (PhObj family)
class PhObj {
public:
    virtual void vf08();
#ifdef PORT
    virtual void port_dtor_slot_vf08(); // GCC's second destructor slot
#endif
    virtual PhObj* GetObject();                                         // 0xC
    virtual void vf10();
    virtual void vf14();
    virtual const rmt::Vector* GetPositionPtr();                        // 0x18
    virtual void vf1C();
    virtual void vf20();
    virtual void SetTransform(const rmt::Vector* pos, const rmt::Matrix* rot); // 0x24
    virtual void GetTransform(rmt::Matrix* out);                        // 0x28
    virtual void vf2C();
    virtual void vf30();
    virtual void vf34();
    virtual float GetMass();                                            // 0x38
    virtual void vf3C();
    virtual void vf40();
    virtual void GetPointVelocity(const rmt::Vector* point, rmt::Vector* out); // 0x44
    virtual void vf48();
    virtual void vf4C();
    virtual void vf50();
    virtual void vf54();
    virtual void vf58();
    virtual void vf5C();
    virtual void vf60();
    virtual void vf64();
    virtual void vf68();
    virtual void vf6C();
    virtual void vf70();
    virtual void vf74();
    virtual void vf78();
    virtual void Update(float dt);                                      // 0x7C
    virtual void vf80();
    virtual void Rotate(const rmt::Vector* pivot, const rmt::Matrix* rot); // 0x84
    virtual void vf88();
    virtual void vf8C();
    virtual void vf90();
    virtual void AddForce(const rmt::Vector* force);                    // 0x94
    virtual void vf98();
    virtual void vf9C();
    virtual void GetCM(rmt::Vector* out);                               // 0xA0
    virtual void vfA4();
    virtual void AddForceAt(const rmt::Vector* force, const rmt::Vector* point); // 0xA8
    virtual void AddTorque(const rmt::Vector* torque);                  // 0xAC

    void SetVelocity(const rmt::Vector& v) {
        m_velocity.x = v.x;
        m_velocity.y = v.y;
        m_velocity.z = v.z;
    }
    void SetVelocity(float x, float y, float z) {
        m_velocity.x = x;
        m_velocity.y = y;
        m_velocity.z = z;
    }

    void SetAngularVelocity(const rmt::Vector& w);
    rmt::Vector GetAngularVelocity() { return m_angularVelocity; }

    unsigned char m_pad4[0xAC];
    rmt::Vector m_velocity;        // 0xB0
    unsigned char m_padBC[0x44];
    rmt::Vector m_angularVelocity; // 0x100
};
extern "C" void fn_80134F68(PhObj* obj, rmt::Vector* cm);               // SetCM
extern "C" void fn_80135BB4(PhObj* obj, float x, float y, float z);     // SetAngularVelocity
inline void PhObj::SetAngularVelocity(const rmt::Vector& w) {
    fn_80135BB4(this, w.x, w.y, w.z);
}
class PhWorld;
struct PhGravity {
    unsigned char m_pad0[0x1C];
    float m_y; // 0x1C
};
extern "C" PhGravity* fn_8013D148(PhWorld* world);
struct tWorldPhysics {
    unsigned char m_pad0[0xF8];
    PhWorld* m_world; // 0xF8
};
extern "C" tWorldPhysics lbl_8026A304;
// end TODO(header)

// TODO(header): VehicleWheel (the Wheel TU, 0x800B4F3C; size 0x1B0)
class VehicleWheel {
public:
    virtual ~VehicleWheel();
    bool m_unk4; // 0x4 (on the ground)
    unsigned char m_pad5[0x1AB];
};
extern "C" bool fn_800B5BBC(VehicleWheel* wheel, rmt::Vector* force);
// end TODO(header)

// TODO(header): VehicleSound (the DriverDialogCallback TU, ctor 0x800AA5AC; size 0x510)
class VehicleSound {
public:
    virtual ~VehicleSound();
    unsigned char m_pad4[0x2C0];
    float m_wheelSpeed[4];   // 0x2C4
    bool m_wheelSkid[4];     // 0x2D4
    unsigned char m_pad2D8[4];
    float m_unk2DC;          // 0x2DC
    unsigned char m_pad2E0[0x230];
};
// end TODO(header)

// TODO(header): CTF game manager (lbl_8026A4B8)
struct CtfManagerPhysView {
    unsigned char m_pad0[0x40];
    int m_flagCarrier; // 0x40
    unsigned char m_pad44[0xC];
};
extern "C" CtfManagerPhysView lbl_8026A4B8;
// end TODO(header)

// Header-level statics seen in many game TUs (each TU has its own copy).
// TODO(header): unknown 8-byte type whose constructor sets its first word to -1.
struct UnkHandle {
    UnkHandle() : m_id(-1) {}
    int m_id;
    int m_unk4;
};
// end TODO(header)
static rmt::Vector s_unkVector0(0.0f, 1.0f, 0.0f);
static UnkHandle s_unkHandle;
static rmt::Vector s_unkVector1(0.0f, 0.0f, 0.0f);
static rmt::Vector s_unkVector2(0.0f, 0.0f, 0.0f);

extern "C" float lbl_802A3650; // 2.5
extern "C" float lbl_802A3654; // 1000

inline float Dot(const rmt::Vector& a, const rmt::Vector& b) {
    float r = a.x * b.x + a.y * b.y + a.z * b.z;
    return r;
}
inline int CountAirborne(const float* contact) {
    int n = 0;
    for (int i = 0; i < 4; i++) {
        if (0.0f == contact[i]) {
            n++;
        }
    }
    return n;
}
inline float Magnitude(const rmt::Vector& v) {
    float r = sqrtf(v.x * v.x + v.y * v.y + v.z * v.z);
    return r;
}
inline float MagnitudeSqr(const rmt::Vector& v) {
    float r = v.x * v.x + v.y * v.y + v.z * v.z;
    return r;
}
inline void Scale(rmt::Vector& v, float k) {
    v.x *= k;
    v.y *= k;
    v.z *= k;
}
inline void Normalize(rmt::Vector& v) {
    float len2 = MagnitudeSqr(v);
    if (len2 > 1e-7f) {
        Scale(v, 1.0f / sqrtf(len2));
    } else {
        v.x = v.y = v.z = 0.0f;
    }
}

// 0x800AE3EC
void Vehicle::fn_800AE3EC(float a, float b) {}

// 0x800AE3F0
void Vehicle::fn_800AE3F0(float a) {
    if (m_speed > 50.0f) {
        float s = -1.0f * (4.0f * (a * m_speed));
        PhObj* p = m_physics;
        rmt::Vector v = m_forward;
        Scale(v, s);
        rmt::Vector w = p->m_angularVelocity;
        w.x += v.x;
        w.y += v.y;
        w.z += v.z;
        m_physics->SetAngularVelocity(w);
        m_unk351 = true;
    }
}

// NONMATCHING: fp register choice: the target keeps b/e/c in f31/f30/f29, ours in f29/f31/f30. Frame and code otherwise match.
// 0x800AE480
void Vehicle::fn_800AE480(float a, float b, float c, float d, float e) {
    if (m_engine->m_unkF5) {
        b = m_engine->m_unkF8;
        if (!m_unk2D8) {
            m_unk29C = Dot(m_forward, m_velocity);
            m_unk350 = false;
            if (m_unk29C < 0.0f) {
                m_unk350 = true;
            }
            m_unk288 = 0.0f;
            m_unk28C = false;
            float top = 1000.0f * m_topSpeed / 3600.0f;
            if (m_unk29C > top) {
                m_unk29C = top;
            }
            if (m_unk29C < 0.0f) {
                m_unk29C = 0.0f;
            }
        }
        float fwd = Dot(m_forward, m_velocity);
        if (c > 0.0f && fwd < 17.0f && Abs(a) < 0.01f &&
            (m_player >= 2 || lbl_80269DA4.fn_80017A8C(0x10000))) {
            m_unk28C = true;
            m_unk288 += e;
            if (m_unk288 > 1.0f) {
                m_unk288 = 1.0f;
            }
            for (int i = 0; i < 2; i++) {
                if (m_unk288 > m_unk31C[4 + i]) {
                    m_unk31C[4 + i] = m_unk288;
                }
                if (m_unk288 > m_unk31C[8 + i]) {
                    m_unk31C[8 + i] = m_unk288;
                }
            }
        } else {
            m_unk28C = false;
            m_unk288 = 0.0f;
        }
        fn_800AFD60(a, b, c, e);
        m_unk2D8 = true;
    } else {
        if (m_unk2D8 && m_unk28C) {
            float up = Dot(m_unk3C0, m_up);
            float boost = m_acceleration * (m_unk288 * m_peelOutBurstFudge);
            if (up < 0.7071f) {
                float t = (up - 0.4226f) / 0.28449997f;
                if (t < 0.0f) {
                    t = 0.0f;
                }
                if (t > 1.0f) {
                    t = 1.0f;
                }
                boost *= t;
            }
            rmt::Vector v = m_forward;
            Scale(v, boost);
            m_velocity.x += v.x;
            m_velocity.y += v.y;
            m_velocity.z += v.z;
            m_physics->SetVelocity(m_velocity);
        }
        m_unk28C = false;
        m_unk288 -= e;
        if (m_unk288 > 0.0f) {
            for (int i = 0; i < 2; i++) {
                if (m_unk288 > m_unk31C[4 + i]) {
                    m_unk31C[4 + i] = m_unk288;
                }
                if (m_unk288 > m_unk31C[8 + i]) {
                    m_unk31C[8 + i] = m_unk288;
                }
            }
        } else {
            m_unk288 = 0.0f;
        }
        if (m_unk2D8 || m_unk2D9) {
            rmt::Vector v;
            rmt::Vector p = m_wheelOffsets[0];
            p.x *= m_wheelScaleX[0];
            p.y *= m_wheelScaleY[0];
            p.z *= m_wheelScaleZ[0];
            p.Transform(m_transform);
            m_physics->GetPointVelocity(&p, &v);
            Normalize(v);
            if (Abs(Dot(m_forward, v)) > 0.9962f) {
                m_unk2D9 = false;
                m_unk2AC = true;
                m_unk2A0 = 0.0f;
            } else {
                m_unk2D9 = true;
            }
        }
        fn_800AF4F0(a, b, c, m_unk2D9);
        m_unk2D8 = false;
        m_unk348 = 0.0f;
    }
}

// NONMATCHING: frame 0x30 vs 0x38. The target has 0x10 of slots above the cm vector that we can't reproduce.
// 0x800AE9C8
void Vehicle::fn_800AE9C8() {
    bool upright = true;
    int airborne = 0;
    for (int i = 0; i < 4; i++) {
        if (0.0f == m_wheelContact[i]) {
            airborne++;
        }
    }
    if (Dot(m_unk3C0, m_up) < 0.866f || airborne > 1) {
        upright = false;
    }
    if (upright == true) {
        if (m_unk2E0) {
            fn_80134F68(m_physics, &m_unk2E4);
            m_unk2E0 = false;
        }
    } else if (!m_unk2E0) {
        rmt::Vector cm;
        cm.x = m_unk2E4.x + m_unk2F0.x;
        cm.y = m_unk2E4.y + m_unk2F0.y;
        cm.z = m_unk2E4.z + m_unk2F0.z;
        fn_80134F68(m_physics, &cm);
        m_unk2E0 = true;
    }
}

// NONMATCHING: frame 0x98 vs 0xC0 (stack offsets only; registers and code match).
// 0x800AEB08
void Vehicle::fn_800AEB08(float dt) {
    int i;
    bool onGround = false;
    m_unk38 = 4.0f;
    m_unk39C = 0.85f;
    for (i = 0; i < 4; i++) {
        onGround |= fn_800B5BBC(m_wheels[i], &m_wheelNormals[i]);
        float len = 0.0f;
        if (Dot(m_wheelNormals[i], m_up) > len) {
            len = Magnitude(m_wheelNormals[i]);
        }
        float max = m_unkD0[i];
        if (len < max) {
            float up = Dot(m_unk3C0, m_up);
            if (up < 0.4226f) {
                if (up < 0.01f) {
                    up = 0.0f;
                }
                m_unkC0[i] = max * up;
            } else {
                m_unkC0[i] = max;
            }
        } else {
            m_unkC0[i] = len;
        }
        rmt::Vector p = m_wheelOffsets[i];
        p.x *= m_wheelScaleX[i];
        p.y *= m_wheelScaleY[i];
        p.z *= m_wheelScaleZ[i];
        p.Transform(m_transform);
        m_physics->AddForceAt(&m_wheelNormals[i], &p);
    }
    if (onGround) {
        PhObj* p = m_physics;
        rmt::Vector l;
        l.x = Dot(m_right, p->m_angularVelocity);
        l.y = Dot(m_up, p->m_angularVelocity);
        l.z = Dot(m_forward, p->m_angularVelocity);
        l.x *= m_unk39C;
        l.z *= m_unk39C;
        fn_80135BB4(p, m_right.x * l.x + m_up.x * l.y + m_forward.x * l.z,
                    m_right.y * l.x + m_up.y * l.y + m_forward.y * l.z,
                    m_right.z * l.x + m_up.z * l.y + m_forward.z * l.z);
    }
}

// NONMATCHING: frame 0x1A8 vs 0x1D8, plus fp register choice for the hoisted constants (1000/3600/0.25).
// 0x800AED98
void Vehicle::fn_800AED98(float a, float b, float c) {
    float mass = m_physics->GetMass();
    a *= lbl_802A3650;
    a *= mass / lbl_802A3654;
    a *= m_acceleration;
    if (0.0f == m_engine->m_unkEC) {
        a *= b;
    }
    float grip[2] = {1.0f, 1.0f};
    float force[2] = {0.0f, 0.0f};
    float fwd = Dot(m_forward, m_velocity);
    int i;
    for (i = 0; i < 2; i++) {
        if (m_wheelContact[i] > 0.0f) {
            float f = m_unkC0[i] * m_locomotionFriction;
            if (a < 0.0f) {
                f *= -1.0f;
            }
            if (Abs(a) <= Abs(f)) {
                force[i] = a;
            } else {
                grip[i] = 1.1f;
                force[i] = f;
                if (Abs(fwd) < 0.25f * (1000.0f * m_topSpeed / 3600.0f) && 1.0f == m_wheelContact[i]) {
                    float t = a / f - 1.0f;
                    if (t > 1.0f) {
                        t = 1.0f;
                    }
                    if (t > m_unk31C[4 + i]) {
                        m_unk31C[4 + i] = t;
                    }
                    if (t > m_unk31C[8 + i]) {
                        m_unk31C[8 + i] = t;
                    }
                }
            }
            force[i] = m_wheelContact[i] * force[i];
            float up = Dot(m_unk3C0, m_up);
            if (up > 0.7071f) {
                if (m_forward.y > 0.0f && b > 0.0f) {
                    float s = Dot(m_unk3C0, m_forward);
                    float g = fn_8013D148(lbl_8026A304.m_world)->m_y;
                    force[i] += s * (-1.0f * g * m_physics->GetMass());
                }
            } else {
                float t = (up - 0.4226f) / 0.28449997f;
                if (t < 0.0f) {
                    t = 0.0f;
                }
                if (t > 1.0f) {
                    t = 1.0f;
                }
                force[i] *= t;
                grip[i] = 10.0f;
            }
        } else if (b > 0.0f) {
            force[i] = a * m_unk2B4;
            grip[i] = 1.1f;
        } else {
            force[i] = 0.0f;
            grip[i] = 0.9f;
        }
    }
    for (i = 0; i < 2; i++) {
        rmt::Vector p = m_wheelOffsets[i];
        if (Dot(m_unk3C0, m_up) < 0.93969f) {
            m_physics->GetCM(&p);
            p.Transform(m_transform);
        } else if (m_wheels[i]->m_unk4) {
            p.x *= m_wheelScaleX[i];
            p.y *= m_wheelScaleY[i];
            p.z *= m_wheelScaleZ[i];
            p.Transform(m_transform);
        } else {
            m_physics->GetCM(&p);
            p.Transform(m_transform);
        }
        rmt::Vector f = m_forward;
        Scale(f, force[i]);
        m_physics->AddForceAt(&f, &p);
        float top = 1000.0f * m_topSpeed / 3600.0f;
        if ((m_wheels[i]->m_unk4 && b > 0.0f && c < 0.5f && Abs(fwd) < 0.25f * top &&
             Dot(m_unk3C0, m_up) > 0.9848f) ||
            (m_wheels[i]->m_unk4 && b > 0.0f && m_unk288 > 0.0f && Dot(m_unk3C0, m_up) > 0.9848f)) {
            rmt::Vector t = m_right;
            Scale(t, -(m_lurchTorqueScale * (mass * force[i])));
            m_physics->AddTorque(&t);
        }
    }
    if (m_unk34D) {
        grip[0] = 10.0f;
        grip[1] = 10.0f;
    }
    for (i = 0; i < 2; i++) {
        rmt::Vector v;
        rmt::Vector p = m_wheelOffsets[i];
        p.Transform(m_transform);
        m_physics->GetPointVelocity(&p, &v);
        m_sound->m_wheelSpeed[i] = Dot(m_forward, v) * grip[i];
    }
    float s = fwd * m_unk2B8;
    m_engine->m_unkC4 = s;
    m_engine->m_unkC8 = s * (0.5f * (grip[0] + grip[1]));
}

// NONMATCHING: frame 0x2A0 vs 0x298 (one inline slot too many), plus fp register numbering.
// 0x800AF4F0
void Vehicle::fn_800AF4F0(float a, float b, float c, bool d) {
    rmt::Vector points[4];
    rmt::Vector forces[4];
    rmt::Vector p;
    float top = 1000.0f * m_topSpeed / 3600.0f;
    int i;
    for (i = 0; i < 2; i++) {
        forces[i].x = forces[i].y = forces[i].z = 0.0f;
        if (m_wheelContact[i] > 0.0f) {
            float load = m_unkC0[i];
            rmt::Vector v;
            rmt::Vector q = m_wheelOffsets[i];
            q.Transform(m_transform);
            m_physics->GetPointVelocity(&q, &v);
            float lat = Dot(m_right, v);
            if (Abs(lat) > m_unk344) {
                if (lat < 0.0f) {
                    lat = -m_unk344;
                } else {
                    lat = m_unk344;
                }
            }
            float lateral = m_tireTransverseFriction * (load * lat);
            float max = load * m_tireForceMax;
            if (lateral < 0.0f) {
                max *= -1.0f;
            }
            rmt::Vector f = m_right;
            if (d && Abs(lateral) > Abs(max)) {
                Scale(f, -max * m_wheelContact[i]);
            } else {
                Scale(f, -lateral * m_wheelContact[i]);
            }
            forces[i].x = f.x;
            forces[i].y = f.y;
            forces[i].z = f.z;
        }
        p.x = m_wheelOffsets[i].x;
        p.y = m_wheelOffsets[i].y;
        p.z = m_wheelOffsets[i].z;
        if (m_wheelContact[i] < 1.0f) {
            p.y *= m_wheelContact[i];
            if (p.y > m_unk2E4.y) {
                p.y = m_unk2E4.y;
            }
        }
        p.x *= m_wheelScaleX[i];
        p.y *= m_wheelScaleY[i];
        p.z *= m_wheelScaleZ[i];
        p.Transform(m_transform);
        points[i].x = p.x;
        points[i].y = p.y;
        points[i].z = p.z;
    }

    rmt::Vector side(1.0f, 0.0f, 0.0f);
    rmt::Vector ahead(0.0f, 0.0f, 1.0f);
    rmt::Matrix rot;
    rot.Identity();
    fn_801A2094(&rot, -a);
    side.Transform(rot);
    ahead.Transform(rot);
    rmt::Matrix inv = m_transform;
    fn_801A1FE4(&inv);
    side.Transform(inv);
    fn_801A3EA0(&side);
    ahead.Transform(inv);
    fn_801A3EA0(&ahead);
    float drift = Dot(m_velocity, ahead);
    float hiScale = 0.55f;
    float loScale = 0.45f;
    float hi = top * hiScale;
    float lo = top * loScale;
    for (i = 2; i < 4; i++) {
        bool slide = false;
        forces[i].x = forces[i].y = forces[i].z = 0.0f;
        if (m_wheelContact[i] > 0.0f) {
            float load = m_unkC0[i];
            rmt::Vector v;
            rmt::Vector q = m_wheelOffsets[i];
            q.Transform(m_transform);
            m_physics->GetPointVelocity(&q, &v);
            float speed = Magnitude(v);
            if (0.0f != a) {
                Normalize(v);
            }
            float lat = Dot(side, v);
            if (Abs(lat) > m_unk344) {
                if (lat < 0.0f) {
                    lat = -m_unk344;
                } else {
                    lat = m_unk344;
                }
            }
            float lateral = m_tireTransverseFriction * (load * lat);
            float max = load * m_tireForceMax;
            if (0.0f != a) {
                float t = speed / (top * m_turnForceSpeedThreshold);
                if (t > 1.0f) {
                    t = 1.0f;
                }
                lateral *= t * m_turnForce + (1.0f - t) * m_lowSpeedTurnForce;
            }
            if (lateral < 0.0f) {
                max *= -1.0f;
            }
            rmt::Vector dir = side;
            if (b < 0.5f && c > 0.0f) {
                dir.x = m_right.x;
                dir.y = m_right.y;
                dir.z = m_right.z;
            }
            if (Abs(lateral) > Abs(max)) {
                slide = true;
            }
            if (speed > hi && a > 0.9f * m_sound->m_unk2DC && b > 0.5f) {
                float t = (speed - hi) / lo;
                if (t > 1.0f) {
                    t = 1.0f;
                }
                if (t < 0.0f) {
                    t = 0.0f;
                }
                if (t > m_unk31C[4 + i]) {
                    m_unk31C[4 + i] = t;
                }
            }
            if (slide && d) {
                Scale(dir, -max * m_wheelContact[i]);
            } else {
                Scale(dir, -lateral * m_wheelContact[i]);
            }
            forces[i].x = dir.x;
            forces[i].y = dir.y;
            forces[i].z = dir.z;
            m_sound->m_wheelSpeed[i] = drift;
        }
        p.x = m_wheelOffsets[i].x;
        p.y = m_wheelOffsets[i].y;
        p.z = m_wheelOffsets[i].z;
        if (m_wheelContact[i] < 1.0f) {
            p.y *= m_wheelContact[i];
            if (p.y > m_unk2E4.y) {
                p.y = m_unk2E4.y;
            }
        }
        if (slide) {
            p.y = 0.0f;
            if (p.y > m_unk2E4.y) {
                p.y = m_unk2E4.y;
            }
        }
        p.x *= m_wheelScaleX[i];
        p.y *= m_wheelScaleY[i];
        p.z *= m_wheelScaleZ[i];
        p.Transform(m_transform);
        points[i].x = p.x;
        points[i].y = p.y;
        points[i].z = p.z;
    }
    m_physics->AddForceAt(&forces[0], &points[0]);
    m_physics->AddForceAt(&forces[1], &points[1]);
    m_physics->AddForceAt(&forces[2], &points[2]);
    m_physics->AddForceAt(&forces[3], &points[3]);
}

// NONMATCHING: frame 0x1D8 vs 0x1F0, plus fp register choice in the e-brake velocity block.
// 0x800AFD60
void Vehicle::fn_800AFD60(float a, float b, float c, float d) {
    float top = 1000.0f * m_topSpeed / 3600.0f;
    float fwd = Dot(m_velocity, m_forward);
    float speed = m_speed;
    float ratio = Abs(fwd / top);
    if (ratio > 1.0f) {
        ratio = 1.0f;
    }
    m_sound->m_wheelSpeed[2] = fwd;
    m_sound->m_wheelSpeed[3] = fwd;
    int i;
    if (Abs(a) < 0.01f) {
        for (i = 0; i < 2; i++) {
            if (m_wheelContact[i] > 0.0f) {
                float load = m_unkC0[i];
                rmt::Vector v;
                rmt::Vector p = m_wheelOffsets[i];
                p.x *= m_wheelScaleX[i];
                p.y *= m_wheelScaleY[i];
                p.z *= m_wheelScaleZ[i];
                p.Transform(m_transform);
                m_physics->GetPointVelocity(&p, &v);
                float speed = Magnitude(v);
                float t = speed / top;
                if (t > 1.0f) {
                    t = 1.0f;
                }
                float brake = m_unk280 * (load * speed);
                float max = load * m_unk284;
                if (brake > max) {
                    brake = max;
                }
                rmt::Vector dir = v;
                Normalize(dir);
                Scale(dir, -brake);
                m_physics->AddForceAt(&dir, &p);
                if (0.0f == c) {
                    m_sound->m_wheelSkid[i] = true;
                }
                if (t < 0.1) {
                    t = 0.0f;
                }
                if (t * m_wheelContact[i] > m_unk31C[i]) {
                    m_unk31C[i] = t * m_wheelContact[i];
                }
                if (t * m_wheelContact[i] > m_unk31C[4 + i]) {
                    m_unk31C[4 + i] = t * m_wheelContact[i];
                }
                m_unk34F = true;
            }
        }
    } else if (m_wheelContact[0] > 0.0f || m_wheelContact[1] > 0.0f || m_wheelContact[2] > 0.0f ||
               m_wheelContact[3] > 0.0f) {
        float s = 1.0f;
        if (speed < 8.0f) {
            float k = 0.125f;
            s = speed * k;
        }
        float spin = d * (m_eBrakeRotateScale * (-a * s)) / 0.005f;
        if (ratio < 0.02 && c > 0.0f) {
            m_unk348 += d;
            float max = 15.0f;
            float k = 1.0f + m_unk348 * max;
            if (k > max) {
                k = max;
            }
            spin *= k;
        } else {
            m_unk348 = 0.0f;
        }
        if (m_unk350) {
            spin *= -1.0f;
        }
        rmt::Matrix rot;
        rot.Identity();
        fn_801A2094(&rot, spin);
        rmt::Vector pivot(0.0f, 0.0f, 0.0f);
        m_physics->Rotate(&pivot, &rot);
        float t = m_eBrakeThresholdTime - b;
        if (c > 0.0f && t > 0.0f && ratio > 0.4f) {
            m_unk350 = false;
            rmt::Matrix m;
            m.Identity();
            m_physics->GetTransform(&m);
            float diff = m_unk29C * m_eBrakeSpeedMaintain -
                         (m.m[2][0] * m_velocity.x + m.m[2][1] * m_velocity.y + m.m[2][2] * m_velocity.z);
            if (diff > 0.0f) {
                float k = 3.33f * (ratio - 0.4f);
                if (k > 1.0f) {
                    k = 1.0f;
                }
                float s2 = diff * k;
                rmt::Vector v;
                v.x = m_velocity.x + m.m[2][0] * s2;
                v.y = m_velocity.y + m.m[2][1] * s2;
                v.z = m_velocity.z + m.m[2][2] * s2;
                rmt::Vector side;
                side.x = m.m[0][0];
                side.y = m.m[0][1];
                side.z = m.m[0][2];
                if (a > 0.0f) {
                    Scale(side, -1.0f);
                }
                Scale(side, s2 * m_eBrakeLateralAdjust);
                v.x += side.x;
                v.y += side.y;
                v.z += side.z;
                m_physics->SetVelocity(v);
            }
            for (i = 0; i < 4; i++) {
                float v = t * (ratio * m_wheelContact[i]);
                if (v > m_unk31C[i]) {
                    m_unk31C[i] = v;
                }
                if (v > m_unk31C[4 + i]) {
                    m_unk31C[4 + i] = v;
                }
            }
        } else {
            int start, step, end;
            if (a < 0.0f) {
                start = 0;
                step = 3;
                end = 4;
            } else {
                start = 1;
                step = 1;
                end = 3;
            }
            for (int i = start; i < end; i += step) {
                float load = m_unkC0[i];
                rmt::Vector v;
                rmt::Vector p = m_wheelOffsets[i];
                p.x *= m_wheelScaleX[i];
                p.y *= m_wheelScaleY[i];
                p.z *= m_wheelScaleZ[i];
                p.Transform(m_transform);
                m_physics->GetPointVelocity(&p, &v);
                float speed = Magnitude(v);
                float r = speed / top;
                if (r > 1.0f) {
                    r = 1.0f;
                }
                float brake = m_unk280 * (load * speed);
                float max = load * m_unk284;
                if (brake > max) {
                    brake = max;
                }
                rmt::Vector dir = v;
                Normalize(dir);
                Scale(dir, -brake);
                m_physics->AddForceAt(&dir, &p);
                if (0.0f == c) {
                    m_sound->m_wheelSkid[i] = true;
                }
                if (c > 0.0f) {
                    m_unk350 = false;
                    float k = b + Abs(a);
                    if (k > 1.0f) {
                        k = 1.0f;
                    }
                    if (k > m_unk31C[i]) {
                        m_unk31C[i] = k;
                    }
                    if (k > m_unk31C[4 + i]) {
                        m_unk31C[4 + i] = k;
                    }
                    if (i < 2 && k > m_unk31C[8 + i]) {
                        m_unk31C[8 + i] = k;
                    }
                    m_unk34D = true;
                } else {
                    if (r * m_wheelContact[i] > m_unk31C[i]) {
                        m_unk31C[i] = r * m_wheelContact[i];
                    }
                    if (r * m_wheelContact[i] > m_unk31C[4 + i]) {
                        m_unk31C[4 + i] = r * m_wheelContact[i];
                    }
                    m_unk34C = true;
                }
            }
        }
    }
}

// NONMATCHING: frame matches. `s` is computed in f1 and moved to f25, where the target computes it in f25 directly; the slot order is also 4 bytes off.
// 0x800B0668
void Vehicle::fn_800B0668(float a, float b, float c) {
    m_unk34E = true;
    float limit = m_topSpeed / 3.6f;
    float margin = 0.95f;
    if (m_speed > limit * margin) {
        rmt::Vector v = m_velocity;
        float speed = Magnitude(v);
        float k = 1.0f;
        for (int i = 0; i < 4; i++) {
            if (0.0f == m_wheelContact[i]) {
                k -= 0.25f;
            }
        }
        float s = speed - (1.0f + b) * (k * (m_unk278 * c));
        if (s < 0.0f) {
            s = 0.0f;
        }
        fn_801A3EA0(&v);
        Scale(v, s);
        m_physics->SetVelocity(v);
    } else {
        float r = m_speed / limit;
        if (r > 1.0f) {
            r = 1.0f;
        }
        if (r < 0.2f) {
            r = 0.0f;
        }
        for (int i = 0; i < 4; i++) {
            if (m_wheelContact[i] > 0.0f) {
                float load = m_unkC0[i];
                rmt::Vector v;
                rmt::Vector p = m_wheelOffsets[i];
                p.x *= m_wheelScaleX[i];
                p.y *= m_wheelScaleY[i];
                p.z *= m_wheelScaleZ[i];
                p.Transform(m_transform);
                m_physics->GetPointVelocity(&p, &v);
                float speed = Magnitude(v);
                float brake = m_brake * (m_unk280 * (load * speed));
                float max = m_brake * (1.5f * (load * m_unk284));
                if (brake > max) {
                    brake = max;
                }
                rmt::Vector dir = v;
                Normalize(dir);
                Scale(dir, -brake);
                m_physics->AddForceAt(&dir, &p);
                float t = r / 0.95f;
                m_sound->m_wheelSkid[i] = true;
                t *= m_wheelContact[i];
                if (t > m_unk31C[i]) {
                    m_unk31C[i] = t;
                }
                if (t > m_unk31C[4 + i]) {
                    m_unk31C[4 + i] = t;
                }
            }
        }
    }
}

// NONMATCHING: frame matches. The inline-temporary area is 4 bytes larger than the target's, so every stack offset is off by 4.
// 0x800B0A48
void Vehicle::fn_800B0A48() {
    float speed = m_speed;
    if (lbl_80269DA4.fn_8001825C() > 1 && m_player == lbl_8026A4B8.m_flagCarrier) {
        speed = 1.2f * speed;
    }
    rmt::Vector dir = m_velocity;
    Normalize(dir);
    float k;
    if (Dot(m_velocity, m_forward) < 0.0f) {
        k = speed * (m_unk2B0 * speed);
    } else {
        k = speed * (0.5f * m_unk2B0 * speed);
    }
    Scale(dir, -k);
    m_physics->AddForce(&dir);
    PhObj* p = m_physics;
    rmt::Vector w;
    w.x = p->m_angularVelocity.x;
    w.y = p->m_angularVelocity.y;
    w.z = p->m_angularVelocity.z;
    float len = Magnitude(w);
    rmt::Vector t = w;
    Normalize(t);
    Scale(t, m_mass * (m_unk2DC * (-1.0f * len)));
    m_physics->AddTorque(&t);
}

// 0x800B0CE0
// @rename 0x801A1F58 Identity__Q23rmt6MatrixFv
