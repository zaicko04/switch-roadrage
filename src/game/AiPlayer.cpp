// The AiPlayer TU: .text 0x800B5E40-0x800B64CC, .data 0x80216628-0x802166A0.
// UNIT-NOTE: 0x800B5E20-0x800B5E40 (the weak
// PhFind<PhObj>), belongs to the Wheel TU (src/game/VehicleWheel.cpp); this TU starts at
// 0x800B5E40.
#include "game/AiPlayer.h"
#include "game/PhizObjectManager.h"
#include "game/DBLoader.h"
#include "game/EventListener.h"

extern "C" char* strcpy(char* dst, const char* src);

// TODO(header): PhObj (the car's physics body; only what is used here)
class PhObj {
public:
    void SetVelocity(const rmt::Vector& v) {
        m_velocity.x = v.x;
        m_velocity.y = v.y;
        m_velocity.z = v.z;
    }
    void SetAngularVelocity(const rmt::Vector& v);

    unsigned char m_pad0[0xB0];
    rmt::Vector m_velocity; // 0xB0
};
extern "C" void fn_80135BB4(PhObj* obj, float x, float y, float z); // SetAngularVelocity
inline void PhObj::SetAngularVelocity(const rmt::Vector& v) { fn_80135BB4(this, v.x, v.y, v.z); }
// end TODO(header)

// TODO(header): Vehicle (game/Vehicle.h; vtable __vt__7Vehicle, size 0x3CC; ctor 0x800B0D58)
class VehicleSound;
class Vehicle {
public:
    Vehicle(int player, const char* mesh, Player* owner); // 0x800B0D58
    virtual ~Vehicle();
    PhObj* GetPhysics() { return m_physics; }
    void* GetUnk11C() { return m_unk11C; }
    VehicleSound* GetSound() { return m_sound; }

    unsigned char m_pad4[0x118];
    void* m_unk11C;         // 0x11C
    VehicleSound* m_sound;  // 0x120
    unsigned char m_pad124[0x4];
    PhObj* m_physics;       // 0x128
    unsigned char m_pad12C[0x2A0];
};
extern "C" void fn_800B3204(Vehicle* self, unsigned int flags, float dt); // update
extern "C" void fn_800B3014(Vehicle* self, unsigned int flags);
extern "C" void fn_800B4088(Vehicle* self, unsigned int flags, float dt);
extern "C" void fn_800AC4F8(VehicleSound* sound);
// end TODO(header)

// TODO(header): AiVehicle (game/AiVehicle.h; vtable __vt__9AiVehicle 0x80216A8C, size 0x3E8).
// The constructor is inline.
class AiVehicle : public Vehicle {
public:
    AiVehicle(int player, const char* mesh, Player* owner)
        : Vehicle(player, mesh, owner), m_unk3D0(60.0f), m_unk3D4(1.0f), m_unk3D8(1.0f),
          m_driver(0), m_unk3E0(0) {}
    virtual ~AiVehicle();
    void SetDriver(DriverAi* driver) { m_driver = driver; }

    float m_unk3CC;     // 0x3CC
    float m_unk3D0;     // 0x3D0
    float m_unk3D4;     // 0x3D4
    float m_unk3D8;     // 0x3D8
    DriverAi* m_driver; // 0x3DC
    void* m_unk3E0;     // 0x3E0
    bool m_counted;     // 0x3E4
};
// end TODO(header)

// TODO(header): DriverAi (game/DriverAi.h) and the two drivers derived from it
class DriverAiSpeech {
public:
    virtual void vf08();
#ifdef PORT
    virtual void port_dtor_slot_vf08(); // GCC's second destructor slot
#endif
    virtual void Say(); // 0xC
};
class DriverAi {
public:
    virtual ~DriverAi();                // 0x8
    virtual void vf0C();
    virtual void vf10();
    virtual void Update(float dt);      // 0x14
    virtual void vf18();
    virtual void UpdateTimer(float dt); // 0x1C

    bool IsEnabled() { return m_enabled; }

    unsigned char m_pad4[0x28];
    void* m_script;       // 0x2C
    unsigned char m_pad30[0x30];
    bool m_enabled;       // 0x60
};
extern "C" void fn_800BB89C(DriverAi* self, bool enabled); // SetEnabled
extern "C" void fn_800BA654(DriverAi* self, AiVehicle* vehicle, void* x);
extern "C" void fn_800B9A94(DriverAi* self, AiVehicle* vehicle, void* x);
// The two drivers derived from DriverAi. Their constructors are out of line in other TUs; these
// stand-ins only give the allocation size (no vtable, so nothing is emitted here).
// size 0xA8, ctor 0x800BA654
struct BusDriverAi {
    BusDriverAi(AiVehicle* vehicle, void* x) { fn_800BA654((DriverAi*)this, vehicle, x); }
    unsigned char m_pad0[0xA8];
};
// size 0xB0, ctor 0x800B9A94
struct BurnsDriverAi {
    BurnsDriverAi(AiVehicle* vehicle, void* x) { fn_800B9A94((DriverAi*)this, vehicle, x); }
    unsigned char m_pad0[0xA8];
    DriverAiSpeech* m_speech; // 0xA8
    unsigned char m_padAC[0x4];
};
// end TODO(header)

// TODO(header): TriggerVolumeTracker (game/TriggerVolumeTracker.h; lbl_8026AE9C[4], size 0x158)
class TriggerVolumeTracker {
public:
    void Init(int player);
    unsigned char m_pad0[0x158];
};
extern "C" TriggerVolumeTracker lbl_8026AE9C[4];
// end TODO(header)

// TODO(header): DialogManager (game/DialogManager.h; global lbl_8026AD9C); only the driver
// dialogs
class DriverDialog {
public:
    virtual void vf08();
    virtual void vf0C();
    virtual void Play(int event); // 0x10
};
struct DialogManagerView {
    void PlayDriverDialog(int i, int event) {
        DriverDialog* dialog = m_drivers[i];
        if (dialog) {
            dialog->Play(event);
        }
    }

    unsigned char m_pad0[0x10];
    DriverDialog* m_drivers[4]; // 0x10
};
extern "C" DialogManagerView lbl_8026AD9C;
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

// The camera's offset from the car (unused here).
static rmt::Vector s_cameraOffset(4.3f, 1.4f, -9.08f);

// 0x800B5E40
AiPlayer::AiPlayer() {
    m_aiVehicle = 0;
    m_driverAi = 0;
}

// 0x800B5E88
AiPlayer::~AiPlayer() {}

// 0x800B5EEC
void AiPlayer::Reset() {
    SetAiEnabled(false);
    GetDriverAi()->m_script = 0;
    rmt::Vector zero(0.0f, 0.0f, 0.0f);
    GetVehicle()->GetPhysics()->SetVelocity(zero);
    GetVehicle()->GetPhysics()->SetAngularVelocity(zero);
    DisableCarCollisions();
    m_phiz->Reset();
    lbl_80269D84.TriggerEvent(5, m_vehicle);
}

// 0x800B5F88
// NONMATCHING: `this` and `world` swap registers (target: world in r31, this in r30); code
// otherwise identical
void AiPlayer::Init(int player, PhWorld* world) {
    char mesh[36];
    m_camera = 0;
    m_index = player;
    VehicleDB* db = lbl_8026A5A4.GetVehiclePtr(m_index);
    if (!db) {
        return;
    }
    strcpy(mesh, db->GetMeshName());
    m_aiVehicle = new AiVehicle(m_index, mesh, this);
    if (m_index == 3) {
        m_driverAi = (DriverAi*)new BusDriverAi(m_aiVehicle, m_aiVehicle->GetUnk11C());
    } else if (m_index == 2) {
        m_driverAi = (DriverAi*)new BurnsDriverAi(m_aiVehicle, m_aiVehicle->GetUnk11C());
    }
    m_aiVehicle->SetDriver(m_driverAi);
    m_vehicle = m_aiVehicle;
    lbl_8026AE9C[m_index].Init(m_index);
    m_world = world;
    m_staticRadius = 75.0f;
    m_moveableRadius = 20.0f;
    m_phiz = new PhizObjectManager(m_world, m_index, (PhizCar*)m_aiVehicle);
    Reset();
}

// 0x800B612C
void AiPlayer::Shutdown() {
    if (m_aiVehicle) {
        delete m_aiVehicle;
        m_aiVehicle = 0;
        m_vehicle = 0;
    }
    if (m_driverAi) {
        delete m_driverAi;
        m_driverAi = 0;
    }
    Player::Shutdown();
}

// 0x800B61B8
void AiPlayer::SetAiEnabled(bool enabled) {
    fn_800BB89C(m_driverAi, enabled);
}

// 0x800B61DC
void AiPlayer::vf18() {}

// 0x800B61E0
void AiPlayer::UpdateSound() {
    if (m_driverAi ? m_driverAi->IsEnabled() : false) {
        fn_800AC4F8(m_vehicle->GetSound());
        if (IsBurns()) {
            ((BurnsDriverAi*)m_driverAi)->m_speech->Say();
        }
    }
}

// 0x800B625C
void AiPlayer::vf24(unsigned int flags) {
    if (m_driverAi ? m_driverAi->IsEnabled() : false) {
        UpdatePhysicsObjects();
        fn_800B3014(m_vehicle, flags);
        m_phiz->SyncMoveables();
    }
}

// 0x800B62CC
void AiPlayer::Update(int unused, unsigned int flags, float dt) {
    if (m_driverAi ? m_driverAi->IsEnabled() : false) {
        if (m_driverAi) {
            m_driverAi->Update(dt);
        }
        if (!(flags & 0x400)) {
            fn_800B3204(m_vehicle, flags, dt);
            m_phiz->UpdateMoveables(dt);
        }
    }
}

// 0x800B636C
void AiPlayer::vf28(unsigned int flags, float dt) {
    if (m_driverAi) {
        m_driverAi->UpdateTimer(dt);
    }
    if (m_driverAi ? m_driverAi->IsEnabled() : false) {
        fn_800B4088(m_vehicle, flags, dt);
    }
}

// 0x800B63FC
void AiPlayer::vf08() {
    if (IsBurns()) {
        lbl_8026AD9C.PlayDriverDialog(GetIndex(), 0xCF);
    }
}

// 0x800B6464
bool AiPlayer::IsBurns() {
    return m_index == 2;
}

// 0x800B6478
// (__sinit_AiPlayer_cpp: the header statics)
