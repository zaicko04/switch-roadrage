// The BurnsDriverAi TU: .text 0x800B9A94-0x800BA654 (__sinit 0x800BA600), .data 0x80216AA8-0x80216C10
// (the driver-script names, RTTI glue, vtable), .sdata 0x802A3858-0x802A3878 (RTTI), .sbss
// 0x802A9320-0x802A9328, .bss 0x8027CBF0 (header statics).
// UNIT-NOTE: the implicit BusDriverAi dtor (weak, 0x800B9C24) is emitted here, right after the
// ctor; BusDriverAi declares no dtor.
#include "game/BurnsAi.h"
#include "radmath/vector.hpp" // rmt::CartesianToPolar
#include "game/BurnsDriverAi.h"
#include "game/cGridManager.h"
#include "game/CGameSettings.h"

extern "C" EventManager lbl_80269D84;
extern "C" cGridManager lbl_8026A92C;

// TODO(header): MSL stdlib
extern "C" void fn_800FF944(unsigned int seed); // srand
extern "C" int fn_800FF94C();                   // rand
// end TODO(header)

// TODO(header): radmath
extern "C" rmt::Vector* fn_801A3EA0(rmt::Vector* v);                  // Vector::Normalize
// end TODO(header)

// TODO(header): view-volume test (cRenderEngine TU) and the players' camera
class cScaledVolume;
struct BurnsSphere { // rmt::Sphere
    BurnsSphere(const rmt::Vector& c, float r) : centre(c), radius(r) {}
    rmt::Vector centre;
    float radius;
};
bool fn_8005B904(cScaledVolume* volume, const float* sphere, float farPlane);
// SuperCam (game/SuperCam.h: its tPointCamera at 0x8). SuperCam.h cannot be included yet
// (CameraSpline.h's tEntity stand-in clashes with pure3d/tEntity.h); its header static
// s_superCamOffset is below.
class SuperCam {
public:
    unsigned char m_pad0[0x8];
    cScaledVolume* m_camera; // 0x8
};
// end TODO(header)

// TODO(header): event payloads
struct BurnsEventLocator { // EventLocator (game/Locator.h)
    unsigned char m_pad0[0x14];
    rmt::Vector m_position;   // 0x14
    unsigned char m_pad20[0x18];
    unsigned int m_eventMask; // 0x38
    int m_player;             // 0x3C
};
struct BurnsCollision {
    Vehicle* m_vehicle;              // 0x0
    BurnsCollisionObject* m_object;  // 0x4
    unsigned char m_pad8[0xC];
    float m_impulse;                 // 0x14
};
// end TODO(header)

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

// Debug switch (never set): Mr. Burns always takes the bait.
static bool s_alwaysChase;

// 0x800B9A94
BurnsDriverAi::BurnsDriverAi(AiVehicle* vehicle, AiPlayer* player) : BusDriverAi(vehicle, player) {
    m_burns = 0;
    m_chased = -1;
    lbl_80269D84.AddListener(this, 0x41, 0);
    lbl_80269D84.AddListener(this, 0x45, 0);
    lbl_80269D84.AddListener(this, 0x4A, 0);
    lbl_80269D84.AddListener(this, 0x49, 0);
    lbl_80269D84.AddListener(this, 0x46, 0);
    lbl_80269D84.AddListener(this, 0x42, 0);
    lbl_80269D84.AddListener(this, 1, 0);
    lbl_80269D84.AddListener(this, 0x4B, 0);
    lbl_80269D84.AddListener(this, 0x4C, 0);
    lbl_80269D84.AddListener(this, 0x4D, 0);
    lbl_80269D84.AddListener(this, 0xA, 0);
    lbl_80269D84.AddListener(this, 9, 0);
    m_burns = new BurnsAi((int)this);
    m_burns->Init();
    m_wait = 0.0f;
}

// @rename 0x800B9C24 __dt__11BusDriverAiFv

// 0x800B9C88
BurnsDriverAi::~BurnsDriverAi() {
    if (m_burns) {
        delete m_burns;
    }
}

// 0x800B9D24
void BurnsDriverAi::Reset() {
    fn_800FF944(fn_80018A7C());
    BusDriverAi::Reset();
    m_vehicle->m_unk3D0 = 3.4028235e38f;
    m_unk58 = 1000.0f;
}

// 0x800B9D70
void BurnsDriverAi::Update(float dt) {
    if (m_burns) {
        m_burns->vf64(dt);
        rmt::Matrix transform = *m_vehicle->GetPhysics()->GetTransform();
        rmt::Vector position;
        fn_800B2A08(m_vehicle, &position);
        m_burns->SetTransform(&transform);
        m_burns->SetPosition(&position);
    }
    BusDriverAi::Update(dt);
}

// 0x800B9EA4
void BurnsDriverAi::UpdateTimer(float dt) {
    DriverAi::UpdateTimer(dt);
}

// 0x800B9EC4
// NONMATCHING: frame 0x60 smaller (position/sphere at 0x98/0x88 and the Abs slots at 0x6C in the
// original: unidentified inline temporaries); the &locator->m_player / &settings.m_unk4 registers
// are swapped (r29/r28) and &locator->m_player is formed before the m_player load (99.20% ignoring reloc names)
void BurnsDriverAi::HandleEvent(int id, void* data, unsigned int userData) {
    if (m_action && m_action->HandleEvent(id, this, data, userData)) {
        return;
    }
    switch (id) {
    case 0x41:
        break;
    case 0x4B:
        break;
    case 0x4D:
        break;
    case 0x46:
        break;
    case 0x49:
    case 0x4A:
        if (lbl_80269DA4.m_unk4 != 5 && lbl_80269DA4.fn_800183D0() != 9) {
            FindStop();
            m_wait = lbl_802A3898;
        }
        break;
    case 0x4C:
        if (lbl_80269DA4.m_unk18 == 0) {
            SetEnabled(true);
            SetScript("startgameevergreen");
        } else if (lbl_80269DA4.m_unk18 == 1) {
            SetEnabled(true);
            SetScript("startgamemoes");
        } else if (lbl_80269DA4.m_unk18 == 2) {
            SetEnabled(true);
            SetScript("startgamedam");
        } else if (lbl_80269DA4.m_unk18 == 3) {
            SetEnabled(true);
            SetScript("startgamepowerplant");
        } else if (lbl_80269DA4.m_unk18 == 4) {
            SetEnabled(true);
            SetScript("startgamedowntown");
        } else if (lbl_80269DA4.m_unk18 == 5) {
            SetEnabled(true);
            SetScript("startgamemountains");
        }
        break;
    case 0x42: {
        int* who;
        BurnsEventLocator* locator = (BurnsEventLocator*)data;
        int mask = locator->m_eventMask;
        if (m_atStop && (mask & 0x20000000)) {
            ReachStop((EventLocator*)locator);
            break;
        }
        if (!(mask & 0x1FE) || m_enabled) {
            break;
        }
        bool mission = false;
        if (lbl_80269DA4.m_unk4 == 5) {
            if ((lbl_80269DA4.fn_800183D0() == 1 || lbl_80269DA4.fn_800183D0() == 6 ||
                 lbl_80269DA4.fn_800183D0() == 8 || lbl_80269DA4.fn_800183D0() == 9) &&
                !IsWaiting()) {
                mission = true;
            }
        }
        if (!mission && !s_alwaysChase && IsWaiting()) {
            break;
        }
        who = &locator->m_player;
        int player = locator->m_player;
        if (player >= 2) {
            break;
        }
        int chance = fn_800FF94C() % ((&lbl_80269DA4.m_unk1C)[player] + 1);
        int roll = fn_800FF94C() % 8;
        if (!mission && !s_alwaysChase && chance <= 5000 && roll != 0) {
            break;
        }
        rmt::Vector position = locator->m_position;
        bool seen = false;
        for (int i = 0; i < lbl_80269DA4.fn_8001825C(); i++) {
            Player* p = GetPlayer(i);
            cScaledVolume* volume = p->m_camera->m_camera;
            BurnsSphere sphere(position, 10.0f);
            if (fn_8005B904(volume, (const float*)&sphere, 150.0f)) {
                seen = true;
                break;
            }
        }
        if (!mission && !s_alwaysChase && seen) {
            break;
        }
        Spawn(&position, locator->m_player);
        m_chased = *who;
        if (lbl_80269DA4.m_unk4 == 5 && lbl_80269DA4.fn_800183D0() == 9) {
            SetScript("chaseplayermission");
        } else if (mask == 2) {
            SetScript("chaseplayereasy");
        } else if (mask == 4) {
            SetScript("chaseplayermedium");
        } else if (mask == 8) {
            SetScript("chaseplayerhard");
        } else if (mask == 0x10) {
            SetScript("chaseplayerinsane");
        }
        break;
    }
    case 0xA: {
        BurnsCollision* collision = (BurnsCollision*)data;
        if (collision->m_vehicle == m_vehicle) {
            float speed = m_vehicle->m_unk8C;
            if (rmt::Abs(speed - fn_800B4EA0(m_vehicle)) > 100.0f) {
                Hit(collision->m_object, collision->m_impulse);
            }
        }
        break;
    }
    }
}

// 0x800BA388
void BurnsDriverAi::GetTarget(DriverTarget* target) {
    if (!m_atStop) {
        fn_800B29B4(GetPlayer(m_chased)->GetVehicle(), &target->m_position);
        rmt::Vector* velocity = &GetPlayer(m_chased)->GetVehicle()->GetPhysics()->m_velocity;
        target->m_velocity.x = velocity->x;
        target->m_velocity.y = velocity->y;
        target->m_velocity.z = velocity->z;
    }
}

// radians to degrees (an inline: its float result costs a frame slot)
inline float BurnsRadToDeg(float r) { return 57.29578f * r; }

// 0x800BA41C
// NONMATCHING: frame layout: start/r/theta/index sit 4 bytes lower in the original (a 4-byte slot
// between height and start, one fewer below index); code otherwise identical (99.83% ignoring reloc names)
void BurnsDriverAi::Spawn(rmt::Vector* position, int player) {
    rmt::Vector heading;
    if (s_alwaysChase) {
        Finish();
    }
    m_wait = 0.0f;
    m_unk58 = 600.0f;
    m_atStop = false;
    m_chased = player;
    SetEnabled(true);
    m_player->m_driverAi = 0;
    if (m_burns) {
        m_burns->m_unk120 = 0.0f;
    }
    DriverTarget target;
    GetTarget(&target);
    rmt::Vector normal;
    float height;
    lbl_8026A92C.GetHeight(this, &height, &normal, 0, position->x, position->z);
    rmt::Vector start = *position;
    start.y += fn_800B2614(m_vehicle);
    heading = target.m_position - start;
    fn_801A3EA0(&heading);
    float r = 0.0f;
    float theta = 0.0f;
    rmt::CartesianToPolar(heading.z, heading.x, &r, &theta);
    theta = BurnsRadToDeg(theta);
    fn_800B2950(m_vehicle, &start, theta);
    int index = m_vehicle->GetPlayerIndex();
    lbl_80269D84.TriggerEvent(0x45, &index);
}

// 0x800BA5D0
void BurnsDriverAi::Hit(BurnsCollisionObject* object, float impulse) {
    object->Hit(impulse);
}

// 0x800BA600
// @rename 0x800BA600 __sinit_BurnsDriverAi_cpp
