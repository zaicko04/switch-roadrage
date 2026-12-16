// UNIT-NOTE: the Behaviour TU: .text 0x8008CEEC-0x8008DB0C (Seek, Pursuit, Arrival and
// AvoidObstacles; __sinit 0x8008D954, then the weak dtors/GetType 0x8008D990-0x8008DB0C, which
// are the provisional units AvoidObstacles_2, Arrival, Pursuit and Seek), .data
// 0x80212774-0x80212818, .sdata 0x802A2C88-0x802A2CD0.
#include "game/Behaviour.h"
#include "game/cGridManager.h"
#include "game/EventListener.h"

extern "C" EventManager lbl_80269D84;
extern "C" cGridManager lbl_8026A92C;

// TODO(header): radmath
extern "C" rmt::Vector* fn_801A3EA0(rmt::Vector* v);            // Vector::Normalize
// @rename 0x801A3BC4 Transform__Q23rmt6VectorFRCQ23rmt6Matrix
inline float Distance(const rmt::Vector& a, const rmt::Vector& b) {
    rmt::Vector d;
    d.Sub(a, b);
    return d.Magnitude();
}
// end TODO(header)

// TODO(header): vehicle / collision volumes
extern "C" void fn_800B29B4(tBehaviourCar* car, rmt::Vector* out); // GetPosition
struct tCollisionVolume;
struct tCollisionVolumeList {
    unsigned char m_pad0[0x8];
    int m_count;                  // 0x8
    unsigned char m_padC[0x4];
    tCollisionVolume** m_volumes; // 0x10
};
struct tCollisionVolume {
    virtual void vf08();
#ifdef PORT
    virtual void port_dtor_slot_vf08(); // GCC's second destructor slot
#endif
    virtual void vf0C();
    virtual void vf10();
    virtual void vf14();
    virtual void vf18();
    virtual void Update(); // 0x1C
    rmt::Vector m_position;         // 0x4
    unsigned char m_pad10[0xC];
    float m_radius;                 // 0x1C
    unsigned char m_pad20[0xC];
    tCollisionVolumeList* m_sub;    // 0x2C
    void GetSphere(struct Sphere* s);
};
extern "C" void fn_8012A7B0(tCollisionVolume* volume, rmt::Vector* out, int unk);
struct tCollisionPhysics {
    unsigned char m_pad0[0x3C];
    tCollisionVolume* m_volume; // 0x3C
};
struct DynamicDataObj {
    unsigned char m_pad0[0x18];
    tWorldObject* m_object; // 0x18
};
extern "C" int fn_800C247C(DynamicDataObj* object); // state
struct Sphere {
    rmt::Vector centre;
    float radius;
};
inline void tCollisionVolume::GetSphere(Sphere* s) {
    s->centre.x = m_position.x;
    s->centre.y = m_position.y;
    s->centre.z = m_position.z;
    s->radius = m_radius;
}
// end TODO(header)

// Header-level statics seen in many game TUs (each TU has its own copy).
// TODO(header): unknown 8-byte type whose constructor sets its first word to -1
struct UnkHandle {
    UnkHandle() : m_id(-1) {}
    int m_id;   // 0x0
    int m_unk4; // 0x4
};
// end TODO(header)
static rmt::Vector s_unkVector0(0.0f, 1.0f, 0.0f);
static UnkHandle s_unkHandle;
static rmt::Vector s_unkVector1(0.0f, 0.0f, 0.0f);
static rmt::Vector s_unkVector2(0.0f, 0.0f, 0.0f);

// .sdata 0x802A2C88
static float s_maxSpeed = 60.0f;

// 0x8008CEEC
rmt::Vector Seek::Apply(BehaviourTarget* target, tBehaviourCar* car) {
    rmt::Vector force(0.0f, 0.0f, 0.0f);
    rmt::Vector position;
    char unused[0x14]; // frame filler
    fn_800B29B4(car, &position);
    force.x = target->m_position.x - position.x;
    force.y = target->m_position.y - position.y;
    force.z = target->m_position.z - position.z;
    force.Normalize();
    force.x *= s_maxSpeed;
    force.y *= s_maxSpeed;
    force.z *= s_maxSpeed;
    rmt::Vector& velocity = car->m_drawable->m_velocity;
    force.x -= velocity.x;
    force.y -= velocity.y;
    force.z -= velocity.z;
    return force;
}

// 0x8008CFF4
Pursuit::Pursuit() {
    m_unk4 = 1.0f;
    m_unk8 = 1.0f;
    m_lookAhead = 0.2f;
}

// NONMATCHING: frame 0x78 vs 0xE8 (stack offsets), fp register choice computing predicted, and
// the final scale loads m_unk3D8 before x where the target loads x first.
// 0x8008D024
rmt::Vector Pursuit::Apply(BehaviourTarget* target, tBehaviourCar* car) {
    rmt::Vector position;
    fn_800B29B4(car, &position);
    position.y = 0.0f;
    float t = m_lookAhead;
    rmt::Vector predicted(target->m_position.x + target->m_velocity.x * t,
                          target->m_position.y + target->m_velocity.y * t,
                          target->m_position.z + target->m_velocity.z * t);
    float dx = predicted.x - position.x;
    float dy = predicted.y - position.y;
    float dz = predicted.z - position.z;
    float distance = sqrtf(dx * dx + dy * dy + dz * dz);
    if (distance / car->m_drawable->m_velocity.Magnitude() < car->m_unk3D4) {
        lbl_80269D84.TriggerEvent(0x41, 0);
    }
    predicted.x -= position.x;
    predicted.y -= position.y;
    predicted.z -= position.z;
    float speed = s_maxSpeed;
    rmt::Vector* dir = fn_801A3EA0(&predicted);
    dir->x *= speed;
    dir->y *= speed;
    dir->z *= speed;
    rmt::Vector result;
    result.x = dir->x * car->m_unk3D8;
    result.y = dir->y * car->m_unk3D8;
    result.z = dir->z * car->m_unk3D8;
    return result;}

// 0x8008D1E0
rmt::Vector Arrival::Apply(BehaviourTarget* target, tBehaviourCar* car) {
    rmt::Vector force(0.0f, 0.0f, 0.0f);
    rmt::Vector position;
    char unused[0x10]; // frame filler
    fn_800B29B4(car, &position);
    float ratio = Distance(target->m_position, position) / m_speed;
    if (ratio < m_threshold) {
        lbl_80269D84.TriggerEvent(0x41, 0);
    }
    float speed = ratio < s_maxSpeed ? ratio : s_maxSpeed;
    force.x = target->m_position.x - position.x;
    force.y = target->m_position.y - position.y;
    force.z = target->m_position.z - position.z;
    force.Normalize();
    force.x *= speed;
    force.y *= speed;
    force.z *= speed;
    rmt::Vector& velocity = car->m_drawable->m_velocity;
    force.x -= velocity.x;
    force.y -= velocity.y;
    force.z -= velocity.z;
    return force;
}

// TODO(header): MSL math.h sqrtf body (the calls above are compiled before it and stay out of line)
extern "C" {
inline float sqrtf(float x) {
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
}
// end TODO(header)

// NONMATCHING: frame 0x78 vs 0xA0, a `mr r3,r0` copy of volume in the target, fp register
// allocation (z/width live ranges) and the tmin/tmax moves.
// 0x8008D378
bool AvoidObstacles::Intersect(void* object, rmt::Matrix* toLocal, float* distance, float* side) {
    tCollisionVolume* volume = (tCollisionVolume*)object;
    Sphere sphere;
    sphere.centre.x = volume->m_position.x;
    sphere.centre.y = volume->m_position.y;
    sphere.centre.z = volume->m_position.z;
    sphere.radius = volume->m_radius;
    rmt::Vector axis;
    fn_8012A7B0(volume, &axis, 0);
    float slope = rmt::Abs(axis.x / axis.z);
    sphere.centre.Transform(*toLocal);
    if (sphere.centre.z < 0.0f) {
        return false;
    }
    if (slope > 1.3f && sphere.radius > 20.0f) {
        return false;
    }
    if (sphere.radius > 30.0f) {
        return false;
    }
    if (sphere.centre.z > m_length + sphere.radius) {
        return false;
    }
    if (rmt::Abs(sphere.centre.x) > m_width + sphere.radius) {
        return false;
    }
    float a = 1.0f;
    float b = 2.0f * -sphere.centre.z;
    float c = (sphere.centre.z * sphere.centre.z + sphere.centre.x * sphere.centre.x) - (m_width + sphere.radius) * (m_width + sphere.radius);
    float t1 = a * ((-b + sqrtf(b * b - 4.0f * a * c)) * 0.5f);
    float t2 = a * ((-b - sqrtf(b * b - 4.0f * a * c)) * 0.5f);
    float tmin;
    float tmax;
    if (t1 < t2) {
        tmin = t1;
        tmax = t2;
    } else {
        tmin = t2;
        tmax = t1;
    }
    if (tmin < 0.0f) {
        tmin = tmax;
    }
    *distance = tmin;
    *side = -sphere.centre.x;
    return true;
}

// NONMATCHING: frame 0x130 vs 0x188; only the stack offsets differ.
// 0x8008D654
rmt::Vector AvoidObstacles::Apply(BehaviourTarget* target, tBehaviourCar* car) {
    rmt::Vector position;
    fn_800B29B4(car, &position);
    lbl_8026A92C.ForEach(0x20000001, Collect, this, false, 0, position.x, position.z, m_radius);
    rmt::Matrix transform;
    car->m_drawable->GetTransform(&transform);
    rmt::Matrix toLocal = transform;
    toLocal.InvertOrtho();
    float best = 0.0f;
    float steer = 0.0f;
    AvoidObstacles* self = this;
    for (tWorldObject** it = m_obstacles.begin(); it != m_obstacles.end(); it++) {
        tCollisionVolume* volume = ((tCollisionPhysics*)(*it)->m_physics)->m_volume;
        float distance = 0.0f;
        float side = 0.0f;
        if (volume) {
            volume->Update();
            tCollisionVolumeList* sub = volume->m_sub;
            if (sub && sub->m_count > 0.0f) {
                volume = sub->m_volumes[0];
            }
            if (self->Intersect(volume, &toLocal, &distance, &side)) {
                float weight;
                if (rmt::Abs(weight = 1.0f / distance) > best) {
                    best = weight;                    steer = side * self->m_strength;
                }
            }
        }
    }
    m_obstacles.clear();
    rmt::Vector force(steer, 0.0f, 0.0f);
    if (steer) {
        transform.IdentityTranslation();
        force.Transform(transform);
    }
    return force;
}

inline AvoidObstacles* ToAvoid(void* context) {
    return (AvoidObstacles*)context;
}

// 0x8008D8D8
void AvoidObstacles::Collect(void* context, CellObject* object) {
    AvoidObstacles* self = ToAvoid(context);
    if (object->m_flags & 0x20000000) {
        DynamicDataObj* dynamic = (DynamicDataObj*)object->m_object;
        if (fn_800C247C(dynamic) == 0) {
            self->AddObstacle(dynamic->m_object);
        }
    } else {
        self->AddObstacle((tWorldObject*)object->m_object);
    }
}

// @rename 0x8008D954 __sinit_AvoidObstacles_cpp

// (merged from game/AvoidObstacles_2.cpp)
// @rename 0x8008D990 __dt__14AvoidObstaclesFv
// @rename 0x8008DA08 GetType__14AvoidObstaclesFv
// (merged from game/Arrival.cpp)
// @rename 0x8008DA10 __dt__7ArrivalFv
// @rename 0x8008DA5C GetType__7ArrivalFv
// (merged from game/Pursuit.cpp)
// @rename 0x8008DA64 __dt__7PursuitFv
// @rename 0x8008DAB0 GetType__7PursuitFv
// (merged from game/Seek.cpp)
// @rename 0x8008DAB8 __dt__4SeekFv
// @rename 0x8008DB04 GetType__4SeekFv
