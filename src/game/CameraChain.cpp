// The CameraChain TU: .text 0x800BF0DC-0x800C0370 (__sinit 0x800C031C, inside this unit's
// range), vtable __vt__11CameraChain 0x802172B0. The out-of-line rmt::Vector copy constructor
// (0x800BF484) is emitted mid-TU because the inliner stops at the third nesting level
// (Update -> ApplyCarOffset -> AddCarOffset -> operator+=(Vector) by-value copy).

// TODO(header): MSL math
extern "C" float sqrtf(float x);
// end TODO(header)

#define RMT_VECTOR_COPY_CTOR // see radmath/vector.hpp
#define RMT_VECTOR_ASSIGN
#include "radmath/radmath.hpp"
// TODO(header): radmath functions called by address
extern "C" void fn_801A1FE4(rmt::Matrix* m);                 // clear the translation
// @rename 0x801A3BC4 Transform__Q23rmt6VectorFRCQ23rmt6Matrix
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

#include "game/CameraChain.h"
#include "game/SuperCam.h"

// TODO(header): PhObj (physics object, game/tMoveableObject.h)
class PhObj {
public:
    virtual void vf08();
#ifdef PORT
    virtual void port_dtor_slot_vf08(); // GCC's second destructor slot
#endif
    virtual void vf0C();
    virtual void GetPosition(rmt::Vector* out); // 0x10
    virtual void vf14();
    virtual void vf18();
    virtual void vf1C();
    virtual void vf20();
    virtual void vf24();
    virtual void GetTransform(rmt::Matrix* out); // 0x28
};
// end TODO(header)

// TODO(header): Vehicle / Player / AiPlayer (game/Player.h)
struct VehicleUnk120 {
    unsigned char m_pad0[0x424];
    rmt::Vector m_cameraOffset; // 0x424
};
class Vehicle {
public:
    unsigned char m_pad0[0x120];
    rmt::Vector& GetCameraOffset() { return m_unk120->m_cameraOffset; }

    VehicleUnk120* m_unk120; // 0x120
    unsigned char m_pad124[0x4];
    PhObj* m_physics;        // 0x128
};
struct ChainPlayer {
    unsigned char m_pad0[0xC];
    Vehicle* m_vehicle; // 0xC
    unsigned char m_pad10[0x20];
};
extern "C" ChainPlayer lbl_8026AA48[2];
struct ChainAiDriver {
    unsigned char m_pad0[0x60];
    bool m_active; // 0x60
};
struct ChainAiPlayer {
    unsigned char m_pad0[0xC];
    Vehicle* m_vehicle; // 0xC
    unsigned char m_pad10[0x24];
    ChainAiDriver* m_driver; // 0x34
};
extern "C" ChainAiPlayer lbl_8026AE20[2];
// end TODO(header)

// TODO(header): TripManager / Passenger (game/TripManager.h, game/Passenger.h)
class Passenger {
public:
    virtual void vf08();
#ifdef PORT
    virtual void port_dtor_slot_vf08(); // GCC's second destructor slot
#endif
    virtual void vf0C();
    virtual void vf10();
    virtual void vf14();
    virtual const rmt::Vector* GetPosition(); // 0x18
    float fn_80086150();
};
class TripManager {
public:
    Passenger* GetPassenger();
    unsigned char m_pad0[0x78];
};
extern "C" TripManager lbl_8026A434;
// end TODO(header)

// 0x800BF0DC
CameraChainLink::CameraChainLink()
    : m_locator(0), m_spline(0), m_done(false), m_duration(0.0f), m_time(0.0f),
      m_posVel(0.0f, 0.0f, 0.0f), m_targetType(1), m_defaultTargetType(1),
      m_targetVel(0.0f, 0.0f, 0.0f), m_carRelative(false), m_transition(0.0f) {}

// 0x800BF128
CameraChainLink::~CameraChainLink() {}

// 0x800BF168
void CameraChainLink::SetTargetType(int type) {
    if (m_defaultTargetType != 0) {
        m_targetType = type;
    }
}

// Moves v from the player car's space into the world (adds the car's camera offset first).
inline void AddCarOffset(rmt::Vector* v, int player) {
    *v += lbl_8026AA48[player].m_vehicle->GetCameraOffset();
    rmt::Matrix m;
    lbl_8026AA48[player].m_vehicle->m_physics->GetTransform(&m);
    fn_801A1FE4(&m);
    v->Transform(m);
    rmt::Vector carPos;
    lbl_8026AA48[player].m_vehicle->m_physics->GetPosition(&carPos);
    *v += carPos;
}

inline void CameraChainLink::ApplyCarOffset(rmt::Vector* v, int player) {
    AddCarOffset(v, player);
}

// 0x800BF17C
// NONMATCHING: frame 0x1D0 vs 0x158 (the inlined temporaries are not overlapped), and the target
// reloads the vehicle's 0x120 field instead of keeping its address; logic identical
void CameraChainLink::UpdateTarget(float dt, rmt::Vector* target, int player) {
    if (m_targetType != 0) switch (m_targetType) {
    case 2: {
        *target = *lbl_8026A434.GetPassenger()->GetPosition();
        target->y += lbl_8026A434.GetPassenger()->fn_80086150();
        break;
    }
    case 3:
        if (lbl_8026AE20[0].m_driver ? lbl_8026AE20[0].m_driver->m_active : false) {
            rmt::Matrix m;
            lbl_8026AE20[0].m_vehicle->m_physics->GetTransform(&m);
            *target = m.Row(3);
        }
        break;
    case 4: {
        rmt::Matrix m;
        lbl_8026AA48[player].m_vehicle->m_physics->GetTransform(&m);
        *target = m.Row(3);
    }
    case 5: {
        rmt::Vector* o = &lbl_8026AA48[player].m_vehicle->GetCameraOffset();
        float x = o->x;
        float y = o->y;
        float z = o->z;
        rmt::Vector pos(x, y, z);
        ApplyCarOffset(&pos, player);
        pos += rmt::Vector(0.0f, 1.0f, 0.0f);
        *target = pos;
        break;
    }
    }
    float x = target->x;
    float y = target->y;
    float z = target->z;
    SuperCam::Spring(&target->x, &m_targetVel.x, x, m_springK);
    SuperCam::Spring(&target->z, &m_targetVel.z, z, m_springK);
    SuperCam::Spring(&target->y, &m_targetVel.y, y, m_springK);
}

// @rename 0x800BF484 __ct__Q23rmt6VectorFRCQ23rmt6Vector

// 0x800BF4A0
// NONMATCHING: frame 0x480 vs 0x320 (inlined temporaries get separate slots in the target) and
// the callee-saved registers are assigned in reverse (target position r31, this r30, target r29,
// player r28); instruction sequence otherwise identical
bool CameraChainLink::Update(float dt, rmt::Vector* position, rmt::Vector* target, int player) {
    if (m_transition && !m_done) {
        rmt::Vector start(0.0f, 0.0f, 0.0f);
        if (m_locator) {
            start = m_locator->m_position;
        } else {
            start = *m_spline->GetPoint(0);
        }
        if (m_carRelative) {
            AddCarOffset(&start, player);
        }
        rmt::Vector d;
        d.Sub(*position, start);
        if (!rmt::Epsilon(d.Magnitude(), 0.05f)) {
            rmt::Vector goal;
            if (m_locator) {
                goal = m_locator->m_position;
            } else {
                goal = *m_spline->GetPoint(0);
            }
            if (m_carRelative) {
                ApplyCarOffset(&goal, player);
            }
            float k;
            if (m_transition <= 1.0f) {
                k = 1.0f;
            } else {
                k = 1.0f / m_transition;
            }
            SuperCam::Spring(&position->x, &m_posVel.x, goal.x, k);
            SuperCam::Spring(&position->z, &m_posVel.z, goal.z, k);
            SuperCam::Spring(&position->y, &m_posVel.y, goal.y, k);
        } else {
            m_done = true;
        }
    } else if (!m_transition && !m_done) {
        m_done = true;
    }

    if (m_done && m_time < m_duration) {
        m_time += dt;
        if (m_locator) {
            *position = m_locator->m_position;
            if (m_carRelative) {
                ApplyCarOffset(position, player);
            }
        } else if (m_spline) {
            float t = m_time / m_duration;
            float last = (float)m_spline->m_numPoints - 1.0f;
            float u = 1.0f + last * t;
            if (u >= last - 1.0f) {
                u = last - 1.0f;
            }
            m_spline->Evaluate(position, u);
            if (m_carRelative) {
                ApplyCarOffset(position, player);
            }
        }
    } else {
        if (m_locator) {
            *position = m_locator->m_position;
        } else {
            m_spline->Evaluate(position, (float)m_spline->m_numPoints - 2.0f);
        }
        if (m_carRelative) {
            ApplyCarOffset(position, player);
        }
    }

    if (m_locator) {
        *target = m_locator->m_target;
        UpdateTarget(dt, target, 0);
    } else if (m_spline) {
        if (m_targetType == 0) {
            if (rmt::Epsilon(m_spline->m_unk10.Magnitude(), 0.001f)) {
                m_spline->Evaluate(target, m_time);
                if (m_carRelative) {
                    ApplyCarOffset(target, player);
                }
            } else {
                *target = m_spline->m_unk10;
                target->x = target->x + position->x;
                target->y = target->y + position->y;
                target->z = target->z + position->z;
            }
        }
        UpdateTarget(dt, target, player);
    }

    if (m_done) {
        if (m_time >= m_duration) {
            return true;
        }
        return false;
    }
    return false;
}

// 0x800BFE50
CameraChain::CameraChain() {
    m_flags = 0;
    m_unk14 = 0;
    m_carMask = 0;
    m_count = 0;
    m_links = 0;
    m_current = 0;
    m_unk2C = false;
    m_targetType = 0;
}

// 0x800BFEB0
CameraChain::~CameraChain() {
    if (m_links) {
        delete[] m_links;
    }
}

// 0x800BFF2C
void CameraChain::SetLinks(CameraChainLink* links, unsigned int count) {
    if (m_links) {
        delete[] m_links;
    }
    m_links = links;
    m_count = count;
}

// 0x800BFF8C
// NONMATCHING: the inlined Reset's Vector temporary sits at sp+0x24 vs sp+0x20; otherwise identical
bool CameraChain::Update(float dt, rmt::Vector* position, rmt::Vector* target, int player) {
    m_unk2C = true;
    if (m_current >= m_count) {
        return true;
    }
    if (m_targetType != 0) {
        m_links[m_current].SetTargetType(m_targetType);
    }
    if (m_links[m_current].Update(dt, position, target, player) && m_current < m_count - 1) {
        m_links[m_current].Reset();
        Next();
    }
    if (m_current >= m_count - 1) {
        return true;
    }
    return false;
}

// 0x800C00D4
// NONMATCHING: the inlined Reset's Vector temporary sits at sp+0x14 vs sp+0x10; otherwise identical
void CameraChain::Reset() {
    m_current = 0;
    m_unk2C = false;
    for (unsigned int i = 0; i < m_count; i++) {
        m_links[i].Reset();
    }
}

// 0x800C01A8
float CameraChain::GetTotalTime() {
    float total = 0.0f;
    for (unsigned int i = 0; i < m_count; i++) {
        CameraChainLink* link = &m_links[i];
        total += link->m_duration + link->m_transition;
    }
    return total;
}

// 0x800C02C0
void CameraChain::SetTargetType(int type, bool next) {
    m_targetType = type;
    if (next) {
        Next();
    }
    if (m_current < m_count) {
        m_links[m_current].SetTargetType(m_targetType);
    }
}

// 0x800C031C
