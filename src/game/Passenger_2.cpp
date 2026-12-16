// UNIT-NOTE: the Passenger TU: .text 0x80082D44-0x8008696C (__sinit 0x80086834, weak tail
// 0x800868E4-0x8008696C), .data 0x80211160-0x80211960, .sbss 0x802A9148-0x802A91C0, .sdata2
// 0x802AA618-0x802AA6C0. The tMoveableObject TU before it is game/tMoveableObject.cpp; the
// Pedestrian TU after it is game/Pedestrian.cpp.
#include "pure3d/tEvent.h" // first: the real tEntity / tFrameController win over the game stand-ins
#include "msl/math.h" // MSL float math (fn_801034A4 sinf & co.)
#include "radmath/vector.hpp" // rmt::CartesianToPolar
#include "pure3d/tCamera.h"
#include "game/Passenger.h"
#include "game/CellObject.h"
#include "game/CGameSettings.h"

// TODO(header): cGridManager (only the cell bookkeeping used here; see game/cGridManager.h)
class cGridManager {
public:
    bool GetHeight(void* owner, float* height, rmt::Vector* normal, int* surface, float x, float z);
    void Add(CellObject* object, rmt::Vector* pos);
    void Remove(CellObject* object);
    void Add(CellObject* object, rmt::Vector pos) {
        rmt::Vector* p = &pos;
        Add(object, p);
    }
    unsigned char m_pad0[0x94];
    void Move(CellObject* object, rmt::Vector pos) {
        cGridCell* cell = object->m_cell;
        if (cell) {
            Remove(object);
            Add(object, pos);
        } else {
            Add(object, pos);
        }
    }
};
extern "C" cGridManager lbl_8026A92C;
// end TODO(header)

// TODO(header): MSL C library
extern "C" char* strcpy(char* dst, const char* src);
extern "C" char* strtok(char* s, const char* delim);
extern "C" int sprintf(char* buf, const char* format, ...);
// end TODO(header)

// TODO(header): DBLoader (game/DBLoader.h carries a CharacterDB stand-in that conflicts with
// game/CharacterDB.h)
#include "game/CharacterDB.h"
class DBLoader {
public:
    CharacterDB* GetCharacterDBPtr(int pos);
    unsigned char m_pad0[0x128];
};
extern "C" DBLoader lbl_8026A5A4;
// end TODO(header)

#include "game/EventListener.h"
extern "C" EventManager lbl_80269D84;

// TODO(header): pure3d inventory lookup (see game/CameraSplineLoader.cpp)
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
class tInventory {
public:
    virtual void vf08();
#ifdef PORT
    virtual void port_dtor_slot_vf08(); // GCC's second destructor slot
#endif
    virtual tEntity* Find(tSafeEntityCasterBase* caster, unsigned long long uid); // 0xC
};
struct tContext {
    tInventory* m_inventory; // 0x0
};
extern "C" tContext** fn_801402F0(); // p3d::context
extern "C" unsigned long long fn_80146F38(const char* name); // tEntity::MakeUID
template <class T>
inline T* p3dFind(const char* name) {
    tInventory* inventory = (*fn_801402F0())->m_inventory;
    unsigned long long uid = fn_80146F38(name);
    T* result;
    {
        tSafeEntityCaster<T> caster;
        result = (T*)inventory->Find(&caster, uid);
    }
    return result;
}
class tCompDrawVisibilityAnimationController : public tEntity {};
class tDrawable : public tEntity {};
class tGeometry : public tDrawable {};
// end TODO(header)

// TODO(header): physics lookups and parameters
extern "C" PhObj* fn_80131530(int type, tInventory* inventory, unsigned long long uid);
template <class T>
T* PhFind(int type, tInventory* inventory, unsigned long long uid) {
    return (T*)fn_80131530(type, inventory, uid);
}
extern "C" void fn_801285C4(void* obj, int mode);
inline PhObj* FindPhysics(const char* name) {
    tInventory* inventory = (*fn_801402F0())->m_inventory;
    unsigned long long uid = fn_80146F38(name);
    return PhFind<PhObj>(7, inventory, uid);
}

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
// the out-of-line part (ctor 0x8013F40C, dtor 0x8013F4D0); modelled as one base so that its
// constructor runs before the PhDynObjParam vtables are stored
class iPhDynObjParam : public AccessCounter, public PhUnits {
public:
    iPhDynObjParam(float mass);
    virtual ~iPhDynObjParam();
    virtual void vf0C(); // 0x8013F590 (PhUnits slot)
    void SetUnk(float value); // 0x8013F5A4
    unsigned char m_padC[0x8];
};
class PhDynObjParam : public iPhDynObjParam {
public:
    PhDynObjParam(float mass) : iPhDynObjParam(mass) {}
};
// end TODO(header)

// TODO(header): animation event recipients (game side)
class animEventRecipient : public tEventRecipient {
public:
    animEventRecipient(void* owner) : m_owner(owner) {}
    void* m_owner; // 0x10
    unsigned int m_unk14; // 0x14 (never set here; the objects are newed with size 0x18)
};
// end TODO(header)

// Forwards the animation events of a passenger's model to it. vtable 0x80211510, size 0x18
class PassengerEventRecipient : public animEventRecipient {
public:
    PassengerEventRecipient(Passenger* passenger) : animEventRecipient(passenger) {}
    virtual ~PassengerEventRecipient();
    virtual void HandleEvent(tEvent* event, void* userData);
};

// TODO(header): grid cell object / player car / misc
struct tCollisionOwner {
    unsigned char m_pad0[0x114];
    int m_unk114; // 0x114
};
struct tCollision {
    unsigned char m_pad0[0x10];
    tCollisionOwner* m_owner; // 0x10
};

class tPlayerDrawable {
public:
    virtual void vf08();
#ifdef PORT
    virtual void port_dtor_slot_vf08(); // GCC's second destructor slot
#endif
    virtual void vf0C();
    virtual void vf10();
    virtual rmt::Vector* GetPosition();  // 0x14
    virtual void vf18();
    virtual rmt::Matrix* GetTransform(); // 0x1C
    virtual void vf20();
    virtual void vf24();
    virtual void GetTransform(rmt::Matrix* out); // 0x28
    unsigned char m_pad4[0xAC];
    rmt::Vector m_velocity; // 0xB0
};
extern "C" void fn_801A2094(rmt::Matrix* m, float angle);                     // FillRotateY
extern "C" void fn_801A3D30(rmt::Matrix* out, rmt::Matrix* a, rmt::Matrix* b); // Mult
struct tPlayerCarModel {
    unsigned char m_pad0[0x43C];
    rmt::Vector m_seat; // 0x43C
};
struct tPlayerCar {
    unsigned char m_pad0[0x114];
    int m_player;                // 0x114
    unsigned char m_pad118[0x8];
    tPlayerCarModel* m_model;    // 0x120
    unsigned char m_pad124[0x4];
    tPlayerDrawable* m_drawable; // 0x128
    unsigned char m_pad12C[0x4C];
    rmt::Vector m_up;            // 0x178
};
extern "C" void fn_800B3E44(tPlayerCar* car); // flip the car back onto its wheels
extern "C" void fn_800B2A80(tPlayerCar* car, rmt::Vector* out); // left door
extern "C" void fn_800B2AF8(tPlayerCar* car, rmt::Vector* out); // right door
extern "C" void fn_800B2A08(tPlayerCar* car, rmt::Vector* out); // GetPosition
// @rename 0x801A3BC4 Transform__Q23rmt6VectorFRCQ23rmt6Matrix
extern "C" void fn_800B29B4(tPlayerCar* car, rmt::Vector* out); // GetPosition
class cScaledVolume;
struct tView {
    unsigned char m_pad0[0x8];
    tCamera* m_camera; // 0x8
};
extern "C" tCamera* fn_800A302C(tView* view);
bool fn_8005B904(cScaledVolume* volume, const float* sphere, float far);
// one per player, stride 0x30
struct tPlayerInfo {
    unsigned char m_pad0[0xC];
    tPlayerCar* m_car; // 0xC
    tView* m_view;     // 0x10
    unsigned char m_pad14[0x1C];
};
extern "C" tPlayerInfo lbl_8026AA48;
extern "C" tPlayerInfo* fn_8009A200(void* missions); // the player the mission is about
extern "C" float fn_80081488(tAIMoveableObject* object, tPlayerCar* car); // distance
extern "C" rmt::Matrix* fn_8008B434(tWorldObject* object); // GetTransform
extern "C" bool fn_8009FB68(tPlayerInfo* players, rmt::Vector* pos); // is inside a car
extern "C" CGameSettings lbl_80269DA4;
class GameLoop {
public:
    unsigned int GetState();
    unsigned char m_pad0[0x64];
};
extern "C" GameLoop lbl_80269D14;
// TODO(header): CNavArrow / the nav manager holding one arrow per player (see game/CNavArrow.h)
class CNavArrow {
public:
    void GetDirection(rmt::Vector* out);
};
struct CNavArrows {
    unsigned char m_pad0[0x38];
    CNavArrow* m_arrows[2]; // 0x38
};
extern "C" CNavArrows lbl_8026A9CC;
// end TODO(header)
extern "C" void fn_801A3EA0(rmt::Vector* v);                      // Normalize
extern "C" bool fn_8009A4EC(void* missions);
extern "C" unsigned char lbl_8026A434[];

class VoiceManager {
    unsigned char m_pad0[0x100];
};
extern "C" void fn_8008EF54(VoiceManager* manager, const char* name, PassengerVoice** out);
extern "C" VoiceManager lbl_8026AD9C;

extern "C" const char* lbl_802A2AC0;                 // physics object name
extern "C" const char* __RTTI__18passenger_shadow01; // "passenger_shadow01"
extern "C" const float lbl_801FCFA0[];               // per-character seat height offsets

// a global object of the tAIMoveableObject TU (ctor 0x80082484, dtor 0x800824A4): moves a
// point along a jump arc
struct tAITarget {
    tAITarget();
    ~tAITarget();
    rmt::Vector m_position; // 0x0
    unsigned char m_padC[0x24];
};
extern "C" void fn_80082500(tAITarget* target, void* gravity);
extern "C" void fn_80082560(tAITarget* target, rmt::Vector* from, rmt::Vector* to, float time);
extern "C" void fn_80082610(tAITarget* target, float dt);
struct tWorldPhysics {
    unsigned char m_pad0[0xF8];
    void* m_world; // 0xF8
};
extern "C" tWorldPhysics lbl_8026A304;
extern "C" void* fn_8013D148(void* world); // gravity
extern "C" void fn_8006F370(const char* name); // play a sound
int fn_80018A7C();
extern "C" void fn_801A2764(rmt::Matrix* m); // Invert
extern "C" void fn_801A1FE4(rmt::Matrix* m); // clear the translation
extern "C" void fn_801A2514(rmt::Matrix* m, rmt::Vector* heading); // FillHeading
struct tSphere {
    rmt::Vector m_center; // 0x0
    float m_radius;       // 0xC
};
class tPassengerDrawable {
public:
    virtual void vf08();
#ifdef PORT
    virtual void port_dtor_slot_vf08(); // GCC's second destructor slot
#endif
    virtual void vf0C();
    virtual void vf10();
    virtual void vf14();
    virtual void vf18();
    virtual void GetBoundingSphere(tSphere* sphere); // 0x1C
};
// TODO(header): AIMessage (game/CAIMessageRouter.h)
struct AIMessage {
    tAIMoveableObject* m_target; // 0x0
    int m_unk4;                  // 0x4
    unsigned int m_time;         // 0x8
    unsigned int m_type;         // 0xC
};
// end TODO(header)
// end TODO(header)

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

static rmt::Vector s_seatOffset(4.3f, 1.4f, -9.08f);
static tAITarget s_target;

// .sdata 0x802A28C8
static float s_dodgeDistance = -24.0f;
static float s_dodgeScale = 0.5f;

// tuning (InitStatics), sbss 0x802A914C-
#ifdef PORT
// Other units (TripManager, CtfManager, CGuiOverlayTripTimer, unk_800A35F8, DrawPassenger,
// DrawTraffic) use these through their GameCube names (extern "C" lbl_802A9xxx), so on the port
// the ones they use are global under those names; on the GameCube they share one .sbss.
float s_914C __asm__(PORT_SYM("lbl_802A914C"));
float s_9150 __asm__(PORT_SYM("lbl_802A9150"));
float s_9154 __asm__(PORT_SYM("lbl_802A9154"));
float s_9158 __asm__(PORT_SYM("lbl_802A9158"));
float s_915C __asm__(PORT_SYM("lbl_802A915C"));
float s_9160 __asm__(PORT_SYM("lbl_802A9160"));
float s_9164 __asm__(PORT_SYM("lbl_802A9164"));
float s_9168 __asm__(PORT_SYM("lbl_802A9168"));
tPlayerCar* s_car __asm__(PORT_SYM("lbl_802A916C"));
static bool s_9170;
static bool s_9171;
static float s_9174;
static float s_timeLimit;
float s_timeLeft __asm__(PORT_SYM("lbl_802A917C"));
float s_seatHeight __asm__(PORT_SYM("lbl_802A9180"));
tDrawable* s_shadow __asm__(PORT_SYM("lbl_802A9184"));
static float s_9188;
int s_918C __asm__(PORT_SYM("lbl_802A918C"));
static float s_9190;
static float s_9194;
float s_9198 __asm__(PORT_SYM("lbl_802A9198"));
static float s_919C;
static float s_91A0;
static float s_91A4;
bool s_timerEnabled __asm__(PORT_SYM("lbl_802A91A8"));
#else
static float s_914C;
static float s_9150;
static float s_9154;
static float s_9158;
static float s_915C;
static float s_9160;
static float s_9164;
static float s_9168;
static tPlayerCar* s_car;
static bool s_9170;
static bool s_9171;
static float s_9174;
static float s_timeLimit;
static float s_timeLeft;
static float s_seatHeight;
static tDrawable* s_shadow;
static float s_9188;
static int s_918C;
static float s_9190;
static float s_9194;
static float s_9198;
static float s_919C;
static float s_91A0;
static float s_91A4;
static bool s_timerEnabled;
#endif

static unsigned long long s_wave1 = fn_80146F38("wave1");
static unsigned long long s_wave2 = fn_80146F38("wave2");

// 0x80082D44
// NONMATCHING: frame 0x3A8 vs 0x368 (the target's inventory-lookup inlines have more temporaries), the inventory pointer of the VisAnim lookup is in r28 instead of r26, and the reload of this before fn_8008122C is scheduled one slot later; code otherwise identical
Passenger::Passenger(int character) {
    m_pickup = 0;
    m_destination = 0;
    m_character = character;
    m_unk13C = -3.0f;
    m_unk140 = false;
    m_unk141 = false;
    m_unk144 = 0;
    m_dialog = 0;
    m_dialogCallback = 0;
    m_dialogActive = false;
    m_unk151 = false;
    m_unk152 = false;
    m_unk154 = 0;
    m_unk168 = false;
    SetCharacter(character);
    CharacterDB* db = lbl_8026A5A4.GetCharacterDBPtr(m_character);
    char mesh[256];
    strcpy(mesh, db->GetMesh(1));
    const char* anim = db->GetAnimSeq(1);
    char name[256];
    strcpy(name, mesh);
    strtok(name, "_");
    fn_8008122C(this, mesh, name, "Passengers", anim);
    fn_80081920(this, new PassengerEventRecipient(this));
    vf80();
    fn_80083440();
    fn_8008345C(true);
    fn_800833A8();
    m_unk144 = 0;
    char visName[256];
    sprintf(visName, "%s_VisAnim", name);
    fn_80081944(this, p3dFind<tCompDrawVisibilityAnimationController>(visName));
    vf78(999999.0f);
    SetCellObject(new CellObject(this, 4));
    char physName[32];
    sprintf(physName, lbl_802A2AC0);
    PhObj* phys = FindPhysics(physName);
    if (m_physics == 0) {
        PhObj* object = phys->GetObject();
        m_physics = object;
        m_physics->AddRef();
        object->m_owner = this;
        fn_801285C4(object->m_unk3C, 6);
        object->SetMode(2);
        PhDynObjParam* param = new PhDynObjParam(1.0f);
        param->SetUnk(6.0f);
        object->SetDynParam(param);
    }
    fn_8008ACA4(this, "pedestrian,blood,ped");
}

// 0x80083188
// NONMATCHING: frame 0x158 vs 0x130 (same p3dFind inline-temporary gap as the constructor); code identical
void Passenger::InitStatics() {
    s_car = lbl_8026AA48.m_car;
    s_timerEnabled = true;
    s_914C = 1.0f;
    s_9150 = 10.0f;
    s_9154 = 20.0f;
    s_9158 = 5.0f;
    s_915C = -0.2f;
    s_9160 = 0.0f;
    s_9164 = 2.0f;
    s_9168 = 0.0f;
    s_9170 = false;
    s_9171 = false;
    s_9174 = 0.0f;
    s_timeLimit = 0.0f;
    s_timeLeft = 0.0f;
    s_seatHeight = 0.73f;
    char name[256];
    sprintf(name, __RTTI__18passenger_shadow01);
    s_shadow = p3dFind<tGeometry>(name);
    s_9188 = 3.5f;
    s_918C = 0;
    s_9190 = 0.3f;
    s_9194 = 2.0f;
    s_9198 = 6.0f;
    s_919C = 1.7f;
    s_91A0 = 0.0f;
    s_91A4 = 0.5f;
    s_timerEnabled = true;
}

// 0x800832C4
Passenger::~Passenger() {
    if (m_dialog) {
        if (m_dialogActive) {
            m_dialog->ClearCallback(m_dialogCallback);
            m_dialogActive = false;
        }
        if (m_dialogCallback) {
            delete m_dialogCallback;
            m_dialogCallback = 0;
        }
        m_dialog->Release();
        m_dialog = 0;
    }
    if (m_unk144) {
        fn_8015A4C0(m_unk144);
        m_unk144 = 0;
    }
}

// 0x800833A8
void Passenger::fn_800833A8() {
    CharacterDB* db = lbl_8026A5A4.GetCharacterDBPtr(m_character);
    if (db) {
        fn_8008EF54(&lbl_8026AD9C, db->GetMesh(3), &m_dialog);
        if (m_dialog) {
            m_dialogCallback = new PassengerDialogCallback(this);
        }
    }
}

// 0x80083440
void Passenger::fn_80083440() {
    m_unk154 = (tAIDrawData1E0*)GetDrawData()->m_unk1E0;
}

// 0x8008345C
void Passenger::fn_8008345C(bool enable) {
    m_unk154->m_unkEC = !enable;
}

// 0x80083474
void Passenger::vf80() {
    m_unk164 = GetDrawData()->m_unk224;
}

// 0x80083490
float Passenger::vf7C() {
    if (m_unk168) {
        return m_unkBC - s_seatHeight - lbl_801FCFA0[m_character];
    }
    return m_unkBC - s_seatHeight;
}

// 0x800834D8
void Passenger::Reset(TriggerLocator* pickup, Locator* destination) {
    m_unk94 = -1;
    Place(pickup, destination);
    fn_80080484(this);
    fn_80081794(this, "idle");
    vf64(0.1f);
}

// 0x80083538
void Passenger::Place(TriggerLocator* pickup, Locator* destination) {
    PickupLocator* locator = dynamic_cast<PickupLocator*>(pickup);
    if (locator) {
        locator->m_unk98 = this;
    }
    SetPickup(pickup);
    SetDestination(destination);
    rmt::Vector pos;
    int unused; // frame filler
    pickup->GetPosition(&pos);
    PlaceOnGround(pos);
}

// 0x800835F0
void Passenger::vf9C() {}

// 0x800835F4
void Passenger::vfA0() {}

// 0x800835F8
void Passenger::vfA4() {
    m_unk141 = false;
}

// 0x80083604
void Passenger::StartDialog() {
    if (m_dialog && m_dialogCallback) {
        m_dialog->SetCallback(m_dialogCallback);
        m_dialogActive = true;
    }
}

// 0x8008365C
void Passenger::StopDialog() {
    if (m_dialog && m_dialogCallback) {
        m_dialog->ClearCallback(m_dialogCallback);
        m_dialogActive = false;
    }
}

// 0x800836B4
void Passenger::Update(unsigned int ms) {
    for (int i = 0; i < lbl_80269DA4.fn_8001825C(); i++) {
        tPlayerInfo* info = &(&lbl_8026AA48)[i];
        if (!m_unkD8) {
            return;
        }
        bool visible = false;
        if (!m_unk152) {
            rmt::Vector pos;
            fn_800B29B4(info->m_car, &pos);
            pos.Sub(pos, *GetPosition());
            float dist = pos.Magnitude();
            if (dist < 100.0f) {
                visible = true;
            } else {
                tCamera* camera = fn_800A302C(info->m_view);
                float far = camera->GetFarPlane();
                camera->SetFarPlane(250.0f);
                visible = camera->WorldPointVisible(*GetPosition());
                camera->SetFarPlane(far);
            }
        }
        if (visible || m_unk168 || m_unk152) {
            fn_80081154(this);
            tAIMoveableObject::vf64(ms / 1000.0f);
            if (m_unk168) {
                fn_800857B0();
                fn_80085C34(m_unkB0);
                UpdateTimer(m_unkB0);
            }
            if (m_unk144 && m_unk141) {
                m_unk144->Advance(ms, false);
            }
            return;
        }
    }
}

// called by the DialogManager
// 0x80083910
void Passenger::OnDialogEvent(int event) {
    rmt::Vector unused; // frame filler
    if (lbl_80269D14.GetState() & 0x180) {
        return;
    }
    switch (event) {
    case 0x21:
        vf74("lookback");
        break;
    case 0x23:
        vf74("anger");
        break;
    case 0x25: {
        int result = *(int*)(lbl_8026A434 + 0x24);
        if (result == 3) {
            vf74("cheer");
        } else if (result == 2) {
            vf74("anger");
        }
        break;
    }
    case 0x26:
        vf74("fear");
        break;
    case 0x24:
        vf74("cheer");
        break;
    case 0x45:
    case 0x47:
        fn_80080514(this, 0x1C, this, 0, 0);
        break;
    case 0x4A:
        fn_80080514(this, 0x1E, this, 0, 0);
        break;
    case 0x49:
        fn_80080514(this, 0x1D, this, 0, 0);
        break;
    }
}

// 0x80083A98
// NONMATCHING: frame/stack slot layout and register allocation (r27-r30 swapped, state 12 bool temps); logic complete
bool Passenger::HandleMessage(unsigned int state, AIMessage* message, int unk) {
    if (state == 0) {
        unsigned int type = message->m_type;
        if (type == AI_ENTER) {
            unsigned int current = m_state;
            vf6C(current);
            fn_800804B8(this, 1, true);
            return true;
        }
        if (type == 5) {
            fn_800804B8(this, 1, true);
            return true;
        }
        if (type == 0x15) {
            if (m_unk168) {
                fn_800804B8(this, 10, true);
            }
            return true;
        }
        if (type == 9) {
            if (m_unk168) {
                fn_800804B8(this, 10, true);
            }
            return true;
        }
        if (type == 0x19) {
            return true;
        }
        if (type == 4) {
            if (!m_unk168) {
                fn_800804B8(this, 3, false);
            }
            return true;
        }
        if (type == 8) {
            fn_800804B8(this, 12, true);
            return true;
        }
        if (type == 0x11) {
            fn_800804B8(this, 11, true);
            return true;
        }
        if (type == 0x21) {
            s_9170 = false;
            m_unk168 = true;
            m_unk154->m_unkEC = false;
            fn_800804B8(this, 7, true);
            return true;
        }
        if (type == 10) {
            fn_800804B8(this, 1, true);
            return true;
        }
        if (type == 0x13) {
            vf74("fear");
            return true;
        }
        if (type == 0x14) {
            fn_80081860(this);
            return true;
        }
        if (type == 0x16) {
            if (s_car) {
                rmt::Vector up(0.0f, 1.0f, 0.0f);
                if (s_car->m_up.x * up.x + s_car->m_up.y * up.y + s_car->m_up.z * up.z > 0.965f) {
                    fn_800B3E44(s_car);
                }
            }
            return true;
        }
        if (type == 2) {
            fn_80081860(this);
            return true;
        }
        if (type == 0) {
            fn_800804B8(this, 15, true);
            return true;
        }
    } else if (state == 16) {
        unsigned int type = message->m_type;
        if (type == AI_ENTER) {
            unsigned int current = m_state;
            vf6C(current);
            m_physics->SetMode(12);
            lbl_8026A92C.Remove(m_cellObject);
            lbl_8026A92C.Add(m_cellObject, *GetPosition());
            rmt::Vector* p = GetPosition();
            rmt::Vector pos;
            pos.x = p->x;
            pos.y = p->y;
            pos.z = p->z;
            rmt::Vector vel;
            vel.x = m_physics->m_velocity.x;
            vel.y = m_physics->m_velocity.y;
            vel.z = m_physics->m_velocity.z;
            rmt::Matrix carTransform;
            s_car->m_drawable->GetTransform(&carTransform);
            rmt::Matrix inverse = carTransform;
            fn_801A2764(&inverse);
            pos.Transform(inverse);
            fn_801A1FE4(&inverse);
            vel.Transform(inverse);
            vel.y += vel.Magnitude() * 0.5f;
            pos.y += 5.0f;
            pos.Transform(carTransform);
            SetPosition(&pos);
            fn_801A1FE4(&carTransform);
            vel.Transform(carTransform);
            m_physics->m_velocity.x = vel.x;
            m_physics->m_velocity.y = vel.y;
            m_physics->m_velocity.z = vel.z;
            fn_801332B8(m_physics);
            return true;
        }
        if (type == AI_UPDATE) {
            fn_800804B8(this, 15, true);
            return true;
        }
        if (type == AI_EXIT) {
            return true;
        }
    } else if (state == 15) {
        unsigned int type = message->m_type;
        if (type == AI_ENTER) {
            unsigned int current = m_state;
            vf6C(current);
            fn_80081794(this, "hit");
            m_unk10C = false;
            return true;
        }
        if (type == AI_UPDATE) {
            rmt::Matrix transform = *GetTransform();
            float up = 0.0f * transform.m[2][0] + 1.0f * transform.m[2][1] + 0.0f * transform.m[2][2];
            bool upright = false;
            if (m_physics->m_velocity.y < 5.0f) {
                if (up >= 0.9f && up <= 1.1f) {
                    upright = true;
                }
            }
            if (upright) {
                vf74("dead");
            } else {
                vf74("hit");
            }
            tCamera* camera = lbl_8026AA48.m_view->m_camera;
            tSphere sphere;
            ((tPassengerDrawable*)m_drawable)->GetBoundingSphere(&sphere);
            rmt::Vector center;
            center.x = sphere.m_center.x;
            center.y = sphere.m_center.y;
            center.z = sphere.m_center.z;
            center.Transform(*fn_8008B434(this));
            float far = camera->GetFarPlane();
            camera->SetFarPlane(300.0f);
            Locator* pickup = GetPickup();
            rmt::Vector pickupPos;
            pickupPos.x = pickup->m_position.x;
            pickupPos.y = pickup->m_position.y;
            pickupPos.z = pickup->m_position.z;
            if (!camera->WorldSphereVisible(center, sphere.m_radius) &&
                !camera->WorldSphereVisible(pickupPos, sphere.m_radius)) {
                camera->SetFarPlane(far);
                m_physics->SetMode(2);
                fn_800804B8(this, 1, true);
            } else {
                camera->SetFarPlane(far);
            }
            if (m_physics->GetType() == 2) {
                rmt::Matrix identity;
                identity.Identity();
                PlaceOnGround(*GetPosition());
                SetTransform(&identity);
                vf74("idle");
            }
            return true;
        }
        if (type == 0) {
            return true;
        }
        if (type == AI_EXIT) {
            Locator* pickup = GetPickup();
            rmt::Vector pickupPos;
            pickupPos.x = pickup->m_position.x;
            pickupPos.y = pickup->m_position.y;
            pickupPos.z = pickup->m_position.z;
            PlaceOnGround(pickupPos);
            m_unkB5 = false;
            return true;
        }
    } else if (state == 1) {
        unsigned int type = message->m_type;
        if (type == AI_ENTER) {
            unsigned int current = m_state;
            vf6C(current);
            m_unk152 = false;
            fn_80085218();
            return true;
        }
        if (type == AI_UPDATE) {
            fn_80085218();
            return true;
        }
        if (type == 3) {
            fn_800804B8(this, 2, false);
            return true;
        }
        if (type == AI_EXIT) {
            m_unk152 = true;
            return true;
        }
    } else if (state == 2) {
        unsigned int type = message->m_type;
        if (type == AI_ENTER) {
            unsigned int current = m_state;
            vf6C(current);
            return true;
        }
        if (type == AI_UPDATE) {
            fn_80085218();
            return true;
        }
        if (type == 15) {
            if (m_unk151) {
                Passenger* passenger = this;
                lbl_80269D84.TriggerEvent(0x22, &passenger);
            }
            if (fn_80018A7C() & 1) {
                fn_800816D0(this, s_wave1);
            } else {
                fn_800816D0(this, s_wave2);
            }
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
            m_unk10C = false;
            m_unkF8 = 0.0f;
            return true;
        }
        if (type == AI_UPDATE) {
            fn_80080728(this, m_unkB0);
            return true;
        }
        if (type == 0x17) {
            m_unk10C = false;
            m_unkF8 = s_dodgeDistance;
            return true;
        }
        if (type == 0x18) {
            m_unk10C = false;
            m_unkF8 = 0.0f;
            return true;
        }
        if (type == 8) {
            m_unk140 = true;
            return true;
        }
        if (type == 0xD) {
            if (m_unk140) {
                fn_800804B8(this, 12, true);
            } else {
                fn_800805A8(this);
            }
            return true;
        }
        if (type == AI_EXIT) {
            return true;
        }
    } else if (state == 4) {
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
    } else if (state == 10) {
        unsigned int type = message->m_type;
        if (type == AI_ENTER) {
            unsigned int current = m_state;
            vf6C(current);
            fn_80086000();
            if (!(s_timeLeft <= s_9168) && lbl_80269DA4.m_unk4 != 4 &&
                fn_8009FB68(&lbl_8026AA48, &m_unk130)) {
                Passenger* passenger = this;
                lbl_80269D84.TriggerEvent(0x17, &passenger);
            }
            return true;
        }
        if (type == AI_UPDATE) {
            if (s_9170) {
                fn_80082610(&s_target, m_unkB0);
                rmt::Vector pos;
                pos.x = s_target.m_position.x;
                pos.y = s_target.m_position.y;
                pos.z = s_target.m_position.z;
                SetPosition(&pos);
            }
            return true;
        }
        if (type == 0x17) {
            fn_8006F370("bail");
            s_9170 = true;
            m_unk168 = false;
            fn_80086000();
            fn_80082500(&s_target, fn_8013D148(lbl_8026A304.m_world));
            fn_80082560(&s_target, GetPosition(), &m_unk130, s_91A4);
            return true;
        }
        if (type == 0x18) {
            s_9170 = false;
            SetPosition(&m_unk130);
            m_unkBC = m_unk164;
            return true;
        }
        if (type == AI_EXIT) {
            return true;
        }
    } else if (state == 11) {
        unsigned int type = message->m_type;
        if (type == AI_ENTER) {
            unsigned int current = m_state;
            vf6C(current);
            m_unk168 = false;
            if (!(lbl_80269D14.GetState() & 0x100)) {
                Passenger* passenger = this;
                lbl_80269D84.TriggerEvent(0x20, &passenger);
            }
            s_9170 = false;
            return true;
        }
        if (type == AI_UPDATE) {
            return true;
        }
        if (type == 0xE) {
            if (lbl_80269D14.GetState() & 0x100) {
                Passenger* passenger = this;
                lbl_80269D84.TriggerEvent(0x1D, &passenger);
            }
            fn_800804B8(this, 6, true);
            return true;
        }
        if (type == AI_EXIT) {
            return true;
        }
    } else if (state == 5) {
        unsigned int type = message->m_type;
        if (type == AI_ENTER) {
            unsigned int current = m_state;
            vf6C(current);
            return true;
        }
        if (type == AI_UPDATE) {
            fn_80085218();
            cScaledVolume* volume = (cScaledVolume*)lbl_8026AA48.m_view->m_camera;
            tSphere sphere;
            ((tPassengerDrawable*)m_drawable)->GetBoundingSphere(&sphere);
            sphere.m_center.Transform(*fn_8008B434(this));
            if (!fn_8005B904(volume, (const float*)&sphere, 300.0f)) {
                Passenger* passenger = this;
                lbl_80269D84.TriggerEvent(0x1E, &passenger);
                fn_800804B8(this, 1, true);
            }
            return true;
        }
        if (type == 5) {
            return true;
        }
        if (type == AI_EXIT) {
            return true;
        }
    } else if (state == 6) {
        unsigned int type = message->m_type;
        if (type == AI_ENTER) {
            unsigned int current = m_state;
            vf6C(current);
            return true;
        }
        if (type == AI_UPDATE) {
            fn_80085218();
            return true;
        }
        if (type == 15) {
            fn_800804B8(this, 5, true);
            return true;
        }
        if (type == 5) {
            return true;
        }
        if (type == AI_EXIT) {
            return true;
        }
    } else if (state == 12) {
        unsigned int type = message->m_type;
        if (type == AI_ENTER) {
            unsigned int current = m_state;
            vf6C(current);
            if (m_physics) {
                m_physics->SetMode(2);
            }
            s_car = lbl_8026AA48.m_car;
            rmt::Vector door;
            int side = fn_80085974(&door);
            rmt::Vector seat;
            bool seatOk = fn_80085ABC(&seat);
            if (side == 0 && (IsInfirm() || IsFarFromPickup())) {
                SetPosition(&seat);
            }
            rmt::Vector door2;
            fn_80085974(&door2);
            bool doorBlocked = fn_8009FB68(&lbl_8026AA48, &door2);
            rmt::Vector* p = GetPosition();
            rmt::Vector here;
            here.x = p->x;
            here.y = p->y;
            here.z = p->z;
            bool blocked = doorBlocked | fn_8009FB68(&lbl_8026AA48, &here);
            if (blocked || IsInfirm() || IsFarFromPickup()) {
                if (seatOk && !blocked && (!m_unk140 || side != 0)) {
                    bool bailed = false;
                    if (side == 0) {
                        if (seatOk) {
                            SetPosition(&seat);
                        } else {
                            SetPosition(&door2);
                            bailed = true;
                            Passenger* passenger = this;
                            lbl_80269D84.TriggerEvent(0x17, &passenger);
                        }
                    }
                    if (!bailed) {
                        Passenger* passenger = this;
                        lbl_80269D84.TriggerEvent(0x16, &passenger);
                    }
                } else {
                    SetPosition(&door2);
                    Passenger* passenger = this;
                    lbl_80269D84.TriggerEvent(0x17, &passenger);
                }
            }
            m_unk140 = false;
            return true;
        }
        if (type == AI_UPDATE) {
            rmt::Vector door;
            fn_80085974(&door);
            fn_800809D8(this, &door);
            fn_80085BB0(m_unkB0);
            fn_80080728(this, m_unkB0);
            return true;
        }
        if (type == 1) {
            m_unkF8 = 0.0f;
            fn_800804B8(this, 13, true);
            return true;
        }
        if (type == AI_EXIT) {
            return true;
        }
    } else if (state == 13) {
        unsigned int type = message->m_type;
        if (type == AI_ENTER) {
            unsigned int current = m_state;
            vf6C(current);
            if (IsInfirm()) {
                Passenger* passenger = this;
                lbl_80269D84.TriggerEvent(0x17, &passenger);
            }
            s_car = lbl_8026AA48.m_car;
            rmt::Vector* p = GetPosition();
            rmt::Vector d;
            d.x = p->x;
            d.y = p->y;
            d.z = p->z;
            fn_800B2A08(s_car, &m_unk124);
            d.Sub(d, m_unk124);
            s_91A0 = -d.y - 0.274f;
            rmt::Matrix transform;
            transform.Identity();
            fn_801A2514(&transform, &d);
            m_unkEC = 0.0f;
            SetTransform(&transform);
            fn_800804B8(this, 14, true);
            return true;
        }
        if (type == AI_EXIT) {
            return true;
        }
    } else if (state == 14) {
        unsigned int type = message->m_type;
        if (type == AI_ENTER) {
            unsigned int current = m_state;
            vf6C(current);
            return true;
        }
        if (type == AI_UPDATE) {
            if (s_9170) {
                if (s_91A4 <= -0.5f) {
                    fn_80080514(this, 0x12, this, 0, 0);
                } else {
                    fn_80082610(&s_target, m_unkB0);
                    rmt::Vector pos;
                    pos.x = s_target.m_position.x;
                    pos.y = s_target.m_position.y;
                    pos.z = s_target.m_position.z;
                    SetPosition(&pos);
                    s_91A4 -= m_unkB0;
                }
            }
            return true;
        }
        if (type == 0x12) {
            s_9170 = false;
            m_unk168 = true;
            m_unk154->m_unkEC = false;
            Passenger* passenger = this;
            lbl_80269D84.TriggerEvent(0x19, &passenger);
            fn_800804B8(this, 7, true);
            return true;
        }
        if (type == 0x17) {
            if (!IsInfirm()) {
                fn_8006F370("bail");
            }
            m_unk154->m_unkEC = false;
            s_9170 = true;
            fn_80082500(&s_target, fn_8013D148(lbl_8026A304.m_world));
            m_unk124.y -= 0.4f;
            fn_80082560(&s_target, GetPosition(), &m_unk124, s_91A4);
            return true;
        }
        if (type == 0x18) {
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
            m_unk168 = true;
            return true;
        }
        if (type == AI_UPDATE) {
            return true;
        }
        if (type == 0x1A) {
            fn_800804B8(this, 9, false);
            return true;
        }
        if (type == AI_EXIT) {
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
            float limit = fn_80103310(75.0f);
            if (m_unk16C < limit) {
                if (m_unk16C < 0.0f) {
                    vf74("lookback");
                } else if (m_unk170) {
                    vf74("pointleft");
                } else {
                    vf74("pointright");
                }
            } else {
                vf74("sit");
            }
            return true;
        }
        if (type == 0x1B) {
            fn_800805A8(this);
            return true;
        }
        if (type == AI_EXIT) {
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
        if (type == 0x1D) {
            fn_800805A8(this);
            return true;
        }
        if (type == 0x1E) {
            fn_800805A8(this);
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

// 0x80085218
// NONMATCHING: the target keeps the predicted car position, the difference and the dodge target vectors in memory (frame 0x140); here they live in registers. Logic and calls are the same
void Passenger::fn_80085218() {
    tPlayerCar* nearest = 0;
    bool isTarget = false;
    float best = 0.0f;
    for (int i = 0; i < lbl_80269DA4.fn_8001825C(); i++) {
        tPlayerInfo* info = &(&lbl_8026AA48)[i];
        tPlayerCar* car = info->m_car;
        if (fn_8009A200(lbl_8026A434) == info) {
            isTarget = true;
        }
        if (car) {
            float score = 1.0f / fn_80081488(this, car);
            if (best < score) {
                best = score;
                nearest = car;
            }
        }
    }
    float dist = 1.0f / best;
    rmt::Vector carPos = *nearest->m_drawable->GetPosition();
    rmt::Vector ahead;
    rmt::Vector& velocity = nearest->m_drawable->m_velocity;
    ahead.x = velocity.x;
    ahead.y = velocity.y;
    ahead.z = velocity.z;
    float time = dist / ahead.Magnitude();
    ahead.x *= time;
    ahead.y *= time;
    ahead.z *= time;
    ahead.x += carPos.x;
    ahead.y += carPos.y;
    ahead.z += carPos.z;
    rmt::Vector d;
    d.x = ahead.x;
    d.y = ahead.y;
    d.z = ahead.z;
    d.Sub(d, *GetPosition());
    float len = d.Magnitude();
    if (time < s_9190 && len < 3.0f) {
        rmt::Vector side = *(rmt::Vector*)fn_8008B434(this);
        rmt::Vector* pos = GetPosition();
        if ((pos->x - carPos.x) * side.x + (pos->y - carPos.y) * side.y + (pos->z - carPos.z) * side.z < 0.0f) {
            side.x *= -1.0f;
            side.y *= -1.0f;
            side.z *= -1.0f;
        }
        rmt::Vector target;
        target.x = side.x;
        target.y = side.y;
        target.z = side.z;
        float scale = s_dodgeDistance * s_dodgeScale;
        target.x *= scale;
        target.y *= scale;
        target.z *= scale;
        rmt::Vector* here = GetPosition();
        target.x += here->x;
        target.y += here->y;
        target.z += here->z;
        if (fn_8009FB68(&lbl_8026AA48, &target)) {
            side.x *= -1.0f;
            side.z *= -1.0f;
        }
        float r = 0.0f;
        float theta = 0.0f;
        rmt::CartesianToPolar(side.z, side.x, &r, &theta);
        m_unkDC = m_unkE0 = theta;
        m_unkEC = 1.0f;
        fn_80080514(this, 4, this, 0, 0);
    } else if (dist < 300.0f) {
        rmt::Vector* pos = GetPosition();
        float r = 0.0f;
        float theta = 0.0f;
        rmt::CartesianToPolar(pos->z - carPos.z, pos->x - carPos.x, &r, &theta);
        m_unkDC = m_unkE0 = theta;
        m_unkEC = 1.0f;
        if (!isTarget && !(lbl_80269D14.GetState() & 0x10)) {
            fn_80080514(this, 3, this, 0, 0);
        } else {
            fn_80080514(this, 5, this, 0, 0);
        }
    } else {
        fn_80080514(this, 5, this, 0, 0);
    }
    if (dist < 25.0f) {
        m_unk151 = true;
    } else {
        m_unk151 = false;
    }
}

// 0x800856A0
void Passenger::vf6C(unsigned int state) {
    m_unkBC = m_unk164;
    m_unk154->m_unkEC = false;
    switch (state) {
    case 1:
        fn_80081794(this, "idle");
        break;
    case 7:
        fn_80081794(this, "sit");
        break;
    case 2:
    case 6:
        fn_800816D0(this, s_wave1);
        break;
    case 3:
        fn_80081794(this, "dive");
        break;
    case 10:
        fn_80081794(this, "jumpoutofcar");
        break;
    case 5:
        fn_80081794(this, "idle");
        break;
    case 12:
        fn_80081794(this, "run");
        break;
    case 14: {
        rmt::Vector door;
        if (fn_80085974(&door) == 0) {
            fn_80081794(this, "jumpintocar");
        } else {
            fn_80081794(this, "rollintocar");
        }
        break;
    }
    }
}

// 0x800857B0
// NONMATCHING: frame 0xD8 vs 0xF8 (the three matrices sit 0x24 higher in the target); code identical
void Passenger::fn_800857B0() {
    rmt::Matrix carTransform = *s_car->m_drawable->GetTransform();
    rmt::Matrix transform;
    transform.Identity();
    fn_801A2094(&transform, 3.1415927f);
    rmt::Matrix result;
    fn_801A3D30(&result, &transform, &carTransform);
    transform = result;
    fn_800B2A08(s_car, &m_unk124);
    SetTransform(&transform);
    SetPosition(&m_unk124);
    PhObj* phys = m_physics;
    rmt::Vector& velocity = s_car->m_drawable->m_velocity;
    phys->m_velocity.x = velocity.x;
    phys->m_velocity.y = velocity.y;
    phys->m_velocity.z = velocity.z;
}

// 0x80085974
// NONMATCHING: the copy of the door position into the difference vector is a word copy here (lwz/stw) instead of a float copy, and the frame is 0x58 vs 0x60
unsigned int Passenger::fn_80085974(rmt::Vector* out) {
    unsigned int best = 0;
    float bestScore = 0.0f;
    for (unsigned int i = 0; i < 2; i++) {
        rmt::Vector door;
        if (i == 0) {
            fn_800B2A80(s_car, &door);
        } else {
            fn_800B2AF8(s_car, &door);
        }
        rmt::Vector d;
        d = door;
        d.Sub(d, *GetPosition());
        float score = 1.0f / d.Magnitude();
        if (score > bestScore) {
            bestScore = score;
            best = i;
            *out = door;
        }
    }
    return best;
}

// 0x80085ABC
// NONMATCHING: frame 0x68 vs 0x88 (the target has 0x20 more of scalarised temporaries); code identical
bool Passenger::fn_80085ABC(rmt::Vector* out) {
    rmt::Vector& seat = s_car->m_model->m_seat;
    out->x = seat.x;
    out->y = seat.y;
    out->z = seat.z;
    out->x += s_9188;
    rmt::Matrix transform;
    s_car->m_drawable->GetTransform(&transform);
    out->Transform(transform);
    float height = 0.0f;
    rmt::Vector normal;
    bool hit = lbl_8026A92C.GetHeight(this, &height, &normal, 0, out->x, out->z);
    if (hit) {
        out->y = height;
    }
    bool result = false;
    if (hit && !fn_8009FB68(&lbl_8026AA48, out)) {
        result = true;
    }
    return result;
}

// 0x80085BB0
// NONMATCHING: the r/theta out-parameters sit at 0x38/0x34 instead of 0x28/0x2C and the two subtractions are scheduled differently
void Passenger::fn_80085BB0(float dt) {
    rmt::Vector d = *GetPosition() - m_unk100;
    m_unkF8 = s_9198;
    float r = 0.0f;
    float theta = 0.0f;
    rmt::CartesianToPolar(d.z, d.x, &r, &theta);
    m_unkDC = m_unkE0 = theta;
    m_unkEC = 1.0f;
}

inline CNavArrow* GetArrow(int player) {
    if (player < 2) {
        return lbl_8026A9CC.m_arrows[player];
    }
    return 0;
}

// 0x80085C34
// NONMATCHING: frame 0x80 vs 0x98 (0x18 of scalarised temporaries) and the vector back() address is formed as end()-1 instead of data+(n-1)*8
void Passenger::fn_80085C34(float dt) {
    rmt::Vector accel;
    GetArrow(s_car->m_player)->GetDirection(&accel);
    fn_801A3EA0(&accel);
    rmt::Matrix m = *s_car->m_drawable->GetTransform();
    m_unk16C = accel.x * m.m[2][0] + accel.y * m.m[2][1] + accel.z * m.m[2][2];
    m_unk170 = accel.x * m.m[0][0] + accel.y * m.m[0][1] + accel.z * m.m[0][2] < 0.0f;
    if (s_9171) {
        if (s_9174 > s_9158) {
            Passenger* passenger = this;
            lbl_80269D84.TriggerEvent(0x21, &passenger);
            s_9174 = 0.0f;
        }
        s_9174 += dt;
    }
    if (m_unk16C < s_915C) {
        if (!s_9171) {
            s_9171 = true;
            s_9174 = 0.0f;
        }
    } else {
        if (GetCurrentAnim() == fn_80146F38("lookback")) {
            fn_80081860(this);
        }
        s_9171 = false;
    }
}

// 0x80085E90
void Passenger::SetTimeLimit(unsigned int ms) {
    s_timeLimit = ms / 1000.0f;
    s_timeLeft = s_timeLimit;
}

// 0x80085EC8
void Passenger::UpdateTimer(float dt) {
    if (s_timerEnabled && s_timeLeft >= 0.0f) {
        float old = s_timeLeft;
        s_timeLeft = old - dt;
        if (old > s_9160 && s_timeLeft <= s_9160) {
            Passenger* passenger = this;
            lbl_80269D84.TriggerEvent(0x1F, &passenger);
        }
        if (s_timeLeft <= s_9168) {
            fn_80080514(this, 0x15, this, 0, 0);
        }
    }
}

// 0x80085F78
void Passenger::AddTime(float seconds) {
    s_timeLeft += seconds;
}

// 0x80085F88
int Passenger::GetRating() {
    if (fn_8009A4EC(lbl_8026A434)) {
        return 0;
    }
    float percent = 100.0f * (s_timeLeft / s_timeLimit);
    if (percent > s_9154) {
        return 0;
    }
    if (percent > s_9150) {
        return 1;
    }
    return 2;
}

// 0x80086000
// NONMATCHING: frame 0x70 vs 0x60 (one more 0x10 temporary in the target); code identical
bool Passenger::fn_80086000() {
    rmt::Matrix transform = *s_car->m_drawable->GetTransform();
    m_unk130.x = 0.0f;
    m_unk130.y = 0.0f;
    m_unk130.z = 0.0f;
    m_unk130.x += 2.702491f;
    m_unk130.Transform(transform);
    fn_800B2A08(s_car, &m_unk124);
    m_unk130.x += m_unk124.x;
    m_unk130.y += m_unk124.y;
    m_unk130.z += m_unk124.z;
    rmt::Vector normal;
    lbl_8026A92C.GetHeight(this, &m_unk130.y, &normal, 0, m_unk130.x, m_unk130.z);
    return true;
}

// 0x80086150
float Passenger::fn_80086150() {
    return GetDrawData()->m_unk1074;
}

// 0x80086168
void PassengerEventRecipient::HandleEvent(tEvent* event, void* userData) {
    unsigned long long uid = event->GetUID();
    if (uid == fn_80146F38("dive_roll_end")) {
        fn_80080514((Passenger*)m_owner, 0xD, (Passenger*)m_owner, 0, 0);
    } else if (uid == fn_80146F38("say_goodbye")) {
        fn_80080514((Passenger*)m_owner, 0xE, (Passenger*)m_owner, 0, 0);
    } else if (uid == fn_80146F38("say_hello")) {
        fn_80080514((Passenger*)m_owner, 0x10, (Passenger*)m_owner, 0, 0);
    } else if (uid == fn_80146F38("wave_1hand_end")) {
        fn_80080514((Passenger*)m_owner, 0xF, (Passenger*)m_owner, 0, 0);
    } else if (uid == fn_80146F38("jump_out_of_car_move")) {
        fn_80080514((Passenger*)m_owner, 0x11, (Passenger*)m_owner, 0, 0);
    } else if (uid == fn_80146F38("jump_into_car_end")) {
        fn_80080514((Passenger*)m_owner, 0x12, (Passenger*)m_owner, 0, 0);
    } else if (uid == fn_80146F38("roll_into_car_end")) {
        fn_80080514((Passenger*)m_owner, 0x12, (Passenger*)m_owner, 0, 0);
    } else if (uid == fn_80146F38("run_start")) {
        if (((tGenericEvent*)event)->GetType() == 4) {
            s_9198 = -*(float*)((tGenericEvent*)event)->GetData();
        }
    } else if (uid == fn_80146F38("compress")) {
        fn_80080514((Passenger*)m_owner, 0x16, (Passenger*)m_owner, 0, 0);
    } else if (uid == fn_80146F38("ai_control")) {
        s_91A4 = *(float*)((tGenericEvent*)event)->GetData();
        s_91A4 /= 30.0f;
        fn_80080514((Passenger*)m_owner, 0x17, (Passenger*)m_owner, 0, 0);
    } else if (uid == fn_80146F38("anim_control")) {
        fn_80080514((Passenger*)m_owner, 0x18, (Passenger*)m_owner, 0, 0);
    } else if (uid == fn_80146F38("anim_end")) {
        fn_80080514((Passenger*)m_owner, 2, (Passenger*)m_owner, 0, 0);
    }
}

// 0x80086450
void PassengerDialogCallback::vf0C(int event) {}

// 0x80086454
void PassengerDialogCallback::vf10(int event) {
    m_passenger->m_dialog->ClearCallback(m_passenger->m_dialogCallback);
    m_passenger->m_dialogActive = false;
}

// 0x800864A4
void Passenger::PlaceOnGround(const rmt::Vector& pos) {
    rmt::Vector p;
    rmt::Vector normal;
    p.x = pos.x;
    p.y = pos.y;
    p.z = pos.z;
    if (!lbl_8026A92C.GetHeight(this, &p.y, &normal, 0, p.x, p.z)) {
        p.x = pos.x;
        p.y = pos.y;
        p.z = pos.z;
    }
    SetPosition(&p);
}

// 0x8008654C
bool Passenger::IsInfirm() {
    return lbl_8026A5A4.GetCharacterDBPtr(m_character)->m_infirm;
}

// 0x8008657C
// NONMATCHING: frame 0x70 vs 0x50 (the target's vector difference uses more temporaries); code identical
bool Passenger::IsFarFromPickup() {
    rmt::Vector target = GetPickup()->m_position;
    rmt::Vector diff;
    diff.Sub(target, *GetPosition());
    if (diff.Magnitude() > 25.0f) {
        return true;
    }
    return false;
}

// 0x80086638
void Passenger::vf70() {
    if (m_state != 10) {
        tAIMoveableObject::vf70();
    }
}

// 0x80086664
void Passenger::vf74(const char* anim) {
    if (m_state != 10) {
        tAIMoveableObject::vf74(anim);
    }
}

// 0x80086690
// NONMATCHING: frame 0x50 vs 0x48 and the fabs temporaries sit 0xC higher; code identical
void Passenger::OnCollision(tCollision* collision, const rmt::Vector* pos, float impulse) {
    if (rmt::Abs(impulse) < 0.00001f) {
        return;
    }
    if (!m_unkB5 && collision->m_owner->m_unk114 < 2) {
        Passenger* passenger = this;
        lbl_80269D84.TriggerEvent(0x27, &passenger);
    }
    tAIMoveableObject::OnCollision(collision, pos, impulse);
}

// 0x80086744
PassengerEventRecipient::~PassengerEventRecipient() {}

// 0x80086834
// NONMATCHING: frame 0x60 vs 0x10 (the target's MakeUID static initialisers use stack temporaries); code identical

// @rename 0x800830B0 __dt__18animEventRecipientFv
// @rename 0x80083124 __dt__15tEventRecipientFv
// @rename 0x800867C8 __dt__13PhDynObjParamFv
// @rename 0x800868E4 @8@vf0C__14iPhDynObjParamFv
// @rename 0x800868EC @8@__dt__13PhDynObjParamFv
// @rename 0x800868F4 PhFind<5PhObj>__FiP10tInventoryUx
// @rename 0x80086914 SetCharacter__9PassengerFi
// @rename 0x8008691C SetDestination__9PassengerFP7Locator
// @rename 0x80086924 SetPickup__9PassengerFP7Locator
// @rename 0x8008692C vf08__23PassengerDialogCallbackFv
// @rename 0x80086930 GetCharacter__9PassengerFv
// @rename 0x80086938 Cast__59tSafeEntityCaster<38tCompDrawVisibilityAnimationController>FP7tEntity
// @rename 0x801A1F58 Identity__Q23rmt6MatrixFv
