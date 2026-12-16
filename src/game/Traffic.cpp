// UNIT-NOTE: the Traffic TU: .text 0x80091DB8-0x80093368 (__sinit 0x800932AC, .ctors
// 0x801FC488; weak tail 0x800932E8-0x80093368 = the Lane inlines called through a Lane*
// (GetLength, GetPoint, GetOffset) and Traffic::vf5C), .data 0x80213278-0x802133F0
// (__vt__7Traffic 0x80213368), .sdata 0x802A2DD0-0x802A2E18.
#include "game/Traffic.h"
#include "game/CAIMessageRouter.h"
#include "game/CGameSettings.h"
#include "game/CellObject.h"
#include "game/EventListener.h"

// TODO(header): MSL / radmath helpers
extern "C" void fn_800FF944(unsigned int seed); // srand
extern "C" int fn_800FF94C();                   // rand
extern "C" void fn_801A2514(rmt::Matrix* m, rmt::Vector* heading); // FillHeading
extern "C" void fn_801A2664(rmt::Matrix* m, const rmt::Vector* heading,
                            const rmt::Vector* up); // FillHeading with up
// @rename 0x801A3BC4 Transform__Q23rmt6VectorFRCQ23rmt6Matrix
// end TODO(header)

// TODO(header): tWorldObject methods (pure3d/tWorldObject.cpp; game/tMoveableObject.h still
// carries its own tWorldObject stand-in) and tAIMoveableObject::SetPosition
struct tWorldObjectEvent {
    tWorldObjectEvent() : m_unk0(0), m_object(0), m_impulse(0.0f) {}
    void* m_unk0;            // 0x0
    tWorldObject* m_object;  // 0x4
    rmt::Vector m_position;  // 0x8
    float m_impulse;         // 0x14
};
extern "C" void fn_8008B8B0(tWorldObject* object, const rmt::Vector* pos, float impulse); // PlaySound
extern "C" void fn_8008B924(tWorldObject* object, tCollision* collision, const rmt::Vector* pos,
                            float impulse); // PlayCollisionSound
extern "C" void fn_8008B97C(tWorldObject* object, int id, void* data); // TriggerHitEvent
extern "C" void fn_8008BBAC(tWorldObject* object, const rmt::Vector* pos, float impulse); // PlayHitEffect(pos); the target passes the impulse in f1 too
extern "C" void fn_8008BBDC(tWorldObject* object, tWorldObjectEvent* event, void* unk,
                            const rmt::Vector* pos, float impulse); // FillEvent
extern "C" void fn_80080FD8(tAIMoveableObject* object, rmt::Vector* pos); // SetPosition
// end TODO(header)

// TODO(header): collision data (see game/Pedestrian.cpp)
struct tCollisionOwner {
    unsigned char m_pad0[0x114];
    int m_unk114; // 0x114
};
struct tCollision {
    unsigned char m_pad0[0x10];
    tCollisionOwner* m_owner; // 0x10
};
// end TODO(header)

// TODO(header): the players (see game/Pedestrian.cpp)
class tPlayerDrawable {
public:
    virtual void vf08();
#ifdef PORT
    virtual void port_dtor_slot_vf08(); // GCC's second destructor slot
#endif
    virtual void vf0C();
    virtual void vf10();
    virtual void vf14();
    virtual rmt::Vector* GetPositionPtr(); // 0x18 (PhObj::GetPositionPtr)
    unsigned char m_pad4[0xAC];
    rmt::Vector m_velocity; // 0xB0
};
struct tPlayerCar {
    unsigned char m_pad0[0x128];
    tPlayerDrawable* m_drawable; // 0x128
};
struct tPlayerInfo {
    unsigned char m_pad0[0xC];
    tPlayerCar* m_car; // 0xC
    unsigned char m_pad10[0x20];
};
extern "C" tPlayerInfo lbl_8026AA48[];
// end TODO(header)

// TODO(header): cGridManager (only what is used here; see game/cGridManager.h)
class cGridManager {
public:
    void Add(CellObject* object, rmt::Vector* pos);
    void Remove(CellObject* object);
    void Add(CellObject* object, rmt::Vector pos) {
        rmt::Vector* p = &pos;
        Add(object, p);
    }
    void Move(CellObject* object, rmt::Vector pos) {
        if (object->m_cell) {
            Remove(object);
            Add(object, pos);
        } else {
            Add(object, pos);
        }
    }
    unsigned char m_pad0[0xA0];
};
extern "C" cGridManager lbl_8026A92C;
// end TODO(header)

// TODO(header): TrafficManager (game/TrafficManager.cpp, global lbl_8026ABF0)
class TrafficManager {
public:
    unsigned char m_pad0[0x18];
    int m_count; // 0x18 active (registered) traffic cars
    unsigned char m_pad1C[0x114];
};
extern "C" TrafficManager lbl_8026ABF0;
extern "C" void fn_800939FC(TrafficManager* manager, Traffic* traffic); // register
extern "C" void fn_80094D0C(void* p, Traffic* traffic);
extern "C" float lbl_802A2E34; // follow distance (20.0)
extern "C" int lbl_802A2E44;   // the count above which traffic crawls (5)
// end TODO(header)

extern "C" EventManager lbl_80269D84;

// AI message types delivered by the router
enum {
    AI_ENTER = 0x80000001,
    AI_EXIT = 0x80000002,
    AI_UPDATE = 0x80000003
};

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

extern "C" bool lbl_802A2DD0 = true; // the look-ahead can be set

inline void VAdd(rmt::Vector& v, const rmt::Vector& a) {
    v.x += a.x;
    v.y += a.y;
    v.z += a.z;
}
// the distance between two world objects
inline float Distance(tWorldObject* a, tWorldObject* b) {
    rmt::Vector d;
    rmt::Vector* q = a->GetPosition();
    d.x = q->x;
    d.y = q->y;
    d.z = q->z;
    rmt::Vector* p = b->GetPosition();
    d.x -= p->x;
    d.y -= p->y;
    d.z -= p->z;
    return d.Magnitude();
}
inline float RandScale(float max) {
    return max * (fn_800FF94C() / 32767.0f);
}

// 0x80091DB8
Traffic::Traffic(int type) {
    m_lane = 0;
    m_active = false;
    m_registered = false;
    m_unk120 = 0.0f;
    m_t = 0.0f;
    m_length = 0.0f;
    m_lookAhead = 0.125f;
    m_speed = 0.0f;
    m_targetSpeed = 30.0f;
    m_maxSpeed = 30.0f;
    m_accel = 8.0f;
    m_segmentLength = 0.0f;
    m_segmentPos = 0.0f;
    m_unk160 = 0.0f;
    m_type = type;
    m_follow = 0;
    m_unk17C = 0;
    m_unk180 = 0;
    m_unk184 = 0;
    m_unk188 = 0;
    fn_800FF944(fn_80018A7C());
    m_maxSpeed = 20.0f + RandScale(20.0f);
    m_unkB5 = false;
}

// 0x80091EB8
Traffic::~Traffic() {}

// 0x80091F1C
void Traffic::AddToGrid() {
    CellObject* cell = new CellObject(this, 4);
    SetCellObject(cell);
}

// 0x80091FA4
void Traffic::SetLane(Lane* lane, float t) {
    m_lane = lane;
    m_t = t;
    m_length = m_lane->GetLength();
}

// 0x80091FEC
bool Traffic::HandleMessage(unsigned int state, AIMessage* message, int unk) {
    if (state == 0) {
        unsigned int type = message->m_type;
        if (type == AI_ENTER) {
            unsigned int current = m_state;
            vf6C(current);
            rmt::Vector zero(0.0f, 0.0f, 0.0f);
            SetPosition(&zero);
            return true;
        }
        if (type == 0) {
            fn_800804B8(this, 7, false);
            return true;
        }
        if (type == 8) {
            fn_800804B8(this, 9, false);
            return true;
        }
        if (type == 3) {
            fn_800804B8(this, 2, true);
            return true;
        }
    } else if (state == 8) {
        unsigned int type = message->m_type;
        if (type == AI_ENTER) {
            unsigned int current = m_state;
            vf6C(current);
            return true;
        }
        if (type == AI_UPDATE) {
            return true;
        }
        if (type == AI_EXIT) {
            return true;
        }
    } else if (state == 2) {
        unsigned int type = message->m_type;
        if (type == AI_ENTER) {
            unsigned int current = m_state;
            vf6C(current);
            fn_800804B8(this, 3, true);
            return true;
        }
        if (type == AI_EXIT) {
            return true;
        }
    } else if (state == 3) {
        unsigned int type = message->m_type;
        if (type == AI_ENTER) {
            unsigned int current = m_state;
            vf6C(current);
            return true;
        }
        if (type == AI_UPDATE) {
            Drive(m_unkB0);
            return true;
        }
        if (type == 3) {
            fn_800804B8(this, 2, true);
            return true;
        }
        if (type == AI_EXIT) {
            return true;
        }
    } else if (state == 7) {
        unsigned int type = message->m_type;
        if (type == AI_ENTER) {
            unsigned int current = m_state;
            vf6C(current);
            return true;
        }
        if (type == AI_UPDATE) {
            if (!m_registered) {
                fn_800939FC(&lbl_8026ABF0, this);
                m_registered = true;
            }
            return true;
        }
        if (type == 0) {
            return true;
        }
    } else if (state == 9) {
        unsigned int type = message->m_type;
        if (type == AI_ENTER) {
            unsigned int current = m_state;
            vf6C(current);
            return true;
        }
        if (type == AI_UPDATE) {
            if (!m_registered) {
                fn_800939FC(&lbl_8026ABF0, this);
                m_registered = true;
            }
            return true;
        }
        if (type == AI_EXIT) {
            return true;
        }
    } else {
        return false;
    }
    return false;
}

// 0x8009230C
void Traffic::Drive(float dt) {
    rmt::Vector start = *GetPosition();
    bool wrapped = false;
    Accelerate(dt);
    AvoidPlayers();
    Follow();
    if (m_speed > 0.0f) {
        rmt::Vector step;
        step.y = 0.0f;
        step.x = 0.0f;
        float d = m_speed * dt;
        step.z = d;
        m_segmentPos += step.z;
        if (m_segmentPos >= m_segmentLength) {
            step.z -= m_segmentPos - m_segmentLength;
            wrapped = true;
        }
        step.Transform(*GetTransform());
        step.x += start.x;
        step.y += start.y;
        step.z += start.z;
        Move(&step);
        if (wrapped) {
            Move(&m_target);
            float rest = (m_segmentPos - m_segmentLength) / m_speed;
            m_t += m_lookAhead;
            rmt::Vector next;
            bool end = m_lane->GetPoint(m_t, &next);
            Advance(0.0f);
            if (end) {
                fn_80080514(this, 8, this, 0, 0);
            } else {
                SetTarget(next, &m_from);
                Drive(rest);
            }
        }
    }
}

inline float Dist(const rmt::Vector* p, const rmt::Vector& c) {
    rmt::Vector diff;
    diff.x = p->x - c.x;
    diff.y = p->y - c.y;
    diff.z = p->z - c.z;
    return diff.Magnitude();
}

inline float DistTo(rmt::Vector& a, const rmt::Vector& b) {
    a.x -= b.x;
    a.y -= b.y;
    a.z -= b.z;
    return a.Magnitude();
}

// 0x80092504
// NONMATCHING: CW keeps the car position in FPRs; the target keeps it (and the distance
// vector) in memory, giving a 0xF0 frame with 7 FPRs instead of 0xB8 with 10. Logic is identical.
void Traffic::AvoidPlayers() {
    for (int i = 0; i < lbl_80269DA4.fn_8001825C(); i++) {
        tPlayerDrawable* car = lbl_8026AA48[i].m_car->m_drawable;
        rmt::Vector* v = &car->m_velocity;
        rmt::Vector vel;
        vel.x = v->x;
        vel.y = v->y;
        vel.z = v->z;
        rmt::Vector carPos;
        rmt::Vector* q = car->GetPositionPtr();
        carPos.x = q->x;
        carPos.y = q->y;
        carPos.z = q->z;
        float time = Dist(GetPosition(), carPos) / m_targetSpeed;
        rmt::Vector ahead;
        ahead.y = 0.0f;
        ahead.x = 0.0f;
        float d = m_speed * time;
        ahead.z = d;
        ahead.Transform(*GetTransform());
        VAdd(ahead, *GetPosition());
        vel.x *= time;
        vel.y *= time;
        vel.z *= time;
        VAdd(carPos, vel);
        if (time < 1.0f && DistTo(carPos, ahead) < 5.0f) {
            m_speed = 0.0f;
        }
    }
}

// 0x80092778
// NONMATCHING: frame 0x40 with the distance vector at 0x24 in the target; here it sits at 0x20
void Traffic::Follow() {
    if (m_follow) {
        float dist = Distance(m_follow, this);
        if (dist < lbl_802A2E34) {
            m_speed = m_speed * (dist - 8.0f) / (1.0f + lbl_802A2E34);
        } else {
            m_targetSpeed = m_targetSpeed = fn_800FF94C() % 20 + 10;
        }
    }
}

// 0x800928B8
void Traffic::Accelerate(float dt) {
    if (lbl_8026ABF0.m_count >= lbl_802A2E44) {
        m_speed = 5.0f;
        return;
    }
    float delta = dt * m_accel;
    if (m_targetSpeed > m_speed) {
        m_speed += delta;
        if (m_speed > m_maxSpeed) {
            m_speed = m_maxSpeed;
        }
    } else {
        m_speed -= delta;
    }
    if (m_speed < 0.0f) {
        m_speed = 0.0f;
    }
}

// 0x80092934
// NONMATCHING: frame 0xC0 vs 0xB8 (8 bytes of unidentified padding); code and registers match
void Traffic::SetTarget(rmt::Vector target, const rmt::Vector* from) {
    rmt::Vector* p = GetPosition();
    float px = p->x;
    float py = p->y;
    float pz = p->z;
    rmt::Vector dir;
    if (from) {
        dir.x = target.x - from->x;
        dir.y = target.y - from->y;
        dir.z = target.z - from->z;
    } else {
        dir.x = target.x - px;
        dir.y = target.y - py;
        dir.z = target.z - pz;
    }
    rmt::Matrix m;
    m.Identity();
    rmt::Vector up(0.0f, 1.0f, 0.0f);
    fn_801A2664(&m, &dir, &up);
    rmt::Vector offset(m_lane->GetOffset(), 0.0f, 0.0f);
    offset.Transform(m);
    m_from.x = target.x;
    m_from.y = target.y;
    m_from.z = target.z;
    target.x += offset.x;
    target.y += offset.y;
    target.z += offset.z;
    m_target.x = target.x;
    m_target.y = target.y;
    m_target.z = target.z;
    SetTransform(&m);
    dir.x = m_target.x - px;
    dir.y = m_target.y - py;
    dir.z = m_target.z - pz;
    rmt::Vector forward(0.0f, 0.0f, 1.0f);
    forward.Transform(m);
    m_segmentLength = dir.Magnitude();
    m_segmentPos = 0.0f;
}

// 0x80092B50
void Traffic::Move(rmt::Vector* pos) {
    lbl_8026A92C.Move(m_cellObject, *pos);
    SetPosition(pos);
}

// 0x80092C40
void Traffic::vf6C(unsigned int state) {}

// 0x80092C44
void Traffic::SetFollow(tWorldObject* object) {
    m_follow = object;
}

// 0x80092C4C
void Traffic::SetUnk17C(void* p) {
    m_unk17C = p;
}

// 0x80092C54
void Traffic::Advance(float dt) {
    m_t += dt;
    if (m_t > m_length) {
        m_t = m_t - m_length;
    }
}

// 0x80092C7C
void Traffic::SetLookAhead(float t) {
    if (lbl_802A2DD0) {
        m_lookAhead = t;
        if (m_lookAhead < 0.125f) {
            m_lookAhead = 0.125f;
        } else if (m_lookAhead > 1.0f) {
            m_lookAhead = 1.0f;
        }
    } else {
        m_lookAhead = 0.125f;
    }
}

// 0x80092CC4
void Traffic::Deactivate() {
    if (m_registered) {
        lbl_8026ABF0.m_count--;
    }
    if (m_active && m_lane) {
        m_lane->RemoveTraffic(this);
        m_lane = 0;
    }
    m_segmentPos = 0.0f;
    m_segmentLength = 0.0f;
    m_unk160 = 0.0f;
    m_registered = false;
    m_unk120 = 0.0f;
    m_unkB5 = false;
    if (m_physics) {
        m_physics->SetMode(2);
    }
    fn_800804B8(this, 8, true);
    fn_80082C78();
    if (m_unk180) {
        fn_80094D0C(m_unk180, this);
    }
    m_unk184 = 0;
    m_unk188 = 0;
    lbl_8026A92C.Remove(m_cellObject);
    m_active = false;
}

// 0x80092DD4
void Traffic::Activate() {
    m_active = false;
    m_segmentPos = 0.0f;
    m_segmentLength = 0.0f;
    m_unk160 = 0.0f;
    m_registered = false;
    m_unk120 = 0.0f;
    m_unkB5 = false;
    if (m_physics) {
        m_physics->SetMode(2);
    }
    fn_800804B8(this, 8, true);
    m_active = Place();
}

// 0x80092E5C
// NONMATCHING: two by-value Vector copies (grid add/move) sit 4 bytes higher in the target
bool Traffic::Place() {
    rmt::Vector pos;
    if (m_lane->GetPoint(m_t, &pos)) {
        Deactivate();
        return false;
    }
    rmt::Vector ahead;
    if (m_lane->GetPoint(m_t + m_lookAhead, &ahead)) {
        Deactivate();
        return false;
    }
    m_t += m_lookAhead;
    rmt::Vector next;
    if (m_lane->GetPoint(m_t, &next)) {
        Deactivate();
        return false;
    }
    ahead.x -= pos.x;
    ahead.y -= pos.y;
    ahead.z -= pos.z;
    rmt::Matrix m;
    m.Identity();
    fn_801A2514(&m, &ahead);
    SetTransform(&m);
    ahead.x = pos.x;
    ahead.y = pos.y;
    ahead.z = pos.z;
    rmt::Vector offset(m_lane->GetOffset(), 0.0f, 0.0f);
    offset.Transform(*GetTransform());
    ahead.x += offset.x;
    ahead.y += offset.y;
    ahead.z += offset.z;
    if (!m_cellObject->m_cell) {
        lbl_8026A92C.Add(m_cellObject, ahead);
    }
    Move(&ahead);
    float zero = 0.0f;
    Advance(zero);
    SetTarget(next, &pos);
    return true;
}

// 0x8009316C
void Traffic::SetPosition(rmt::Vector* pos) {
    fn_80080FD8(this, pos);
}

// 0x8009318C
bool Traffic::IsTraffic() {
    return true;
}

// 0x80093194
void Traffic::vf44Traffic() {}

// 0x80093198
void Traffic::OnHit(void* unused, const rmt::Vector* pos, float impulse) {
    fn_8008B8B0(this, pos, impulse);
}

inline float AbsImpulse(float impulse) {
    float r = rmt::Abs(impulse);
    return r;
}

// 0x800931BC
// NONMATCHING: frame and code match; the fabs temporaries sit 4 bytes lower (0x28/0x2c vs 0x2c/0x30)
void Traffic::OnCollision(tCollision* collision, const rmt::Vector* pos, float impulse) {
    if (AbsImpulse(impulse) < 0.00001f) {
        return;
    }
    fn_8008BBAC(this, pos, impulse);
    fn_8008B924(this, collision, pos, impulse);
    tWorldObjectEvent event;
    fn_8008BBDC(this, &event, collision->m_owner, pos, impulse);
    lbl_80269D84.TriggerEvent(10, &event);
    if (collision->m_owner->m_unk114 < 2) {
        fn_8008B97C(this, 12, &event);
    }
}

// 0x800932AC
// @rename 0x800932E8 GetLength__4LaneFv
// @rename 0x80093328 GetPoint__4LaneFfPQ23rmt6Vector
// @rename 0x80093358 GetOffset__4LaneFv
// @rename 0x80093360 vf5C__7TrafficFv
// @rename 0x801A1F58 Identity__Q23rmt6MatrixFv
