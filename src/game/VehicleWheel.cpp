// UNIT-NOTE: this provisional unit is the Wheel TU (the car's suspension wheels): .text
// 0x800B4F3C-0x800B5E40 (__sinit 0x800B5DE4, then the weak PhFind<PhObj> 0x800B5E20, which is
// the first function of the provisional unit game/AiPlayer.cpp), .data 0x80216610-0x80216628,
// .sdata 0x802A3710-0x802A3728 (one tuning float, "Wheel" and its RTTI), .sdata2
// 0x802AADE8-0x802AAE38. The PhDynObjParam / PhBasicObjParam names come only from the inlined
// constructors of the two physics parameter blocks every wheel owns.
#include "game/tWorldObject.h"

extern "C" int sprintf(char* buf, const char* fmt, ...);

// TODO(header): string copy helpers (the UnkCarEngine TU, game/unk_800757E0.cpp)
extern "C" char* fn_800757E0(const char* str); // copies a string into a new[] buffer
extern "C" void fn_80075830(char* str);        // delete[]s it
// end TODO(header)

// TODO(header): radmath
extern "C" void fn_801A2CC0(rmt::Matrix* m, const rmt::Vector* in, rmt::Vector* out);  // Transform
// @rename 0x801A3BC4 Transform__Q23rmt6VectorFRCQ23rmt6Matrix
extern "C" void fn_801A3EA0(rmt::Vector* v);                                            // Normalize
// end TODO(header)

// TODO(header): pure3d inventory lookups (see game/TrafficManager.cpp)
class tInventory;
struct tContext {
    tInventory* m_inventory; // 0x0
};
extern "C" tContext** fn_801402F0();                         // p3d::context
extern "C" unsigned long long fn_80146F38(const char* name); // tEntity::MakeUID
// end TODO(header)

// TODO(header): physics objects and parameters
class PhVolume {
public:
    unsigned char m_pad0[0x40];
    float m_radius; // 0x40
};
class AccessCounter {
public:
    virtual ~AccessCounter();
    int m_count; // 0x4
};
class PhUnits {
public:
    virtual ~PhUnits();
    virtual void vf0C();
#ifndef PORT // the real PhUnits has one virtual after the dtor (game/PhUnits.h)
    virtual void vf10();
#endif
};
// the out-of-line part (ctor 0x8013F40C, dtor 0x8013F4D0)
class iPhDynObjParam : public AccessCounter, public PhUnits {
public:
    iPhDynObjParam(float mass);
    virtual ~iPhDynObjParam();
    virtual void vf0C();
    void SetUnk(float value); // 0x8013F5A4
    unsigned char m_padC[0x8];
};
class PhDynObjParam : public iPhDynObjParam {
public:
    PhDynObjParam(float mass) : iPhDynObjParam(mass) {}
    virtual ~PhDynObjParam(); // 0x800868EC (key function: the vtable lives elsewhere)
};
// the out-of-line part (ctor 0x8013F230, dtor 0x8013F300)
class iPhBasicObjParam : public AccessCounter, public PhUnits {
public:
    iPhBasicObjParam();
    virtual ~iPhBasicObjParam();
    virtual void vf0C();
    void SetUnk1C(float value); // 0x8013F3DC
    void SetUnk20(float value); // 0x8013F3EC
    void SetUnk18(float value); // 0x8013F3F4
    unsigned char m_padC[0x18];
};
class PhBasicObjParam : public iPhBasicObjParam {
public:
    PhBasicObjParam() {}
    virtual ~PhBasicObjParam(); // 0x8008AA80 (key function: the vtable lives elsewhere)
};

class PhObj : public tEntity {
public:
    virtual PhObj* GetObject();                                               // 0xC
    virtual void vf10();
    virtual void vf14();
    virtual void vf18();
    virtual void vf1C();
    virtual void vf20();
    virtual void SetTransform(const rmt::Vector* pos, const rmt::Matrix* m); // 0x24
    virtual void GetTransform(rmt::Matrix* out);                              // 0x28
    virtual void vf2C();
    virtual void vf30();
    virtual void vf34();
    virtual float GetMass();                                                  // 0x38
    virtual void vf3C();
    virtual void vf40();
    virtual void GetPointVelocity(const rmt::Vector* point, rmt::Vector* out); // 0x44
    virtual void vf48();
    virtual void vf4C();
    virtual void vf50();
    virtual void vf54();
    virtual void SetParam(iPhBasicObjParam* param); // 0x58
    virtual void vf5C();
    virtual void vf60();
    virtual void vf64();
    virtual void vf68();
    virtual void vf6C();
    virtual void vf70();
    virtual void vf74();
    virtual void vf78();
    virtual void vf7C();
    virtual void vf80();
    virtual void vf84();
    virtual void ApplyImpulse(const rmt::Vector* impulse); // 0x88
    virtual void vf8C();
    virtual void SetDynParam(iPhDynObjParam* param); // 0x90

    void SetVelocity(const rmt::Vector& v) {
        m_velocity.x = v.x;
        m_velocity.y = v.y;
        m_velocity.z = v.z;
    }
    void SetAngularVelocity(const rmt::Vector& v);

    void* m_owner;      // 0x10
    unsigned char m_pad14[0x28];
    PhVolume* m_volume; // 0x3C
    unsigned char m_pad40[0x70];
    rmt::Vector m_velocity; // 0xB0
};
extern "C" void fn_801285C4(void* volume, int mode);
extern "C" void fn_80135BB4(PhObj* obj, float x, float y, float z); // SetAngularVelocity
inline void PhObj::SetAngularVelocity(const rmt::Vector& v) { fn_80135BB4(this, v.x, v.y, v.z); }

extern "C" PhObj* fn_80131530(int type, tInventory* inventory, unsigned long long uid);
template <class T>
T* PhFind(int type, tInventory* inventory, unsigned long long uid) {
    return (T*)fn_80131530(type, inventory, uid);
}
inline tContext** p3dPlat() { tContext** p = fn_801402F0(); return p; }
inline tContext* p3dCtx() { tContext* c = *p3dPlat(); return c; }
inline tInventory* p3dInv() { tInventory* i = p3dCtx()->m_inventory; return i; }
inline PhObj* FindPhysics(const char* name) {
    tInventory* inventory = p3dInv();
    unsigned long long uid = fn_80146F38(name);
    PhObj* r = PhFind<PhObj>(4, inventory, uid);
    return r;
}

struct tWorldPhysics {
    unsigned char m_pad0[0xF8];
    void* m_world; // 0xF8
};
extern "C" tWorldPhysics lbl_8026A304;
// the physics environment (PhWorld::GetEnv)
struct PhEnv {
    unsigned char m_pad0[0x18];
    rmt::Vector m_gravity; // 0x18
    const rmt::Vector& GetGravity() { return m_gravity; }
};
extern "C" PhEnv* fn_8013D148(void* world); // PhWorld::GetEnv
inline void* GetWorld() { void* w = lbl_8026A304.m_world; return w; }
inline PhEnv* GetEnv() { PhEnv* env = fn_8013D148(GetWorld()); return env; }
// end TODO(header)

// TODO(header): Vehicle (the car the wheel belongs to; see game/Player.h)
struct VehicleDamage {
    unsigned char m_pad0[0x4B0];
    float m_unk4B0; // 0x4B0 accumulated hard landings
};
class Vehicle {
public:
    PhObj* GetPhysics() { return m_physics; }
    unsigned char m_pad0[0x38];
    float m_maxDamperSpeed;   // 0x38
    unsigned char m_pad3C[0xE4];
    VehicleDamage* m_unk120;  // 0x120
    unsigned char m_pad124[0x4];
    PhObj* m_physics;         // 0x128
    unsigned char m_pad12C[0x274];
    float m_unk3A0;           // 0x3A0 hardest landing so far
};
extern "C" void fn_800B262C(Vehicle* vehicle, int unk);
// end TODO(header)

// Header-level statics seen in many game TUs (each TU has its own copy).
// TODO(header): unknown 8-byte type whose constructor sets its first word to -1
struct UnkHandle {
    UnkHandle() : m_id(-1) {}
    int m_id;     // 0x0
    int m_unk4;   // 0x4
};
// end TODO(header)
static rmt::Vector s_unkVector0(0.0f, 1.0f, 0.0f);
static UnkHandle s_unkHandle;
static rmt::Vector s_unkVector1(0.0f, 0.0f, 0.0f);
static rmt::Vector s_unkVector2(0.0f, 0.0f, 0.0f);

extern "C" {
extern float lbl_802A3710;
extern float lbl_802A2D74;
}
float lbl_802A3710 = 1.0f; // bounce of a wheel hitting a kerb

// One contact the collision code reports for a wheel. size 0x34
struct WheelContact {
    rmt::Vector m_normal; // 0x0
    float m_depth;        // 0xC
    float m_unk10;        // 0x10
    float m_unk14;        // 0x14
    rmt::Vector m_unk18;  // 0x18
    rmt::Vector m_point;  // 0x24
    int m_type;           // 0x30
};

// vtable 0x8021661C, size 0x1B0
class Wheel {
public:
    Wheel(Vehicle* vehicle, int index, const char* name, const rmt::Vector* offset);
    virtual ~Wheel();

    void SetSuspension(float stiffness, float damping, float travel);
    void SetOffset(const rmt::Vector* offset);
    void Reset();
    void ClearContacts();
    void Update();
    void AddContact(const rmt::Vector* normal, float depth, float unk10, float unk14,
                    const rmt::Vector* unk18, const rmt::Vector* point, int type);
    void Collide();
    void Relax();
    bool GetForce(rmt::Vector* force);

    bool m_onGround;                  // 0x4
    Vehicle* m_vehicle;               // 0x8
    char* m_name;                     // 0xC
    PhObj* m_physics;                 // 0x10
    PhDynObjParam* m_dynParam;        // 0x14
    PhBasicObjParam* m_basicParam;    // 0x18
    rmt::Vector m_offset;             // 0x1C rest position in car space
    rmt::Vector m_position;           // 0x28 world position
    rmt::Vector m_localPosition;      // 0x34 car space position
    rmt::Matrix m_transform;          // 0x40
    float m_compression;              // 0x80
    float m_radius;                   // 0x84
    float m_travel;                   // 0x88
    float m_stiffness;                // 0x8C
    float m_damping;                  // 0x90
    float m_unk94;                    // 0x94
    WheelContact m_contacts[5];       // 0x98
    int m_contactCount;               // 0x19C
    int m_index;                      // 0x1A0
    rmt::Vector m_up;                 // 0x1A4
};

inline float WheelSqrt(float x) {
    static const double _half = .5;
    static const double _three = 3.0;
    volatile float y;
    if (x > 0.0f) {
        double guess = __frsqrte((double)x);
        guess = _half * guess * (_three - guess * guess * x);
        guess = _half * guess * (_three - guess * guess * x);
        guess = _half * guess * (_three - guess * guess * x);
        guess = _half * guess * (_three - guess * guess * x);
        y = (float)(x * guess);
        return y;
    }
    return x;
}

inline float Sqrt4(float x) { return WheelSqrt(x); }

inline float WheelSqrt3(float x) {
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

inline void Copy(rmt::Vector* dst, const rmt::Vector* src) {
    dst->x = src->x;
    dst->y = src->y;
    dst->z = src->z;
}

inline float Sign(float x) {
    float s = 0.0f;
    if (x < 0.0f) {
        s = -1.0f;
    } else if (x > 0.0f) {
        s = 1.0f;
    }
    return s;
}

// 0x800B4F3C
// NONMATCHING: frame right; the name buffer sits at 0x44 instead of 0x4C (slot order of the inline find chain); code identical
Wheel::Wheel(Vehicle* vehicle, int index, const char* name, const rmt::Vector* offset) {
    m_vehicle = vehicle;
    m_index = index;
    m_name = fn_800757E0(name);
    m_offset.x = offset->x;
    m_offset.y = offset->y;
    m_offset.z = offset->z;
    m_localPosition.x = m_offset.x;
    m_localPosition.y = m_offset.y;
    m_localPosition.z = m_offset.z;
    m_transform.Identity();

    PhDynObjParam* dyn = new PhDynObjParam(1.0f);
    m_dynParam = dyn;
    m_dynParam->SetUnk(1.0f);
    PhBasicObjParam* basic = new PhBasicObjParam;
    m_basicParam = basic;
    m_basicParam->SetUnk18(lbl_802A2D74);
    m_basicParam->SetUnk1C(0.8f);
    m_basicParam->SetUnk20(1.5f);

    char buf[128];
    sprintf(buf, "%s_wheel_%d", m_name, m_index);
    m_physics = FindPhysics(buf)->GetObject();
    m_physics->AddRef();
    m_physics->SetParam(m_basicParam);
    m_physics->SetDynParam(m_dynParam);
    PhVolume* volume = m_physics->m_volume;
    fn_801285C4(volume, 1);
    m_physics->m_owner = this;

    m_up.z = 0.0f;
    m_up.x = 0.0f;
    m_up.y = 1.0f;
    m_radius = volume->m_radius;
    m_compression = 0.0f;
    SetSuspension(0.7f, 0.4f, 0.7f);
    Reset();
}

// 0x800B5178
Wheel::~Wheel() {
    fn_80075830(m_name);
    fn_8015A4C0(m_physics);
}

// 0x800B51E0
// NONMATCHING: frame right; the sqrt temporary sits at 0x38 instead of 0x30; code identical
void Wheel::SetSuspension(float stiffness, float damping, float travel) {
    m_travel = travel * m_radius;
    float range = 0.75f * m_travel;
    float mass = m_vehicle->GetPhysics()->GetMass();
    const rmt::Vector& g = GetEnv()->GetGravity();
    m_stiffness = stiffness * ((mass * -g.y) / range);
    m_unk94 = 2.0f * m_stiffness;
    m_damping = damping * (2.0f * WheelSqrt(m_stiffness * mass));
}

// 0x800B532C
void Wheel::SetOffset(const rmt::Vector* offset) {
    m_offset.x = offset->x;
    m_offset.y = offset->y;
    m_offset.z = offset->z;
    m_localPosition.x = m_offset.x;
    m_localPosition.y = m_offset.y;
    m_localPosition.z = m_offset.z;
    Reset();
}

// 0x800B537C
void Wheel::Reset() {
    m_localPosition.x = m_offset.x;
    m_localPosition.y = m_offset.y;
    m_localPosition.z = m_offset.z;
    rmt::Matrix transform;
    m_vehicle->GetPhysics()->GetTransform(&transform);
    m_position.x = m_localPosition.x;
    m_position.y = m_localPosition.y;
    m_position.z = m_localPosition.z;
    m_position.Transform(transform);
    m_physics->SetTransform(&m_position, &m_transform);
    ClearContacts();
    rmt::Vector zero(0.0f, 0.0f, 0.0f);
    m_physics->SetVelocity(zero);
    m_physics->SetAngularVelocity(zero);
}

// 0x800B5448
void Wheel::ClearContacts() {
    m_onGround = false;
    m_contactCount = 0;
}

// 0x800B5458
void Wheel::Update() {
    Collide();
    ClearContacts();
    m_physics->SetTransform(&m_position, &m_transform);
}

// 0x800B54AC
void Wheel::AddContact(const rmt::Vector* normal, float depth, float unk10, float unk14,
                       const rmt::Vector* unk18, const rmt::Vector* point, int type) {
    if (m_contactCount >= 5) {
        return;
    }
    Copy(&m_contacts[m_contactCount].m_normal, normal);
    m_contacts[m_contactCount].m_depth = depth;
    m_contacts[m_contactCount].m_unk10 = unk10;
    m_contacts[m_contactCount].m_unk14 = unk14;
    Copy(&m_contacts[m_contactCount].m_unk18, unk18);
    Copy(&m_contacts[m_contactCount].m_point, point);
    m_contacts[m_contactCount].m_type = type;
    m_contactCount++;
}

// 0x800B557C
// NONMATCHING: frame 0x210 vs 0x290 and fp register allocation in the contact loop (95%)
void Wheel::Collide() {
    rmt::Matrix transform;
    m_vehicle->m_physics->GetTransform(&transform);
    float upX = transform.m[1][0];
    float upY = transform.m[1][1];
    float upZ = transform.m[1][2];
    if (m_onGround) {
        float lift = 0.0f;
        fn_801A2CC0(&transform, &m_localPosition, &m_position);
        for (int i = 0; i < m_contactCount; i++) {
            rmt::Vector normal;
            normal.x = m_contacts[i].m_normal.x;
            normal.y = m_contacts[i].m_normal.y;
            normal.z = m_contacts[i].m_normal.z;
            float slope = normal.x * m_up.x + normal.y * m_up.y + normal.z * m_up.z;
            float depth = m_contacts[i].m_depth;
            float unk10 = m_contacts[i].m_unk10;
            float unk14 = m_contacts[i].m_unk14;
            rmt::Vector point;
            point.x = m_contacts[i].m_point.x;
            point.y = m_contacts[i].m_point.y;
            point.z = m_contacts[i].m_point.z;
            if (m_contacts[i].m_type == 3 && slope < 0.5f) {
                PhObj* body = m_vehicle->m_physics;
                float speed = body->m_velocity.x * normal.x + body->m_velocity.y * normal.y +
                              body->m_velocity.z * normal.z;
                if (speed < 0.0f) {
                    if (speed > -15.0f) {
                        speed = -15.0f;
                    }
                    float bounce = -1.0f * speed * lbl_802A3710;
                    rmt::Vector push(normal.x * bounce, 0.0f, normal.z * bounce);
                    rmt::Vector velocity(body->m_velocity.x + push.x + push.x,
                                         body->m_velocity.y + push.y + push.y,
                                         body->m_velocity.z + push.z + push.z);
                    Copy(&body->m_velocity, &velocity);
                }
                continue;
            }
            fn_801A3EA0(&normal);
            float lengthSqr = normal.MagnitudeSqr();
            float planeD = normal.x * point.x + normal.y * point.y + normal.z * point.z;
            float length = WheelSqrt3(lengthSqr);
            float distance = rmt::Abs(m_position.x * normal.x + m_position.y * normal.y +
                                      m_position.z * normal.z - planeD) /
                             length;
            rmt::Vector offset;
            if (depth < 0.0f && rmt::Abs(depth) > m_radius) {
                offset.x = normal.x * distance;
                offset.y = normal.y * distance;
                offset.z = normal.z * distance;
            } else {
                float scale = -1.0f * distance;
                offset.x = normal.x * scale;
                offset.y = normal.y * scale;
                offset.z = normal.z * scale;
            }
            rmt::Vector onPlane;
            onPlane.x = m_position.x + offset.x;
            onPlane.y = m_position.y + offset.y;
            onPlane.z = m_position.z + offset.z;
            float upDot = normal.x * upX + normal.y * upY + normal.z * upZ;
            if (upDot < 0.64279f) {
                rmt::Vector impulse;
                impulse.x = normal.x;
                impulse.y = normal.y;
                impulse.z = normal.z;
                if (rmt::Abs(depth) > 5.0f) {
                    fn_800B262C(m_vehicle, 0);
                }
                float strength = rmt::Abs(depth);
                impulse.x *= strength;
                impulse.y *= strength;
                impulse.z *= strength;
                m_vehicle->m_physics->ApplyImpulse(&impulse);
            } else {
                float reach = unk14 + (m_radius + unk10) - 3.0f * unk10;
                rmt::Vector target(onPlane.x + normal.x * reach, onPlane.y + normal.y * reach,
                                   onPlane.z + normal.z * reach);
                rmt::Vector delta = target - m_position;
                float move = delta.Magnitude();
                if (delta.y < 0.0f) {
                    move *= -1.0f;
                }
                move = move / (upX * normal.x + upY * normal.y + upZ * normal.z);
                if (i == 0) {
                    lift = move;
                } else if (move > lift) {
                    lift = move;
                }
            }
        }
        m_localPosition.y += lift;
        m_compression = m_localPosition.y - m_offset.y;
        if (m_compression > m_travel) {
            float excess = m_compression - m_travel;
            m_compression = m_travel;
            float hit = excess;
            m_localPosition.y = m_offset.y + m_travel;
            fn_801A2CC0(&transform, &m_localPosition, &m_position);
            if (excess > 3.0f) {
                hit = 3.0f;
            }
            if (hit > m_vehicle->m_unk3A0) {
                m_vehicle->m_unk3A0 = hit;
                rmt::Vector impulse(upX, upY, upZ);
                impulse.x *= hit;
                impulse.y *= hit;
                impulse.z *= hit;
                m_vehicle->m_physics->ApplyImpulse(&impulse);
                m_vehicle->m_unk120->m_unk4B0 += 0.5f * hit;
            }
        } else if (m_compression < -m_travel) {
            m_compression = -m_travel;
            m_localPosition.y = m_offset.y - m_travel;
            fn_801A2CC0(&transform, &m_localPosition, &m_position);
        } else {
            fn_801A2CC0(&transform, &m_localPosition, &m_position);
        }
    } else {
        Relax();
        fn_801A2CC0(&transform, &m_localPosition, &m_position);
    }
}

// 0x800B5B88
void Wheel::Relax() {
    m_compression = m_localPosition.y - m_offset.y;
    m_compression = 0.985f * m_compression;
    m_localPosition.y = m_offset.y + m_compression;
}

// 0x800B5BBC
// NONMATCHING: frame 0xC0 vs 0xD0 (one unexplained 0xC slot above `up`) and the load order of
// the up row; otherwise identical
bool Wheel::GetForce(rmt::Vector* force) {
    if (!m_onGround) {
        force->x = 0.0f;
        force->y = 0.0f;
        force->z = 0.0f;
        return false;
    }
    m_compression = m_localPosition.y - m_offset.y;
    rmt::Matrix transform;
    m_vehicle->m_physics->GetTransform(&transform);
    rmt::Vector up(transform.m[1][0], transform.m[1][1], transform.m[1][2]);
    fn_801A3EA0(&up);
    float spring = m_stiffness * m_compression;
    spring += m_unk94 * m_compression * rmt::Abs(m_compression);
    rmt::Vector velocity;
    m_vehicle->m_physics->GetPointVelocity(&m_position, &velocity);
    bool clamped = false;
    float speed = up.x * velocity.x + up.y * velocity.y + up.z * velocity.z;
    float limit = m_vehicle->m_maxDamperSpeed;
    if (speed < 0.0f) {
        if (speed < -limit) {
            speed = -limit;
            clamped = true;
        }
    } else if (speed > limit) {
        speed = limit;
        clamped = true;
    }
    float damper = -speed * m_damping;
    if (rmt::Abs(damper) > rmt::Abs(spring)) {
        float springSign = Sign(spring);
        float damperSign = Sign(damper);
        if (damperSign != springSign) {
            clamped = true;
        }
    }
    force->x = up.x;
    force->y = up.y;
    force->z = up.z;
    float total = spring + damper;
    force->x *= total;
    force->y *= total;
    force->z *= total;
    return clamped;
}

// 0x800B5DE4
// (__sinit_VehicleWheel_cpp: the header statics)

// @rename 0x800B5174 __ct__12WheelContactFv
// @rename 0x801A1F58 Identity__Q23rmt6MatrixFv
