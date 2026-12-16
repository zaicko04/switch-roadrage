// The Player TU: .text 0x8009F4B0-0x8009FCFC, .data 0x80214C98-0x80214D00.
// UNIT-NOTE: the three weak DialogCallback overrides at 0x8009FCF0-0x8009FCFC (the head of the
// provisional unit game/SuperCam.cpp) belong to this TU; they follow its __sinit.
#include "game/Player.h"
#include "game/PhizObjectManager.h"
#include "game/DBLoader.h"
#include "game/CGameSettings.h"

// TODO(header): VehicleWheel (same layout as PhizCarWheel in game/PhizObjectManager.h)
class VehicleWheel {
public:
    PhObj* GetPhysics() { return m_physics; }

    unsigned char m_pad0[0x10];
    PhObj* m_physics; // 0x10
};
// end TODO(header)

// TODO(header): Vehicle (the player car, vtable __vt__7Vehicle, size 0x3CC; ctor 0x800B0D58)
class Vehicle {
public:
    virtual ~Vehicle();
    PhObj* GetPhysics() { return m_physics; }
    VehicleWheel* GetWheel(int i) { return m_wheels[i]; }

    unsigned char m_pad4[0x124];
    PhObj* m_physics;          // 0x128
    unsigned char m_pad12C[0x6C];
    VehicleWheel* m_wheels[4]; // 0x198
};
extern "C" void fn_800B0D58(Vehicle* self, int player, const char* mesh, class Player* owner);
extern "C" void fn_800B3204(Vehicle* self, unsigned int flags, float dt); // update
extern "C" void fn_800B3014(Vehicle* self, unsigned int flags);
extern "C" void fn_800B4088(Vehicle* self, unsigned int flags, float dt);
extern "C" void fn_800B29B4(Vehicle* self, rmt::Vector* position);         // GetPosition
extern "C" void fn_800B2950(Vehicle* self);
// end TODO(header)

// TODO(header): SuperCam (the player camera, vtable __vt__8SuperCam, size 0x130; ctor 0x8009FCFC)
class SuperCam {
public:
    virtual ~SuperCam();
};
extern "C" void fn_8009FCFC(SuperCam* self);
extern "C" void fn_800A00EC(SuperCam* self, Vehicle* vehicle, int car, int player,
                            rmt::Vector offset);
extern "C" void fn_800A0458(SuperCam* self, float ms);
// end TODO(header)

// TODO(header): PhSphere (physics collision sphere, size 0x44; ctor 0x80129900)
class PhSphere {
public:
    virtual ~PhSphere();

    rmt::Vector m_center; // 0x4
};
extern "C" void fn_80129900(PhSphere* self, rmt::Vector* center, float radius);
extern "C" void fn_801285C4(PhSphere* self, int type);
// end TODO(header)

extern "C" char* strcpy(char* dst, const char* src);

// TODO(header): PhObj / PhWorld (physics); only the fields read here
class PhCollData {
public:
    unsigned char m_pad0[0xC];
    int m_count; // 0xC number of contacts found
};
class PhObj {
public:
    unsigned char m_pad0[0x3C];
    void* GetCollEl() { return m_collEl; }
    void* m_collEl; // 0x3C
};
class PhWorld {
public:
    unsigned char m_pad0[0x40];
    PhCollData* GetCollData() { return m_collData; }
    PhCollData* m_collData; // 0x40
};
struct PhCollDetect {
    unsigned char m_pad0[0x8];
    PhCollData* m_data; // 0x8
    unsigned char m_padC[0x8];
    float m_tolerance;  // 0x14
};
extern "C" PhCollDetect* fn_8013C6B0();
extern "C" void fn_801282C4(PhCollData* data);
extern "C" void fn_8012312C(PhCollDetect* detect, PhSphere* sphere, void* other);
extern "C" float lbl_802A2D74;
// end TODO(header)

inline void Player::SetCarCollision(PhObj* physics, bool enable) {
    m_phiz->SetCarCollision(physics, enable);
}

// TODO(header): accessors (PhizObjectManager / tWorldObject); the original reads these through
// value-returning inlines (each adds a frame slot)
inline tWorldObject* GetStatic(PhizObjectManager* phiz, int i) { return phiz->m_statics[i]; }
inline tWorldObject* GetMoveable(PhizObjectManager* phiz, int i) {
    return (tWorldObject*)phiz->m_moveables[i];
}
// end TODO(header)

// TODO(header): AiPlayer (lbl_8026AE20[2], derives from Player, size 0x38)
struct AiPlayerView {
    unsigned char m_pad0[0xC];
    Vehicle* GetVehicle() { return m_vehicle; }
    Vehicle* m_vehicle; // 0xC
    unsigned char m_pad10[0x28];
};
extern "C" AiPlayerView lbl_8026AE20[2];
// end TODO(header)

// TODO(header): TriggerVolumeTracker (lbl_8026AE9C[4], size 0x158)
struct TriggerVolumeTracker {
    unsigned char m_pad0[0x158];
};
extern "C" TriggerVolumeTracker lbl_8026AE9C[4];
#ifdef PORT
// TriggerVolumeTracker::Init(int player): the GameCube call leaves m_index in r4 from the
// address computation, which is the player argument; x86 has to pass it.
extern "C" void fn_800A8F64(TriggerVolumeTracker* tracker, int player);
#else
extern "C" void fn_800A8F64(TriggerVolumeTracker* tracker);
#endif
// end TODO(header)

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

// The camera's offset from the car.
static rmt::Vector s_cameraOffset(4.3f, 1.4f, -9.08f);

// 0x8009F4B0
Player::Player() {
    m_vehicle = 0;
    m_camera = 0;
    m_phiz = 0;
    m_dt = 0.0f;
    m_unk4 = false;
    m_unk5 = false;
    m_unk6 = false;
    m_unk7 = false;
    m_unk20 = 3.0f;
    m_staticRadius = 39.0f;
    m_moveableRadius = 19.0f;
}

// 0x8009F50C
Player::~Player() {
    Shutdown();
}

// 0x8009F578
void Player::vf18() {}

// 0x8009F57C
// NONMATCHING: the zero centre vector is stored from f1 with an `fmr f0,f1` copy for z, and one 8-byte
// local slot sits below the locals instead of above them (98.75% ignoring reloc names)
// (Set(), chained field stores, float locals, const, inline Vector helpers all give the same code)
void Player::Init(int player, PhWorld* world) {
    m_index = player;
    int car = (&lbl_80269DA4.m_unk10)[m_index];
    char mesh[40];
    strcpy(mesh, lbl_8026A5A4.GetVehiclePtr(m_index)->GetMeshName());

    SuperCam* camera = (SuperCam*)operator new(0x130);
    if (camera) {
        fn_8009FCFC(camera);
    }
    m_camera = camera;

    Vehicle* vehicle = (Vehicle*)operator new(0x3CC);
    if (vehicle) {
        fn_800B0D58(vehicle, m_index, mesh, this);
    }
    m_vehicle = vehicle;

    rmt::Vector center(0.0f, 0.0f, 0.0f);
    PhSphere* sphere = (PhSphere*)operator new(0x44);
    if (sphere) {
        fn_80129900(sphere, &center, 0.75f);
    }
    m_sphere = sphere;
    fn_801285C4(m_sphere, 4);

    m_moveableRadius = 19.0f;
    m_staticRadius = 39.0f;
    fn_800A00EC(m_camera, m_vehicle, car, player, s_cameraOffset);

    m_world = world;
    m_phiz = new PhizObjectManager(m_world, m_index, (PhizCar*)m_vehicle);
    EnableCarCollisions();
#ifdef PORT
    fn_800A8F64(&lbl_8026AE9C[m_index], m_index);
#else
    fn_800A8F64(&lbl_8026AE9C[m_index]);
#endif
}

// 0x8009F70C
void Player::EnableCarCollisions() {
    int i;
    for (i = 0; i < 2; i++) {
        if (i != m_index) {
            Vehicle* vehicle = lbl_8026AA48[i].GetVehicle();
            if (vehicle) {
                SetCarCollision(vehicle->m_physics, true);
                for (int j = 0; j < 4; j++) {
                    SetCarCollision(vehicle->GetWheel(j)->GetPhysics(), true);
                }
            }
        }
    }
    for (i = 0; i < 2; i++) {
        if (m_index != i + 2) {
            Vehicle* vehicle = lbl_8026AE20[i].GetVehicle();
            if (vehicle) {
                SetCarCollision(vehicle->m_physics, true);
                for (int j = 0; j < 4; j++) {
                    SetCarCollision(vehicle->GetWheel(j)->GetPhysics(), true);
                }
            }
        }
    }
}

// 0x8009F810
void Player::DisableCarCollisions() {
    int i;
    for (i = 0; i < 2; i++) {
        if (i != m_index) {
            Vehicle* vehicle = lbl_8026AA48[i].GetVehicle();
            if (vehicle) {
                SetCarCollision(vehicle->m_physics, false);
                for (int j = 0; j < 4; j++) {
                    SetCarCollision(vehicle->GetWheel(j)->GetPhysics(), false);
                }
            }
        }
    }
    for (i = 0; i < 2; i++) {
        if (m_index != i + 2) {
            Vehicle* vehicle = lbl_8026AE20[i].GetVehicle();
            if (vehicle) {
                SetCarCollision(vehicle->m_physics, false);
                for (int j = 0; j < 4; j++) {
                    SetCarCollision(vehicle->GetWheel(j)->GetPhysics(), false);
                }
            }
        }
    }
}

// 0x8009F914
void Player::Shutdown() {
    if (m_camera) {
        delete m_camera;
    }
    if (m_vehicle) {
        delete m_vehicle;
    }
    m_camera = 0;
    m_vehicle = 0;
    if (m_phiz) {
        delete m_phiz;
        m_phiz = 0;
    }
    if (m_sphere) {
        delete m_sphere;
        m_sphere = 0;
    }
}

// 0x8009F9E8
void Player::Update(int unused, unsigned int flags, float dt) {
    if (!(flags & 0x400)) {
        fn_800B3204(m_vehicle, flags, dt);
        m_phiz->UpdateMoveables(dt);
    }
    m_dt = dt;
    fn_800A0458(m_camera, m_dt * 1000.0f);
}

// 0x8009FA58
void Player::vf24(unsigned int flags) {
    fn_800B3014(m_vehicle, flags);
    UpdatePhysicsObjects();
    m_phiz->SyncMoveables();
}

// 0x8009FA98
void Player::vf28(unsigned int flags, float dt) {
    fn_800B4088(m_vehicle, flags, dt);
}

// 0x8009FABC
void Player::UpdatePhysicsObjects() {
    m_phiz->ClearStatics();
    m_phiz->ClearMoveables();
    rmt::Vector position;
    fn_800B29B4(m_vehicle, &position);
    m_phiz->QueryStatics(position.x, position.z, m_staticRadius);
    m_phiz->QueryMoveables(position.x, position.z, m_moveableRadius);
    m_phiz->Update();
    m_phiz->ReleaseStatics();
    m_phiz->ReleaseMoveables(0);
}

// 0x8009FB44
void Player::fn_8009FB44() {
    fn_800B2950(m_vehicle);
}

// 0x8009FB68
bool Player::fn_8009FB68(const rmt::Vector* position) {
    rmt::Vector& center = m_sphere->m_center;
    center.x = position->x;
    center.y = position->y;
    center.z = position->z;
    PhCollDetect* detect = fn_8013C6B0();
    PhCollData* data = m_world->GetCollData();
    detect->m_data = data;
    detect->m_tolerance = 2.0f * (0.01f * lbl_802A2D74);
    int i;
    for (i = 0; i < 30; i++) {
        tWorldObject* object = GetStatic(m_phiz, i);
        if (object) {
            void* other = object->m_physics->GetCollEl();
            fn_801282C4(data);
            fn_8012312C(detect, m_sphere, other);
            if (data->m_count > 0) {
                return true;
            }
        }
    }
    for (i = 0; i < 25; i++) {
        tWorldObject* object = GetMoveable(m_phiz, i);
        if (object) {
            void* other = object->m_physics->GetCollEl();
            fn_801282C4(data);
            fn_8012312C(detect, m_sphere, other);
            if (data->m_count > 0) {
                return true;
            }
        }
    }
    return false;
}

// @rename 0x8009FC9C __sinit_Player_cpp
// @rename 0x8009FCF0 vf08__6PlayerFv
// @rename 0x8009FCF4 vf0C__6PlayerFi
// @rename 0x8009FCF8 vf10__6PlayerFi
