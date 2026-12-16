// UNIT-NOTE: the provisional unit pure3d/tAIMoveableObject.cpp (0x8008027C-0x800826A8) holds two
// real TUs:
//  * the tAIMoveableObject TU: .text 0x8008027C-0x80082484 (__sinit 0x80081AB8, .ctors
//    0x801FC458; weak tail 0x80081B84-0x80082484: the vector<unsigned int> / vector<unsigned
//    long long> members, PhObj / PhRgdBody / tWorldObject / tMoveableObject / tAIMoveableObject
//    inline virtuals and the three tSafeEntityCaster<>::Cast), .data 0x80210D80-0x80211090
//    (caster RTTI and vtables, __vt__17tAIMoveableObject 0x80210EF0, the vector error strings),
//    .bss 0x8027BDF0-0x8027BE54 (header statics, the two prototype stacks), .sbss 0x802A9130,
//    .sdata2 0x802AA5D0-0x802AA5F8.
//  * a small jump-arc mover TU (tAITarget, used by game/Passenger_2.cpp): .text
//    0x80082484-0x800827B0 (code 0x80082484-0x800826A8; its __sinit 0x800826A8 and the weak
//    vector<T*>::erase 0x800826E4 are the provisional unit game/unk_800826A8.cpp, whose UNIT-NOTE
//    wrongly attributes them to tAIMoveableObject), .sdata2 0x802AA5F8-0x802AA608, header
//    statics bss 0x8027BE48 / sbss 0x802A9138. Its code is kept at the end of this file until it
//    gets its own source file (it then compiles with its own 0.0f/1.0f/0.5f constants).
#define RMT_VECTOR_ASSIGN
#include "game/tWorldObject.h"
#include "game/CGameSettings.h"
#include "game/CellObject.h"
#include "game/CAIMessageRouter.h"

// TODO(header): tMoveableObject (game/tMoveableObject.h declares it on top of its own tWorldObject
// / PhObj stand-ins, which lack the slots used here; it should include game/tWorldObject.h).
// The inline virtuals below are emitted weak in this TU (0x800823B8-0x800823DC) and shared by
// __vt__15tMoveableObject.
#define GAME_TMOVEABLEOBJECT_H
extern "C" float sqrtf(float x);
class PhObj : public tEntity {
public:
    virtual PhObj* GetObject();                                              // 0xC
    virtual void GetPosition(rmt::Vector* out);                              // 0x10
    virtual const rmt::Vector* GetCentre();                                  // 0x14
    virtual const rmt::Vector* GetPositionPtr() { return &m_position; }      // 0x18
    virtual rmt::Matrix* GetMatrix();                                        // 0x1C
    virtual void vf20();
    virtual void SetTransform(const rmt::Vector* pos, const rmt::Matrix* m); // 0x24
    virtual void GetTransform(rmt::Matrix* out);                             // 0x28
    virtual void SetMode(int mode);                                          // 0x2C
    virtual short GetType() { return m_type; }                               // 0x30
    virtual void vf34();
    virtual void vf38();
    virtual void vf3C();
    virtual void vf40();
    virtual void vf44();
    virtual void vf48();
    virtual void vf4C();
    virtual float vf50();                                                    // 0x50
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
    virtual void Update(float dt);                                           // 0x7C
    virtual void vf80();
    virtual void vf84();
    virtual void Translate(const rmt::Vector* delta);                        // 0x88

    void* m_owner;            // 0x10
    unsigned char m_pad14[0x18];
    rmt::Vector m_position;   // 0x2C
    unsigned char m_pad38[0x2];
    short m_type;             // 0x3A
};
class PhRgdBody : public PhObj {
public:
    virtual const rmt::Vector* GetCentre() { return &m_centre; } // 0x14
    unsigned char m_pad3C[0x9C];
    rmt::Vector m_centre;     // 0xD8
};
class tPoseController;
class tMoveableObject : public tWorldObject {
public:
    tMoveableObject();
    virtual ~tMoveableObject();
    virtual void Update(float dt);                                           // 0x10
    virtual bool vf3C() { return true; }                                     // 0x3C
    virtual void SetCellObject(CellObject* object);                          // 0x48
    virtual bool vf4C();
    virtual void vf50();
    virtual unsigned long long GetTypeUID() { return m_typeUID; }            // 0x54
    virtual void SetTypeUID(unsigned long long uid) { m_typeUID = uid; }     // 0x58
    virtual int vf5C() { return 0; }                                         // 0x5C
    virtual bool CheckRest(PhObj* physics);                                  // 0x60

    tPoseController* m_controller;   // 0x78
    rmt::Matrix* m_initialTransform; // 0x7C
    CellObject* m_cellObject;        // 0x80
    unsigned char m_pad84[0x4];
    unsigned long long m_typeUID;    // 0x88
};
// end TODO(header)

#include "pure3d/tAIMoveableObject.h"

#include "game/GameLoopInfo.h"
extern "C" GameLoop lbl_80269D14;

// TODO(header): cGridManager (only the cell bookkeeping; see game/cGridManager.h and
// game/tMoveableObject.cpp)
class cGridManager {
public:
    bool GetHeight(void* owner, float* height, rmt::Vector* normal, int* surface, float x, float z);
    void Add(CellObject* object, rmt::Vector* pos);
    void Remove(CellObject* object);
    void Add(CellObject* object, rmt::Vector pos) {
        rmt::Vector* p = &pos;
        Add(object, p);
    }
    void Move(CellObject* object, rmt::Vector pos) {
        cGridCell* cell = object->m_cell;
        if (cell) {
            Remove(object);
            Add(object, pos);
        } else {
            Add(object, pos);
        }
    }
    unsigned char m_pad0[0xC0];
};

extern "C" cGridManager lbl_8026A92C;
// end TODO(header)

// TODO(header): pure3d inventory lookup (see game/tWorldObject.cpp)
class tSafeEntityCasterBase {
public:
    tSafeEntityCasterBase();
    virtual tEntity* Cast(tEntity* entity);
};
template <class T>
class tSafeEntityCaster : public tSafeEntityCasterBase {
public:
    virtual tEntity* Cast(tEntity* entity) { return dynamic_cast<T*>(entity); }
};
extern "C" unsigned long long fn_80146F38(const char* name);          // tEntity::MakeUID
extern "C" void fn_80146EEC(tEntity* entity, const char* name);       // tEntity::SetName
class tInventory {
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
        return (T*)Find(&caster, uid);


    }
};
struct tContext {
    tInventory* m_inventory; // 0x0
};
extern "C" tContext** fn_801402F0();                                  // p3d::context
extern "C" void fn_80150470(tInventory* inventory, const char* section); // SelectSection
inline tContext* p3dContext() {
    tContext* context = *fn_801402F0();
    return context;
}
inline tInventory* p3dInventory() { return p3dContext()->m_inventory; }
template <class T>
inline T* p3dFind(const char* name) {
    T* result = p3dInventory()->Find<T>(name);
    return result;





}

// end TODO(header)

// TODO(header): pure3d animation (skeleton, pose, drawable pose, sequencer and its player)
class tPose;
class tSkeleton : public tEntity {
public:
    tPose* NewPose(); // 0x80178C84 (pure3d/tSkeleton.cpp)
};
class tSequencer : public tEntity {};
class tDrawablePose : public tWorldDrawable {
public:
    virtual void vf10();
    virtual void vf14();
    virtual void vf18();
    virtual void vf1C();
#ifndef PORT // CodeWarrior embeds the tPosable base's vtable (RTTI, offset, GetPose thunk)
             // here; GCC keeps it separate, so these three slots do not exist there
    virtual void vf20();
    virtual void vf24();
    virtual void vf28();
#endif
    virtual void vf2C();
    virtual void SetPose(tPose* pose); // 0x30
    virtual tPose* GetPose();          // 0x34
};
class tAnimPlayer : public tEntity {};
extern "C" tAnimPlayer* fn_801745D8(tSequencer* sequencer);                  // create player
extern "C" void fn_801747A4(tAnimPlayer* player, unsigned long long uid, int unk); // play
extern "C" void fn_8017497C(tAnimPlayer* player, float time);                // advance
extern "C" void fn_80174A20(tAnimPlayer* player, tPoseAnimationController* pose, int unk);      // set pose
extern "C" void fn_80174B3C(tAnimPlayer* player, tEventRecipient* recipient); // set recipient
// end TODO(header)
#include "pure3d/tPoseAnimation.h"

// TODO(header): tPlayerCar (only the rigid body)
class tPlayerCar {
public:
    unsigned char m_pad0[0x128];
    PhRgdBody* m_body; // 0x128
};
// end TODO(header)

// TODO(header): radmath out-of-line helpers
// @rename 0x801A3BC4 Transform__Q23rmt6VectorFRCQ23rmt6Matrix
extern "C" void fn_801A2094(rmt::Matrix* m, float angle);    // Matrix::FillRotateY
extern "C" void fn_801A1FE4(rmt::Matrix* m);                 // Matrix::IdentityTranslation
extern "C" rmt::Matrix lbl_8027C164;                         // tWorldObject's scratch matrix
inline float Min(float a, float b) { return a < b ? a : b; }
inline float Distance(const rmt::Vector& a, const rmt::Vector& b) {
    rmt::Vector d;
    d.Sub(a, b);
    return d.Magnitude();
}
// end TODO(header)

// TODO(header): the router instance is larger than CAIMessageRouter.h shows (it is in .bss, not
// .sbss), so it is declared as an unsized array here
extern "C" char lbl_8026A6D8[];
inline CAIMessageRouter* AIRouter() { return (CAIMessageRouter*)lbl_8026A6D8; }
// end TODO(header)

// AI message types
enum {
    AI_REST = 0,
    AI_ARRIVED = 1,
    AI_ENTER = 0x80000001,
    AI_UPDATE = 0x80000003
};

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

// Prototypes the per-object stacks are copied from (so they start with some capacity).
static std::vector<unsigned int> s_stateStack(10, 0);
static std::vector<unsigned long long> s_animStack(4, 0);


// 0x8008027C
// NONMATCHING: copy-ctor argument (&s_stateStack/&s_animStack) is built in r4 before this+0x9C in r3 in the target; also const-label names
tAIMoveableObject::tAIMoveableObject()
    : m_controller90(0), m_unk94(-1), m_unk98(0), m_states(s_stateStack), m_state(0),
      m_lastDt(0.0f), m_stateChanged(false), m_restSent(false), m_advancing(false), m_pose(0),
      m_animTime(0.0f), m_player(0), m_anims(s_animStack), m_unkD4(0), m_unkD8(true),
      m_unkD9(true), m_targetHeading(0.0f), m_heading(0.0f), m_turnSpeed(0.0f),
      m_maxTurnSpeed(3.1415927f), m_turnDir(0.0f), m_turnAccel(3.1415927f), m_unkF4(0.0f),
      m_speed(0.0f), m_unkFC(5.0f), m_hasTarget(false) {
    ClearStates();
    while (m_anims.size()) {
        m_anims.pop_back();
    }
}

// 0x80080384
tAIMoveableObject::~tAIMoveableObject() {
    if (m_controller90) {
        fn_8015A4C0(m_controller90);
    }
    if (m_unk98) {
        delete m_unk98;
        m_unk98 = 0;
    }
    if (m_player) {
        fn_8015A4C0(m_player);
    }
    if (m_pose) {
        fn_8015A4C0(m_pose);
    }
    if (m_unkD4) {
        fn_8015A4C0(m_unkD4);
    }
}

// 0x80080484
void tAIMoveableObject::Enter() {
    SendMessage(AI_ENTER, this, 0, 0);
}

// 0x800804B8
void tAIMoveableObject::SetNextState(unsigned int state, bool now) {
    if (m_state != state) {
        if (now) {
            ClearStates();
        }
        m_nextState = state;
        m_stateChanged = true;
    }
}

// 0x80080514
void tAIMoveableObject::SendMessage(unsigned int type, tAIMoveableObject* target, int data,
                                    unsigned int delay) {
    AIMessage message;
    message.m_type = type;
    message.m_target = target;
    message.m_unk4 = data;
    message.m_time = delay + fn_80018A7C();
    AIRouter()->fn_8008011C(&message);
}

// 0x80080564
void tAIMoveableObject::PushState(unsigned int state) {
    m_states.push_back(state);
    SetState(state);
}

// 0x800805A8
bool tAIMoveableObject::PopState() {
    if (m_states.size()) {
        m_states.pop_back();
        SetNextState(m_states.back(), false);
        SetState(m_states.back());
        return true;
    }
    return false;
}

// 0x8008063C
void tAIMoveableObject::ClearStates() {
    while (m_states.size()) {
        m_states.pop_back();
    }
}

// 0x8008067C
void tAIMoveableObject::SetState(unsigned int state) {
    m_state = state;
}

// 0x80080684
void tAIMoveableObject::UpdateAI(float dt) {
    m_animTime += 1000.0f * dt;
    m_lastDt = dt;
    Turn(dt);
    AIMessage message;
    message.m_type = AI_UPDATE;
    message.m_target = this;
    message.m_unk4 = (int)message.m_target;
    message.m_time = 0;
    AIRouter()->fn_8008011C(&message);
    if (!m_physics || m_physics->GetType() == 2) {
        OnRest();
    }
}

// 0x80080728
// NONMATCHING: 99.8%; height/normal/abs temp stack slots 4-0x10 off (frame layout)
void tAIMoveableObject::MoveToTarget(float dt) {
    if (m_speed != 0.0f) {
        bool arrived = false;
        if (m_hasTarget) {
            float t = m_distance / rmt::Abs(m_speed);


            if (t <= dt) {
                dt = t;
                arrived = true;
            }
        }
        rmt::Vector step(0.0f, 0.0f, m_speed * dt);
        m_distance -= step.Magnitude();
        step.Transform(*GetTransform());
        const rmt::Vector* pos = GetPosition();
        step.x += pos->x;
        step.y += pos->y;
        step.z += pos->z;


        float height;
        rmt::Vector normal;



        if (lbl_8026A92C.GetHeight(this, &height, &normal, 0, step.x, step.z)) {

            step.y = height;
        } else {
            SendMessage(AI_ARRIVED, this, 0, 0);
            m_hasTarget = false;
            return;
        }
        SetPosition(&step);
        if (m_cellObject && m_cellObject->m_cell) {
            lbl_8026A92C.Move(m_cellObject, *GetPosition());

        }
        if (arrived) {
            SendMessage(AI_ARRIVED, this, 0, 0);
            m_hasTarget = false;
        }
    }
}

// 0x800809D8
// NONMATCHING: 99.9%; d lands at 0x24 instead of 0x34 (frame layout)
void tAIMoveableObject::SetTarget(const rmt::Vector* target) {
    m_target = *target;
    rmt::Vector pos = *GetPosition();
    pos.y = target->y;
    rmt::Vector d;
    d.Sub(m_target, pos);
    rmt::Vector* pd = &d;
    m_distance = pd->Magnitude();




    m_hasTarget = true;
}

// 0x80080A94
void tAIMoveableObject::Turn(float dt) {
    if (m_turnDir != 0.0f) {
        if (m_targetHeading != m_heading) {
            m_turnSpeed += m_turnAccel * dt;
            m_turnSpeed = Min(m_turnSpeed, m_maxTurnSpeed);

            m_turnSpeed *= m_turnDir;
            float step = m_turnSpeed * dt;
            float diff = m_targetHeading - m_heading;
            if (rmt::Abs(diff) < rmt::Abs(step)) {


                m_heading = m_targetHeading;
                m_turnDir = 0.0f;
            } else {
                m_heading += m_turnSpeed * dt;
            }
            if (m_heading > 6.2831855f) {
                m_heading -= 6.2831855f;
            } else if (m_heading < 0.0f) {
                m_heading += 6.2831855f;
            }
        }
        rmt::Matrix m;
        m.Identity();
        fn_801A2094(&m, m_heading);
        SetTransform(&m);
        m_turnDir = 0.0f;
    }
}

// 0x80080BEC
void tAIMoveableObject::Update(float dt) {
    PhObj* physics = m_physics;
    if (physics && physics->GetType() == 12) {
        if (!m_restSent) {
            float f = physics->vf50();
            SendMessage(AI_REST, this, (int)&f, 0);
            m_restSent = true;
        }
        physics->Update(dt);
        CheckRest(physics);
        SyncTransform();
        rmt::Vector pos = *GetPosition();
        cGridManager* grid = &lbl_8026A92C;
        grid->Move(m_cellObject, pos);
    }
}

// 0x80080D98
void tAIMoveableObject::SetPhysics(PhObj* physics) {
    if (m_physics) {
        fn_8015A4C0(m_physics);
    }
    m_physics = physics;
    m_physics->AddRef();
    m_position = *m_physics->GetPositionPtr();
    m_physics->GetTransform(&m_transform);
}

// 0x80080E34
void tAIMoveableObject::SetFullTransform(const rmt::Matrix* matrix) {
    m_transform = *matrix;
    if (m_physics) {
        m_physics->SetTransform(&matrix->Row(3), matrix);

        m_position = *m_physics->GetPositionPtr();
    } else {
        m_position = m_transform.Row(3);
        lbl_8027C164 = m_transform;
        fn_801A1FE4(&lbl_8027C164);



    }
}

// 0x80080FD8
void tAIMoveableObject::SetPosition(const rmt::Vector* pos) {
    if (m_physics && !(m_physics->GetType() & 2)) {
        return;
    }
    if (m_physics) {
        rmt::Vector delta;
        delta.x = pos->x - m_position.x;
        delta.y = pos->y - m_position.y;
        delta.z = pos->z - m_position.z;
        m_physics->Translate(&delta);
        m_position = *m_physics->GetPositionPtr();
        m_physics->GetTransform(&m_transform);
    } else {
        m_transform.m[3][0] = pos->x;
        m_transform.m[3][1] = pos->y;
        m_transform.m[3][2] = pos->z;
    }
}

// 0x800810E4
void tAIMoveableObject::SyncTransform() {
    m_physics->GetTransform(&m_transform);
    m_position = *m_physics->GetPositionPtr();
}

// 0x80081150
void tAIMoveableObject::OnRest() {}

// 0x80081154
void tAIMoveableObject::AdvanceAnim() {
    if (!m_advancing && (lbl_80269D14.GetState() & 0x3B0) && m_player) {
        m_advancing = true;
        fn_8017497C(m_player, m_animTime);
        m_animTime = 0.0f;
        m_advancing = false;
    }
}

// 0x800811CC
void tAIMoveableObject::SetDrawable(const char* name, tDrawablePose* drawable) {
    m_pose->SetPose(drawable->GetPose());
    tWorldObject::SetDrawable(drawable);
}

// 0x8008122C
// NONMATCHING: 99.9% ignoring reloc names; caster temporaries 0x14 lower than the target (frame 0x98 vs 0xB0)
void tAIMoveableObject::LoadModel(const char* name, const char* skeleton, const char* section,
                                  const char* anim) {
    fn_80150470(p3dContext()->m_inventory, section);
    m_player = fn_801745D8(p3dFind<tSequencer>(anim));
    m_player->AddRef();
    fn_80146EEC(m_player, name);
    m_pose = CreatePose(skeleton);
    fn_80146EEC(m_pose, name);
    fn_80174A20(m_player, m_pose, 0);
    fn_80146EEC(this, name);
    tWorldObject::SetDrawable(p3dFind<tDrawablePose>(name));
}

// 0x80081380
tPoseAnimationController* tAIMoveableObject::CreatePose(const char* skeleton) {
    tPoseAnimationController* pose = new tPoseAnimationController;
    pose->AddRef();
    tSkeleton* skel = p3dFind<tSkeleton>(skeleton);
    pose->SetPose(skel->NewPose());
    return pose;
}

// 0x80081448
void tAIMoveableObject::UpdatePose() {
    if (m_pose) {
        ((tDrawablePose*)m_drawable)->SetPose(m_pose->m_pose);
    }
}

// 0x80081488
float tAIMoveableObject::Distance(tPlayerCar* car) {
    PhRgdBody* body = car->m_body;
    rmt::Vector centre;
    centre = *body->GetCentre();
    rmt::Vector d = *GetPosition();
    rmt::Vector* pd = &d;
    pd->Sub(centre);
    float dist = pd->Magnitude();
    float result = dist;
    return result;
}

// 0x80081560
const rmt::Vector* tAIMoveableObject::GetPosition() {
    if (m_physics) {
        return &m_position;
    }
    return (const rmt::Vector*)m_transform.m[3];
}

// 0x8008157C
rmt::Matrix* tAIMoveableObject::GetTransform() {
    return tWorldObject::GetTransform();
}

// 0x8008159C
void tAIMoveableObject::PlayAnim(unsigned long long uid) {
    if (m_player && uid != m_anims.back()) {
        PopAnim();
        m_anims.push_back(uid);
        AdvanceAnim();
        fn_801747A4(m_player, uid, 0);
    }
}

// 0x80081684
void tAIMoveableObject::PlayAnim(const char* name) {
    PlayAnim(fn_80146F38(name));
}

// 0x800816D0
void tAIMoveableObject::SetAnim(unsigned long long uid) {
    if (m_player) {
        while (m_anims.size()) {
            m_anims.pop_back();
        }
        m_anims.push_back(uid);
        AdvanceAnim();
        fn_801747A4(m_player, uid, 0);
    }
}

// 0x80081794
void tAIMoveableObject::SetAnim(const char* name) {
    SetAnim(fn_80146F38(name));
}

// 0x80081860
void tAIMoveableObject::PopAnim() {
    if (m_player && m_anims.size() > 1) {
        m_anims.pop_back();
        AdvanceAnim();
        fn_801747A4(m_player, m_anims.back(), 0);
    }
}

// 0x80081920
void tAIMoveableObject::SetEventRecipient(tEventRecipient* recipient) {
    fn_80174B3C(m_player, recipient);
}

// 0x80081944
void tAIMoveableObject::SetController(tFrameController* controller) {
    if (m_controller90) {
        fn_8015A4C0(m_controller90);
    }
    m_controller90 = controller;
    if (controller) {
        m_controller90->AddRef();
    }
}

// 0x800819A4
void tAIMoveableObject::SetSpeed(float speed) {
    if (m_controller90) {
        if (lbl_80269DA4.fn_80017A8C(0x100)) {
            m_controller90->SetFrame(0.0f);
            m_controller90->Advance(0.0f, true);
        } else {
            if (speed > 75.0f) {
                m_controller90->SetFrame(0.0f);
            } else if (speed > 15.0f) {
                m_controller90->SetFrame(1.0f);
            } else {
                m_controller90->SetFrame(2.0f);
            }
            m_controller90->Advance(0.0f, true);
        }
    }
}

// NONMATCHING (weak/sinit, no inline annotation possible):
//   __sinit 0x80081AB8: frame 0x70 vs 0x20 (the original's vector(n, value) ctor keeps allocator
//     temporaries on the stack).
//   vector copy ctors 0x80081E14/0x800820E4: frame 8 bytes too big.
//   push_back / __init (~99%): register-order differences.
// @rename 0x80081AB8 __sinit_tAIMoveableObject_cpp
// @rename 0x80081B84 __dt__Q23std32vector<Ux,Q23std13allocator<Ux>>Fv
// @rename 0x80081BD8 __dt__Q23std32vector<Ui,Q23std13allocator<Ui>>Fv
// @rename 0x80081C2C __free__Q23std32vector<Ui,Q23std13allocator<Ui>>Fv
// @rename 0x80081C84 pop_back__Q23std32vector<Ui,Q23std13allocator<Ui>>Fv
// @rename 0x80081C94 push_back__Q23std32vector<Ui,Q23std13allocator<Ui>>FRCUi
// @rename 0x80081E14 __ct__Q23std32vector<Ui,Q23std13allocator<Ui>>FRCQ23std32vector<Ui,Q23std13allocator<Ui>>
// @rename 0x80081EE4 __free__Q23std32vector<Ux,Q23std13allocator<Ux>>Fv
// @rename 0x80081F3C pop_back__Q23std32vector<Ux,Q23std13allocator<Ux>>Fv
// @rename 0x80081F4C push_back__Q23std32vector<Ux,Q23std13allocator<Ux>>FRCUx
// @rename 0x800820E4 __ct__Q23std32vector<Ux,Q23std13allocator<Ux>>FRCQ23std32vector<Ux,Q23std13allocator<Ux>>
// @rename 0x800821BC __init__Q23std32vector<Ui,Q23std13allocator<Ui>>FUlRCUi
// @rename 0x8008229C __init__Q23std32vector<Ux,Q23std13allocator<Ux>>FUlRCUx
// @rename 0x80082384 GetType__5PhObjFv
// @rename 0x8008238C GetPositionPtr__5PhObjFv
// @rename 0x80082394 GetCentre__9PhRgdBodyFv
// @rename 0x8008239C vf38__17tAIMoveableObjectFv
// @rename 0x800823A4 vf5C__17tAIMoveableObjectFv
// @rename 0x800823AC vf7C__17tAIMoveableObjectFv
// @rename 0x800823B4 vf80__17tAIMoveableObjectFv
// @rename 0x800823B8 vf3C__15tMoveableObjectFv
// @rename 0x800823C0 GetTypeUID__15tMoveableObjectFv
// @rename 0x800823D0 SetTypeUID__15tMoveableObjectFUx
// @rename 0x800823DC vf40__12tWorldObjectFv
// @rename 0x800823E4 vf44__12tWorldObjectFv
// @rename 0x800823E8 Cast__29tSafeEntityCaster<9tSkeleton>FP7tEntity
// @rename 0x8008241C Cast__34tSafeEntityCaster<13tDrawablePose>FP7tEntity
// @rename 0x80082450 Cast__31tSafeEntityCaster<10tSequencer>FP7tEntity
