// The PhizSim TU: .text 0x80090D14-0x80091DB8, .data 0x802131C0-0x80213284,
// .sdata 0x802A2D70-0x802A2DD0.
// UNIT-NOTE: the real TU is 0x80090D14-0x80091DB8, ending with PhEnv's two weak MI thunks
// (0x80091D9C-0x80091DAC) and the weak inlines PhizSim::OnUpdate2 and PhizSim::GetName
// (0x80091DAC-0x80091DB8). The first function before it, 0x80090D0C (`li r3,0; blr`,
// PhBasicObj-family vtable slot 21, called through vtable offset 0x5C by PhizAICollSolver), is a
// weak inline emitted by the preceding game/PhizAICollSolver.cpp TU, after its __sinit.
#include "game/PhizSim.h"
#include "game/CGameSettings.h"
#include "game/CGameTimer.h"
#include "game/EventListener.h"
#include "game/VehicleRender.h"
#include "game/iPhEnv.h"

// AccessCounter::Release taking any counter (PhizAICollSolver's stand-in below has no base)
extern "C" void fn_8013E7F8(void* counter);

// TODO(header): PhWorld (physics world, vtable 0x8024DA..., size 0x78)
class PhWorld {
public:
    PhWorld();
    virtual ~PhWorld();
    unsigned char m_pad4[0x50];
    float GetStepTime() { return m_unk54; }
    int GetNumSteps() { return m_unk5C; }
    float m_unk54;          // 0x54 sub-step time
    unsigned char m_pad58[0x4];
    int m_unk5C;            // 0x5C sub-step count
    unsigned char m_pad60[0x18];
};
extern "C" void fn_8013D088(PhWorld* world, PhEnv* env);
extern "C" void fn_8013D4C8(PhWorld* world, float dt);
extern "C" void fn_8013D150(PhWorld* world);
extern "C" void fn_8013D2A0(PhWorld* world);
extern "C" void fn_8013C9C0(PhWorld* world);
struct PhSimState {
    unsigned char m_pad0[0x44];
    void SetUnk44(int v) { m_unk44 = v; }
    int m_unk44; // 0x44
};
extern "C" void fn_8013C65C(PhizAICollSolver* solver); // set the global collision solver
extern "C" PhSimState* fn_8013C6B0();
extern "C" void fn_8013C6B8();
// end TODO(header)

// TODO(header): PhizAICollSolver (vtable __vt__16PhizAICollSolver, size 0x88)
class PhizAICollSolver {
public:
    PhizAICollSolver();
    void AddRef() { m_count++; }
    void* m_vptr;          // 0x0
    int m_count;           // 0x4
    unsigned char m_pad8[0x58];
    int m_unk60;           // 0x60
    bool m_unk64;          // 0x64
    unsigned char m_pad65[0x1F];
    PhizSim* m_sim;        // 0x84
};
// end TODO(header)

// TODO(header): physics object (PhObj family) and its game-side owner
class PhizCollUser {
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
    virtual void OnCollide(PhizCollUser* other, const rmt::Vector* pos, float impulse);        // 0x2C
    virtual void OnCollideType2(PhizCollUser* other, const rmt::Vector* pos, float impulse);   // 0x30
    virtual void OnCollideType3(PhizCollUser* other, const rmt::Vector* pos, float impulse);   // 0x34
    unsigned char m_pad4[0xC];
    PhizCollUser* GetOwner() { return m_unk10; }
    PhizCollUser* m_unk10; // 0x10
    unsigned char m_pad14[0x37C];
    bool m_unk390;         // 0x390
};

class PhObj {
public:
    unsigned char m_pad0[0x28];
    int GetType() { return m_type; }
    PhizCollUser* m_user; // 0x28
    unsigned char m_pad2C[0x10];
    int m_type;           // 0x3C
};
// end TODO(header)

// TODO(header): Player / AiPlayer (lbl_8026AA48, lbl_8026AE20)
struct Player {
    unsigned char m_pad0[0xC];
    void* GetUnkC() { return m_unkC; }
    void* m_unkC; // 0xC
    unsigned char m_pad10[0x20];
};
extern "C" void fn_8009F57C(Player* player, int index, PhWorld* world);
extern "C" void fn_8009F914(Player* player);
extern "C" void fn_8009F9E8(Player* player, unsigned int y, unsigned int mask, float dt);
extern "C" void fn_8009FA58(Player* player, unsigned int mask);
extern "C" void fn_8009FA98(Player* player, unsigned int mask, float t);
struct AiPlayer {
    unsigned char m_pad0[0x38];
};
extern "C" void fn_800B5F88(AiPlayer* player, int index, PhWorld* world);
extern "C" void fn_800B612C(AiPlayer* player);
extern "C" void fn_800B625C(AiPlayer* player, unsigned int mask);
extern "C" void fn_800B62CC(AiPlayer* player, unsigned int y, unsigned int mask, float dt);
extern "C" void fn_800B636C(AiPlayer* player, unsigned int mask, float t);
extern "C" Player lbl_8026AA48[2];
extern "C" AiPlayer lbl_8026AE20[2];
// end TODO(header)

// TODO(header): PhBasicObjParam-unit object (size 0x3C), 100 of them in lbl_8027BFAC
extern "C" void fn_8008A5EC(void* self);
extern "C" void fn_8008A704(void* self);
extern "C" void fn_8008A864(void* self, short flags);
struct PhizParam {
    PhizParam() {
        fn_8008A5EC(this);
        fn_8008A704(&m_unk2C);
    }
    ~PhizParam() { fn_8008A864(&m_unk2C, -1); }
    void SetUnk38(bool v) { m_unk38 = v; }
    unsigned char m_pad0[0x2C];
    unsigned char m_unk2C[0xC]; // 0x2C
    bool m_unk38;               // 0x38
    unsigned char m_pad39[0x3];
};
extern "C" PhizParam* lbl_8027BFAC[100];
// end TODO(header)

// TODO(header): Pure3D loading (p3d context, file handler, the two Ph* chunk loaders)
struct PhizLoadContext {
    unsigned char m_pad0[0x4];
    void* m_unk4; // 0x4
};
extern "C" PhizLoadContext** fn_801402F0();
extern "C" void* fn_80152B44(void* context);
extern "C" void fn_80151FF8(void* handler, void* loader);
inline PhizLoadContext* PhizContext() {
    PhizLoadContext** holder = fn_801402F0();
    PhizLoadContext* context = *holder;
    return context;
}
inline void* PhizLoadManager() {
    void* manager = PhizContext()->m_unk4;
    return manager;
}
extern "C" void fn_80130024(void* self);
extern "C" void fn_801300AC(void* self);
struct PhizLoaderA {
    PhizLoaderA() { fn_80130024(this); }
    unsigned char m_pad0[0x268];
};
struct PhizLoaderB {
    PhizLoaderB() { fn_801300AC(this); }
    unsigned char m_pad0[0x268];
};
// end TODO(header)

extern "C" EventManager lbl_80269D84;
extern "C" CGameTimer lbl_8026A41C;
extern "C" VehicleRender lbl_8026A6E8;
extern "C" bool lbl_802A9840;

// TODO(header): header-level statics (see game/VehicleDB.cpp)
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

// The same collision pair is reported at most once per this many milliseconds.
extern "C" unsigned int lbl_802A2D70;
unsigned int lbl_802A2D70 = 200;
extern "C" float lbl_802A2D74;
float lbl_802A2D74 = 2.0f;

// 0x80090D14
PhizSim::PhizSim() {
    m_nextCollision = 0;
    m_world = 0;
    m_env = 0;
    m_solver = 0;
    m_unk104 = true;
    m_unk108 = 0.0f;
}

// 0x80090D54
PhizSim::~PhizSim() {}

// 0x80090DB0
void PhizSim::fn_80090DB0() {
    PhUnitsManager units;
    units.SetUnits(0.01f, 1.0f, 1.0f);
    void* handler = fn_80152B44(PhizLoadManager());
    if (handler) {
        fn_80151FF8(handler, new PhizLoaderA);
        fn_80151FF8(handler, new PhizLoaderB);
    }
}

// @rename 0x80090E80 __dt__14PhUnitsManagerFv

inline bool PhizSim::FindPair(PhObj* a, PhObj* b, int* index) {
    for (int i = 0; i < 20; i++) {
        if ((a == m_collisions[i].m_a && b == m_collisions[i].m_b) ||
            (b == m_collisions[i].m_a && a == m_collisions[i].m_b)) {
            *index = i;
            return true;
        }
    }
    return false;
}

#pragma dont_inline on

// 0x80090EE4
bool PhizSim::FindCollision(PhObj* a, PhObj* b, int* index) {
    for (int i = 0; i < 20; i++) {
        if ((a == m_collisions[i].m_a && b == m_collisions[i].m_b) ||
            (b == m_collisions[i].m_a && a == m_collisions[i].m_b)) {
            *index = i;
            return true;
        }
    }
    return false;
}
#pragma dont_inline reset

// 0x8009103C
void PhizSim::RecordCollision(unsigned int time, PhObj* a, PhObj* b) {
    int index = -1;
    if (FindPair(a, b, &index)) {
        m_collisions[index].m_time = time;
        return;
    }
    for (int i = 0; i < 20 && time - m_collisions[m_nextCollision].m_time < lbl_802A2D70; i++) {
        m_nextCollision++;
        m_nextCollision %= 20;
    }
    m_collisions[m_nextCollision].m_time = time;
    m_collisions[m_nextCollision].m_a = a;
    m_collisions[m_nextCollision].m_b = b;
    m_nextCollision++;
    m_nextCollision %= 20;
}

inline bool PhizSim::IsRecent(PhObj* a, PhObj* b) {
    int index = -1;
    unsigned int timeout = lbl_802A2D70;
    unsigned int now = fn_80018A7C();
    if (FindCollision(a, b, &index) && now - m_collisions[index].m_time < timeout) {
        return true;
    }
    return false;
}

struct PhizCollisionEvent {
    rmt::Vector m_pos;   // 0x0
    float m_impulse;     // 0xC
    PhizCollUser* m_a;   // 0x10
    PhizCollUser* m_b;   // 0x14
} __attribute__((aligned(8))); // the frame layout needs an 8-aligned event

struct PhizCarCollisionEvent {
    PhizCarCollisionEvent(PhizCollUser* a, PhizCollUser* b, const rmt::Vector* pos, float impulse)
        : m_a(a), m_b(b) {
        m_impulse = impulse;
        m_pos.x = pos->x;
        m_pos.y = pos->y;
        m_pos.z = pos->z;
    }
    PhizCollUser* m_a;   // 0x0
    PhizCollUser* m_b;   // 0x4
    rmt::Vector m_pos;   // 0x8
    float m_impulse;     // 0x14
};

// 0x80091280
void PhizSim::OnCollision(PhObj* a, PhObj* b, const rmt::Vector* pos, float impulse) {
    PhizCollUser* userA = 0;
    PhizCollUser* userB = 0;
    bool ownerA = false;
    bool ownerB = false;
    if (a->GetType() == 1 || a->GetType() == 2 || a->GetType() == 3) {
        userA = a->m_user;
    }
    if (b->GetType() == 1 || b->GetType() == 2 || b->GetType() == 3) {
        userB = b->m_user;
    }
    if (IsRecent(a, b)) {
        return;
    }
    RecordCollision(fn_80018A7C(), a, b);
    if (userA == 0) {
        ownerA = true;
        userA = a->m_user->m_unk10;
    }
    if (userB == 0) {
        ownerB = true;
        userB = b->m_user->m_unk10;
    }
    PhizCollisionEvent event;
    event.m_pos.x = pos->x;
    event.m_pos.y = pos->y;
    event.m_pos.z = pos->z;
    event.m_impulse = impulse;
    event.m_a = userA;
    event.m_b = userB;
    if (userA && ownerA) {
        if (ownerB) {
            userA->OnCollide(userB, pos, impulse);
        } else if (b->GetType() == 3) {
            userA->OnCollideType3(userB, pos, impulse);
        } else if (b->GetType() == 2) {
            userA->OnCollideType2(userB, pos, impulse);
        }
    }
    if (userB && ownerB) {
        if (ownerA) {
            userB->OnCollide(userA, pos, impulse);
        } else if (a->GetType() == 3) {
            userB->OnCollideType3(userA, pos, impulse);
        } else if (a->GetType() == 2) {
            userB->OnCollideType2(userA, pos, impulse);
        }
    }
    if (b->GetType() == 2 && a->GetType() == 2) {
        PhizCarCollisionEvent carEvent(userA->GetOwner(), userB->GetOwner(), pos, impulse);
        lbl_80269D84.TriggerEvent(9, &carEvent);
    }
    if ((b->GetType() == 2 && a->GetType() == 3) || (b->GetType() == 3 && a->GetType() == 2)) {
        PhizCollUser* car;
        if (a->GetType() == 2) {
            car = userA->m_unk10;
        } else {
            car = userB->GetOwner();
        }
        if (car->m_unk390) {
            lbl_80269D84.TriggerEvent(0x13, car);
        }
    }
    lbl_80269D84.TriggerEvent(8, &event);
}

inline float PhizMsToSeconds(unsigned int ms) {
    return ms * 0.001f;
}

// 0x800915C0
void PhizSim::OnUpdate(FlowServer* server, int id, unsigned int elapsed, unsigned int y,
                       unsigned int mask, int userData) {
    int i;
    if (mask & 0x400) {
        float dt = PhizMsToSeconds(elapsed);
        for (i = 0; i < lbl_80269DA4.fn_8001825C(); i++) {
            fn_8009F9E8(&lbl_8026AA48[i], y, mask, dt);
        }
        for (i = 0; i < 2; i++) {
            fn_800B62CC(&lbl_8026AE20[i], y, mask, dt);
        }
        for (i = 0; i < lbl_80269DA4.fn_8001825C(); i++) {
            fn_8009FA98(&lbl_8026AA48[i], mask, m_unk108);
        }
        return;
    }
    if (m_unk104) {
        for (i = 0; i < lbl_80269DA4.fn_8001825C(); i++) {
            fn_8009FA58(&lbl_8026AA48[i], mask);
        }
        for (i = 0; i < 2; i++) {
            fn_800B625C(&lbl_8026AE20[i], mask);
        }
        m_unk104 = false;
        m_unk108 = 0.0f;
    }
    float dt = PhizMsToSeconds(elapsed);
    fn_8013D4C8(m_world, dt);
    if (m_world->GetNumSteps() > 0) {
        for (int step = 0; step < m_world->m_unk5C; step++) {
            fn_8013D150(m_world);
            m_solver->m_unk64 = false;
            fn_8013D2A0(m_world);
            for (i = 0; i < lbl_80269DA4.fn_8001825C(); i++) {
                fn_8009F9E8(&lbl_8026AA48[i], y, mask, m_world->GetStepTime());
            }
            for (i = 0; i < 2; i++) {
                fn_800B62CC(&lbl_8026AE20[i], y, mask, m_world->GetStepTime());
            }
        }
    }
    m_unk108 += dt;
    if ((unsigned char)y) {
        for (i = 0; i < lbl_80269DA4.fn_8001825C(); i++) {
            fn_8009FA98(&lbl_8026AA48[i], mask, m_unk108);
        }
        for (i = 0; i < 2; i++) {
            fn_800B636C(&lbl_8026AE20[i], mask, m_unk108);
        }
        m_unk104 = true;
        m_unk108 = 0.0f;
    }
    for (i = 0; i < lbl_80269DA4.fn_8001825C(); i++) {
        lbl_80269D84.TriggerEvent(7, lbl_8026AA48[i].GetUnkC());
    }
}

inline void PhizInitParam(int i) {
    lbl_8027BFAC[i] = new PhizParam;
    lbl_8027BFAC[i]->SetUnk38(false);
}

// 0x80091964
void PhizSim::OnEnter(FlowServer* server, int id, unsigned int oldState, unsigned int newState,
                      int userData) {
    int i;
    if (!(oldState & 0x13F0) && (newState & 0x13F0)) {
        m_env = new PhEnv;
        m_env->AddRef();
        m_env->SetGravity(0.0f, -4000.0f, 0.0f);
        m_solver = new PhizAICollSolver;
        m_solver->AddRef();
        m_solver->m_sim = this;
        m_solver->m_unk60 = 2;
        m_world = new PhWorld;
        fn_8013D088(m_world, m_env);
        fn_8013C65C(m_solver);
        fn_8013C6B0()->SetUnk44(0);
        lbl_802A9840 = true;
        for (i = 0; i < lbl_80269DA4.fn_8001825C(); i++) {
            fn_8009F57C(&lbl_8026AA48[i], i, m_world);
        }
        if (!lbl_80269DA4.fn_80017A8C(2)) {
            for (i = 0; i < 2; i++) {
                fn_800B5F88(&lbl_8026AE20[i], i + 2, m_world);
            }
        } else {
            lbl_8026A41C.m_time = 0;
            lbl_8026A41C.m_paused = true;
        }
        for (i = 0; i < 100; i++) {
            PhizInitParam(i);
        }
        lbl_8026A6E8.Setup(lbl_80269DA4.fn_8001825C());
        m_unk104 = true;
        m_unk108 = 0.0f;
    }
}

// 0x80091B9C
bool PhizSim::OnInput(FlowServer* server, int id, unsigned int oldState, unsigned int newState,
                      int userData) {
    return true;
}

// 0x80091BA4
void PhizSim::OnLeave(FlowServer* server, int id, unsigned int oldState, unsigned int newState,
                      int userData) {
    if ((oldState & 0x13F0) && !(newState & 0x13F0)) {
        fn_8013C65C(0);
        fn_8013C9C0(m_world);
        fn_8013E7F8(m_solver);
        m_env->Release();
        delete m_world;
        fn_8013C6B8();
        for (int i = 0; i < lbl_80269DA4.fn_8001825C(); i++) {
            fn_8009F914(&lbl_8026AA48[i]);
        }
        for (int i = 0; i < 2; i++) {
            fn_800B612C(&lbl_8026AE20[i]);
        }
        for (int i = 0; i < 100; i++) {
            delete lbl_8027BFAC[i];
        }
        lbl_8026A6E8.Release(lbl_80269DA4.fn_8001825C());
    }
}

// @rename 0x80091CF4 __dt__5PhEnvFv
// 0x80091D60
// @rename 0x80091D9C @8@UpdateUnits__6iPhEnvFv
// @rename 0x80091DA4 @8@__dt__5PhEnvFv
// @rename 0x80091DAC OnUpdate2__7PhizSimFP10FlowServeriUiUiUiUii
// @rename 0x80091DB0 GetName__7PhizSimFv

// @rename 0x8013EDD0 __ct__7PhUnitsFv
// @rename 0x8013EE54 __dt__7PhUnitsFv
// @rename 0x8013EF6C __ct__6iPhEnvFv
// @rename 0x8013F034 __dt__6iPhEnvFv
// @rename 0x8013F0F4 UpdateUnits__6iPhEnvFv
// @rename 0x8013C6C8 __ct__7PhWorldFv
// @rename 0x8008F350 __ct__16PhizAICollSolverFv

// @rename 0x80091D9C @8@UpdateUnits__6iPhEnvFv
// @rename 0x80091DA4 @8@__dt__5PhEnvFv
// @rename 0x80091CF4 __dt__5PhEnvFv
// @rename 0x8013F0F4 UpdateUnits__6iPhEnvFv
// @rename 0x80091DAC OnUpdate2__7PhizSimFP10FlowServeriUiUiUiUii
// @rename 0x80091DB0 GetName__7PhizSimFv
