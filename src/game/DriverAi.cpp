// The DriverAi TU: .text 0x800BAF4C-0x800BBB04 (__sinit 0x800BB974), .data 0x80216C80-0x80216E78
// (RTTI glue for the dynamic_cast to AiPlayer, vtable, tSafeEntityCaster<DriverScript> vtable, the
// MSL list/deque error strings), .sdata 0x802A389C-0x802A3900, .bss 0x8027CC48.
// UNIT-NOTE: the TU's weak tail is the provisional unit pure3d/tSafeEntityCaster_DriverScript_.cpp
// (0x800BB9C8-0x800BBB04: deque<T*>::pop_back and tSafeEntityCaster<DriverScript>::Cast), which
// includes this file.
#include "game/DriverAi.h"
#include "game/Behaviour.h"
#include "game/CGameSettings.h"

extern "C" EventManager lbl_80269D84;

// TODO(header): pure3d context / inventory (only the slots used here)
class tSafeEntityCasterBase {
public:
    tSafeEntityCasterBase();
    virtual tEntity* Cast(tEntity* entity) = 0;
};
template <class T>
class tSafeEntityCaster : public tSafeEntityCasterBase {
public:
    virtual tEntity* Cast(tEntity* entity) { return dynamic_cast<T*>(entity); }
};
extern "C" unsigned long long fn_80146F38(const char* name); // tName::MakeUID
class tAiInventory {
public:
    virtual void vf08();
#ifdef PORT
    virtual void port_dtor_slot_vf08(); // GCC's second destructor slot
#endif
    virtual tEntity* Find(tSafeEntityCasterBase* caster, unsigned long long uid); // 0xC

    template <class T>
    T* Find(const char* name) {
        return FindUID<T>(fn_80146F38(name));
    }
    template <class T>
    T* FindUID(unsigned long long uid) {
        tSafeEntityCaster<T> caster;
        T* found = (T*)Find(&caster, uid);
        return found;
    }
};
struct tAiContext {
    tAiInventory* m_inventory; // 0x0
};
extern "C" tAiContext** fn_801402F0();
inline tAiContext* p3dContext() {
    tAiContext* context = *fn_801402F0();
    return context;
}
inline tAiInventory* p3dInventory() {
    tAiContext* context = p3dContext();
    tAiInventory* inventory = context->m_inventory;
    return inventory;
}
template <class T>
inline T* p3dFind(const char* name) {
    T* found = p3dInventory()->Find<T>(name);
    return found;
}
// end TODO(header)

// TODO(header): pure3d camera (only the slots used here)
class tAiCamera : public tEntity {
public:
    virtual void vf0C();
    virtual void vf10();
    virtual void vf14();
    virtual void vf18();
    virtual void SetFarPlane(float farPlane);                            // 0x1C
    virtual float GetFarPlane();                                         // 0x20
    virtual void vf24();
    virtual void vf28();
    virtual void vf2C();
    virtual void vf30();
    virtual void vf34();
    virtual void vf38();
    virtual void vf3C();
    virtual void vf40();
    virtual void vf44();
    virtual bool SphereVisible(const rmt::Vector* centre, float radius); // 0x48
};
// end TODO(header)

// TODO(header): SuperCam (game/SuperCam.h: its tPointCamera at 0x8). SuperCam.h cannot be
// included yet (CameraSpline.h's tEntity stand-in clashes with pure3d/tEntity.h); its header
// static s_superCamOffset is below.
class SuperCam {
public:
    unsigned char m_pad0[0x8];
    tAiCamera* m_camera; // 0x8
};
// end TODO(header)

extern "C" float fn_80087A30(const rmt::Vector* v); // MagnitudeSqr
extern "C" void fn_800AA968(void* object);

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
// Header-level static of SuperCam.h (every TU including it has its own copy).
static rmt::Vector s_superCamOffset(4.3f, 1.4f, -9.08f);

float lbl_802A3898 = 20.0f;

// 0x800BAF4C
void DriverAi::SetScript(const char* name) {
    DriverScript* script = p3dFind<DriverScript>(name);
    if (script) {
        if (m_driverScript) {
            fn_8015A4C0(m_driverScript);
        }
        m_driverScript = script;
        m_driverScript->AddRef();
        m_script = &m_driverScript->m_actions;
        m_scriptPos = m_script->begin();
        while (!m_stack.empty()) {
            m_stack.pop();
        }
        NextAction();
    }
}

// 0x800BB04C
// NONMATCHING: the stack's default-argument temp deque sits 0xC bytes higher (addi r4,r1,0x34 vs
// 0x28); the rest matches apart from reloc names
DriverAi::DriverAi(AiVehicle* vehicle, AiPlayer* player)
    : m_player(player), m_target(0), m_vehicle(vehicle), m_unk24(20.0f), m_action(0), m_script(0),
      m_driverScript(0), m_unk54(15.0f), m_unk58(350.0f), m_wait(0.0f) {
    m_target = new DriverTarget;
    m_behaviours.clear();
    m_behaviours.push_back((Scrooby::Drawable*)new Pursuit);
}

// 0x800BB18C
// NONMATCHING: registers r27/r28/r29 rotate in the behaviour-list loop (msl/list); the deque<T*>
// teardown matches
DriverAi::~DriverAi() {
    for (PtrListIterator it = AiPtrBegin(m_behaviours); it != AiPtrEnd(m_behaviours); ++it) {
        Behaviour*& behaviour = (Behaviour*&)PtrListValue(it.node_);
        m_behaviourMask &= ~behaviour->GetType();
        delete behaviour;
    }
    m_behaviours.clear();
    if (m_driverScript) {
        fn_8015A4C0(m_driverScript);
        m_driverScript = 0;
    }
    if (m_target) {
        delete m_target;
    }
}

// 0x800BB2B0
void DriverAi::Reset() {}

// 0x800BB2B4
void DriverAi::UpdateTarget() {
    GetTarget(m_target);
}

// 0x800BB2E4
void DriverAi::PushAction(Action* action) {
    if (m_action) {
        m_action->End(this);
        m_stack.push((SoundLoadRequest*)m_action);
        m_action = 0;
    }
    m_action = action;
    m_action->m_time = 0;
    m_action->Begin(this);
}

// 0x800BB374
// NONMATCHING: deque<T*>::back() computes size-1 in r5 then adds start into r30; the original
// computes it in r30 directly (one register)
void DriverAi::NextAction() {
    if (m_script) {
        if (m_action) {
            m_action->End(this);
            m_action = 0;
        }
        if (!m_stack.empty()) {
            m_action = (Action*)m_stack.top();
            m_stack.pop();
        } else if (!m_script->empty()) {
            if (m_scriptPos != AiPtrEnd(*m_script).node_) {
                m_action = (Action*)*m_scriptPos;
                ++m_scriptPos;
            }
        }
        if (m_action) {
            m_action->m_time = 0;
            m_action->Begin(this);
        }
    }
}

// 0x800BB498
// NONMATCHING: frame 0x10 smaller and the action/player-loop registers shift by one;
// deque<T*>::back() adds (size-1) + start in the other operand order
void DriverAi::Update(float dt) {
    if (m_script) {
        if (!m_action) {
            if (!m_stack.empty()) {
                m_action = (Action*)m_stack.top();
                m_stack.pop();
            } else if (!m_script->empty() && m_scriptPos != AiPtrEnd(*m_script).node_) {
                m_action = (Action*)*m_scriptPos;
                ++m_scriptPos;
            } else if (!m_vehicle->IsVisible()) {
                Finish();
            }
            if (m_action) {
                m_action->m_time = 0;
                m_action->Begin(this);
            }
        }
        if (m_action) {
            m_action->m_time += (int)(dt * 1000.0f);
            Action* action = m_action;
            if (action->m_duration != 0 && action->m_time > action->m_duration + (int)(dt * 1000.0f)) {
                action->Timeout(this);
                if (action == m_action) {
                    m_action->End(this);
                    m_action = 0;
                }
            } else {
                action->Update(dt, this);
            }
        }
        int count = 0;
        for (int i = 0; i < lbl_80269DA4.fn_8001825C(); i++) {
            Player* player = GetPlayer(i);
            rmt::Vector position;
            fn_800B29B4(m_vehicle, &position);
            rmt::Vector playerPosition;
            fn_800B29B4(player->m_vehicle, &playerPosition);
            rmt::Vector d = position - playerPosition;
            tAiCamera* camera = player->m_camera->m_camera;
            float distanceSqr = fn_80087A30(&d);
            float farPlane = camera->GetFarPlane();
            camera->SetFarPlane(m_unk58);
            bool visible = camera->SphereVisible(&position, 5.0f);
            if (distanceSqr > m_unk58 * m_unk58 && !visible) {
                count++;
            }
            camera->SetFarPlane(farPlane);
        }
        if (count == lbl_80269DA4.fn_8001825C()) {
            if (dynamic_cast<AiPlayer*>(m_vehicle->m_owner)) {
                Finish();
            }
        }
    } else {
        Finish();
    }
}

inline void DAISetVelocity(VehiclePhysics* p, const rmt::Vector& v) {
    p->m_velocity.x = v.x;
    p->m_velocity.y = v.y;
    p->m_velocity.z = v.z;
}
// 0x800BB800
void DriverAi::ScaleVelocity(float scale) {
    rmt::Vector v = m_vehicle->m_physics->m_velocity;
    v.x *= scale;
    v.y *= scale;
    v.z *= scale;
    DAISetVelocity(m_vehicle->m_physics, v);
}

// 0x800BB830
void DriverAi::Finish() {
    lbl_8026AE20[m_vehicle->m_player - 2].Reset();
}

// 0x800BB86C
void DriverAi::UpdateTimer(float dt) {
    if (m_wait > 0.0f) {
        m_wait -= dt;
    }
    if (m_wait < 0.0f) {
        m_wait = 0.0f;
    }
}

// the vehicle's VehicleAIRenderData accessor (named result: one frame slot per call)
inline void* DAIRenderData(AiVehicle* v) {
    void* r = v->m_unk120;
    return r;
}

// 0x800BB89C
void DriverAi::SetEnabled(bool enabled) {
    if (!m_enabled && enabled) {
        lbl_8026AE20[m_vehicle->m_player - 2].EnableCarCollisions();
        fn_800AA968(DAIRenderData(m_vehicle));
        lbl_80269D84.TriggerEvent(6, m_vehicle);
    } else if (m_enabled && !enabled) {
        fn_800AA968(DAIRenderData(m_vehicle));
        lbl_80269D84.TriggerEvent(5, m_vehicle);
    }
    m_enabled = enabled;
}

// 0x800BB95C
bool DriverAi::IsWaiting() {
    return m_wait > 0.0f;
}

// 0x800BB974
// @rename 0x800BB974 __sinit_DriverAi_cpp

// (merged from pure3d/tSafeEntityCaster_DriverScript_.cpp)
// @rename 0x800BB9C8 pop_back__Q23std65deque<P16SoundLoadRequest,Q23std30allocator<P16SoundLoadRequest>>Fv
// @rename 0x800BBAD0 Cast__33tSafeEntityCaster<12DriverScript>FP7tEntity

// Shared weak std::list<T*> implementation (__list_imp<const void*>, include/msl/list):
// @rename 0x800396F4 clear__Q23std38__list_imp<PCv,Q23std14allocator<PCv>>Fv
// @rename 0x8003976C insert__Q23std38__list_imp<PCv,Q23std14allocator<PCv>>FQ33std38__list_imp<PCv,Q23std14allocator<PCv>>8iteratorRCPCv
// @rename 0x80039838 __ct__Q23std38__list_imp<PCv,Q23std14allocator<PCv>>FRCQ23std14allocator<PCv>
