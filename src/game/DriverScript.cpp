// The DriverScript TU: .text 0x800B64CC-0x800B9870, .data 0x802166A0-0x80216A50.
// UNIT-NOTE: the provisional unit game/Action.cpp (0x800B9774-0x800B9870) is this TU's weak tail
// (Action::Action, Action::Timeout, Action::HandleEvent, tSafeEntityCaster<Action>::Cast); it
// #includes this file. __sinit is 0x800B9720.
#include "game/DriverScript.h"
#include "game/PtrListIterator.h"
#include "msl/math.h" // MSL float math (fn_801034A4 sinf & co.)
#include "radmath/vector.hpp" // rmt::CartesianToPolar
#include "game/EventListener.h"
#include "game/CGameSettings.h"

// TODO(header): pure3d inventory / context and the safe entity caster
extern "C" void fn_80146EEC(tEntity* entity, const char* name);     // tEntity::SetName
extern "C" unsigned long long fn_80146F38(const char* name);       // tName::MakeUID

class tSafeEntityCasterBase {
public:
    tSafeEntityCasterBase() {}
    virtual tEntity* Cast(tEntity* entity) = 0;
};
template <class T>
class tSafeEntityCaster : public tSafeEntityCasterBase {
public:
    virtual tEntity* Cast(tEntity* entity) { return dynamic_cast<T*>(entity); }
};

class tInventory {
public:
    virtual void vf08();
#ifdef PORT
    virtual void port_dtor_slot_vf08(); // GCC's second destructor slot
#endif
    virtual tEntity* Find(tSafeEntityCasterBase* caster, unsigned long long uid); // 0xC
    virtual void Store(tEntity* entity);                                         // 0x10

    template <class T>
    T* FindUID(unsigned long long uid) {
        tSafeEntityCaster<T> caster;
        T* found = static_cast<T*>(Find(&caster, uid));
        return found;
    }
    template <class T>
    T* Get(unsigned long long uid) {
        return FindUID<T>(uid);
    }
    template <class T>
    T* Find(const char* name) {
        return FindUID<T>(fn_80146F38(name));
    }
};
struct tContext {
    tInventory* m_inventory; // 0x0
};
extern "C" tContext** fn_801402F0(); // p3d::context
namespace p3d {
inline tContext* GetContext() {
    tContext* context = *fn_801402F0();
    return context;
}
inline tInventory* GetInventory() {
    tInventory* inventory = GetContext()->m_inventory;
    return inventory;
}
template <class T>
inline T* find(unsigned long long uid) {
    T* found = GetInventory()->Get<T>(uid);
    return found;
}
template <class T>
inline T* find(const char* name) {
    return GetInventory()->Find<T>(name);
}
} // namespace p3d
// end TODO(header)

// TODO(header): radmath
extern "C" float sqrtf(float x);
extern "C" void fn_801A2764(rmt::Matrix* m);                    // Invert
extern "C" void fn_801A1FE4(rmt::Matrix* m);                    // Transpose
// @rename 0x801A3BC4 Transform__Q23rmt6VectorFRCQ23rmt6Matrix
extern "C" void fn_801A3EA0(rmt::Vector* v);                    // Normalize
// end TODO(header)

// TODO(header): UnkCarEngine (the car's controls; game/CCarEngineController.h)
class UnkCarEngine {
public:
    void fn_80076C9C();
    void fn_80076CB0();
    void fn_80076CC0();
    void fn_80076CD0();
    void fn_80076CE8();
    void ResetF5() {
        m_unkF5 = false;
        m_unkF8 = 0.0f;
    }

    unsigned char m_pad0[0x34];
    int m_unk34;         // 0x34
    unsigned char m_pad38[0x4];
    float m_maxSteer;    // 0x3C
    unsigned char m_pad40[0x84];
    float m_speed;       // 0xC4
    unsigned char m_padC8[0xC];
    float m_throttle;    // 0xD4
    unsigned char m_padD8[0x14];
    float m_brake;       // 0xEC
    unsigned char m_padF0[0x4];
    bool m_reverse;      // 0xF4
    bool m_unkF5;        // 0xF5
    unsigned char m_padF6[0x2];
    float m_unkF8;       // 0xF8
    unsigned char m_padFC[0x4];
    float m_steer;       // 0x100
};
// end TODO(header)

// TODO(header): Vehicle / AiVehicle (game/Vehicle.h, game/AiVehicle.h)
class VehiclePhysics {
public:
    virtual void vf08();
#ifdef PORT
    virtual void port_dtor_slot_vf08(); // GCC's second destructor slot
#endif
    virtual void vf0C();
    virtual void vf10();
    virtual void vf14();
    virtual void vf18();
    virtual void vf1C();
    virtual void vf20();
    virtual void SetTransform(rmt::Vector* position, rmt::Matrix* m); // 0x24
    virtual void GetTransform(rmt::Matrix* out);                      // 0x28
};
class Vehicle {
public:
    int GetPlayerIndex() { return m_player; }
    VehiclePhysics* GetPhysics() { return m_physics; }
    float GetSpeed();

    unsigned char m_pad0[0x8C];
    float m_unk8C;             // 0x8C
    unsigned char m_pad90[0x84];
    int m_player;              // 0x114
    unsigned char m_pad118[0x10];
    VehiclePhysics* m_physics; // 0x128
    unsigned char m_pad12C[0x2A8];
    float m_unk3D4;            // 0x3D4 (AiVehicle)
};
extern "C" void fn_800B29B4(Vehicle* self, rmt::Vector* position);                // GetPosition
extern "C" float fn_800B4EA0(Vehicle* self);                                      // speed
extern "C" void fn_800B2950(Vehicle* self, rmt::Vector* position, float heading); // Place
inline float Vehicle::GetSpeed() { return fn_800B4EA0(this); }
// end TODO(header)

// TODO(header): DriverAi / Behaviour / DriverTarget (game/DriverAi.h, game/Behaviour.h)
struct DriverTarget {
    float m_radius;         // 0x0
    rmt::Vector m_position; // 0x4
    rmt::Vector m_velocity; // 0x10
};
class Behaviour {
public:
    virtual rmt::Vector Apply(DriverTarget* target, Vehicle* car) = 0; // 0x8
    virtual unsigned int GetType() = 0;                                // 0xC
};
class DriverAi {
public:
    void UpdateTarget();             // 0x800BB2B4
    void PushAction(Action* action); // 0x800BB2E4
    void NextAction();               // 0x800BB374
    void ScaleVelocity(float scale); // 0x800BB800
    Vehicle* GetVehicle() { return m_vehicle; }
    UnkCarEngine* GetEngine() { return m_engine; }

    unsigned char m_pad0[0x8];
    UnkCarEngine* m_engine;                     // 0x8
    std::list<Scrooby::Drawable*> m_behaviours; // 0xC (Behaviour*)
    unsigned int m_behaviourMask;               // 0x18
    DriverTarget* m_target;                     // 0x1C
    Vehicle* m_vehicle;                         // 0x20
    unsigned char m_pad24[0x3C];
    bool m_enabled;                             // 0x60
};
extern "C" void fn_800BB2B4(DriverAi* self);
extern "C" void fn_800BB2E4(DriverAi* self, Action* action);
extern "C" void fn_800BB374(DriverAi* self);
extern "C" void fn_800BB800(DriverAi* self, float scale);
// end TODO(header)

// TODO(header): the collision event data (events 9 and 10)
struct CollisionEvent {
    Vehicle* m_a;   // 0x0
    Vehicle* m_b;   // 0x4
    unsigned char m_pad8[0xC];
    float m_impulse; // 0x14
};
class CollisionObject {
public:
    virtual void vf08();
#ifdef PORT
    virtual void port_dtor_slot_vf08(); // GCC's second destructor slot
#endif
    virtual void vf0C();
    virtual void vf10();
    virtual void vf14();
    virtual void vf18();
    virtual void vf1C();
    virtual void vf20();
    virtual void vf24();
    virtual void vf28();
    virtual void vf2C();
    virtual void vf30();
    virtual void vf34();
    virtual void vf38();
    virtual bool vf3C(); // 0x3C
};
struct HitEvent {
    Vehicle* m_vehicle;        // 0x0
    CollisionObject* m_object; // 0x4
};
// end TODO(header)

// TODO(header): cGridManager (game/cGridManager.h; only the height query; the padding keeps the
// global out of the small data area like the real class)
class cGridManager {
public:
    bool GetHeight(void* owner, float* height, rmt::Vector* normal, int* surface, float x, float z);
    unsigned char m_pad0[0x100];
};
extern "C" cGridManager lbl_8026A92C;
// end TODO(header)

extern "C" EventManager lbl_80269D84;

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
static rmt::Vector s_cameraOffset(4.3f, 1.4f, -9.08f);

// Shared action helpers.

inline void ReleaseControls(DriverAi* driver) {
    driver->m_engine->fn_80076CD0();
    driver->m_engine->fn_80076CC0();
    driver->m_engine->ResetF5();
    driver->m_engine->fn_80076CB0();
    driver->m_engine->fn_80076C9C();
}
inline void TriggerPlayerEvent(DriverAi* driver, int id) {
    int player = driver->GetVehicle()->GetPlayerIndex();
    lbl_80269D84.TriggerEvent(id, &player);
}

inline void Action::Register() {
    if (!p3d::find<Action>(GetUID())) {
        p3d::GetInventory()->Store(this);
    }
}

// Registers an action prototype in the inventory under its name (unless one is there already).
#define DECLARE_ACTION(Class, name)                                                                \
    Class() {                                                                                      \
        fn_80146EEC(this, name);                                                                   \
        if (!p3d::find<Action>(GetUID())) {                                                           \
            p3d::GetInventory()->Store(this);                                                      \
        }                                                                                          \
    }

class Gas : public Action {
public:
    DECLARE_ACTION(Gas, "gas")
    virtual void Begin(DriverAi* driver);
    virtual void Update(float dt, DriverAi* driver);
    virtual void Finish(DriverAi* driver);
    virtual void Timeout(DriverAi* driver);
    virtual bool HandleEvent(int id, DriverAi* driver, void* data);
    virtual Action* Clone();
};

class Start : public Action {
public:
    DECLARE_ACTION(Start, "start")
    virtual void Begin(DriverAi* driver);
    virtual void Update(float dt, DriverAi* driver);
    virtual void Finish(DriverAi* driver);
    virtual Action* Clone();
};

class Taunt : public Action {
public:
    DECLARE_ACTION(Taunt, "taunt")
    virtual void Begin(DriverAi* driver);
    virtual void Update(float dt, DriverAi* driver);
    virtual void Finish(DriverAi* driver);
    virtual Action* Clone();
};

class End : public Action {
public:
    DECLARE_ACTION(End, "end")
    virtual void Begin(DriverAi* driver);
    virtual void Update(float dt, DriverAi* driver);
    virtual void Finish(DriverAi* driver);
    virtual Action* Clone();
};

class Wait : public Action {
public:
    DECLARE_ACTION(Wait, "wait")
    virtual void Begin(DriverAi* driver);
    virtual void Update(float dt, DriverAi* driver);
    virtual void Finish(DriverAi* driver);
    virtual Action* Clone();
};

class BrakeToStop : public Action {
public:
    DECLARE_ACTION(BrakeToStop, "braketostop")
    virtual void Begin(DriverAi* driver);
    virtual void Update(float dt, DriverAi* driver);
    virtual void Finish(DriverAi* driver);
    virtual Action* Clone();
};

class Brake : public Action {
public:
    DECLARE_ACTION(Brake, "brake")
    virtual void Begin(DriverAi* driver);
    virtual void Update(float dt, DriverAi* driver);
    virtual void Finish(DriverAi* driver);
    virtual Action* Clone();
};

class DriveToDestination : public Action {
public:
    DECLARE_ACTION(DriveToDestination, "drivetodestination")
    virtual void Begin(DriverAi* driver);
    virtual void Update(float dt, DriverAi* driver);
    virtual void Finish(DriverAi* driver);
    virtual bool HandleEvent(int id, DriverAi* driver, void* data);
    virtual Action* Clone();
};

class ChasePlayer : public Action {
public:
    DECLARE_ACTION(ChasePlayer, "chaseplayer")
    virtual void Begin(DriverAi* driver);
    virtual void Update(float dt, DriverAi* driver);
    virtual void Finish(DriverAi* driver);
    virtual void Timeout(DriverAi* driver);
    virtual bool HandleEvent(int id, DriverAi* driver, void* data);
    virtual Action* Clone();
};

// size 0xA8
class Burnout : public Action {
public:
    DECLARE_ACTION(Burnout, "burnout")
    virtual void Begin(DriverAi* driver);
    virtual void Update(float dt, DriverAi* driver);
    virtual void Finish(DriverAi* driver);
    virtual Action* Clone();

    rmt::Matrix m_transform; // 0x68 the car's transform when the burnout started
};

// 0x800B64CC
// NONMATCHING: stack slots of the inlined caster/uid temporaries differ and one load is
// scheduled one slot later; code otherwise identical (99.5%)
DriverScript::DriverScript() {
    m_count = 0;
    for (int i = 0; i < 10; i++) {
        m_actions[i] = 0;
    }
    AddAction(new Burnout);
    AddAction(new ChasePlayer);
    AddAction(new DriveToDestination);
    AddAction(new Brake);
    AddAction(new BrakeToStop);
    AddAction(new Wait);
    AddAction(new End);
    AddAction(new Taunt);
    AddAction(new Start);
    AddAction(new Gas);
}

// 0x800B6C94
// NONMATCHING: frame 0x30 vs 0x50 (the target builds end() through the out-of-line iterator
// ctor fn_800396EC and keeps it in a stack slot); loop code identical
DriverScript::~DriverScript() {
    std::__list_node_base* end = &m_list.end_;
    for (std::__list_node_base* node = m_list.end_.next_; node != PtrListIterator(end).node_;
         node = node->next_) {
        Scrooby::Drawable*& value = ((std::list<Scrooby::Drawable*>::node*)node)->value_;
        fn_8015A4C0((tRefCounted*)value);
    }
    m_list.clear();
    for (int i = 0; i < m_count; i++) {
        if (m_actions[i]) {
            fn_8015A4C0(m_actions[i]);
            m_actions[i] = 0;
        }
    }
}

// 0x800B6D7C
void DriverScript::AddAction(Action* action) {
    if (m_count < 10) {
        action->AddRef();
        m_actions[m_count++] = action;
    }
}

// 0x800B6DB0
Action* Action::Copy(Action* prototype) {
    return prototype->Clone();
}

// 0x800B6E50
// NONMATCHING: the inlined tSafeEntityCaster<Action> temporary sits at sp+0x48 instead of
// sp+0x4c; code otherwise identical
Action* Gas::Clone() {
    Gas* action = new Gas;
    action->CopyParams(this);
    return action;
}

// 0x800B6FE8
void Gas::Begin(DriverAi* driver) {
    ReleaseControls(driver);
}

// 0x800B7044
void Gas::Update(float dt, DriverAi* driver) {
    driver->GetEngine()->m_throttle = 1.0f;
    driver->GetEngine()->m_steer = 0.0f;
}

// 0x800B7060
void Gas::Finish(DriverAi* driver) {
    ReleaseControls(driver);
}

// 0x800B70BC
void Gas::Timeout(DriverAi* driver) {
    TriggerPlayerEvent(driver, 0x4A);
}

// 0x800B70F8
bool Gas::HandleEvent(int id, DriverAi* driver, void* data) {
    bool handled = true;
    switch (id) {
    case 9: {
        CollisionEvent* event = (CollisionEvent*)data;
        if (event->m_a == driver->GetVehicle() || event->m_b == driver->GetVehicle()) {
            float speed = driver->GetVehicle()->GetSpeed();
            if (event->m_impulse < -5.0f) {
                if (lbl_80269DA4.m_unk4 != 5 && lbl_80269DA4.fn_800183D0() != 9) {
                    driver->m_behaviourMask = 0;
                    fn_800BB374(driver);
                }
                TriggerPlayerEvent(driver, 0x49);
            }
        }
        break;
    }
    default:
        handled = false;
        break;
    }
    return handled;
}

// 0x800B7244
// NONMATCHING: the inlined tSafeEntityCaster<Action> temporary sits at sp+0x48 instead of
// sp+0x4c; code otherwise identical
Action* Start::Clone() {
    Start* action = new Start;
    action->CopyParams(this);
    return action;
}

// 0x800B73DC
// NONMATCHING: the target indexes m_params with unfolded constant indices (li/slwi/add) and
// keeps driver/this in r31/r30; frame 0x88 vs 0x78 (68%)
void Start::Begin(DriverAi* driver) {
    driver->m_enabled = true;
    rmt::Vector position((float)GetParam(0), 0.0f, (float)GetParam(1));
    rmt::Vector direction((float)GetParam(2) - position.x, 0.0f - position.y,
                          (float)GetParam(3) - position.z);
    fn_801A3EA0(&direction);
    rmt::Vector normal;
    lbl_8026A92C.GetHeight(driver, &position.y, &normal, 0, position.x, position.z);
    float r = 0.0f;
    float heading = 0.0f;
    rmt::CartesianToPolar(direction.z, direction.x, &r, &heading);
    heading = 57.295776f * heading;
    fn_800B2950(driver->m_vehicle, &position, heading);
}

// 0x800B755C
void Start::Update(float dt, DriverAi* driver) {
    fn_800BB374(driver);
}

// 0x800B7580
void Start::Finish(DriverAi* driver) {
    ReleaseControls(driver);
}

// 0x800B7650
// NONMATCHING: the inlined tSafeEntityCaster<Action> temporary sits at sp+0x48 instead of
// sp+0x4c; code otherwise identical
Action* Taunt::Clone() {
    Taunt* action = new Taunt;
    action->CopyParams(this);
    return action;
}

// 0x800B77E8
void Taunt::Begin(DriverAi* driver) {
    TriggerPlayerEvent(driver, 0x47);
}

// 0x800B7824
void Taunt::Update(float dt, DriverAi* driver) {
    fn_800BB374(driver);
}

// 0x800B7848
void Taunt::Finish(DriverAi* driver) {}

// 0x800B78C0
// NONMATCHING: the inlined tSafeEntityCaster<Action> temporary sits at sp+0x48 instead of
// sp+0x4c; code otherwise identical
Action* End::Clone() {
    End* action = new End;
    action->CopyParams(this);
    return action;
}

// 0x800B7A58
void End::Begin(DriverAi* driver) {}

// 0x800B7A5C
void End::Update(float dt, DriverAi* driver) {
    fn_800BB374(driver);
}

// 0x800B7A80
void End::Finish(DriverAi* driver) {
    ReleaseControls(driver);
}

// 0x800B7B50
// NONMATCHING: the inlined tSafeEntityCaster<Action> temporary sits at sp+0x48 instead of
// sp+0x4c; code otherwise identical
Action* Wait::Clone() {
    Wait* action = new Wait;
    action->CopyParams(this);
    return action;
}

// 0x800B7CE8
void Wait::Begin(DriverAi* driver) {}

// 0x800B7CEC
void Wait::Update(float dt, DriverAi* driver) {}

// 0x800B7CF0
void Wait::Finish(DriverAi* driver) {}

// 0x800B7D68
// NONMATCHING: the inlined tSafeEntityCaster<Action> temporary sits at sp+0x48 instead of
// sp+0x4c; code otherwise identical
Action* BrakeToStop::Clone() {
    BrakeToStop* action = new BrakeToStop;
    action->CopyParams(this);
    return action;
}

// 0x800B7F04
void BrakeToStop::Begin(DriverAi* driver) {
    driver->GetEngine()->fn_80076CB0();
    driver->GetEngine()->m_brake = 1.0f;
    driver->GetEngine()->fn_80076C9C();
}

// 0x800B7F48
void BrakeToStop::Update(float dt, DriverAi* driver) {
    driver->GetEngine()->m_steer = 0.0f;
    if (driver->GetEngine()->m_speed < (float)GetParam(0)) {
        fn_800BB374(driver);
    }
}

// 0x800B7FA8
void BrakeToStop::Finish(DriverAi* driver) {
    driver->GetEngine()->fn_80076CB0();
    driver->GetEngine()->fn_80076CD0();
    driver->GetEngine()->fn_80076C9C();
}

// 0x800B805C
// NONMATCHING: the inlined tSafeEntityCaster<Action> temporary sits at sp+0x48 instead of
// sp+0x4c; code otherwise identical
Action* Brake::Clone() {
    Brake* action = new Brake;
    action->CopyParams(this);
    return action;
}

// 0x800B81F4
void Brake::Begin(DriverAi* driver) {
    driver->GetEngine()->fn_80076CB0();
    driver->GetEngine()->m_brake = 1.0f;
    driver->GetEngine()->fn_80076C9C();
}

// 0x800B8238
void Brake::Update(float dt, DriverAi* driver) {
    driver->GetEngine()->m_steer = 0.0f;
}

// 0x800B8248
void Brake::Finish(DriverAi* driver) {
    driver->GetEngine()->fn_80076CB0();
    driver->GetEngine()->fn_80076CD0();
    driver->GetEngine()->fn_80076C9C();
}

// 0x800B82FC
// NONMATCHING: the inlined tSafeEntityCaster<Action> temporary sits at sp+0x48 instead of
// sp+0x4c; code otherwise identical
Action* DriveToDestination::Clone() {
    DriveToDestination* action = new DriveToDestination;
    action->CopyParams(this);
    return action;
}

// 0x800B8498
void DriveToDestination::Begin(DriverAi* driver) {
    driver->m_behaviourMask = 0;
    if (m_params[0] != 0 && m_params[1] != 0) {
        driver->m_target->m_position.x = (float)m_params[0];
        driver->m_target->m_position.y = 0.0f;
        driver->m_target->m_position.z = (float)m_params[1];
    }
    rmt::Vector* velocity = &driver->m_target->m_velocity;
    velocity->x = 0.0f;
    velocity->y = 0.0f;
    velocity->z = 0.0f;
    driver->m_behaviourMask |= 4;
    driver->GetEngine()->m_unk34 = 0;
}

// Steers towards the (normalized, car-space) direction.
inline void Steer(DriverAi* driver, rmt::Vector* direction) {
    fn_801A3EA0(direction);
    float angle = fn_80102EF4(direction->x * 0.0f + direction->y * 0.0f + direction->z * 1.0f);
    float reverse = driver->GetEngine()->m_reverse ? -1.0f : 1.0f;
    float side = -direction->x;
    float sign = 0.0f;
    if (side < 0.0f) {
        sign = -1.0f;
    } else if (side > 0.0f) {
        sign = 1.0f;
    }
    float steer = angle * (reverse * sign);
    float max = driver->GetEngine()->m_maxSteer;
    float clamped = -max;
    bool inRange = steer >= -max && steer <= max;
    if (inRange) {
        clamped = steer;
    } else if (steer > max) {
        clamped = max;
    }
    driver->GetEngine()->m_steer = clamped / max;
}

inline void Accelerate(DriverAi* driver) {
    driver->GetEngine()->fn_80076CD0();
    driver->GetEngine()->ResetF5();
    driver->GetEngine()->m_throttle = 1.0f;
}

// 0x800B8540
// NONMATCHING: frame 0x1e8 vs 0x1b0 (more inline temporaries in the target); the code is
// otherwise the same shape (94%)
void DriveToDestination::Update(float dt, DriverAi* driver) {
    rmt::Matrix transform;
    driver->m_vehicle->GetPhysics()->GetTransform(&transform);
    rmt::Matrix inverse = transform;
    fn_801A2764(&inverse);
    rmt::Vector force(0.0f, 0.0f, 0.0f);
    rmt::Vector position;
    fn_800B29B4(driver->m_vehicle, &position);
    position.y = 0.0f;
    DriverTarget* target = driver->m_target;
    rmt::Vector toTarget(target->m_position.x - position.x, target->m_position.y - position.y,
                         target->m_position.z - position.z);
    if (sqrtf(toTarget.x * toTarget.x + toTarget.y * toTarget.y + toTarget.z * toTarget.z) <
        driver->m_target->m_radius) {
        fn_800BB374(driver);
        return;
    }
    for (PtrListIterator it(driver->m_behaviours.end_.next_);
         it != PtrListIterator(&driver->m_behaviours.end_); it.node_ = it.node_->next_) {
        Behaviour*& behaviour =
            *(Behaviour**)&((std::list<Scrooby::Drawable*>::node*)it.node_)->value_;
        if (driver->m_behaviourMask & behaviour->GetType()) {
            rmt::Vector f = behaviour->Apply(driver->m_target, driver->m_vehicle);
            force.x += f.x;
            force.y += f.y;
            force.z += f.z;
        }
    }
    if (0.0f == sqrtf(force.x * force.x + force.y * force.y + force.z * force.z)) {
        driver->GetEngine()->m_throttle = 0.0f;
        driver->GetEngine()->m_steer = 0.0f;
        return;
    }
    fn_801A1FE4(&inverse);
    force.Transform(inverse);
    force.y = 0.0f;
    float speed = fn_800B4EA0(driver->m_vehicle);
    if (speed < 30.0f && rmt::Abs(force.x / force.z) > 1.0f) {
        driver->GetEngine()->fn_80076CE8();
        driver->GetEngine()->m_throttle = 1.0f;
    } else if (force.z < 0.0f) {
        if (speed > 30.0f && !driver->GetEngine()->m_reverse) {
            driver->GetEngine()->ResetF5();
            Action* action = p3d::find<Action>("braketostop");
            action->m_params[0] = 15;
            fn_800BB2E4(driver, action);
            return;
        }
        driver->GetEngine()->fn_80076CE8();
        driver->GetEngine()->m_throttle = 1.0f;
    } else if (speed > 50.0f) {
        if (rmt::Abs(force.x) > 25.0f) {
            driver->GetEngine()->fn_80076CE8();
            driver->GetEngine()->m_throttle = 0.0f;
        } else if (rmt::Abs(force.x) > 25.0f) {
            driver->GetEngine()->fn_80076CE8();
        } else {
            Accelerate(driver);
        }
    } else {
        Accelerate(driver);
    }
    Steer(driver, &force);
}

// 0x800B8A40
void DriveToDestination::Finish(DriverAi* driver) {
    ReleaseControls(driver);
}

// 0x800B8A9C
bool DriveToDestination::HandleEvent(int id, DriverAi* driver, void* data) {
    bool handled = true;
    switch (id) {
    case 9: {
        driver->GetEngine()->ResetF5();
        Action* action = p3d::find<Action>("wait");
        action->m_duration = 2000;
        fn_800BB2E4(driver, action);
        break;
    }
    default:
        handled = false;
        break;
    }
    return handled;
}

// 0x800B8BCC
// NONMATCHING: the inlined tSafeEntityCaster<Action> temporary sits at sp+0x48 instead of
// sp+0x4c; code otherwise identical
Action* ChasePlayer::Clone() {
    ChasePlayer* action = new ChasePlayer;
    action->CopyParams(this);
    return action;
}

// 0x800B8D68
void ChasePlayer::Begin(DriverAi* driver) {
    driver->m_behaviourMask = 0;
    driver->m_behaviourMask |= 4;
}

// 0x800B8D80
// NONMATCHING: frame 0x1d8 vs 0x1a0 and stmw r27 vs separate saves; same shape (92%)
void ChasePlayer::Update(float dt, DriverAi* driver) {
    fn_800BB2B4(driver);
    rmt::Matrix transform;
    driver->m_vehicle->GetPhysics()->GetTransform(&transform);
    rmt::Matrix inverse = transform;
    fn_801A2764(&inverse);
    rmt::Vector force(0.0f, 0.0f, 0.0f);
    rmt::Vector position;
    fn_800B29B4(driver->m_vehicle, &position);
    position.y = 0.0f;
    driver->m_vehicle->m_unk3D4 = (float)GetParam(0) / 1000.0f;
    for (PtrListIterator it(driver->m_behaviours.end_.next_);
         it != PtrListIterator(&driver->m_behaviours.end_); it.node_ = it.node_->next_) {
        Behaviour*& behaviour =
            *(Behaviour**)&((std::list<Scrooby::Drawable*>::node*)it.node_)->value_;
        if (driver->m_behaviourMask & behaviour->GetType()) {
            rmt::Vector f = behaviour->Apply(driver->m_target, driver->m_vehicle);
            force.x += f.x;
            force.y += f.y;
            force.z += f.z;
        }
    }
    if (0.0f == sqrtf(force.x * force.x + force.y * force.y + force.z * force.z)) {
        driver->GetEngine()->m_throttle = 0.0f;
        driver->GetEngine()->m_steer = 0.0f;
        return;
    }
    force.y = 0.0f;
    fn_801A1FE4(&inverse);
    force.Transform(inverse);
    float speed = fn_800B4EA0(driver->m_vehicle);
    if (speed > 50.0f) {
        if (rmt::Abs(force.x) > 2.0f) {
            driver->GetEngine()->fn_80076CE8();
            driver->GetEngine()->m_throttle = 0.0f;
        } else if (rmt::Abs(force.x) > 5.0f) {
            driver->GetEngine()->fn_80076CE8();
        } else {
            Accelerate(driver);
        }
    } else if (force.z < 0.0f) {
        if (speed > 30.0f && !driver->GetEngine()->m_reverse) {
            driver->GetEngine()->ResetF5();
            Action* action = p3d::find<Action>("braketostop");
            action->m_params[0] = 1;
            fn_800BB2E4(driver, action);
            return;
        }
        driver->GetEngine()->m_reverse = true;
        driver->GetEngine()->m_brake = 1.0f;
    } else {
        Accelerate(driver);
    }
    Steer(driver, &force);
}

// 0x800B91FC
void ChasePlayer::Finish(DriverAi* driver) {}

// 0x800B9200
void ChasePlayer::Timeout(DriverAi* driver) {
    TriggerPlayerEvent(driver, 0x4A);
}

inline float AbsF(float x) { return rmt::Abs(x); }

// 0x800B923C
// NONMATCHING: the TriggerPlayerEvent temporaries sit 4 bytes lower than the target's
// (sp+0x70.. vs sp+0x74..); code otherwise identical
bool ChasePlayer::HandleEvent(int id, DriverAi* driver, void* data) {
    bool handled = true;
    switch (id) {
    case 10: {
        HitEvent* event = (HitEvent*)data;
        if (event->m_vehicle == driver->GetVehicle() && !event->m_object->vf3C()) {
            float last = driver->GetVehicle()->m_unk8C;
            if (AbsF(last - fn_800B4EA0(driver->GetVehicle())) > 20.0f &&
                lbl_80269DA4.m_unk4 != 5 && lbl_80269DA4.fn_800183D0() != 9) {
                TriggerPlayerEvent(driver, 0x4A);
                fn_800BB374(driver);
            }
        }
        break;
    }
    case 0x41:
        fn_800BB800(driver, 2.0f);
        TriggerPlayerEvent(driver, 0x48);
        fn_800BB374(driver);
        break;
    case 9: {
        CollisionEvent* event = (CollisionEvent*)data;
        if (event->m_a == driver->m_vehicle || event->m_b == driver->m_vehicle) {
            if (event->m_impulse < -5.0f) {
                if (lbl_80269DA4.m_unk4 != 5 && lbl_80269DA4.fn_800183D0() != 9) {
                    driver->m_behaviourMask = 0;
                    fn_800BB374(driver);
                }
                TriggerPlayerEvent(driver, 0x49);
            }
        }
        break;
    }
    default:
        handled = false;
        break;
    }
    return handled;
}

// 0x800B9478
// NONMATCHING: the inlined tSafeEntityCaster<Action> temporary sits at sp+0x48 instead of
// sp+0x4c; code otherwise identical
Action* Burnout::Clone() {
    Burnout* action = new Burnout;
    action->CopyParams(this);
    return action;
}

// 0x800B9610
void Burnout::Begin(DriverAi* driver) {
    driver->GetEngine()->m_throttle = 1.0f;
    driver->GetEngine()->fn_80076CE8();
    driver->GetEngine()->m_steer = 0.0f;
    m_transform.Identity();
    driver->m_vehicle->GetPhysics()->GetTransform(&m_transform);
}

// 0x800B9688
void Burnout::Update(float dt, DriverAi* driver) {
    driver->GetEngine()->m_steer = 0.0f;
}

// 0x800B9698
void Burnout::Finish(DriverAi* driver) {
    driver->m_engine->m_throttle = 1.0f;
    driver->m_engine->ResetF5();
    driver->m_engine->fn_80076C9C();
    rmt::Vector position;
    fn_800B29B4(driver->GetVehicle(), &position);
    driver->GetVehicle()->GetPhysics()->SetTransform(&position, &m_transform);
}

// 0x800B9720
// (__sinit_DriverScript_cpp: the header statics)

// Compiler-generated, emitted after their first user:
// @rename 0x800B6C14 __ct__26tSafeEntityCaster<6Action>Fv
// @rename 0x800B6C30 __dt__6ActionFv
// @rename 0x800B6DDC __dt__3GasFv
// @rename 0x800B71D0 __dt__5StartFv
// @rename 0x800B75DC __dt__5TauntFv
// @rename 0x800B784C __dt__3EndFv
// @rename 0x800B7ADC __dt__4WaitFv
// @rename 0x800B7CF4 __dt__11BrakeToStopFv
// @rename 0x800B7FE8 __dt__5BrakeFv
// @rename 0x800B8288 __dt__18DriveToDestinationFv
// @rename 0x800B8B58 __dt__11ChasePlayerFv
// @rename 0x800B9404 __dt__7BurnoutFv

// (merged from game/Action.cpp)
// @rename 0x800B9774 __ct__6ActionFv
// @rename 0x800B9830 Timeout__6ActionFP8DriverAi
// @rename 0x800B9834 HandleEvent__6ActionFiP8DriverAiPv
// @rename 0x800B983C Cast__26tSafeEntityCaster<6Action>FP7tEntity
// @rename 0x801A1F58 Identity__Q23rmt6MatrixFv

// Shared weak std::list<T*> implementation (__list_imp<const void*>, include/msl/list):
// @rename 0x800396F4 clear__Q23std38__list_imp<PCv,Q23std14allocator<PCv>>Fv
// @rename 0x8003976C insert__Q23std38__list_imp<PCv,Q23std14allocator<PCv>>FQ33std38__list_imp<PCv,Q23std14allocator<PCv>>8iteratorRCPCv
// @rename 0x80039838 __ct__Q23std38__list_imp<PCv,Q23std14allocator<PCv>>FRCQ23std14allocator<PCv>
