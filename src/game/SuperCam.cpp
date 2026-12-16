// The SuperCam TU: .text 0x8009FCFC-0x800A2E60 (__sinit 0x800A2CC8, then the weak
// EventLocator::GetDataType, tInventoryIterator<CameraChain>::Next,
// tSafeEntityCaster<CameraChain>::Cast and SuperCamDef::SuperCamDef), .data 0x80214D00-0x80214E08,
// .sdata 0x802A3298-0x802A32A4, .bss 0x8027C608-0x8027C890.
// UNIT-NOTE: the provisional unit game/SuperCam.cpp (0x8009FCFC-0x800A35F8) holds two TUs. Its
// tail 0x800A2E60-0x800A35F8 is a second TU (own .sdata2 pool from 0x802AAA78, own copy of the
// SuperCam.h static at 0x8027C890, the TU1 globals lbl_8027C7B8/lbl_8027C7D0 addressed by name)
// whose __sinit is game/unk_800A35F8.cpp; that code is in game/unk_800A35F8.cpp.
#include "game/CameraSpline.h"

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

#include "game/SuperCam.h"
#include "game/CGameSettings.h"
#include "game/cGridManager.h"
#include "game/Locator.h"

extern "C" float sqrtf(float x);
extern "C" unsigned int fn_800FF94C(); // rand
extern "C" cGridManager lbl_8026A92C;

// TODO(header): rmt::Matrix and radmath helpers
#include "radmath/radmath.hpp"
extern "C" void fn_801A2014(rmt::Matrix* m, float angle);         // FillRotateX
extern "C" void fn_801A2094(rmt::Matrix* m, float angle);         // FillRotateY
extern "C" void fn_801A2514(rmt::Matrix* m, rmt::Vector* heading); // FillHeading
// @rename 0x801A3BC4 Transform__Q23rmt6VectorFRCQ23rmt6Matrix
extern "C" bool fn_801A3AF8(rmt::Vector* a, rmt::Vector* b, float epsilon); // Equals
#ifdef PORT
// rmt::CartesianToSpherical's real parameter order (the GameCube passes the floats in f1..f3 and
// the pointers in r3..r5 wherever they are declared).
extern "C" void fn_801A38D4(float x, float y, float z, float* r, float* theta, float* phi);
#else
extern "C" void fn_801A38D4(float* r, float* theta, float* phi, float x, float y, float z);
#endif
// end TODO(header)

// TODO(header): pure3d tPointCamera
class tPointCamera : public tEntity {
public:
    tPointCamera();                                // 0x80155774
    virtual void SetFOV(float fov, float aspect);   // 0xC
    virtual void GetFOV(float* fov, float* aspect); // 0x10
    virtual void SetNearPlane(float plane);         // 0x14
    virtual void vf18();
    virtual void SetFarPlane(float plane);          // 0x1C
    unsigned char m_pad10[0x108];
};
extern "C" void fn_80146EEC(tEntity* entity, const char* name);        // tEntity::SetName
extern "C" void fn_80155868(tPointCamera* camera, rmt::Vector* pos);    // SetPosition
extern "C" void fn_80155844(tPointCamera* camera, rmt::Vector* target); // SetTarget
extern "C" void fn_8015588C(tPointCamera* camera, rmt::Vector* up);     // SetVUp
extern "C" void fn_801558CC(tPointCamera* camera, rmt::Vector* out);    // GetWorldPosition
// end TODO(header)

// TODO(header): physics objects (PhObj / PhSphere)
class PhObj {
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
    virtual void GetTransform(rmt::Matrix* out); // 0x28
    virtual void vf2C();
    virtual void vf30();
    virtual void vf34();
    virtual void vf38();
    virtual void vf3C();
    virtual void vf40();
    virtual void vf44();
    virtual void vf48();
    virtual void vf4C();
    virtual float GetSpeed();                    // 0x50

    unsigned char m_pad4[0xAC];
    rmt::Vector m_direction; // 0xB0
};
class PhSphere {
public:
    virtual ~PhSphere();
};
extern "C" void fn_80129900(PhSphere* self, rmt::Vector* center, float radius);
extern "C" void fn_801285C4(PhSphere* self, int type);
// end TODO(header)

// TODO(header): Vehicle (the player car, size 0x3CC)
struct VehicleUnk11C {
    unsigned char m_pad0[0xF4];
    bool m_unkF4; // 0xF4
};
class Vehicle {
public:
    PhObj* GetPhysics() { return m_physics; }
    unsigned char m_pad0[0x11C];
    VehicleUnk11C* m_unk11C; // 0x11C
    unsigned char m_pad120[0x8];
    PhObj* m_physics;        // 0x128
    unsigned char m_pad12C[0x58];
    rmt::Vector m_unk184;    // 0x184
    unsigned char m_pad190[0x1BC];
    bool m_unk34C;           // 0x34C
    bool m_unk34D;           // 0x34D
    unsigned char m_pad34E[0x3];
    bool m_unk351;           // 0x351
};
extern "C" void fn_800B29B4(Vehicle* self, rmt::Vector* position); // GetPosition
// end TODO(header)

// TODO(header): Player (lbl_8026AA48[2], size 0x30)
struct PlayerView {
    unsigned char m_pad0[0xC];
    Vehicle* GetVehicle() { return m_vehicle; }
    Vehicle* m_vehicle; // 0xC
    unsigned char m_pad10[0x20];
};
extern "C" PlayerView lbl_8026AA48[2];
// end TODO(header)

// TODO(header): per-player trigger volume tracker (lbl_8026AE9C, stride 0x158)
struct TriggerVolumeTrackerUnk {
    unsigned char m_pad0[0x158];
};
extern "C" TriggerVolumeTrackerUnk lbl_8026AE9C[];
extern "C" Locator* fn_800A9F24(TriggerVolumeTrackerUnk* self); // current camera locator
// end TODO(header)

// TODO(header): CameraChain (game/CameraChain.cpp)
class CameraChain : public tEntity {
public:
    virtual ~CameraChain();

    unsigned int m_flags;      // 0x10 event types
    unsigned int m_unk14;      // 0x14
    unsigned int m_carMask;    // 0x18
    unsigned int m_worldMask;  // 0x1C
    unsigned char m_pad20[0xC];
    bool m_unk2C;              // 0x2C
};
#ifdef PORT
// CameraChain::Update(float, Vector*, Vector*, int): the GameCube call leaves the caller's own
// `ms` argument in f1, so it is passed explicitly here.
extern "C" void fn_800BFF8C(CameraChain* self, float ms, rmt::Vector* pos, rmt::Vector* target, int player);
#else
extern "C" void fn_800BFF8C(CameraChain* self, rmt::Vector* pos, rmt::Vector* target, int player);
#endif
extern "C" void fn_800C00D4(CameraChain* self);
inline bool HasBit(unsigned int mask, unsigned int bit) {
    bool result = true;
    if (mask != 0 && (mask & bit) < 1) {
        result = false;
    }
    return result;
}
// end TODO(header)

// TODO(header): CutCamEventLocator::FindCamera (takes the position by value)
#ifdef PORT
// PowerPC passes a struct "by value" as a pointer to a copy; x86 copies it onto the stack.
// FindCamera only reads it.
extern "C" Locator* fn_800A6B34(EventLocator* self, rmt::Vector* pos, float minDist);
#else
extern "C" Locator* fn_800A6B34(EventLocator* self, rmt::Vector pos, float minDist);
#endif
// end TODO(header)

// TODO(header): TripManager / Passenger (game/TripManager.h, game/Passenger.h)
class Passenger {
public:
    unsigned int fn_80085974(rmt::Vector* out);
};
class TripManager {
public:
    Passenger* GetPassenger();
    unsigned char m_pad0[0x28];
    int m_style; // 0x28
};
extern "C" TripManager lbl_8026A434;
// end TODO(header)

// TODO(header): pure3d inventory and its iterator
struct tEntityTable;
struct tEntityTableIterator {
    unsigned char m_pad0[0x8];
};
extern "C" void fn_801471C8(tEntityTableIterator* self, tEntityTable* table); // ctor
extern "C" void fn_801471E8(tEntityTableIterator* self, short flags);         // dtor
extern "C" tEntity* fn_8014723C(tEntityTableIterator* self);                  // First
extern "C" tEntity* fn_80147264(tEntityTableIterator* self);                  // Next

class tSafeEntityCasterBase {
public:
    tSafeEntityCasterBase() {}
    virtual void* Cast(tEntity* entity) = 0;
};

template <class T>
class tSafeEntityCaster : public tSafeEntityCasterBase {
public:
    virtual void* Cast(tEntity* entity) { return dynamic_cast<T*>(entity); }
};

class tInventory : public tRefCounted {
public:
    virtual tEntity* Find(tSafeEntityCasterBase* caster, unsigned long long uid); // 0xC

    template <class T>
    T* FindUID(unsigned long long uid) {
        tSafeEntityCaster<T> caster;
        T* found = (T*)Find(&caster, uid);
        return found;
    }

    unsigned char m_pad8[0x4];
    int m_current;               // 0xC
    unsigned char m_pad10[0x48];
    tEntityTable* m_sections[1]; // 0x58
};
extern "C" void fn_80150674(tInventory* inv, const char* name); // PushSection
extern "C" void fn_80150754(tInventory* inv);                   // PopSection

struct tContext {
    tInventory* m_inventory; // 0x0
};
extern "C" tContext** fn_801402F0(); // p3d::context
inline tInventory* p3dInventory() { return (*fn_801402F0())->m_inventory; }

template <class T>
class tInventoryIterator {
public:
    tInventoryIterator() {
        m_store = p3dInventory();
        m_store->AddRef();
        tEntityTableIterator* raw = (tEntityTableIterator*)operator new(sizeof(tEntityTableIterator));
        if (raw) {
            fn_801471C8(raw, m_store->m_sections[m_store->m_current]);
        }
        m_raw = raw;
    }
    ~tInventoryIterator() {
        fn_8015A4C0(m_store);
        fn_801471E8(m_raw, 1);
    }
    T* First() {
        tEntity* entity = fn_8014723C(m_raw);
        if (dynamic_cast<T*>(entity)) {
            return (T*)entity;
        }
        return Next();
    }
    // Next() is defined after its only out-of-line user (it stays a weak call in First());
    // the loop step is the same body, inlined.
    T* Next();
    T* Step() {
        tEntity* entity;
        for (entity = fn_80147264(m_raw); entity != 0 && !dynamic_cast<T*>(entity);
             entity = fn_80147264(m_raw)) {
        }
        return (T*)entity;
    }

    tInventory* m_store;          // 0x0
    tEntityTableIterator* m_raw;  // 0x4
};

// end TODO(header)

// TODO(header): rmt::Vector helpers (radmath; the TODO Vector has no such members)
inline void VSet(rmt::Vector& v, float x, float y, float z) {
    v.x = x;
    v.y = y;
    v.z = z;
}
inline rmt::Vector& VCopy(rmt::Vector& d, const rmt::Vector& s) {
    d.x = s.x;
    d.y = s.y;
    d.z = s.z;
    return d;
}
inline void VAdd(rmt::Vector& d, const rmt::Vector& s) {
    d.x = d.x + s.x;
    d.y = d.y + s.y;
    d.z = d.z + s.z;
}
inline rmt::Vector VSum(const rmt::Vector& a, const rmt::Vector& b) {
    return rmt::Vector(a.x + b.x, a.y + b.y, a.z + b.z);
}
inline void VAdd(rmt::Vector& d, const rmt::Vector& a, const rmt::Vector& b) {
    d.x = a.x + b.x;
    d.y = a.y + b.y;
    d.z = a.z + b.z;
}
inline void VSub(rmt::Vector& d, const rmt::Vector& s) {
    d.x = d.x - s.x;
    d.y = d.y - s.y;
    d.z = d.z - s.z;
}
inline void VSub(rmt::Vector& d, const rmt::Vector& a, const rmt::Vector& b) {
    d.x = a.x - b.x;
    d.y = a.y - b.y;
    d.z = a.z - b.z;
}
inline void VScale(rmt::Vector& v, float s) {
    v.x = v.x * s;
    v.y = v.y * s;
    v.z = v.z * s;
}
inline float VMagnitudeSqr(const rmt::Vector& v) { return v.x * v.x + v.y * v.y + v.z * v.z; }
inline float VMagnitude(const rmt::Vector& v) { return sqrtf(VMagnitudeSqr(v)); }
inline float VDot(const rmt::Vector& a, const rmt::Vector& b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}
inline void VNormalizeSafe(rmt::Vector& v) {
    float magSqr = VMagnitudeSqr(v);
    if (magSqr > 1e-7f) {
        VScale(v, 1.0f / sqrtf(magSqr));
    } else {
        v.x = v.y = v.z = 0.0f;
    }
}
inline bool VIsZero(const rmt::Vector& v) { return 0.0f == v.x && 0.0f == v.y && 0.0f == v.z; }
inline rmt::Vector& LocatorPosition(Locator* l) { return l->m_position; }
inline rmt::Vector& MatrixRow(rmt::Matrix& m, int row) { return *(rmt::Vector*)m.m[row]; }
// end TODO(header)

SuperCamDef lbl_8027C638[2][4];
// @data 0x8027C7B8 gSuperCamPosition
rmt::Vector gSuperCamPosition;  // 0x8027C7B8
rmt::Vector s_oldPosition;      // 0x8027C7C4
// @data 0x8027C7D0 gSuperCamTarget
rmt::Vector gSuperCamTarget;    // 0x8027C7D0
rmt::Vector s_unused;           // 0x8027C7DC
rmt::Vector s_carPosition;      // 0x8027C7E8
rmt::Vector s_offset;           // 0x8027C7F4
rmt::Vector s_temp;             // 0x8027C800
rmt::Matrix s_carTransform;     // 0x8027C80C
rmt::Matrix s_rotation;         // 0x8027C84C

// @data 0x802A3298 s_collisionStiffness
float s_collisionStiffness = 0.3f;
int lbl_802A329C[2] = {-1, -1};

inline float DefaultFov() {
    if (lbl_80269DA4.fn_8001825C() > 1) {
        if (lbl_80269DA4.fn_80017A8C(0x80)) {
            return 48.0f;
        }
        return 68.0f;
    }
    return 70.0f;
}

// 0x8009FCFC
// NONMATCHING: the original frame is 0x60 bytes larger (its locals sit 0x30/0x60 higher); code otherwise identical (99.27% ignoring reloc names)
SuperCam::SuperCam()
    : m_camera(0), m_velocity(0.0f, 0.0f, 0.0f), m_collided(false), m_unk8C(false), m_timer(0.0f),
      m_unk94(0.0f), m_unk98(0.0f), m_mode(0), m_unkA0(false), m_unkA1(false), m_chain(0),
      m_locator(0), m_unkAC(false), m_unkAD(false), m_vehicle(0), m_car(-1), m_player(-1),
      m_buttons(0), m_def(&lbl_8027C638[0][0]), m_unkC4(0), m_unkC8(1), m_unkCC(0.0f),
      m_unkD0(true), m_carPos(0.0f, 0.0f, 0.0f), m_unkE0(false), m_unkE1(false), m_unkE2(false),
      m_unkE3(false), m_unkE4(0.0f), m_unkE8(0.0f), m_unkEC(0.0f), m_unkF0(0.0f, 0.0f, 0.0f),
      m_unk118(0.0f), m_unk11C(0.0f), m_unk120(0.0f), m_unk124(false), m_fovVelocity(0.0f) {
    m_camera = new tPointCamera;
    m_camera->AddRef();
    fn_80146EEC(m_camera, "super camera");
    if (lbl_80269DA4.fn_8001825C() > 1) {
        if (lbl_80269DA4.fn_80017A8C(0x80)) {
            m_fov = 48.0f;
            m_camera->SetFOV(0.83775806f, 0.97f);
        } else {
            m_fov = 68.0f;
            m_camera->SetFOV(1.1868238f, 2.6666667f);
        }
    } else {
        m_fov = 70.0f;
        m_camera->SetFOV(1.2217305f, 1.3333334f);
    }
    if (lbl_80269DA4.fn_80017A8C(0x8)) {
        m_camera->SetFarPlane(400.0f);
    } else {
        m_camera->SetFarPlane(20000.0f);
    }
    m_camera->SetNearPlane(1.0f);
    SetPositionTarget(rmt::Vector(0.0f, 2.0f, -6.0f), rmt::Vector(0.0f, 0.0f, 0.0f), 0);
    rmt::Vector center(0.0f, 0.0f, 0.0f);
    PhSphere* sphere = (PhSphere*)operator new(0x44);
    if (sphere) {
        fn_80129900(sphere, &center, 1.0f);
    }
    m_sphere = sphere;
    fn_801285C4(m_sphere, 7);
    m_push.x = m_push.y = m_push.z = 0.0f;
    m_collided = false;
    m_heading = 0.0f;
    m_dir.x = 0.0f;
    m_dir.y = 0.0f;
    m_dir.z = 0.0f;
    m_dirVel.x = 0.0f;
    m_dirVel.y = 0.0f;
    m_dirVel.z = 0.0f;
}

// 0x800A003C
SuperCam::~SuperCam() {
    fn_8015A4C0(m_camera);
    delete m_sphere;
    fn_800A2F8C();
    UnregisterEvents();
    lbl_802A329C[m_player] = -1;
}

// 0x800A00EC
// NONMATCHING: frame 0x10 smaller, and the position sum loads/adds in a different register order (98.92% ignoring reloc names)
void SuperCam::Init(Vehicle* vehicle, int car, int player, rmt::Vector offset) {
    m_car = car;
    vehicle->GetPhysics()->GetTransform(&s_carTransform);
    m_player = player;
    m_mode = lbl_80269DA4.fn_80018370(m_player);
    fn_800A03BC();
    VSet(s_offset, 0.0f, 0.0f, 0.0f);
    rmt::Vector& row = MatrixRow(s_carTransform, 3);
    rmt::Vector& off = m_def->m_unkC;
    VSet(m_position, off.x + row.x, off.y + row.y, off.z + row.z);
    VCopy(m_unk30, VCopy(m_desiredPos, m_position));
    VCopy(m_posVel, VCopy(m_targetVel, s_offset));
    rmt::Vector target = m_def->m_unk0;
    target.Transform(s_carTransform);
    VCopy(m_target, VCopy(m_targetVel, VCopy(m_desiredTarget, target)));
    SetPositionTarget(m_position, m_target, 0);
    VCopy(m_carPos, MatrixRow(s_carTransform, 3));
    m_unk8C = false;
    m_timer = 0.0f;
    m_unkA1 = false;
    m_unkC4 = 0;
    m_unkC8 = 1;
    m_unkCC = 0.0f;
    m_chain = 0;
    m_locator = 0;
    m_unkAC = false;
    m_vehicle = vehicle;
    m_unkD0 = true;
    RegisterEvents();
    m_unkE0 = false;
    m_unkE1 = false;
    m_unkE2 = false;
    m_unkE3 = false;
    m_unkE4 = 0.0f;
    m_unkE8 = 0.0f;
    m_unkEC = 0.0f;
    m_unkF0.x = 0.0f;
    m_unkF0.y = 0.0f;
    m_unkF0.z = 0.0f;
    m_heading = 0.0f;
    m_dir.x = 0.0f;
    m_dir.y = 0.0f;
    m_dir.z = 0.0f;
    m_dirVel.x = 0.0f;
    m_dirVel.y = 0.0f;
    m_dirVel.z = 0.0f;
    m_unk118 = 0.0f;
    m_unk11C = 0.0f;
    m_unk120 = 0.0f;
    m_unk124 = false;
    m_fovVelocity = 0.0f;
    if (lbl_80269DA4.fn_8001825C() > 1) {
        if (lbl_80269DA4.fn_80017A8C(0x80)) {
            m_fov = 48.0f;
        } else {
            m_fov = 68.0f;
        }
    } else {
        m_fov = 70.0f;
    }
}

// 0x800A03BC
void SuperCam::fn_800A03BC() {
    fn_800A2F8C();
    if (m_mode < 4) {
        m_def = &lbl_8027C638[m_player][m_mode];
        fn_800A2F88(lbl_80269DA4.fn_8001825C() - 1);
        m_def->m_unk18 = 0.25f;
        m_def->m_unk1C = 0.25f;
        m_def->m_unk28 = 100.0f;
        m_unkD0 = true;
    }
}

// 0x800A0458
void SuperCam::Update(float ms) {
    rmt::Vector unused; // frame filler
    fn_800A2E60();
    fn_801558CC(m_camera, &s_oldPosition);
    m_unkE0 = false;
    if (m_chain != 0) {
        fn_800A2010(ms);
        m_unkE0 = true;
    } else if (m_locator != 0) {
        if (fn_800A1E6C(ms)) {
            m_unkE0 = true;
        } else {
            fn_800A0618(ms);
        }
    } else {
        fn_800A0618(ms);
    }
    if (m_unkD1) {
        m_velocity.x = 0.0f;
        m_velocity.y = 0.0f;
        m_velocity.z = 0.0f;
        m_unkD1 = false;
    } else {
        fn_801558CC(m_camera, &gSuperCamPosition);
        VSub(s_oldPosition, gSuperCamPosition);
        VCopy(s_temp, s_oldPosition);
        if (ms > 0.0f) {
            VScale(s_temp, 1.0f / ms);
            VCopy(m_velocity, s_temp);
        } else {
            m_velocity.x = 0.0f;
            m_velocity.y = 0.0f;
            m_velocity.z = 0.0f;
        }
    }
    fn_800B29B4(m_vehicle, &m_carPos);
    fn_800A35F4();
}

// 0x800A0618
void SuperCam::fn_800A0618(float ms) {
    if (lbl_80269DA4.fn_80017A8C(0x20000)) {
        fn_800A2190(ms);
        return;
    }
    // Case numbers from the jump table at 0x80214D10 (the code alone does not fix them).
    switch (m_mode) {
    case 3:
        fn_800A072C(m_vehicle->GetPhysics(), true, ms);
        break;
    case 4:
        fn_800A394C();
        fn_800A1B28();
        break;
    case 5:
        fn_800A394C();
        fn_800A1C70();
        break;
    case 6:
        fn_800A394C();
        fn_800A1D40();
        break;
    case 0:
        fn_800A0A58(ms);
        break;
    case 1:
        fn_800A0A58(ms);
        break;
    case 2:
        fn_800A072C(m_vehicle->GetPhysics(), false, ms);
        break;
    }
}

// 0x800A072C
void SuperCam::fn_800A072C(PhObj* obj, bool snap, float ms) {
    float scale = 1.0f;
    if (ms < 16.0f) {
        scale = 0.0625f * ms;
    }
    obj->GetTransform(&s_carTransform);
    VCopy(gSuperCamPosition, m_def->m_unkC);
    if (!snap) {
        if (lbl_80269DA4.fn_80017A8C(0x400)) {
            VCopy(s_temp, MatrixRow(s_carTransform, 2));
            s_rotation.Identity();
            fn_801A2514(&s_rotation, &s_temp);
            gSuperCamPosition.Transform(s_rotation);
            VAdd(gSuperCamPosition, MatrixRow(s_carTransform, 3));
        } else {
            VAdd(gSuperCamPosition, MatrixRow(s_carTransform, 3));
        }
    } else {
        gSuperCamPosition.Transform(s_carTransform);
    }
    VCopy(gSuperCamTarget, m_def->m_unk0);
    if (!snap) {
        VAdd(gSuperCamTarget, MatrixRow(s_carTransform, 3));
    } else {
        gSuperCamTarget.Transform(s_carTransform);
    }
    if (lbl_80269DA4.fn_80017A8C(0x400) && !snap) {
        VCopy(m_desiredPos, gSuperCamPosition);
        VCopy(m_target, gSuperCamTarget);
        float k = 0.01f * scale;
        Spring(&m_position.x, &m_posVel.x, m_desiredPos.x, k);
        Spring(&m_position.z, &m_posVel.z, m_desiredPos.z, k);
        Spring(&m_position.y, &m_posVel.y, m_desiredPos.y, scale);
        SetPositionTarget(m_position, m_target, 0);
    } else {
        VCopy(m_position, gSuperCamPosition);
        VCopy(m_target, gSuperCamTarget);
        fn_80155868(m_camera, &gSuperCamPosition);
        fn_80155844(m_camera, &gSuperCamTarget);
        if (!snap) {
            fn_8015588C(m_camera, &rmt::Vector(0.0f, 1.0f, 0.0f));
        } else {
            fn_8015588C(m_camera, &MatrixRow(s_carTransform, 1));
        }
    }
}

// 0x800A0A58
// NONMATCHING: frame 0x68 smaller and the saved GPRs are allocated differently (95.40% ignoring reloc names)
void SuperCam::fn_800A0A58(float ms) {
    float scale = 1.0f;
    if (ms < 16.0f) {
        scale = 0.0625f * ms;
    }
    PhObj* obj = m_vehicle->m_physics;
    rmt::Vector direction = obj->m_direction;
    obj->GetTransform(&s_carTransform);
    rmt::Vector forward = MatrixRow(s_carTransform, 2);
    float speed = obj->GetSpeed();
    float carSpeed = 0.0f;
    if (ms > carSpeed) {
        VSub(s_temp, m_carPos, MatrixRow(s_carTransform, 3));
        carSpeed = VMagnitude(s_temp) / ms;
    }
    fn_800B29B4(m_vehicle, &s_carPosition);
    if (m_unkE4 > 0.0f) {
        m_unkE4 -= ms;
    }
    if (m_unk8C) {
        m_timer += ms;
        if (m_timer >= m_def->m_unk28 || m_unkD0) {
            m_unk8C = false;
            m_timer = 0.0f;
            VSet(m_posVel, 0.0f, 0.0f, 0.0f);
            VCopy(m_targetVel, m_posVel);
            VSet(m_dirVel, 0.0f, 0.0f, 0.0f);
            VCopy(s_temp, MatrixRow(s_carTransform, 2));
            float r;
            rmt::CartesianToPolar(s_temp.x, s_temp.z, &r, &m_heading);
            m_heading -= 1.5707964f;
            m_heading *= -1.0f;
            VCopy(m_unk30, m_def->m_unkC);
            if (m_unkE3) {
                m_unkE3 = false;
                m_unkE4 = m_def->m_unk28;
            }
        }
    }
    if ((speed > m_def->m_unk2C && m_def->m_unk28 > 0.0f && !m_vehicle->m_unk11C->m_unkF4 &&
         VDot(forward, direction) < 0.0f) ||
        m_vehicle->m_unk34C || m_vehicle->m_unk34D || m_vehicle->m_unk351) {
        if (m_vehicle->m_unk34C || m_vehicle->m_unk34D) {
            m_unkE3 = true;
        }
        if (0.0f == m_timer) {
            VSub(m_unk30, m_position, m_carPos);
            VSet(m_posVel, 0.0f, 0.0f, 0.0f);
            VSet(m_dirVel, 0.0f, 0.0f, 0.0f);
            VCopy(m_targetVel, m_posVel);
        }
        m_unk8C = true;
        m_timer = 0.0f;
    }
    if (m_unk8C) {
        VCopy(s_offset, m_unk30);
        m_unkE2 = false;
    } else {
        VCopy(s_offset, m_def->m_unkC);
        m_unkE2 = m_vehicle->m_unk11C->m_unkF4;
        VSub(s_temp, m_target, m_position);
        VNormalizeSafe(s_temp);
        if (VDot(s_temp, m_vehicle->m_unk184) >= 0.0f) {
            VCopy(s_temp, MatrixRow(s_carTransform, 2));
            float r;
            float theta;
            float phi;
#ifdef PORT
            fn_801A38D4(s_temp.x, s_temp.z, s_temp.y, &r, &theta, &phi);
#else
            fn_801A38D4(&r, &theta, &phi, s_temp.x, s_temp.z, s_temp.y);
#endif
            phi -= 1.5707964f;
            s_rotation.Identity();
            fn_801A2014(&s_rotation, phi);
            s_offset.Transform(s_rotation);
        }
        VCopy(s_temp, MatrixRow(s_carTransform, 2));
        if (m_unkE4 > 0.0f) {
            float k = 0.08f * scale;
            Spring(&m_dir.x, &m_dirVel.x, s_temp.x, k);
            Spring(&m_dir.z, &m_dirVel.z, s_temp.z, k);
        } else if (m_unkE2) {
            Spring(&m_dir.x, &m_dirVel.x, s_temp.x, s_collisionStiffness * scale);
            Spring(&m_dir.z, &m_dirVel.z, s_temp.z, s_collisionStiffness * scale);
        } else if (m_unk124) {
            Spring(&m_dir.x, &m_dirVel.x, s_temp.x, scale);
            Spring(&m_dir.z, &m_dirVel.z, s_temp.z, scale);
            m_unk124 = false;
        } else if (carSpeed < 0.1f) {
            float k = 0.05f * scale;
            Spring(&m_dir.x, &m_dirVel.x, s_temp.x, k);
            Spring(&m_dir.z, &m_dirVel.z, s_temp.z, k);
        } else {
            float k = 0.05f * scale * (carSpeed / 0.1f);
            Spring(&m_dir.x, &m_dirVel.x, s_temp.x, k);
            Spring(&m_dir.z, &m_dirVel.z, s_temp.z, k);
        }
        float r;
        rmt::CartesianToPolar(m_dir.x, m_dir.z, &r, &m_heading);
        m_heading -= 1.5707964f;
        m_heading *= -1.0f;
        s_rotation.Identity();
        fn_801A2094(&s_rotation, m_heading);
        s_offset.Transform(s_rotation);
    }
    if (m_unkE1) {
        s_offset.x = -s_offset.x;
        s_offset.z = -s_offset.z;
    }
    VCopy(m_desiredPos, s_offset);
    VAdd(m_desiredPos, s_carPosition);
    VCopy(m_desiredTarget, m_def->m_unk0);
    VAdd(m_desiredTarget, s_carPosition);
    if (m_unkD0 || m_unkE1) {
        VCopy(m_position, m_desiredPos);
        VCopy(m_target, m_desiredTarget);
        VSet(m_posVel, 0.0f, 0.0f, 0.0f);
        VCopy(m_targetVel, m_posVel);
        VSet(m_dirVel, 0.0f, 0.0f, 0.0f);
        VCopy(m_unk30, m_def->m_unkC);
        VCopy(m_unkF0, m_def->m_unkC);
        VCopy(s_temp, MatrixRow(s_carTransform, 2));
        float r;
        rmt::CartesianToPolar(s_temp.x, s_temp.z, &r, &m_heading);
        m_heading -= 1.5707964f;
        m_heading *= -1.0f;
        m_unkD0 = false;
    }
    if (!m_unk8C || m_unkE2) {
        if (m_unkE2) {
            Spring(&m_position.x, &m_posVel.x, m_desiredPos.x, s_collisionStiffness * scale);
            Spring(&m_position.z, &m_posVel.z, m_desiredPos.z, s_collisionStiffness * scale);
            Spring(&m_position.y, &m_posVel.y, m_desiredPos.y, s_collisionStiffness * scale);
            Spring(&m_target.x, &m_targetVel.x, m_desiredTarget.x, scale);
            Spring(&m_target.z, &m_targetVel.z, m_desiredTarget.z, scale);
            Spring(&m_target.y, &m_targetVel.y, m_desiredTarget.y, scale);
        } else {
            Spring(&m_position.x, &m_posVel.x, m_desiredPos.x, m_def->m_unk18 * scale);
            Spring(&m_position.z, &m_posVel.z, m_desiredPos.z, m_def->m_unk18 * scale);
            Spring(&m_position.y, &m_posVel.y, m_desiredPos.y, m_def->m_unk1C * scale);
            Spring(&m_target.x, &m_targetVel.x, m_desiredTarget.x, m_def->m_unk20 * scale);
            Spring(&m_target.z, &m_targetVel.z, m_desiredTarget.z, m_def->m_unk20 * scale);
            Spring(&m_target.y, &m_targetVel.y, m_desiredTarget.y, m_def->m_unk24 * scale);
        }
    } else {
        VCopy(m_position, m_desiredPos);
        VCopy(m_target, m_desiredTarget);
    }
    m_collided = false;
    VSet(m_push, 0.0f, 0.0f, 0.0f);
    VSet(m_push2, 0.0f, 0.0f, 0.0f);
    fn_800A3034();
    if (m_collided) {
        bool moved = false;
        if (!VIsZero(m_push)) {
            moved = true;
            VAdd(m_position, m_push);
        }
        VSub(s_temp, m_target, m_position);
        VNormalizeSafe(s_temp);
        if (!VIsZero(m_push2)) {
            m_collided = true;
            VCopy(s_offset, m_push2);
            VNormalizeSafe(s_offset);
            if ((VDot(s_offset, s_temp) < 0.0f || carSpeed < 0.03f) && !m_unk8C) {
                m_unk124 = true;
                VSub(s_temp, m_target, m_position);
                float maxDist = VMagnitude(m_def->m_unkC);
                if (VMagnitude(s_temp) > maxDist) {
                    VSub(s_temp, MatrixRow(s_carTransform, 3), m_carPos);
                    VAdd(m_position, s_temp);
                    VSet(m_posVel, 0.0f, 0.0f, 0.0f);
                    VCopy(m_dirVel, m_posVel);
                } else if (!moved) {
                    VCopy(m_position, s_oldPosition);
                    VSub(s_temp, s_oldPosition, m_position);
                    if (m_unk8C) {
                        VAdd(m_unk30, s_temp);
                    }
                    if (m_unkE2) {
                        VAdd(m_unkF0, s_temp);
                    }
                }
            } else {
                VAdd(m_position, m_push2);
                VAdd(s_temp, m_push, m_push2);
                VNormalizeSafe(s_temp);
                VScale(s_temp, -0.02f);
                VAdd(s_temp, m_push);
                VAdd(s_temp, m_push2);
                VAdd(m_position, s_temp);
                VSet(m_posVel, 0.0f, 0.0f, 0.0f);
                VCopy(m_dirVel, m_posVel);
                if (m_unk8C) {
                    VAdd(m_unk30, s_temp);
                }
                if (m_unkE2) {
                    VAdd(m_unkF0, s_temp);
                }
            }
        }
    }
    SetPositionTarget(m_position, m_target, 0);
}

// 0x800A1B28
// NONMATCHING: frame 8 bytes smaller than the original; code otherwise identical (99.82% ignoring reloc names)
void SuperCam::fn_800A1B28() {
    VSet(s_offset, 0.0f, 0.0f, 1.0f);
    VCopy(gSuperCamPosition, m_position);
    s_rotation.Identity();
    fn_801A2014(&s_rotation, m_unk94);
    s_offset.Transform(s_rotation);
    fn_801A2094(&s_rotation, m_unk98);
    s_offset.Transform(s_rotation);
    VAdd(s_offset, gSuperCamPosition);
    VCopy(m_target, s_offset);
    fn_80155844(m_camera, &m_target);
    fn_8015588C(m_camera, &GetUp(gSuperCamPosition, s_offset));
}

// 0x800A1C70
void SuperCam::fn_800A1C70() {
    fn_800B29B4(m_vehicle, &s_carPosition);
    VCopy(m_target, s_carPosition);
    fn_80155844(m_camera, &s_carPosition);
    VCopy(gSuperCamPosition, m_position);
    fn_8015588C(m_camera, &GetUp(gSuperCamPosition, s_carPosition));
}

// 0x800A1D40
void SuperCam::fn_800A1D40() {
    fn_800B29B4(m_vehicle, &s_carPosition);
    if (m_unkA0) {
        m_unkA0 = false;
        VCopy(s_temp, m_position);
        VSub(m_unk30, s_temp, s_carPosition);
    }
    VCopy(gSuperCamPosition, s_carPosition);
    VAdd(gSuperCamPosition, m_unk30);
    SetPositionTarget(gSuperCamPosition, s_carPosition, 0);
}

// 0x800A1E6C
bool SuperCam::fn_800A1E6C(float ms) {
    VCopy(gSuperCamPosition, m_position);
    fn_800B29B4(m_vehicle, &gSuperCamTarget);
    VAdd(gSuperCamTarget, m_def->m_unk0);
    if (m_locator->GetDataType() & 0x2000000) {
        if (!m_unkAC) {
#ifdef PORT
            Locator* camera = fn_800A6B34(m_locator, &gSuperCamTarget, 0.0f);
#else
            Locator* camera = fn_800A6B34(m_locator, gSuperCamTarget, 0.0f);
#endif
            if (camera) {
                VCopy(gSuperCamPosition, LocatorPosition(camera));
            } else {
                m_locator = 0;
                return false;
            }
            m_unkAC = true;
        }
    } else {
        VCopy(gSuperCamPosition, LocatorPosition(m_locator));
    }
    SetPositionTarget(gSuperCamPosition, gSuperCamTarget, 0);
    m_unkAC = true;
    return true;
}

// 0x800A2010
void SuperCam::fn_800A2010(float ms) {
    if (!m_collided) {
#ifdef PORT
        fn_800BFF8C(m_chain, ms, &m_position, &m_target, m_player);
#else
        fn_800BFF8C(m_chain, &m_position, &m_target, m_player);
#endif
        VSet(m_push, 0.0f, 0.0f, 0.0f);
        VSet(m_push2, 0.0f, 0.0f, 0.0f);
        m_collided = false;
        fn_800A3034();
        if (m_collided) {
            VAdd(m_position, m_push);
            VAdd(m_position, m_push2);
        }
    } else {
        lbl_8026AA48[m_player].GetVehicle()->GetPhysics()->GetTransform(&s_rotation);
        VCopy(m_target, MatrixRow(s_rotation, 3));
    }
    SetPositionTarget(m_position, m_target, 0);
}

// 0x800A2190
// NONMATCHING: frame 0x10 smaller than the original; code otherwise identical (99.29% ignoring reloc names)
void SuperCam::fn_800A2190(float ms) {
    float scale = 1.0f;
    if (ms < 16.0f) {
        scale = 0.0625f * ms;
    }
    Locator* camera = fn_800A9F24(&lbl_8026AE9C[m_player]);
    if (camera) {
        VCopy(s_temp, LocatorPosition(camera));
        VAdd(s_temp, rmt::Vector(0.0f, 10.0f, 0.0f));
        if (!fn_801A3AF8(&s_temp, &m_position, 0.05f)) {
            VCopy(m_position, s_temp);
            if (lbl_80269DA4.fn_8001825C() > 1) {
                if (lbl_80269DA4.fn_80017A8C(0x80)) {
                    m_fov = 48.0f;
                } else {
                    m_fov = 68.0f;
                }
            } else {
                m_fov = 70.0f;
            }
            m_fovVelocity = 0.0f;
        }
        fn_800B29B4(m_vehicle, &s_carPosition);
        VCopy(m_target, s_carPosition);
        SetPositionTarget(m_position, m_target, 0);
    }
    VSub(s_temp, m_position, s_carPosition);
    float dist = VMagnitude(s_temp);
    float fov;
    if (dist <= 5.0f) {
        fov = DefaultFov();
    } else if (dist > 100.0f) {
        fov = 6.0f;
    } else {
        float t = (dist - 5.0f) / 95.0f;
        if (lbl_80269DA4.fn_8001825C() > 1) {
            if (lbl_80269DA4.fn_80017A8C(0x80)) {
                fov = 48.0f - 42.0f * t;
            } else {
                fov = 68.0f - 62.0f * t;
            }
        } else {
            fov = 70.0f - 64.0f * t;
        }
    }
    Spring(&m_fov, &m_fovVelocity, fov, 0.05f * scale);
    float current;
    float aspect;
    m_camera->GetFOV(&current, &aspect);
    m_camera->SetFOV(0.017453292f * m_fov, aspect);
}

// 0x800A24C4
void SuperCam::fn_800A24C4() {
    if (lbl_80269DA4.fn_80017A8C(0x10)) {
        m_mode = (m_mode + 1) % 7;
        lbl_80269DA4.fn_80018380(m_player, m_mode);
    } else {
        switch (m_mode) {
        case 1:
            m_mode = 0;
            lbl_80269DA4.fn_80018380(m_player, m_mode);
            break;
        case 0:
            m_mode = 3;
            lbl_80269DA4.fn_80018380(m_player, m_mode);
            break;
        case 3:
            m_mode = 1;
            lbl_80269DA4.fn_80018380(m_player, m_mode);
            break;
        case 2:
        default:
            m_mode = 1;
            lbl_80269DA4.fn_80018380(m_player, m_mode);
            break;
        }
    }
    fn_800A4A24();
    m_unkA0 = true;
    fn_800A03BC();
}

// 0x800A2674
void SuperCam::fn_800A2674() {
    if (lbl_80269DA4.fn_80017A8C(0x10)) {
        int mode = m_mode - 1;
        if (mode < 0) {
            mode = 6;
        }
        m_mode = mode;
        lbl_80269DA4.fn_80018380(m_player, m_mode);
    } else {
        switch (m_mode) {
        case 1:
            m_mode = 3;
            lbl_80269DA4.fn_80018380(m_player, m_mode);
            break;
        case 0:
            m_mode = 1;
            lbl_80269DA4.fn_80018380(m_player, m_mode);
            break;
        case 3:
            m_mode = 0;
            lbl_80269DA4.fn_80018380(m_player, m_mode);
            break;
        case 2:
        default:
            m_mode = 1;
            lbl_80269DA4.fn_80018380(m_player, m_mode);
            break;
        }
    }
    fn_800A4A24();
    m_unkA0 = true;
    fn_800A03BC();
}

// 0x800A280C
// NONMATCHING: the original keeps both the count and count*4 as induction variables (one more saved GPR, frame 0xE0) and the iterator destructor is not emitted out of line there (95.72% ignoring reloc names)
bool SuperCam::fn_800A280C(int type) {
    CameraChain* chains[10];
    for (unsigned int i = 0; i < 10; i++) {
        chains[i] = 0;
    }
    fn_800B29B4(m_vehicle, &s_carPosition);
    int world = lbl_8026A92C.GetWorld(s_carPosition.x, s_carPosition.z);
    unsigned int count = 0;
    fn_80150674(p3dInventory(), "CameraChains");
    tInventoryIterator<CameraChain> it;
    fn_80150754(p3dInventory());
    for (CameraChain* chain = it.First(); chain != 0; chain = it.Step()) {
        if (chain->m_unk2C) {
            continue;
        }
        if (!HasBit(chain->m_carMask, 1 << m_car)) {
            continue;
        }
        if (!HasBit(chain->m_worldMask, 1 << world)) {
            continue;
        }
        if (!HasBit(chain->m_flags, 1 << type)) {
            continue;
        }
        switch (type) {
        case 0x1A: {
            bool waiting = lbl_8026A434.GetPassenger()->fn_80085974(&s_temp) == 1;
            if ((waiting && HasBit(chain->m_unk14, 2)) || (!waiting && HasBit(chain->m_unk14, 1))) {
                if (fn_800A2E64(chain, !waiting) && count < 10) {
                    chains[count++] = chain;
                }
            }
            break;
        }
        case 0x1B: {
            int style = lbl_8026A434.m_style;
            if ((style == 1 && HasBit(chain->m_unk14, 4)) || (style == 2 && HasBit(chain->m_unk14, 8)) ||
                (style == 3 && HasBit(chain->m_unk14, 0x10)) ||
                (style == 4 && HasBit(chain->m_unk14, 0x20)) ||
                (style == 0 && HasBit(chain->m_unk14, 0x20))) {
                if (count < 10) {
                    chains[count++] = chain;
                }
            }
            break;
        }
        default:
            if (count < 10) {
                chains[count++] = chain;
            }
            break;
        }
    }
    if (count != 0) {
        unsigned int index = fn_800FF94C() % count;
        if (m_chain != 0) {
            fn_800C00D4(m_chain);
        }
        m_chain = chains[index];
        return true;
    }
    return false;
}

// NONMATCHING: (weak Next, 0x800A2D5C) frame 8 bytes smaller than the original (99.77% ignoring reloc names)
template <class T>
inline T* tInventoryIterator<T>::Next() {
    tEntity* entity;
    for (entity = fn_80147264(m_raw); entity != 0 && !dynamic_cast<T*>(entity);
         entity = fn_80147264(m_raw)) {
    }
    return (T*)entity;
}

// @rename 0x800A2CC8 __sinit_SuperCam_cpp
// @rename 0x800A2D54 GetDataType__12EventLocatorFv
// @rename 0x800A2D5C Next__33tInventoryIterator<11CameraChain>Fv
// @rename 0x800A2DD4 Cast__33tSafeEntityCaster<11CameraChain>FP7tEntity
// @rename 0x800A2E08 __ct__11SuperCamDefFv
// @rename 0x801A1F58 Identity__Q23rmt6MatrixFv
