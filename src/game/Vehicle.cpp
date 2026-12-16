// The Vehicle TU: .text 0x800B0D1C-0x800B4F3C, .data 0x802162C8-0x80216490.
// UNIT-NOTE: real TU = game/Vehicle_2.cpp + game/Vehicle_3.cpp (0x800B4F14-0x800B4F3C, the weak
// tail: PhFind<PhObj> and Vehicle::GetUpdateMask), which #includes this file. __sinit is
// 0x800B4EC0. The car-handling members before it (0x800AE3EC-0x800B0D1C) are a separate TU
// (src/game/unk_800AE3EC.cpp).
#include "game/DBLoader.h"
#include "game/GameLoopInfo.h"
#include "game/Locator.h"
#include "game/UnkCarEngine.h"
#include "game/TireSFX.h"
#include "game/SkidMark.h"
#include "game/DialogManager.h"
#include "game/Vehicle.h"

extern "C" int sprintf(char* buf, const char* fmt, ...);
extern "C" int strcmp(const char* a, const char* b);
extern "C" float sqrtf(float x);

// TODO(header): radmath helpers
// fn_801A1F58 (Identity) is declared by TireSFX.h
extern "C" void fn_801A22A4(rmt::Matrix* m, float x, float y, float z);       // FillRotateXYZ
inline void FillRotateXYZ(rmt::Matrix* m, float x, float y, float z) {
    fn_801A22A4(m, x, y, z);
}
extern "C" void fn_801A2664(rmt::Matrix* m, const rmt::Vector* heading, const rmt::Vector* up);
// @rename 0x801A3BC4 Transform__Q23rmt6VectorFRCQ23rmt6Matrix
extern "C" void fn_801A2094(rmt::Matrix* m, float angle);                    // FillRotateY
// @rename 0x801A3C6C ExtractEulerYZX__Q23rmt6VectorFRCQ23rmt6Matrix
extern "C" void fn_801A3EA0(rmt::Vector* v);                                  // Normalize
inline float Dot(const rmt::Vector& a, const rmt::Vector& b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}
inline void Add(rmt::Vector& a, const rmt::Vector& b) {
    a.x += b.x;
    a.y += b.y;
    a.z += b.z;
}
inline void Scale(rmt::Vector& a, float s) {
    a.x *= s;
    a.y *= s;
    a.z *= s;
}
inline void Normalize(rmt::Vector& a) {
    float m = a.x * a.x + a.y * a.y + a.z * a.z;
    if (m > 0.0000001f) {
        Scale(a, 1.0f / sqrtf(m));
    } else {
        a.x = a.y = a.z = 0.0f;
    }
}
inline float Abs(float x) {
    int i = *(int*)&x & 0x7FFFFFFF;
    return *(float*)&i;
}
// end TODO(header)

// TODO(header): pure3d inventory lookups
extern "C" unsigned long long fn_80146F38(const char* name); // tName::MakeUID
class tSafeEntityCasterBase {
public:
    tSafeEntityCasterBase();
    virtual void* Cast(tEntity* entity) = 0;
};
template <class T>
class tSafeEntityCaster : public tSafeEntityCasterBase {
public:
    virtual void* Cast(tEntity* entity) { return dynamic_cast<T*>(entity); }
};
class tInventory {
public:
    virtual void vf08();
#ifdef PORT
    virtual void port_dtor_slot_vf08(); // GCC's second destructor slot
#endif
    virtual void* Find(tSafeEntityCasterBase* caster, unsigned long long uid); // +0xC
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
struct tInventoryHolder {
    tInventory* m_inventory; // 0x0
};
struct tContext {
    tInventoryHolder* m_unk0; // 0x0
};
extern "C" tContext* fn_801402F0(); // p3d context
template <class T>
inline T* p3dFind(const char* name) {
    return fn_801402F0()->m_unk0->m_inventory->Find<T>(name);
}
class tSkeleton : public tEntity {};
// end TODO(header)

// TODO(header): physics objects (PhObj family)
class PhObj : public tEntity {
public:
#ifdef PORT
    virtual ~PhObj(); // (PhBasicObj.cpp's; an implicit inline copy clashes with it under GCC)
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
    virtual void SetBasicParam(iPhBasicObjParam* param);                // 0x58
    virtual void vf5C();
    virtual void vf60();
    virtual void vf64();
    virtual void vf68();
    virtual void Attach(PhObj* obj);                                    // 0x6C
    virtual void vf70();
    virtual void vf74();
    virtual void vf78();
    virtual void Update(float dt);                                      // 0x7C
    virtual void vf80();
    virtual void vf84();
    virtual void vf88();
    virtual void UpdateMass();                                          // 0x8C
    virtual void SetDynParam(iPhDynObjParam* param);                    // 0x90
    virtual void vf94();
    virtual void vf98();
    virtual void vf9C();
    virtual void GetCM(rmt::Vector* out);                               // 0xA0
    virtual void vfA4();
    virtual void AddForceAt(const rmt::Vector* force, const rmt::Vector* point); // 0xA8
    virtual void AddTorque(const rmt::Vector* torque);                  // 0xAC

    void AddRef() { m_refCount++; }
    float ToUnits(float v) {
        float r = v / m_unkAC;
        return r;
    }
    void SetVelocity(float x, float y, float z) {
        m_velocity.x = x;
        m_velocity.y = y;
        m_velocity.z = z;
    }

    void* m_owner;             // 0x10
    unsigned char m_pad14[0x28];
    void* m_unk3C;             // 0x3C
    unsigned char m_pad40[0x6C];
    float m_unkAC;             // 0xAC
    rmt::Vector m_velocity;    // 0xB0
    unsigned char m_padBC[0x44];
    rmt::Vector m_angularVelocity; // 0x100
};
extern "C" PhObj* fn_80131530(int type, tInventory* inventory, unsigned long long uid);
template <class T>
T* PhFind(int type, tInventory* inventory, unsigned long long uid) {
    return (T*)fn_80131530(type, inventory, uid);
}
extern "C" void fn_8015A4C0(tRefCounted* obj);                          // tRefCounted::Release
extern "C" void fn_801285C4(void* obj, int mode);
extern "C" void fn_801332B8(PhObj* obj);
extern "C" void fn_80134F68(PhObj* obj, rmt::Vector* cm);               // SetCM
extern "C" void fn_80135BB4(PhObj* obj, float x, float y, float z);     // SetAngularVelocity
// a ground plane (size 0x58)
class PhPlane {
public:
    PhPlane(const rmt::Vector& point, const rmt::Vector& normal);       // 0x8012A934
    unsigned char m_pad0[0x58];
};
struct PhPlaneData {
    unsigned char m_pad0[0x4];
    rmt::Vector m_point;  // 0x4
    unsigned char m_pad10[0x30];
    rmt::Vector m_normal; // 0x40
};
// the body that holds the wheels and the chassis (size 0x58)
class PhJoint {
public:
    PhJoint();                                                          // 0x80132E98
    unsigned char m_pad0[0x58];
};
// the physics world (tWorldPhysics lbl_8026A304, +0xF8)
struct PhContactInfo {
    unsigned char m_pad0[0x3C];
    int m_unk3C; // 0x3C
};
struct PhContact {
    PhContactInfo* m_info; // 0x0
    unsigned char m_pad4[0x4];
    rmt::Vector m_offset;  // 0x8
    float m_depth;         // 0x14
};
struct PhContactList {
    unsigned char m_pad0[0xC];
    int m_count;              // 0xC
    unsigned char m_pad10[0x4];
    PhContact** m_contacts;   // 0x14
};
struct PhCollisionQuery {
    unsigned char m_pad0[0x8];
    PhContactList* m_contacts; // 0x8
    unsigned char m_padC[0x8];
    float m_unk14;             // 0x14
};
extern "C" PhCollisionQuery* fn_8013C6B0();
extern "C" void fn_801282C4(PhContactList* list, PhObj* obj);           // clear
extern "C" void fn_8012312C(PhCollisionQuery* query, void* shape, PhObj* other);
extern "C" rmt::Vector fn_80122810(PhContact* contact);                // normal
extern "C" rmt::Vector fn_801228D0(PhContact* contact);                // point
class PhWorld {
public:
    virtual void vf08();
#ifdef PORT
    virtual void port_dtor_slot_vf08(); // GCC's second destructor slot
#endif
    virtual void Add(PhObj* obj, int flags);                            // 0xC
    unsigned char m_pad4[0x3C];
    PhContactList* m_contacts; // 0x40
};
extern "C" void fn_8013CD4C(PhWorld* world, PhObj* joint, PhObj* body); // connect
extern "C" void fn_8013CE24(PhWorld* world, PhObj* joint, PhObj* body); // disconnect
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
class AccessCounter {
public:
    virtual ~AccessCounter();
    void AddRef() { m_count++; }
    int m_count; // 0x4
};
extern "C" void fn_8013E7F8(AccessCounter* counter); // AccessCounter::Release
class PhUnits {
public:
    virtual ~PhUnits();
    virtual void vf0C();
#ifndef PORT // the real PhUnits has one virtual after the dtor (game/PhUnits.h)
    virtual void vf10();
#endif
};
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
};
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
class PhBasicObjParam : public iPhBasicObjParam {};
extern "C" float lbl_802A2D74; // 2.0, PhizSim's .sdata
// end TODO(header)

// TODO(header): VehicleWheel (the Wheel TU, 0x800B4F3C; size 0x1B0)
struct WheelContact {
    rmt::Vector m_normal;  // 0x0
    unsigned char m_padC[0x1C];
    float m_height;        // 0x28
    unsigned char m_pad2C[0x4];
    int m_type;            // 0x30
};
class VehicleWheel {
public:
    VehicleWheel(Vehicle* vehicle, int index, const char* name, rmt::Vector* offset); // 0x800B4F3C
    virtual ~VehicleWheel();
    void SetSuspension(float k, float c, float limit);           // 0x800B51E0
    void SetOffset(rmt::Vector* offset);                         // 0x800B532C
    void Reset();                                                // 0x800B537C
    void Update();                                               // 0x800B5458
#ifdef PORT
    // Wheel::AddContact's real parameter order (the GameCube passes the floats in f1..f3 wherever
    // they are declared).
    void Collide(const rmt::Vector* offset, float depth, float k, float c, const rmt::Vector* a,
                 const rmt::Vector* b, int type);                // 0x800B54AC
#else
    void Collide(const rmt::Vector* offset, const rmt::Vector* a, const rmt::Vector* b, int type,
                 float depth, float k, float c);                 // 0x800B54AC
#endif

    bool m_unk4;              // 0x4
    unsigned char m_pad5[0xB];
    PhObj* m_physics;         // 0x10
    unsigned char m_pad14[0x14];
    rmt::Vector m_position;   // 0x28
    unsigned char m_pad34[0x50];
    float m_radius;           // 0x84
    unsigned char m_pad88[0x10];
    WheelContact m_contacts[5]; // 0x98
    int m_numContacts;        // 0x19C
    unsigned char m_pad1A0[0x10];
};
// end TODO(header)

// TODO(header): VehicleSound (the DriverDialogCallback TU, ctor 0x800AA5AC; size 0x510)
class VehicleSound {
public:
    VehicleSound(Vehicle* vehicle, const char* name); // 0x800AA5AC
    virtual ~VehicleSound();
    void Reset();                                     // 0x800AA968
    void fn_800ACBC0();
#ifdef PORT
    void fn_800ACBD8(unsigned int flags, float dt); // VehicleAIRenderData::Update
#else
    void fn_800ACBD8();
#endif

    unsigned char m_pad4[0x40];
    bool m_unk44;              // 0x44
    unsigned char m_pad45[0x3F];
    rmt::Matrix m_transform;   // 0x84
    unsigned char m_padC4[0x210];
    bool m_unk2D4[4];          // 0x2D4
    float m_unk2D8;            // 0x2D8
    unsigned char m_pad2DC[0x144];
    bool m_unk420;             // 0x420
    unsigned char m_pad421[0xF];
    rmt::Vector m_doorPosition;  // 0x430
    rmt::Vector m_seatPosition2; // 0x43C
    rmt::Vector m_seatPosition1; // 0x448
    unsigned char m_pad454[0x20];
    bool m_airborne;           // 0x474
    unsigned char m_pad475[0x93];
    bool m_horn;               // 0x508
    unsigned char m_pad509[0x7];
};
// end TODO(header)

// TODO(header): TriggerVolumeTracker (lbl_8026AE9C[4]), cGridManager (lbl_8026A92C)
class TriggerVolumeTracker {
public:
    Locator* GetNearestLocator();
    void GetPosition(rmt::Vector* out);
    unsigned char m_pad0[0x158];
};
extern "C" TriggerVolumeTracker lbl_8026AE9C[4];
class cGridManager {
public:
    bool GetHeight(void* owner, float* height, rmt::Vector* normal, int* surface, float x, float z);
#ifdef PORT
    bool GetWorld(int* world, float x, float z);
#endif
    unsigned char m_pad0[0x40];
};
extern "C" cGridManager lbl_8026A92C;
// end TODO(header)

// TODO(header): player views (lbl_8026AA48[2], size 0x30), CTF manager (lbl_8026A4B8)
struct PlayerHud {
    unsigned char m_pad0[0xD0];
    bool m_unkD0; // 0xD0
};
struct PlayerSlot {
    unsigned char m_pad0[0xC];
    Vehicle* m_vehicle; // 0xC
    PlayerHud* m_hud; // 0x10
    unsigned char m_pad14[0x1C];
};
extern "C" PlayerSlot lbl_8026AA48[2];
struct CtfManagerView {
    unsigned char m_pad0[0x40];
    int m_unk40; // 0x40
};
extern "C" CtfManagerView lbl_8026A4B8;
// end TODO(header)

// TODO(header): game timer (lbl_8026A41C)
struct CGameTimerView {
    unsigned char m_pad0[0x4];
    bool m_unk4;  // 0x4
    unsigned char m_pad5;
    bool m_unk6;  // 0x6
    unsigned char m_pad7;
    int m_unk8;   // 0x8
    unsigned char m_padC[0x10];
};
extern "C" CGameTimerView lbl_8026A41C;
// end TODO(header)

// TODO(header): SFXManager (game/SFXManager.h's Task stand-in clashes with DBLoader.h's)
struct SFXManagerView {
    unsigned char m_pad0[0x10];
    TireSFX* m_tireSFX;    // 0x10
    SkidMark* m_skidMarks; // 0x14
};
extern "C" SFXManagerView lbl_8026AD44;
// end TODO(header)

// TODO(header): p3d skeleton
struct tSkeletonJoint {
    unsigned char m_pad0[0x10];
    rmt::Matrix m_restPose; // 0x10
};
extern "C" tSkeletonJoint* fn_80178C2C(tSkeleton* skeleton, unsigned long long uid);
inline tSkeletonJoint* FindJoint(tSkeleton* skeleton, const char* name) {
    return fn_80178C2C(skeleton, fn_80146F38(name));
}
// end TODO(header)

// event 0x12 (landed)
struct LandEvent {
    Vehicle* vehicle; // 0x0
    int surface;      // 0x4
};

inline rmt::Vector Sub(const rmt::Vector& a, const rmt::Vector& b) {
    return rmt::Vector(a.x - b.x, a.y - b.y, a.z - b.z);
}
inline rmt::Vector Row(const rmt::Matrix& m, int i) {
    return rmt::Vector(m.m[i][0], m.m[i][1], m.m[i][2]);
}
inline void Set(rmt::Vector& a, const rmt::Vector& b) {
    a.x = b.x;
    a.y = b.y;
    a.z = b.z;
}
inline float Length(const rmt::Vector& v) {
    return sqrtf(v.x * v.x + v.y * v.y + v.z * v.z);
}

// event 0x10 (horn)
struct HornEvent {
    Vehicle* vehicle; // 0x0
    bool on;          // 0x4
};


// TODO(header): the data of event 0x42 (a trigger locator entered)
struct LocatorEventData {
    unsigned char m_pad0[0x38];
    unsigned int m_flags; // 0x38
};
// end TODO(header)

extern "C" EventManager lbl_80269D84;
extern "C" GameLoop lbl_80269D14;
// TODO(header): DialogManager: the call passes the driver too, so the real signature has a
// second (unused) parameter; DialogManager.h declares LoadDriverDialog(unsigned int).
class DialogManagerView {
public:
    void LoadDriverDialog(unsigned int player, int driver);
};
// end TODO(header)
extern "C" unsigned char lbl_8026AD9C[];

// Header-level statics seen in many game TUs (each TU has its own copy); this TU has one more
// vector before them.
// TODO(header): unknown type whose constructor sets its first word to -1. Other TUs model it
// as 8 bytes; here the second word is a separate float (read by GetDoorPosition through its own
// .sbss label, 0x802A92EC), so the handle is 4 bytes followed by that float.
struct UnkHandle {
    UnkHandle() : m_id(-1) {}
    int m_id; // 0x0
};
// end TODO(header)
static rmt::Vector s_unkVector3(4.3f, 1.4f, -9.08f);
static rmt::Vector s_unkVector0(0.0f, 1.0f, 0.0f);
static UnkHandle s_unkHandle;
static float s_doorDrop;
static rmt::Vector s_unkVector1(0.0f, 0.0f, 0.0f);
static rmt::Vector s_unkVector2(0.0f, 0.0f, 0.0f);

// Tuning values shared with the handling TU.
extern "C" {
float lbl_802A3648 = 80.0f;
float lbl_802A364C = 10.0f;
float lbl_802A3650 = 2.5f;
float lbl_802A3654 = 1000.0f;
float lbl_802A3658 = 4400.0f;
}
extern "C" {
float lbl_802A3688 = 5.0f;
float lbl_802A368C = 139.0f;
}

// TODO(header): PhRgdBody (the rigid body; these two of its virtuals are defined in this TU)
class PhRgdBody {
public:
    float GetMass();
    void AddForce(const rmt::Vector& force);
    unsigned char m_pad0[0xA4];
    float m_mass;           // 0xA4
    unsigned char m_padA8[0x24];
    rmt::Vector m_force;    // 0xCC
};
// end TODO(header)

// 0x800B0D1C
float PhRgdBody::GetMass() {
    return m_mass;
}

// 0x800B0D24
void PhRgdBody::AddForce(const rmt::Vector& force) {
    m_force.x += force.x;
    m_force.y += force.y;
    m_force.z += force.z;
}


inline PhObj* FindChassis(const char* name) {
    tInventory* inventory = fn_801402F0()->m_unk0->m_inventory;
    unsigned long long uid = fn_80146F38(name);
    return PhFind<PhObj>(4, inventory, uid);
}


// 0x800B0D58
// NONMATCHING: frame 0x568 vs 0x3B8 (missing inline temporaries) and lfs/lwz scheduling in 4 switch cases
Vehicle::Vehicle(int player, const char* name, int driver) : m_unk8C(0.0f) {
    m_unk390 = false;
    m_unk394 = 0.0f;
    m_player = player;
    m_name = fn_800757E0(name);
    m_driver = driver;

    m_dynParam = new PhDynObjParam(1.0f);
    m_dynParam->AddRef();
    m_dynParam->SetUnk(1.0f);
    m_basicParam = new PhBasicObjParam();
    m_basicParam->AddRef();
    m_basicParam->SetUnk18(lbl_802A2D74);
    m_basicParam->SetUnk1C(0.8f);
    m_basicParam->SetUnk20(1.5f);

    char chassis[64];
    sprintf(chassis, "%s_chassis", m_name);
    m_physics = FindChassis(chassis)->GetObject();
    m_physics->AddRef();
    m_physics->SetBasicParam(m_basicParam);
    m_physics->SetDynParam(m_dynParam);
    fn_801332B8(m_physics);
    fn_801285C4(m_physics->m_unk3C, 2);
    m_physics->m_owner = this;
    m_physics->GetCM(&m_cm);

    switch (lbl_80269DA4.m_unk18) {
    case 0: {
        CarStartLocator* loc;
        if (lbl_80269DA4.fn_8001825C() == 2) {
            char buf[64];
            sprintf(buf, "EVER_H2H_Player%d", m_player + 1);
            loc = p3dFind<CarStartLocator>(buf);
        } else {
            loc = p3dFind<CarStartLocator>("ever");
        }
        if (loc != 0) {
            loc->GetPosition(&m_startPosition);
            m_startRotation = loc->m_rotation;
        } else {
            m_startPosition.x = 530.697f;
            m_startPosition.y = 2.223f;
            m_startPosition.z = -1007.072f;
            m_startRotation = 0.0f;
        }
        break;
    }
    case 1: {
        CarStartLocator* loc;
        if (lbl_80269DA4.fn_8001825C() == 2) {
            char buf[64];
            sprintf(buf, "MOE_H2H_Player%d", m_player + 1);
            loc = p3dFind<CarStartLocator>(buf);
        } else {
            loc = p3dFind<CarStartLocator>("moes");
        }
        if (loc != 0) {
            loc->GetPosition(&m_startPosition);
            m_startRotation = loc->m_rotation;
        } else {
            m_startPosition.x = -1111.7f;
            m_startPosition.y = -85.2f;
            m_startPosition.z = 454.8f;
            m_startRotation = 0.0f;
        }
        break;
    }
    case 2: {
        CarStartLocator* loc;
        if (lbl_80269DA4.fn_8001825C() == 2) {
            char buf[64];
            sprintf(buf, "DAM_H2H_Player%d", m_player + 1);
            loc = p3dFind<CarStartLocator>(buf);
        } else {
            loc = p3dFind<CarStartLocator>("dam");
        }
        if (loc != 0) {
            loc->GetPosition(&m_startPosition);
            m_startRotation = loc->m_rotation;
        } else {
            m_startPosition.x = -1954.0f;
            m_startPosition.y = -78.0f;
            m_startPosition.z = 912.0f;
            m_startRotation = 0.0f;
        }
        break;
    }
    case 3: {
        CarStartLocator* loc;
        if (lbl_80269DA4.fn_8001825C() == 2) {
            char buf[64];
            sprintf(buf, "PLANT_H2H_Player%d", m_player + 1);
            loc = p3dFind<CarStartLocator>(buf);
        } else {
            loc = p3dFind<CarStartLocator>("plant");
        }
        if (loc != 0) {
            loc->GetPosition(&m_startPosition);
            m_startRotation = loc->m_rotation;
        } else {
            m_startPosition.x = -1814.0f;
            m_startPosition.y = -116.0f;
            m_startPosition.z = -1286.0f;
            m_startRotation = 0.0f;
        }
        break;
    }
    case 4: {
        CarStartLocator* loc;
        if (lbl_80269DA4.fn_8001825C() == 2) {
            char buf[64];
            sprintf(buf, "DOWNTOWN_H2H_Player%d", m_player + 1);
            loc = p3dFind<CarStartLocator>(buf);
        } else {
            loc = p3dFind<CarStartLocator>("downtown");
        }
        if (loc != 0) {
            loc->GetPosition(&m_startPosition);
            m_startRotation = loc->m_rotation;
        } else {
            m_startPosition.x = -611.0f;
            m_startPosition.y = -125.0f;
            m_startPosition.z = -1385.0f;
            m_startRotation = 0.0f;
        }
        break;
    }
    case 5: {
        CarStartLocator* loc;
        if (lbl_80269DA4.fn_8001825C() == 2) {
            char buf[64];
            sprintf(buf, "MOUNTAIN_H2H_Player%d", m_player + 1);
            loc = p3dFind<CarStartLocator>(buf);
        } else {
            loc = p3dFind<CarStartLocator>("mountain");
        }
        if (loc != 0) {
            loc->GetPosition(&m_startPosition);
            m_startRotation = loc->m_rotation;
        } else {
            m_startPosition.x = 1418.285f;
            m_startPosition.y = 4.494f;
            m_startPosition.z = -2748.739f;
            m_startRotation = 0.0f;
        }
        break;
    }
    }
#ifdef PORT
    // PORT_WORLD_START=x,y,z,deg: start somewhere else (inspecting the combined world's seams).
    if (m_player == 0) {
        float start[3];
        float degrees;
        if (port_world_start(start, &degrees)) {
            m_startPosition.x = start[0];
            m_startPosition.y = start[1];
            m_startPosition.z = start[2];
            m_startRotation = degrees;
        }
    }
#endif

    m_startRotationX = 0.0f;
    rmt::Matrix rotation;
    rotation.Identity();
    FillRotateXYZ(&rotation, 0.0f, 0.017453292f * m_startRotation, 0.017453292f * m_startRotationX);
    m_transform.Identity();
    fn_80135BB4(m_physics, 0.0f, 0.0f, 0.0f);
    m_physics->SetVelocity(0.0f, 0.0f, 0.0f);
    Init();
    UpdateWheelTransforms();
    UpdateWheelOffsets();

    float y = 1.59f * m_unkE4[2].y;
    if (y > -1.0f) {
        y = -1.0f;
    }
    m_unk2F0.x = 0.0f;
    m_unk2F0.y = y;
    m_unk2F0.z = 0.0f;

    int i;
    for (i = 0; i < 4; i++) {
        m_wheels[i] = new VehicleWheel(this, i, m_name, &m_wheelOffsets[i]);
    }

    rmt::Vector pos;
    pos.x = m_startPosition.x;
    pos.y = m_startPosition.y;
    pos.z = m_startPosition.z;
    pos.y += GetRideHeight();
    m_physics->SetTransform(&pos, &rotation);

    rmt::Vector zero(0.0f, 0.0f, 0.0f);
    rmt::Vector up(0.0f, 1.0f, 0.0f);
    for (i = 0; i < 4; i++) {
        m_groundPlanes[i] = (PhObj*)new PhPlane(zero, up);
        fn_801285C4(m_groundPlanes[i], 3);
    }
    m_unk1C8 = (PhObj*)new PhJoint();
    m_unk1C8->AddRef();
    m_unk1C8->SetBasicParam(m_basicParam);
    m_unk1CC = (PhObj*)new PhPlane(zero, up);
    fn_801285C4(m_unk1CC, 3);
    m_unk1C8->Attach(m_unk1CC);
    m_unk1C8->m_owner = 0;
    AddToWorld();

    m_engine = new UnkCarEngine((UnkCarPlayer*)this);
    m_sound = new VehicleSound(this, name);
    LoadParams();
    ((DialogManagerView*)lbl_8026AD9C)->LoadDriverDialog(m_player, m_driver);
    lbl_80269D84.AddListener(this, 0x44, 0);
    lbl_80269D84.AddListener(this, 0xA, 0);
    lbl_80269D84.AddListener(this, 0x42, 0);
    lbl_80269D84.AddListener(this, 0x39, 0);
    lbl_80269D84.AddListener(this, 0x50, 0);
    lbl_80269D84.AddListener(this, 0x51, 0);
    lbl_80269D84.AddListener(this, 0x2C, 0);
}

// 0x800B1A0C
// NONMATCHING: frame 0x40 too small and float register order
void Vehicle::HandleEvent(int id, void* data, unsigned int userData) {
    switch (id) {
    case 0xA:
        if (m_player < 2 && *(Vehicle**)data == this) {
            int player = m_player;
            rmt::Vector& vel = m_physics->m_velocity;
            float speed = 3600.0f * sqrtf(vel.x * vel.x + vel.y * vel.y + vel.z * vel.z) / 1000.0f;
            float delta = Abs(m_unk8C - speed);
            if (delta > lbl_802A3648) {
                lbl_80269D84.TriggerEvent(0x23, &player);
            } else if (delta > lbl_802A364C && (m_unk353 || m_unk2D9)) {
                lbl_80269D84.TriggerEvent(0x25, &player);
            }
        }
        break;
    case 0x42:
        if (((LocatorEventData*)data)->m_flags & 0x4000) {
            Reset(false);
        }
        break;
    case 0x44:
        break;
    case 0x2C:
    case 0x39:
    case 0x50:
    case 0x51:
        m_engine->m_unk11C = false;
        if (id == 0x2C && lbl_8026A4B8.m_unk40 == m_player) {
            m_engine->m_unk11C = true;
        }
        break;
    }
}

// The in-line square root (the MSL math.h sqrtf body), used by ApplyParams.
inline float FastSqrt(float x) {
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

// 0x800B1BA8
// NONMATCHING: small instruction scheduling differences
void Vehicle::Init() {
    m_mass = 1000.0f;
    m_acceleration = 1.2f;
    m_topSpeed = 200.0f;
    m_brake = 100.0f;
    m_eBrakeSpeedMaintain = 0.95f;
    m_eBrakeLateralAdjust = 1.0f;
    m_unk288 = 0.0f;
    m_unk28C = false;
    m_peelOutBurstFudge = 30.0f;
    m_turnForceScale = 0.005f;
    m_lowSpeedTurnForceScale = 0.007f;
    m_turnForceSpeedThreshold = 0.5f;
    m_wheelTrackScaleFront = 1.0f;
    m_unk22C = 1.0f;
    m_unk230 = 1.0f;
    m_unk234 = 1.0f;
    m_unk238 = 1.0f;
    if (strcmp(m_name, "tractor") == 0) {
        m_unk234 = 2.07f;
        m_unk238 = 0.2f;
    }
    m_unk23C = 1.0f;
    m_unk240 = 1.0f;
    m_cmOffsetX = 0.0f;
    m_cmOffsetY = 0.0f;
    m_cmOffsetZ = 0.0f;
    m_kScale = 0.7f;
    m_cScale = 0.4f;
    m_limitScale = 0.7f;
    m_unk38 = 4.0f;
    m_unkE0 = 2.0f;
    m_unk2DC = 3.5f;
    m_suspensionYAdjust = -0.1f;
    m_locomotionFriction = 2.25f;
    m_tireTransverseFriction = 0.85f;
    m_tireForceMax = 2.0f * m_tireTransverseFriction;
    m_unk244 = 0.0f;
    m_unk27C = 1.0f;
    m_unk2B4 = 0.3f;
    m_lurchTorqueScale = 0.0005f;
    m_unk2C0 = 0.1f;
    m_unk2D8 = false;
    m_unk2D9 = false;
    m_unk2DA = false;
    m_unk2E0 = false;
    m_eBrakeThresholdTime = 0.5f;
    m_eBrakeRotateScale = 0.0007f;
    m_unk29C = 0.0f;
    m_unk2A0 = 0.0f;
    m_afterDriftBoostTime = 2.0f;
    m_afterDriftBoostScale = 1.0f;
    m_unk2AC = false;
    m_unk31C[3] = 0.0f;
    m_unk31C[2] = 0.0f;
    m_unk31C[1] = 0.0f;
    m_unk31C[0] = 0.0f;
    m_unk31C[7] = 0.0f;
    m_unk31C[6] = 0.0f;
    m_unk31C[5] = 0.0f;
    m_unk31C[4] = 0.0f;
    m_unk31C[9] = 0.0f;
    m_unk31C[8] = 0.0f;
    m_unk3C.x = 0.0f;
    m_unk3C.y = 0.0f;
    m_unk3C.z = 0.0f;
    m_unk54.x = 0.0f;
    m_unk54.y = 0.0f;
    m_unk54.z = 0.0f;
    m_unk34C = false;
    m_unk34D = false;
    m_unk350 = false;
    m_unk34E = false;
    m_unk34F = false;
    m_unk352 = false;
    m_unk353 = false;
    m_unk354 = false;
    m_unk358.y = 0.0f;
    m_unk358.y = 0.0f;
    m_unk358.x = 0.0f;
    m_unk364 = 3.0f;
    m_unk368 = 4.0f;
    m_unk36C = 80.0f;
    m_wheelContact[3] = 0.0f;
    m_wheelContact[2] = 0.0f;
    m_wheelContact[1] = 0.0f;
    m_wheelContact[0] = 0.0f;
    m_unk370 = 1.0f;
    m_unk374 = 0.0f;
    m_unk378 = 3.0f;
    m_surfaces[0] = 0;
    m_surfaces[1] = 0;
    m_surfaces[2] = 0;
    m_surfaces[3] = 0;
    m_unk398 = false;
    m_unk399 = false;
    m_unk39C = 0.5f;
    m_unk3A0 = 0.0f;
    m_unk3A4 = 0.0f;
    m_unk3A8 = false;
    m_unk3A9 = false;
    m_unk3AA = false;
    m_unk3AB = false;
    m_unk70.z = 0.0f;
    m_unk70.y = 0.0f;
    m_unk70.x = 0.0f;
    m_unk7C.z = 0.0f;
    m_unk7C.x = 0.0f;
    m_unk7C.y = 1.0f;
    m_unk88 = true;
    m_unk89 = false;
    m_unk8A = false;
    m_unk344 = 42.0f;
    if (strcmp(m_name, "bartcart") == 0 || strcmp(m_name, "frinkcar") == 0 ||
        strcmp(m_name, "homercar") == 0 || strcmp(m_name, "hween") != 0) {
        m_unk344 = 25.0f;
    }
    m_unk348 = 0.0f;
    m_unk3AC = 0.0f;
    m_velocity.z = 0.0f;
    m_velocity.y = 0.0f;
    m_velocity.x = 0.0f;
    m_speed = 0.0f;
    m_unk3C0.z = 0.0f;
    m_unk3C0.x = 0.0f;
    m_unk3C0.y = 1.0f;
}

// 0x800B1EC0
void Vehicle::LoadParams() {
    VehicleDB* db = lbl_8026A5A4.GetVehiclePtr(m_player);
    if (db != 0) {
        m_mass = db->GetMass();
        m_acceleration = db->GetAcceleration();
        m_topSpeed = db->GetTopSpeed();
        m_brake = db->GetBrake();
        m_eBrakeSpeedMaintain = db->GetEBrakeSpeedMaintain();
        m_eBrakeLateralAdjust = db->GetEBrakeLateralAdjust();
        m_eBrakeRotateScale = db->GetEBrakeRotateScale();
        m_eBrakeThresholdTime = db->GetEBrakeThresholdTime();
        m_peelOutBurstFudge = db->GetpeelOutBurstFudge();
        m_lurchTorqueScale = db->GetlurchTorqueScale();
        m_afterDriftBoostTime = db->GetafterDriftBoostTime();
        m_afterDriftBoostScale = db->GetafterDriftBoostScale();
        m_turnForceScale = db->GetTurnForceScale();
        m_lowSpeedTurnForceScale = db->GetLowSpeedTurnForceScale();
        m_turnForceSpeedThreshold = db->GetturnForceSpeedThreshold();
        m_cmOffsetX = db->GetCMOffsetX();
        m_cmOffsetY = db->GetCMOffsetY();
        m_cmOffsetZ = db->GetCMOffsetZ();
        m_locomotionFriction = db->GetLocomotionFrictionCoeff();
        m_tireTransverseFriction = db->GetTireTransverseFrictionCoeff();
        m_tireForceMax = db->GetTireForceMaxCoeff();
        m_kScale = db->GetKScale();
        m_cScale = db->GetCScale();
        m_limitScale = db->GetLimitScale();
        m_suspensionYAdjust = db->GetSuspensionYAdjust();
        m_wheelTrackScaleFront = db->GetwheelTrackScaleFront();
    }
    ApplyParams();
    if (m_player < 2) {
        m_peelOutBurstFudge = 75.0f;
    }
}

// 0x800B205C
// NONMATCHING: frame 0x38 vs 0x68: the target has cm at 0x44 and FastSqrt's volatile at 0x28 (0x30 of
// unexplained temporaries); dummy locals get 99.99% but not the exact slot order
void Vehicle::ApplyParams() {
    SetMass(m_mass);
    UpdateWheelOffsets();
    for (int i = 0; i < 4; i++) {
        m_wheels[i]->SetSuspension(m_kScale, m_cScale, m_limitScale);
        m_wheels[i]->SetOffset(&m_wheelOffsets[i]);
    }
    m_unk278 = 13.888889f;
    m_turnForce = m_mass * m_turnForceScale;
    m_lowSpeedTurnForce = m_mass * m_lowSpeedTurnForceScale;
    m_wheelScaleX[0] = m_unk22C;
    m_wheelScaleX[1] = m_unk22C;
    m_wheelScaleX[2] = m_wheelTrackScaleFront;
    m_wheelScaleX[3] = m_wheelTrackScaleFront;
    m_wheelScaleY[0] = m_unk234;
    m_wheelScaleY[1] = m_unk234;
    m_wheelScaleY[2] = m_unk230;
    m_wheelScaleY[3] = m_unk230;
    m_wheelScaleZ[0] = m_unk240;
    m_wheelScaleZ[1] = m_unk240;
    m_wheelScaleZ[2] = m_unk23C;
    m_wheelScaleZ[3] = m_unk23C;
    rmt::Vector cm;
    cm.x = m_cm.x + m_cmOffsetX;
    cm.y = m_cm.y + m_cmOffsetY;
    cm.z = m_cm.z + m_cmOffsetZ;
    fn_80134F68(m_physics, &cm);
    m_unk2E4.x = cm.x;
    m_unk2E4.y = cm.y;
    m_unk2E4.z = cm.z;
    UpdateTopSpeed();
    m_unk280 = 1.3f * m_tireTransverseFriction;
    m_unk284 = 1.3f * m_tireForceMax;
    float gravity = fn_8013D148(lbl_8026A304.m_world)->m_y;
    float mass = m_physics->GetMass();
    float weight = mass * -gravity;
    m_unk1D4 = 0.6f * (weight / m_wheels[0]->m_radius);
    m_unk1D8 = 0.4f * (2.0f * FastSqrt(m_unk1D4 * mass));
    float d = 0.25f * weight;
    m_unkD0[0] = d;
    m_unkD0[1] = d;
    m_unkD0[2] = d;
    m_unkD0[3] = d;
}

// 0x800B22F0
void Vehicle::AddToWorld() {
    PhWorld* world = lbl_8026A304.m_world;
    world->Add(m_physics, 0);
    world->Add(m_unk1C8, 0);
    fn_8013CD4C(world, m_unk1C8, m_physics);
    m_inWorld = true;
    PhObj* wheels[4];
    rmt::Vector unused; // frame filler
    for (int i = 0; i < 4; i++) {
        wheels[i] = m_wheels[i]->m_physics;
        world->Add(wheels[i], 0);
    }
}

// 0x800B23D4
Vehicle::~Vehicle() {
    delete m_engine;
    delete m_sound;
    fn_8013E7F8(m_dynParam);
    fn_8013E7F8(m_basicParam);
    fn_8015A4C0(m_physics);
    m_unk1C8->Attach(0);
    delete m_unk1CC;
    fn_8015A4C0(m_unk1C8);
    for (int i = 0; i < 4; i++) {
        delete m_wheels[i];
        delete m_groundPlanes[i];
    }
    fn_80075830(m_name);
    lbl_80269D84.RemoveAll(this);
}

// 0x800B253C
void Vehicle::SetMass(float mass) {
    m_dynParam->SetUnk(m_physics->ToUnits(mass));
    m_physics->UpdateMass();
}

// 0x800B258C
void Vehicle::UpdateTopSpeed() {
    if (m_topSpeed > 0.0f) {
        float speed = 1000.0f * m_topSpeed / 3600.0f;
        m_unk2B0 = 2.0f * (2.5f * (m_acceleration * (lbl_802A3658 * (m_mass / 1000.0f)))) /
                   (speed * speed);
    } else {
        m_unk2B0 = 1.0f;
    }
    m_unk2B8 = 3600.0f * m_engine->m_unk28 / 1000.0f / m_topSpeed;
}

// 0x800B2614
float Vehicle::GetRideHeight() {
    return -m_wheelOffsets[2].y + m_wheels[2]->m_radius;
}

// 0x800B262C
// NONMATCHING: frame size and register allocation
void Vehicle::Reset(bool atStart) {
    Locator* nearest = lbl_8026AE9C[m_player].GetNearestLocator();
    rmt::Vector pos;
    if (!atStart && !lbl_80269DA4.fn_80017A8C(2)) {
        if (nearest != 0) {
            pos.x = nearest->m_position.x;
            pos.y = nearest->m_position.y;
            pos.z = nearest->m_position.z;
        } else {
            pos.x = m_startPosition.x;
            pos.y = m_startPosition.y;
            pos.z = m_startPosition.z;
        }
    } else {
        pos.x = m_startPosition.x;
        pos.y = m_startPosition.y;
        pos.z = m_startPosition.z;
    }
    float height;
    rmt::Vector normal;
    int surface;
    if (lbl_8026A92C.GetHeight(this, &height, &normal, &surface, pos.x, pos.z) && height > pos.y) {
        pos.y = height;
    }
    pos.y += GetRideHeight();
    if (!atStart) {
        pos.y += 3.0f;
    }
    rmt::Matrix rotation;
    rotation.Identity();
    if (atStart) {
        FillRotateXYZ(&rotation, 0.0f, 0.017453292f * m_startRotation, 0.017453292f * m_startRotationX);
    } else {
        rmt::Vector heading;
        lbl_8026AE9C[m_player].GetPosition(&heading);
        rmt::Vector up(0.0f, 1.0f, 0.0f);
        if (up.x * heading.x + up.y * heading.y + up.z * heading.z > 0.9f) {
            heading.y = 0.0f;
            heading.x = 0.0f;
            heading.z = 1.0f;
        }
        fn_801A2664(&rotation, &heading, &up);
    }
    m_physics->SetTransform(&pos, &rotation);
    fn_80135BB4(m_physics, 0.0f, 0.0f, 0.0f);
    m_physics->SetVelocity(0.0f, 0.0f, 0.0f);
    for (int i = 0; i < 4; i++) {
        m_wheels[i]->Reset();
    }
    m_sound->Reset();
    m_unk54.x = 0.0f;
    m_unk54.y = 0.0f;
    m_unk54.z = 0.0f;
    m_unk48.x = 0.0f;
    m_unk48.y = 0.0f;
    m_unk48.z = 0.0f;
    m_unk352 = false;
    m_unk353 = false;
    m_unk354 = false;
    m_unk358.y = 0.0f;
    m_unk358.y = 0.0f;
    m_unk358.x = 0.0f;
    m_unk398 = false;
    m_unk3A4 = 0.0f;
    m_unk3A8 = false;
    m_unk3A9 = false;
    m_unk3AA = false;
    m_unk3AB = false;
    if (m_player < 2) {
        lbl_8026AA48[m_player].m_hud->m_unkD0 = true;
    }
    m_unk70.z = 0.0f;
    m_unk70.y = 0.0f;
    m_unk70.x = 0.0f;
    m_unk7C.z = 0.0f;
    m_unk7C.x = 0.0f;
    m_unk7C.y = 1.0f;
    m_unk88 = true;
    m_unk89 = false;
    m_unk8A = false;
    m_unk348 = 0.0f;
}

// 0x800B2950
void Vehicle::ResetAt(const rmt::Vector& pos, float rotation) {
    m_startPosition.x = pos.x;
    m_startPosition.y = pos.y;
    m_startPosition.z = pos.z;
    m_startRotation = rotation;
    Reset(true);
    SetState(lbl_80269D14.GetState());
}

// 0x800B29B4
void Vehicle::GetPosition(rmt::Vector* out) {
    const rmt::Vector* pos = m_physics->GetPositionPtr();
    out->x = pos->x;
    out->y = pos->y;
    out->z = pos->z;
}

// 0x800B2A08
void Vehicle::GetDoorPosition(rmt::Vector* out) {
    rmt::Matrix transform;
    rmt::Vector unused; // frame filler
    rmt::Vector& door = m_sound->m_doorPosition;
    out->x = door.x;
    out->y = door.y;
    out->z = door.z;
    out->y -= s_doorDrop;
    m_physics->GetTransform(&transform);
    out->Transform(transform);
}

// 0x800B2A80
void Vehicle::GetSeatPosition1(rmt::Vector* out) {
    rmt::Matrix transform;
    rmt::Vector unused; // frame filler
    rmt::Vector& seat = m_sound->m_seatPosition1;
    out->x = seat.x;
    out->y = seat.y;
    out->z = seat.z;
    out->x *= 1.15f;
    m_physics->GetTransform(&transform);
    out->Transform(transform);
}

// 0x800B2AF8
void Vehicle::GetSeatPosition2(rmt::Vector* out) {
    rmt::Matrix transform;
    rmt::Vector unused; // frame filler
    rmt::Vector& seat = m_sound->m_seatPosition2;
    out->x = seat.x;
    out->y = seat.y;
    out->z = seat.z;
    out->x *= 1.15f;
    m_physics->GetTransform(&transform);
    out->Transform(transform);
}

// 0x800B2B70
float Vehicle::GetWheelBase() {
    return m_wheelOffsets[3].z - m_wheelOffsets[0].z;
}

// 0x800B2B80
// NONMATCHING: frame size and register allocation
void Vehicle::UpdateGroundPlanes() {
    for (int i = 0; i < 4; i++) {
        int oldSurface = m_surfaces[i];
        float x = m_wheels[i]->m_position.x;
        float z = m_wheels[i]->m_position.z;
        float y = m_wheels[i]->m_position.y;
        float height;
        rmt::Vector normal;
        bool hit = lbl_8026A92C.GetHeight(this, &height, &normal, &m_surfaces[i], x, z);
        if (!(Abs(height - y) > 1.0f) && m_sound->m_unk44 && oldSurface != m_surfaces[i]) {
            struct {
                Vehicle* vehicle;
                int surface;
            } event;
            event.vehicle = this;
            event.surface = m_surfaces[i];
            lbl_80269D84.TriggerEvent(0x12, &event);
        }
        float drop = y - height;
        float radius = m_wheels[i]->m_radius;
        if (hit && ((drop > 1.1f * radius && normal.y < 0.5f) || drop > 3.0f * radius)) {
            PhPlaneData* plane = (PhPlaneData*)m_groundPlanes[i];
            plane->m_normal.x = 0.0f;
            plane->m_normal.y = 1.0f;
            plane->m_normal.z = 0.0f;
            plane = (PhPlaneData*)m_groundPlanes[i];
            plane->m_point.x = x;
            plane->m_point.y = height;
            plane->m_point.z = z;
        } else if (hit && normal.y > 0.0f) {
            PhPlaneData* plane = (PhPlaneData*)m_groundPlanes[i];
            plane->m_normal.x = normal.x;
            plane->m_normal.y = normal.y;
            plane->m_normal.z = normal.z;
            plane = (PhPlaneData*)m_groundPlanes[i];
            plane->m_point.x = x;
            plane->m_point.y = height;
            plane->m_point.z = z;
        }
    }
}

// 0x800B2D58
// NONMATCHING: the target unrolls the normal and point sums into separate passes with a frame of 0x80 (ours 0xC8); likely radmath operator inlines
void Vehicle::UpdateChassisPlane() {
    PhWorld* world = lbl_8026A304.m_world;
    if ((Dot(((PhPlaneData*)m_groundPlanes[0])->m_normal, ((PhPlaneData*)m_groundPlanes[2])->m_normal) < 0.9848f ||
         Dot(((PhPlaneData*)m_groundPlanes[1])->m_normal, ((PhPlaneData*)m_groundPlanes[3])->m_normal) < 0.9848f) &&
        Dot(m_up, m_unk3C0) > 0.0f) {
        fn_8013CE24(world, m_unk1C8, m_physics);
        m_inWorld = false;
    } else {
        if (!m_inWorld) {
            fn_8013CD4C(world, m_unk1C8, m_physics);
            m_inWorld = true;
        }
        rmt::Vector point(0.0f, 0.0f, 0.0f);
        rmt::Vector normal(0.0f, 0.0f, 0.0f);
        for (int i = 0; i < 4; i++) {
            Add(normal, ((PhPlaneData*)m_groundPlanes[i])->m_normal);
            Add(point, ((PhPlaneData*)m_groundPlanes[i])->m_point);
        }
        Scale(normal, 0.25f);
        Scale(point, 0.25f);
        Normalize(normal);
        PhPlaneData* plane = ((PhPlaneData*)m_unk1CC);
        plane->m_normal.x = normal.x;
        plane->m_normal.y = normal.y;
        plane->m_normal.z = normal.z;
        plane = ((PhPlaneData*)m_unk1CC);
        plane->m_point.x = point.x;
        plane->m_point.y = point.y;
        plane->m_point.z = point.z;
    }
}

// 0x800B3014
void Vehicle::SetState(unsigned int state) {
    m_unk8C = GetSpeedKPH();
    UpdateGroundPlanes();
    UpdateChassisPlane();
    const rmt::Vector* pos = m_physics->GetPositionPtr();
    m_unk70.x = pos->x;
    m_unk70.y = pos->y;
    m_unk70.z = pos->z;
    m_unk7C.x = m_up.x;
    m_unk7C.y = m_up.y;
    m_unk7C.z = m_up.z;
    m_unk70.y = 0.5f * (((PhPlaneData*)m_groundPlanes[0])->m_point.y + ((PhPlaneData*)m_groundPlanes[2])->m_point.y);
    m_unk88 = true;
    m_unk89 = false;
    m_unk8A = false;
    m_unk3A8 = false;
    m_unk3A9 = false;
    m_unk3AA = false;
    m_unk3AB = false;
    m_sound->fn_800ACBC0();
    ResetSkid(state);
    m_unk34C = false;
    m_unk34D = false;
    m_unk34E = false;
    m_unk34F = false;
    m_unk352 = false;
    m_unk353 = false;
    m_unk354 = false;
    m_unk358.y = 0.0f;
    m_unk358.y = 0.0f;
    m_unk358.x = 0.0f;
}

// 0x800B3130
void Vehicle::HornOn() {
    if (!m_sound->m_horn) {
        HornEvent event;
        event.vehicle = this;
        event.on = true;
        lbl_80269D84.TriggerEvent(0x10, &event);
        m_unk398 = true;
        m_sound->m_horn = true;
    }
}

// 0x800B319C
void Vehicle::HornOff() {
    if (m_sound->m_horn) {
        HornEvent event;
        event.vehicle = this;
        event.on = false;
        lbl_80269D84.TriggerEvent(0x10, &event);
        m_sound->m_horn = false;
    }
}

inline void Vehicle::ClampSpin() {
    float x = m_physics->m_angularVelocity.x;
    float y = m_physics->m_angularVelocity.y;
    float z = m_physics->m_angularVelocity.z;
    if (x * x + y * y + z * z > lbl_802A3688 * lbl_802A3688) {
        float scale = lbl_802A3688 / sqrtf(x * x + y * y + z * z);
        x *= scale;
        y *= scale;
        z *= scale;
        fn_80135BB4(m_physics, x, y, z);
    }
}

// 0x800B3204
// NONMATCHING: frame 0x1D0 vs 0xB8 (many inline temporaries) and register allocation
void Vehicle::Update(unsigned int mask, float dt) {
    rmt::Vector lastPos;
    const rmt::Vector* p = m_physics->GetPositionPtr();
    lastPos.x = p->x;
    lastPos.y = p->y;
    lastPos.z = p->z;
#ifdef PORT
    // PORT_WORLD: the player's car feeds the autopilot and the location tracking, and is traced
    // every 25 units.
    if (m_player == 0 && port_world()) {
        port_world_car(&p->x, &m_forward.x, &m_right.x);
        // Track which location the car is in (fog, draw distance and fares follow it).
        static int s_zoneFrame;
        int zone = -1;
        if ((++s_zoneFrame & 15) == 0 && lbl_8026A92C.GetWorld(&zone, p->x, p->z)) {
            port_world_set_zone(zone, 0);
        }
        static float s_lastX = 1e9f, s_lastZ = 1e9f;
        float mx = p->x - s_lastX, mz = p->z - s_lastZ;
        if (mx * mx + mz * mz > 625.0f) {
            port_log("[world] car %.0f %.0f %.0f\n", p->x, p->y, p->z);
            s_lastX = p->x;
            s_lastZ = p->z;
        }
    }
#endif
    ClampSpin();
    CollideWheels();
    m_physics->GetTransform(&m_transform);
    Set(m_right, Row(m_transform, 0));
    fn_801A3EA0(&m_right);
    Set(m_up, Row(m_transform, 1));
    fn_801A3EA0(&m_up);
    Set(m_forward, Row(m_transform, 2));
    fn_801A3EA0(&m_forward);
    rmt::Vector& vel = m_physics->m_velocity;
    m_velocity.x = vel.x;
    m_velocity.y = vel.y;
    m_velocity.z = vel.z;
    m_speed = sqrtf(m_velocity.x * m_velocity.x + m_velocity.y * m_velocity.y +
                    m_velocity.z * m_velocity.z);
    UpdateWheelContact();
    fn_800AEB08(dt);
    fn_800AE9C8();
    m_engine->Update(dt);
    m_unk351 = false;
    if (mask & GetUpdateMask()) {
        float unk104 = m_engine->m_unk104;
        m_sound->m_unk2D8 = unk104;
        float steer = m_engine->m_unkD4;
        float unk30 = m_engine->m_unk30;
        float brake = m_engine->m_unkD8;
        float throttle = m_engine->m_unk48;
        m_unk3AC = steer;
        static int s_count;
        static float s_time;
        static float s_lastTime;
        s_time += dt;
        if (m_unk398) {
            m_unk398 = false;
            if (s_time - s_lastTime > 0.2f) {
                s_lastTime = s_time;
                if (lbl_80269DA4.fn_80017A8C(2)) {
                    switch (s_count) {
                    case 0:
                        lbl_8026A41C.m_unk6 = false;
                        lbl_8026A41C.m_unk4 = true;
                        break;
                    case 1:
                        lbl_8026A41C.m_unk6 = true;
                        break;
                    case 2:
                        lbl_8026A41C.m_unk8 = 0;
                        break;
                    }
                    s_count++;
                    if (s_count > 2) {
                        s_count = 0;
                    }
                }
            }
        }
        if (m_unk354) {
            m_physics->m_velocity.x = m_unk358.x;
            m_physics->m_velocity.y = m_unk358.y;
            m_physics->m_velocity.z = m_unk358.z;
        } else if (IsStopped(throttle, steer)) {
            m_physics->SetVelocity(0.0f, 0.0f, 0.0f);
            fn_80135BB4(m_physics, 0.0f, 0.0f, 0.0f);
            m_sound->m_unk420 = false;
            m_sound->m_unk2D4[0] = true;
            m_sound->m_unk2D4[1] = true;
            m_sound->m_unk2D4[2] = true;
            m_sound->m_unk2D4[3] = true;
        } else {
            if (throttle > 0.0f) {
                float scale = 1.0f - 0.5f * brake;
                if (scale < 0.5f) {
                    scale = 0.5f;
                }
                throttle = lbl_802A3658 * scale;
            }
            fn_800AED98(throttle, steer, brake);
            if (m_engine->m_unkE0 > 0.0f) {
                fn_800AE3EC(m_engine->m_unkE4, unk104);
            }
            float eBrake = m_engine->m_unkEC;
            float unkF0 = m_engine->m_unkF0;
            if (eBrake > 0.0f && throttle >= 0.0f) {
                if (m_engine->m_unkF5 && lbl_80269DA4.fn_80017A8C(0x10000)) {
                    fn_800AE3F0(unk104);
                } else {
                    fn_800B0668(eBrake, unkF0, dt);
                }
            }
            if (eBrake > 0.0f && throttle < 0.0f) {
                m_sound->m_unk420 = true;
            } else {
                m_sound->m_unk420 = false;
            }
            fn_800B0A48();
            if (m_unk3A4 > 0.0f) {
                m_unk3A4 -= dt;
            } else {
                m_unk3A4 = 0.0f;
                fn_800AE480(unk104, unk30, steer, throttle, dt);
            }
            if (m_unk2AC) {
                m_unk2A0 += dt;
                if (m_unk2A0 > m_afterDriftBoostTime) {
                    m_unk2AC = false;
                }
            }
            if (m_unk352) {
                m_velocity.x += m_unk358.x;
                m_velocity.y += m_unk358.y;
                m_velocity.z += m_unk358.z;
                m_physics->m_velocity.x = m_velocity.x;
                m_physics->m_velocity.y = m_velocity.y;
                m_physics->m_velocity.z = m_velocity.z;
            } else if (m_unk353) {
                m_velocity.x += m_unk358.x;
                m_velocity.y += m_unk358.y;
                m_velocity.z += m_unk358.z;
                m_physics->m_velocity.x = m_velocity.x;
                m_physics->m_velocity.y = m_velocity.y;
                m_physics->m_velocity.z = m_velocity.z;
            }
            m_unk352 = false;
            m_unk353 = false;
            m_unk358.y = 0.0f;
            m_unk358.y = 0.0f;
            m_unk358.x = 0.0f;
        }
    } else {
        m_engine->Reset(false);
        m_sound->m_unk2D4[0] = true;
        m_sound->m_unk2D4[1] = true;
        m_sound->m_unk2D4[2] = true;
        m_sound->m_unk2D4[3] = true;
        m_sound->m_unk420 = false;
        m_velocity.z = 0.0f;
        m_velocity.x = 0.0f;
        m_physics->m_velocity.x = m_velocity.x;
        m_physics->m_velocity.y = m_velocity.y;
        m_physics->m_velocity.z = m_velocity.z;
        fn_80135BB4(m_physics, m_physics->m_angularVelocity.x, 0.0f, m_physics->m_angularVelocity.z);
        m_unk2AC = false;
        m_unk2D9 = false;
        m_unk354 = false;
    }
    m_physics->Update(dt);
    fn_801332B8(m_physics);
    ClampSpin();
    {
        rmt::Vector& v = m_physics->m_velocity;
        float x = v.x;
        float y = v.y;
        float z = v.z;
        float limit = lbl_802A368C;
        if (x * x + y * y + z * z > limit * limit) {
            float scale = lbl_802A368C / sqrtf(x * x + y * y + z * z);
            x *= scale;
            y *= scale;
            z *= scale;
            m_physics->m_velocity.x = x;
            m_physics->m_velocity.y = y;
            m_physics->m_velocity.z = z;
        }
    }
    FindBadGround();
    m_unk3A0 = 0.0f;
    for (int i = 0; i < 4; i++) {
        m_wheels[i]->Update();
    }
    const rmt::Vector* pos = m_physics->GetPositionPtr();
    float dx = pos->x - lastPos.x;
    float dy = pos->y - lastPos.y;
    float dz = pos->z - lastPos.z;
    float dist = sqrtf(dx * dx + dy * dy + dz * dz);
    if (dist > 300.0f) {
        rmt::Vector euler;
        euler.ExtractEulerYZX(m_transform);
        float heading = euler.y;
        rmt::Matrix rotation;
        rotation.Identity();
        fn_801A2094(&rotation, 0.017453292f * heading);
        m_physics->SetTransform(&lastPos, &rotation);
        fn_80135BB4(m_physics, 0.0f, 0.0f, 0.0f);
        m_physics->SetVelocity(0.0f, 0.0f, 0.0f);
        for (int j = 0; j < 4; j++) {
            m_wheels[j]->Reset();
        }
        m_sound->Reset();
        SetState(lbl_80269D14.GetState());
    } else {
        m_unk394 += dist;
    }
    if (mask == 0x20) {
        CheckFlipped();
    }
}

// 0x800B3AC4
void Vehicle::FindBadGround() {
    if (m_wheelContact[0] > 0.0f || m_wheelContact[1] > 0.0f || m_wheelContact[2] > 0.0f ||
        m_wheelContact[3] > 0.0f) {
        for (int i = 0; i < 4; i++) {
            for (int j = 0; j < m_wheels[i]->m_numContacts; j++) {
                if (m_wheels[i]->m_contacts[j].m_type == 4 &&
                    Dot(m_wheels[i]->m_contacts[j].m_normal, m_unk3C0) > 0.7071f) {
                    m_unk88 = false;
                    const rmt::Vector* pos = m_physics->GetPositionPtr();
                    m_unk70.x = pos->x;
                    m_unk70.y = pos->y;
                    m_unk70.z = pos->z;
                    m_unk70.y = m_wheels[i]->m_contacts[j].m_height;
                    Set(m_unk7C, m_wheels[i]->m_contacts[j].m_normal);
                    return;
                }
            }
        }
    } else if (m_unk89) {
        m_unk8A = true;
    }
}

// 0x800B3C4C
bool Vehicle::IsFarFromOpponent() {
    if (lbl_80269D14.GetState() & 0x180) {
        return false;
    }
    if (lbl_80269DA4.m_unk4 == 4) {
        PlayerSlot* slots = lbl_8026AA48;
        rmt::Vector a = *slots[0].m_vehicle->m_physics->GetPositionPtr();
        rmt::Vector b = *slots[1].m_vehicle->m_physics->GetPositionPtr();
        if (Length(Sub(a, b)) < 150.0f) {
            return false;
        }
    }
    return true;
}

// 0x800B3D44
// NONMATCHING: frame matches; f1/f2 swapped loading the up row (component-wise copy, a named Row()
// temporary and struct assignment all tried)
void Vehicle::CheckFlipped() {
    rmt::Vector normal = ((PhPlaneData*)m_unk1CC)->m_normal;
    m_physics->GetTransform(&m_transform);
    Set(m_up, Row(m_transform, 1));
    fn_801A3EA0(&m_up);
    if (Dot(m_up, normal) < 0.0175f) {
        PhObj* p = m_physics;
        if (Length(rmt::Vector(p->m_angularVelocity.x, p->m_angularVelocity.y, p->m_angularVelocity.z)) < 0.2f && m_speed < 0.2f) {
            Reset(false);
        }
    }
}

// 0x800B3E44
void Vehicle::ApplyGravity() {
    rmt::Vector v = m_physics->m_velocity;
    v.y -= 27.0f;
    m_physics->SetVelocity(v.x, v.y, v.z);
}

// 0x800B3E6C
void Vehicle::UpdateWheelContact() {
    int grounded = 0;
    for (int i = 0; i < 4; i++) {
        VehicleWheel* wheel = m_wheels[i];
        if (!wheel->m_unk4) {
            float height = wheel->m_position.y - ((PhPlaneData*)m_groundPlanes[i])->m_point.y;
            float range = m_unkE0 * m_wheels[2]->m_radius;
            float gap = height - wheel->m_radius;
            if (gap < 0.0f) {
                m_wheelContact[i] = 1.0f;
                grounded++;
            } else if (gap < range) {
                m_wheelContact[i] = (range - gap) / range;
            } else {
                m_wheelContact[i] = 0.0f;
            }
        } else {
            m_wheelContact[i] = 1.0f;
            grounded++;
        }
    }
    m_sound->m_airborne = false;
    if (grounded < 2) {
        m_sound->m_airborne = true;
    }
}

// 0x800B3FA4
bool Vehicle::IsStopped(float throttle, float steer) {
    if (throttle != 0.0f || steer != 0.0f) {
        return false;
    }
    for (int i = 0; i < 4; i++) {
        if (!m_wheels[i]->m_unk4) {
            return false;
        }
    }
    if (Dot(m_unk3C0, m_up) > 0.9962f) {
        if (m_speed > 0.1f) {
            return false;
        }
        return true;
    }
    return false;
}

// 0x800B4088
// NONMATCHING: frame 0x140 vs 0xE0 (inline temporaries) and register allocation
#ifdef PORT
void Vehicle::UpdateEffects(unsigned int state, float dt) {
    // The GameCube call leaves `state` in r4 and the caller's frame time in f1.
    m_sound->fn_800ACBD8(state, dt);
#else
void Vehicle::UpdateEffects(unsigned int state) {
    m_sound->fn_800ACBD8();
#endif
    if (state & 0x400) {
        return;
    }
    UpdateSkid();
    if (m_sound->m_unk44) {
        float skid[4];
        skid[0] = m_unk31C[0] + m_unk31C[8];
        skid[1] = m_unk31C[1] + m_unk31C[8];
        skid[2] = m_unk31C[2];
        skid[3] = m_unk31C[3];
        float max = 0.0f;
        int i;
        for (i = 0; i < 4; i++) {
            if (skid[i] > 1.0f) {
                skid[i] = 1.0f;
            }
            if (m_unk34C && skid[i] > max) {
                max = skid[i];
            }
        }
        if (m_unk34C) {
            for (i = 0; i < 4; i++) {
                if (skid[i] < max) {
                    skid[i] = max;
                }
            }
        }
        float width[4];
        width[0] = 0.5f * m_wheels[0]->m_radius;
        width[1] = 0.5f * m_wheels[1]->m_radius;
        width[2] = 0.5f * m_wheels[2]->m_radius;
        width[3] = 0.5f * m_wheels[3]->m_radius;
        for (i = 0; i < 4; i++) {
            if (m_wheelContact[i] > 0.8f) {
                rmt::Vector pos = m_wheels[i]->m_position;
                pos.y -= m_wheels[i]->m_radius;
                if (Abs(pos.y - ((PhPlaneData*)m_groundPlanes[i])->m_point.y) < 1.3f * m_wheels[i]->m_radius) {
                    lbl_8026AD44.m_skidMarks->Add(pos, i + m_player * 4, m_surfaces[i], width[i],
                                                  skid[i]);
                } else {
                    lbl_8026AD44.m_skidMarks->Add(pos, i + m_player * 4, 0, width[i], skid[i]);
                }
            } else {
                lbl_8026AD44.m_skidMarks->Stop(i + m_player * 4);
            }
        }
    }
    bool skidding = m_unk34E || m_unk34F;
    (&lbl_8026AD44.m_skidMarks->m_unk8)[m_player] = skidding || m_unk34C;
    if (m_sound->m_unk44) {
        float amount[4];
        amount[0] = m_unk31C[8];
        amount[1] = m_unk31C[9];
        amount[2] = 0.0f;
        amount[3] = 0.0f;
        if (m_unk34D) {
            if (amount[0] > amount[1]) {
                amount[1] = amount[0];
            } else {
                amount[0] = amount[1];
            }
        }
        if (m_unk351) {
            amount[0] = 1.0f;
            amount[1] = 1.0f;
        }
        rmt::Matrix m = m_sound->m_transform;
        for (int j = 0; j < 4; j++) {
            if (m_wheelContact[j] > 0.8f || m_unk351) {
                VehicleWheel* wheel = m_wheels[j];
                m.m[3][0] = wheel->m_position.x;
                m.m[3][1] = wheel->m_position.y - wheel->m_radius;
                m.m[3][2] = wheel->m_position.z;
                if (m_unk351 ||
                    Abs(m.m[3][1] - ((PhPlaneData*)m_groundPlanes[j])->m_point.y) > 1.3f * m_wheels[j]->m_radius) {
                    lbl_8026AD44.m_tireSFX->Update(m, j + m_player * 4, 0, amount[j]);
                } else {
                    lbl_8026AD44.m_tireSFX->Update(m, j + m_player * 4, m_surfaces[j], amount[j]);
                }
            }
        }
    }
}

// 0x800B45C8
void Vehicle::ResetSkid(unsigned int state) {
    rmt::Vector& vel = m_physics->m_velocity;
    float speed = Length(rmt::Vector(vel.x, vel.y, vel.z));
    PhObj* p = m_physics;
    float spin = Length(rmt::Vector(p->m_angularVelocity.x, p->m_angularVelocity.y, p->m_angularVelocity.z));
    if (state == 0x20 && (m_unk34C || m_unk34E || m_unk34F)) {
        if (speed < 1.0f && spin < 1.0f) {
            ClearSkid();
        }
    } else {
        ClearSkid();
    }
}

// 0x800B4724
// NONMATCHING: frame 0x58 vs 0x28: the event lives at 0x40 in the target
void Vehicle::UpdateSkid() {
    m_unk3C.x = 0.25f * (m_unk31C[0] + m_unk31C[1] + m_unk31C[2] + m_unk31C[3]);
    if (m_unk34C || m_unk34D) {
        m_unk3C.x *= 2.0f;
        if (m_unk3C.x > 1.0f) {
            m_unk3C.x = 1.0f;
        }
    }
    if (m_unk3C.x > 0.0f) {
        m_unk3C.x += 0.2f;
        if (m_unk3C.x > 1.0f) {
            m_unk3C.x = 1.0f;
        }
        if (m_unk3C.x < 0.6f) {
            m_unk3C.x = 0.6f;
        }
    }
    m_engine->m_unk24 = m_unk3C.x;
    m_unk48.x = m_unk3C.x;
    if (m_unk48.x > m_unk54.x) {
        m_unk54.x = m_unk48.x;
    }
    m_unk3C.y = 0.25f * (m_unk31C[4] + m_unk31C[5] + m_unk31C[6] + m_unk31C[7]);
    if (m_unk34C || m_unk34D) {
        m_unk3C.y *= 2.0f;
        if (m_unk3C.y > 1.0f) {
            m_unk3C.y = 1.0f;
        }
    }
    if (m_unk3C.y > 0.0f) {
        m_unk3C.y += 0.2f;
        if (m_unk3C.y > 1.0f) {
            m_unk3C.y = 1.0f;
        }
        if (m_unk3C.y < 0.6f) {
            m_unk3C.y = 0.6f;
        }
    }
    m_engine->m_unk1C = m_unk3C.y;
    m_unk48.y = m_unk3C.y;
    if (m_unk48.y > m_unk54.y) {
        m_unk54.y = m_unk48.y;
    }
    m_unk3C.z = 0.5f * (m_unk31C[8] + m_unk31C[9]);
    if (m_unk34D) {
        m_unk3C.z *= 2.0f;
        if (m_unk3C.z > 1.0f) {
            m_unk3C.z = 1.0f;
        }
    }
    if (m_unk3C.z > 0.0f) {
        m_unk3C.z += 0.2f;
        if (m_unk3C.z > 1.0f) {
            m_unk3C.z = 1.0f;
        }
        if (m_unk3C.z < 0.6f) {
            m_unk3C.z = 0.6f;
        }
    }
    m_engine->m_unk20 = m_unk3C.z;
    m_unk48.z = m_unk3C.z;
    if (m_unk48.z > m_unk54.z) {
        m_unk54.z = m_unk48.z;
    }
    bool landed = false;
    unsigned int mask = 0;
    for (int i = 0; i < 4; i++) {
        if (m_wheelContact[i] > 0.0f) {
            mask |= 1 << i;
        }
    }
    if (mask == 0xF) {
        landed = true;
        if (m_unk390) {
            m_unk390 = false;
            lbl_80269D84.TriggerEvent(0x13, this);
            if (m_sound->m_unk44) {
                LandEvent event;
                event.vehicle = this;
                event.surface = m_surfaces[0];
                lbl_80269D84.TriggerEvent(0x12, &event);
            }
        }
    }
    if (!landed && !m_unk390) {
        lbl_80269D84.TriggerEvent(0x14, this);
        m_unk390 = true;
    }
}

// 0x800B4AB0
// NONMATCHING: frame 0xB0 vs 0x80 and loop register order
void Vehicle::CollideWheels() {
    PhWorld* world = lbl_8026A304.m_world;
    PhCollisionQuery* query = fn_8013C6B0();
    PhContactList* contacts = world->m_contacts;
    query->m_contacts = contacts;
    float scale = 0.01f;
    query->m_unk14 = 2.0f * (scale * lbl_802A2D74);
    for (int i = 0; i < 4; i++) {
        fn_801332B8(m_wheels[i]->m_physics);
        void* shape = m_wheels[i]->m_physics->m_unk3C;
        fn_801282C4(contacts, m_wheels[i]->m_physics);
        fn_8012312C(query, shape, m_groundPlanes[i]);
        if (contacts->m_count > 0) {
            m_wheels[i]->m_unk4 = true;
            PhContact* contact = contacts->m_contacts[0];
            rmt::Vector normal = fn_80122810(contact);
            rmt::Vector point = fn_801228D0(contact);
            float depth = contact->m_depth;
            rmt::Vector offset = contact->m_offset;
            if (contact->m_info->m_unk3C == 1) {
#ifdef PORT
                m_wheels[i]->Collide(&offset, depth, scale * lbl_802A2D74, scale * lbl_802A2D74,
                                     &normal, &point, 3);
#else
                m_wheels[i]->Collide(&offset, &normal, &point, 3, depth, scale * lbl_802A2D74,
                                     scale * lbl_802A2D74);
#endif
            } else {
                rmt::Vector flipped = offset;
                Scale(flipped, -1.0f);
#ifdef PORT
                m_wheels[i]->Collide(&flipped, depth, scale * lbl_802A2D74, scale * lbl_802A2D74,
                                     &point, &normal, 3);
#else
                m_wheels[i]->Collide(&flipped, &point, &normal, 3, depth, scale * lbl_802A2D74,
                                     scale * lbl_802A2D74);
#endif
            }
        }
    }
}

// 0x800B4C84
// NONMATCHING: frame 0x128 vs 0xE8 (inline temporaries in the p3d lookup)
void Vehicle::UpdateWheelTransforms() {
    char buf[64];
    sprintf(buf, "%s", m_name);
    tSkeleton* skeleton = p3dFind<tSkeleton>(buf);
    for (int i = 0; i < 4; i++) {
        sprintf(buf, "%s_wheel_%d_trans", m_name, i);
        tSkeletonJoint* joint = FindJoint(skeleton, buf);
        rmt::Matrix m = joint->m_restPose;
        Set(m_unkE4[i], Row(m, 3));
    }
}

// 0x800B4DFC
void Vehicle::UpdateWheelOffsets() {
    for (int i = 0; i < 4; i++) {
        m_wheelOffsets[i].x = m_unkE4[i].x;
        m_wheelOffsets[i].y = m_unkE4[i].y;
        m_wheelOffsets[i].z = m_unkE4[i].z;
        m_wheelOffsets[i].y += m_suspensionYAdjust;
    }
}

// 0x800B4EA0
float Vehicle::GetSpeedKPH() {
    return 3600.0f * m_speed / 1000.0f;
}

// 0x800B4EB8
float Vehicle::GetTopSpeed() {
    return m_topSpeed;
}

// 0x800B4EC0

// (merged from game/Vehicle_3.cpp)
// @rename 0x800B4F14 PhFind<5PhObj>__FiP10tInventoryUx
// @rename 0x800B4F34 GetUpdateMask__7VehicleFv
// @rename 0x801A1F58 Identity__Q23rmt6MatrixFv
