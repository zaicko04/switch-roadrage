// The TripManager TU: .text 0x800978BC-0x8009AD20, .data 0x80213C00-0x802144D0 (see
// game/TripManager.h).
#include "game/TripManager.h"
#include "game/DrawPassenger.h"
#include "game/CGameSettings.h"
#include "game/GameLoopInfo.h"
#include "game/CGameTimer.h"
#include "game/CNavManager.h"
#include "game/cGridManager.h"
#include "game/cViewDisplay.h"
#include "game/CellObject.h"

extern "C" int sprintf(char* buf, const char* fmt, ...);

#include "msl/math.h"

// TODO(header): MSL C library
extern "C" void fn_800FF944(unsigned int seed); // srand
extern "C" int fn_800FF94C();                   // rand
// end TODO(header)

// TODO(header): the console (variable/function registration and the config file parser)
struct TripConsole {
    unsigned char m_pad0[0x154];
};
extern "C" void fn_8011FC90(TripConsole* console);              // ctor
extern "C" void fn_8011FE84(TripConsole* console, short flags); // dtor
extern "C" void fn_80120028(TripConsole* console, const char* type, const char* name,
                            void* var); // add variable
extern "C" void fn_80120760(TripConsole* console, const char* name, void* func, const char* args,
                            int a, int b); // add function
extern "C" void fn_801205E8(TripConsole* console, const char* file); // execute file
// end TODO(header)

// TODO(header): pure3d inventory (tEntityTable iterator, sections, safe entity casts)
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

class tEntityTable;
struct tEntityTableIterator {
    unsigned char m_pad0[0x8];
};
extern "C" void fn_801471C8(tEntityTableIterator* self, tEntityTable* table); // ctor
extern "C" void fn_801471E8(tEntityTableIterator* self, short flags);         // dtor
extern "C" tEntity* fn_8014723C(tEntityTableIterator* self);                  // First
extern "C" tEntity* fn_80147264(tEntityTableIterator* self);                  // Next
// The iterator's real (inline-constructed, out-of-line destroyed) form.
struct EntityIterator : tEntityTableIterator {
    EntityIterator(tEntityTable* table) { fn_801471C8(this, table); }
    ~EntityIterator() { fn_801471E8(this, -1); }
};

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

    unsigned char m_pad4[0x8];
    int m_current;                 // 0xC
    unsigned char m_pad10[0x48];
    tEntityTable* m_sections[1];   // 0x58
};
extern "C" void fn_80150674(tInventory* inventory, const char* section); // PushSection
extern "C" void fn_80150754(tInventory* inventory);                      // PopSection

struct tContext {
    tInventory* m_inventory; // 0x0
};
extern "C" tContext** fn_801402F0(); // p3d::context
inline tInventory* p3dInventory() { return (*fn_801402F0())->m_inventory; }

template <class T>
inline T* p3dFind(const char* name) {
    tInventory* inventory = p3dInventory();
    return inventory->Find<T>(name);
}
template <class T>
inline T* p3dFindUID(unsigned long long uid) {
    return p3dInventory()->FindUID<T>(uid);
}

class tSkeleton : public tEntity {
public:
    unsigned char m_pad10[0x4];
    tAIDrawData* m_unk14; // 0x14
};
// end TODO(header)

// TODO(header): locators (game/Locator*.cpp): the trigger flags / volume and the pickup data
struct TripLocatorVolume {
    unsigned char m_pad0[0x8];
    int m_unk8; // 0x8
};
struct TripLocatorData {
    unsigned char m_pad0[0x10];
    int m_id;                     // 0x10 neighbourhood * 100 + number
    unsigned char m_pad14[0xC];
    unsigned int m_flags;         // 0x20 (bit 0: active)
    unsigned char m_pad24[0xC];
    TripLocatorVolume* m_volume;  // 0x30
    unsigned char m_pad34[0x5C];
    unsigned int m_numDropoffs;   // 0x90
    int m_dropoff;                // 0x94 the chosen dropoff
    Passenger* m_passenger;       // 0x98 the passenger waiting here
    int m_time;                   // 0x9C seconds
};
inline TripLocatorData* TL(Locator* locator) { return (TripLocatorData*)locator; }
class LocatorTyped : public tEntity {
public:
    virtual unsigned int GetType(); // 0xC
};
class DropoffLocator : public TimedTriggerLocator {};
extern "C" unsigned long long fn_800A6A28(TriggerLocator* pickup, unsigned int i); // dropoff uid
extern "C" int fn_800A6AD8(DropoffLocator* dropoff); // dropoff kind
// end TODO(header)

// TODO(header): Passenger fields 0xD8 / 0xD9 (highlight flags)
struct PassengerFlags {
    unsigned char m_pad0[0xD8];
    bool m_unkD8; // 0xD8
    bool m_unkD9; // 0xD9
};
inline PassengerFlags* PF(Passenger* passenger) { return (PassengerFlags*)passenger; }
// end TODO(header)

// TODO(header): Vehicle / AiVehicle (only the player index and the ride-goal flag)
class Vehicle : public EventListener {
public:
    unsigned char m_pad8[0x10C];
    int m_player;   // 0x114
    int GetPlayerIndex() { return m_player; }
};
class AiVehicle : public Vehicle {
public:
    unsigned char m_pad118[0x2CC];
    bool m_counted; // 0x3E4
};
struct TripCar {
    unsigned char m_pad0[0x394];
    float m_unk394; // 0x394
};
extern "C" float fn_800B4EA0(NavVehicle* vehicle); // speed
// end TODO(header)

// TODO(header): PhizObjectManager (game/PhizObjectManager.h clashes with tMoveableObject.h)
class PhizObjectManager {
public:
    void RemoveMoveable(tMoveableObject* object);
};
struct NavPlayerPhiz {
    unsigned char m_pad0[0x14];
    PhizObjectManager* m_phiz; // 0x14
};
inline PhizObjectManager* GetPhiz(NavPlayer* player) {
    return ((NavPlayerPhiz*)player)->m_phiz;
}
// end TODO(header)

// TODO(header): the AI cars (lbl_8026AE20, stride 0x38)
struct TripAiCar {
    unsigned char m_pad0[0xC];
    Vehicle* m_vehicle;          // 0xC
    unsigned char m_pad10[0x4];
    PhizObjectManager* m_phiz;   // 0x14
    unsigned char m_pad18[0x20];
};
extern "C" TripAiCar lbl_8026AE20[2];
// end TODO(header)

// TODO(header): per-player trigger volume tracking (lbl_8026AE9C, stride 0x158)
struct PlayerTriggers {
    unsigned char m_pad0[0x158];
};
struct TripTrigger {
    unsigned char m_pad0[0x10];
    PickupLocator* m_locator; // 0x10
    PickupLocator* GetLocator() { return m_locator; }
};
extern "C" PlayerTriggers lbl_8026AE9C[2];
extern "C" bool fn_800A9738(PlayerTriggers* self, int volume);            // is inside
extern "C" TripTrigger* fn_800A976C(PlayerTriggers* self, unsigned int flags); // current trigger
extern "C" bool fn_800A7B34(TripTrigger* trigger);
// end TODO(header)

// TODO(header): MissionManager (lbl_8026A538) and the CTF manager (lbl_8026A4B8)
struct MissionManagerTrip {
    unsigned char m_pad0[0x10];
    unsigned long long m_mission; // 0x10 uid of the mission to start
    unsigned char m_pad18[0x18];
};
extern "C" MissionManagerTrip lbl_8026A538;
extern "C" void fn_8009E22C(MissionManagerTrip* self, PickupLocator* pickup);
extern "C" void fn_8009E27C(MissionManagerTrip* self, Passenger* passenger);
struct CtfManagerTrip {
    unsigned char m_pad0[0x40];
    int m_carrier; // 0x40
    unsigned char m_pad44[0x2C];
};
extern "C" CtfManagerTrip lbl_8026A4B8;
extern "C" NavPlayer* fn_8009B178(CtfManagerTrip* self);
extern "C" Passenger* fn_8009B1A0(CtfManagerTrip* self);
// end TODO(header)

// TODO(header): DBLoader (game/DBLoader.h declares its own Task)
class CharacterDB {
public:
    int GetRidePref();
    bool GetDestination(int set, int i);
};
class DBLoader {
public:
    CharacterDB* GetCharacterDBPtr(int pos);
    bool fn_8000B5C8(int id);

    unsigned char m_pad0[0x128]; // size 0x128 (.bss)
};
extern "C" DBLoader lbl_8026A5A4;
// end TODO(header)

// TODO(header): globals of other TUs
extern "C" EventManager lbl_80269D84;
extern "C" GameLoop lbl_80269D14;
extern "C" CNavManager lbl_8026A9CC;
extern "C" cRenderEngine lbl_8026A700;
extern "C" cGridManager lbl_8026A92C;
extern "C" CGameTimer lbl_8026A41C;
extern "C" TripManager lbl_8026A434;
// Passenger TU statics
extern "C" float lbl_802A914C; // bigairtime
extern "C" float lbl_802A9150; // triptimeaveragetrip
extern "C" float lbl_802A9154; // triptimefasttrip
extern "C" float lbl_802A9158; // goingwrongwaytime
extern "C" float lbl_802A915C; // cosine of the wrong-way angle tolerance
extern "C" float lbl_802A9160; // triptimebailoutwarning
extern "C" float lbl_802A9164; // triptimescalefactor
extern "C" float lbl_802A9168; // triptimebailout
extern "C" Vehicle* lbl_802A916C; // the car carrying the passenger
extern "C" float lbl_802A917C;    // trip time left (seconds)
extern "C" float lbl_802A9180;
extern "C" unsigned int lbl_802A918C; // time of the last jump
extern "C" bool lbl_802A91A8;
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

// The trip timer tables of one difficulty: every pickup adds game time and sets the trip time
// limit from the route distance to the destination, scaled by the factor of the interval the
// pickup count falls in.
struct TripTimerConfig {
    float m_gameScale[10];     // 0x0
    int m_gameInterval[10];    // 0x28
    int m_gameMin;             // 0x50
    int m_gameMax;             // 0x54
    float m_tripScale[10];     // 0x58
    int m_tripInterval[10];    // 0x80
    int m_tripMin;             // 0xA8
    int m_tripMax;             // 0xAC

    float GetGameScale(int n) {
        for (int i = 0; i < 10; i++) {
            if ((n -= m_gameInterval[i]) < 0) {
                return m_gameScale[i];
            }
        }
        return m_gameScale[9];
    }
    float GetTripScale(int n) {
        for (int i = 0; i < 10; i++) {
            if ((n -= m_tripInterval[i]) < 0) {
                return m_tripScale[i];
            }
        }
        return m_tripScale[9];
    }
};

static TripTimerConfig s_easy;
static TripTimerConfig s_normal;
static TripTimerConfig s_hard;

static int s_onePlayerBaseTime = 60000;
static float s_easyBaseTimeMultiplier = 1.25f;
static float s_normalBaseTimeMultiplier = 1.0f;
static float s_hardBaseTimeMultiplier = 0.75f;
static int s_safeCollisionGoal = 3;
static int s_destructiveCollisionGoal = 20;
static float s_destructiveCollisionGoalMultiplier = 1.0f;
static float s_stopSpeedThreshold = 5.0f;

static float s_dollarsPerSecondEasy;
static float s_dollarsPerSecondMedium;
static float s_dollarsPerSecondHard;
static float s_dollarsMultiplierEasy;
static float s_dollarsMultiplierMedium;
static float s_dollarsMultiplierHard;
static int s_tripBonusSlow;
static int s_tripBonusNormal;
static int s_tripBonusFast;
static int s_tripBonusSafe;
static int s_tripBonusRoadRage;
static int s_messageTimer;

// The context of the "is another passenger of this character near the pickup" grid query.
struct PickupQuery {
    int m_character;          // 0x0
    TriggerLocator* m_pickup; // 0x4
    Locator* m_destination;   // 0x8
    bool m_found;             // 0xC
};

inline CellObject* Cell(Passenger* passenger) {
    return passenger->m_cellObject;
}
inline int DrawId(Passenger* passenger) {
    return passenger->m_unk94;
}
inline Passenger* RemoveDraw(Passenger* passenger) {
    delete lbl_8026A700.m_playerViews[0]->Remove(DrawId(passenger));
    return passenger;
}

// UID helpers over tEntity::GetUID: the two spellings leave different stack temporaries; PickUp's
// frame needs one of each.
inline unsigned long long EntityUID(tEntity* entity) {
    return entity->GetUID();
}
inline unsigned long long GetUID(tEntity* entity) {
    unsigned long long uid = entity->GetUID();
    return uid;
}

// 0x800978BC
TripManager::TripManager()
    : m_passenger(0), m_rideType(0), m_style(0), m_goalCount(0), m_collisions(0), m_pickups(0),
      m_dropoffs(0), m_elapsed(0), m_removed(0), m_previous(0) {}

// 0x80097970
void TripManager::SetWrongWayAngle(float degrees) {
    lbl_802A915C = fn_80103310(0.017453292f * degrees);
}

// 0x8009799C
void TripManager::SetMission(const char* name) {
    lbl_80269DA4.m_unk4 = 5;
    lbl_8026A538.m_mission = fn_80146F38(name);
}

// 0x800979DC
void TripManager::LoadConfig() {
    TripConsole console;
    char easy[80];
    char normal[80];
    char hard[80];
    int i;

    fn_8011FC90(&console);
    for (i = 0; i < 10; i++) {
        sprintf(easy, "EasyGameTimerScale_%d", i);
        fn_80120028(&console, "float", easy, &s_easy.m_gameScale[i]);
        sprintf(easy, "EasyGameTimerInterval_%d", i);
        fn_80120028(&console, "int", easy, &s_easy.m_gameInterval[i]);
        fn_80120028(&console, "int", "EasyGameTimerMax", &s_easy.m_gameMax);
        fn_80120028(&console, "int", "EasyGameTimerMin", &s_easy.m_gameMin);
        sprintf(easy, "EasyTripTimerScale_%d", i);
        fn_80120028(&console, "float", easy, &s_easy.m_tripScale[i]);
        sprintf(easy, "EasyTripTimerInterval_%d", i);
        fn_80120028(&console, "int", easy, &s_easy.m_tripInterval[i]);
        fn_80120028(&console, "int", "EasyTripTimerMax", &s_easy.m_tripMax);
        fn_80120028(&console, "int", "EasyTripTimerMin", &s_easy.m_tripMin);
    }
    for (i = 0; i < 10; i++) {
        sprintf(normal, "NormalGameTimerScale_%d", i);
        fn_80120028(&console, "float", normal, &s_normal.m_gameScale[i]);
        sprintf(normal, "NormalGameTimerInterval_%d", i);
        fn_80120028(&console, "int", normal, &s_normal.m_gameInterval[i]);
        fn_80120028(&console, "int", "NormalGameTimerMax", &s_normal.m_gameMax);
        fn_80120028(&console, "int", "NormalGameTimerMin", &s_normal.m_gameMin);
        sprintf(normal, "NormalTripTimerScale_%d", i);
        fn_80120028(&console, "float", normal, &s_normal.m_tripScale[i]);
        sprintf(normal, "NormalTripTimerInterval_%d", i);
        fn_80120028(&console, "int", normal, &s_normal.m_tripInterval[i]);
        fn_80120028(&console, "int", "NormalTripTimerMax", &s_normal.m_tripMax);
        fn_80120028(&console, "int", "NormalTripTimerMin", &s_normal.m_tripMin);
    }
    for (i = 0; i < 10; i++) {
        sprintf(hard, "HardGameTimerScale_%d", i);
        fn_80120028(&console, "float", hard, &s_hard.m_gameScale[i]);
        sprintf(hard, "HardGameTimerInterval_%d", i);
        fn_80120028(&console, "int", hard, &s_hard.m_gameInterval[i]);
        fn_80120028(&console, "int", "HardGameTimerMax", &s_hard.m_gameMax);
        fn_80120028(&console, "int", "HardGameTimerMin", &s_hard.m_gameMin);
        sprintf(hard, "HardTripTimerScale_%d", i);
        fn_80120028(&console, "float", hard, &s_hard.m_tripScale[i]);
        sprintf(hard, "HardTripTimerInterval_%d", i);
        fn_80120028(&console, "int", hard, &s_hard.m_tripInterval[i]);
        fn_80120028(&console, "int", "HardTripTimerMax", &s_hard.m_tripMax);
        fn_80120028(&console, "int", "HardTripTimerMin", &s_hard.m_tripMin);
    }
    fn_80120760(&console, "goingwrongwayangletolerance", (void*)SetWrongWayAngle, "f", 0, 0);
    fn_80120760(&console, "setmission", (void*)SetMission, "s", 0, 0);
    fn_80120028(&console, "float", "bigairtime", &lbl_802A914C);
    fn_80120028(&console, "float", "triptimeaveragetrip", &lbl_802A9150);
    fn_80120028(&console, "float", "triptimefasttrip", &lbl_802A9154);
    fn_80120028(&console, "float", "goingwrongwaytime", &lbl_802A9158);
    fn_80120028(&console, "float", "triptimebailoutwarning", &lbl_802A9160);
    fn_80120028(&console, "float", "triptimescalefactor", &lbl_802A9164);
    fn_80120028(&console, "float", "triptimebailout", &lbl_802A9168);
    fn_80120028(&console, "int", "OnePlayerBaseTime", &s_onePlayerBaseTime);
    fn_80120028(&console, "float", "EasyBaseTimeMultiplier", &s_easyBaseTimeMultiplier);
    fn_80120028(&console, "float", "NormalBaseTimeMultiplier", &s_normalBaseTimeMultiplier);
    fn_80120028(&console, "float", "HardBaseTimeMultiplier", &s_hardBaseTimeMultiplier);
    fn_80120028(&console, "int", "SafeCollisionGoal", &s_safeCollisionGoal);
    fn_80120028(&console, "int", "DestructiveCollisionGoal", &s_destructiveCollisionGoal);
    fn_80120028(&console, "float", "DestructiveCollisionGoalMultiplier",
                &s_destructiveCollisionGoalMultiplier);
    fn_80120028(&console, "float", "DollarsPerSecondEasy", &s_dollarsPerSecondEasy);
    fn_80120028(&console, "float", "DollarsPerSecondMedium", &s_dollarsPerSecondMedium);
    fn_80120028(&console, "float", "DollarsPerSecondHard", &s_dollarsPerSecondHard);
    fn_80120028(&console, "float", "DollarsMultiplierEasy", &s_dollarsMultiplierEasy);
    fn_80120028(&console, "float", "DollarsMultiplierMedium", &s_dollarsMultiplierMedium);
    fn_80120028(&console, "float", "DollarsMultiplierHard", &s_dollarsMultiplierHard);
    fn_80120028(&console, "int", "TripBonusSlow", &s_tripBonusSlow);
    fn_80120028(&console, "int", "TripBonusNormal", &s_tripBonusNormal);
    fn_80120028(&console, "int", "TripBonusFast", &s_tripBonusFast);
    fn_80120028(&console, "int", "TripBonusSafe", &s_tripBonusSafe);
    fn_80120028(&console, "int", "TripBonusRoadRage", &s_tripBonusRoadRage);
    fn_80120028(&console, "float", "StopSpeedThreshold", &s_stopSpeedThreshold);
    fn_801205E8(&console, "trip.cfg");
    fn_8011FE84(&console, -1);
}

// 0x80097FD8
void TripManager::Init() {
    lbl_80269D84.AddListener(this, 0x18, 0);
    lbl_80269D84.AddListener(this, 0x1C, 0);
    lbl_80269D84.AddListener(this, 0x1A, 0);
    lbl_80269D84.AddListener(this, 0x1B, 0);
    lbl_80269D84.AddListener(this, 0x19, 0);
    lbl_80269D84.AddListener(this, 0x1D, 0);
    lbl_80269D84.AddListener(this, 0x20, 0);
    lbl_80269D84.AddListener(this, 0x39, 0);
    lbl_80269D84.AddListener(this, 0xB, 0);
    lbl_80269D84.AddListener(this, 0xC, 0);
    lbl_80269D84.AddListener(this, 0x9, 0);
    lbl_80269D84.AddListener(this, 0x14, 0);
    lbl_80269D84.AddListener(this, 0x13, 0);
    lbl_80269D84.AddListener(this, 0x1E, 0);
    lbl_80269D84.AddListener(this, 0x25, 0);
    lbl_80269D84.AddListener(this, 0x23, 0);
    lbl_80269D84.AddListener(this, 0x51, 0);
    lbl_80269D84.AddListener(this, 0x50, 0);
    lbl_80269D84.AddListener(this, 0x2C, 0);
}

// 0x800982A8
TripManager::~TripManager() {}

// 0x80098358
void TripManager::OnUpdate(FlowServer* server, int id, unsigned int elapsed, unsigned int frame,
                           unsigned int mask, int userData) {
    m_elapsed += elapsed;
    if ((unsigned char)frame && lbl_80269DA4.m_unk4 != 4) {
        switch (lbl_80269DA4.fn_80017A8C(2)) {
        case false:
            Update(server, id, m_elapsed, mask, userData);
            m_elapsed = 0;
            break;
        }
    }
}

// 0x800983F0
// NONMATCHING: stack frame 0x40 smaller and the register numbering is shifted by one (the original keeps &m_unk4 in r24)
void TripManager::OnEnter(FlowServer* server, int id, unsigned int oldState,
                          unsigned int newState, int userData) {
    if (lbl_80269DA4.fn_80017A8C(2) || lbl_80269DA4.m_unk4 == 4) {
        if (!(oldState & 0x13F0) && (newState & 0x13F0)) {
            m_state = 0;
        }
        return;
    }
    if (!(oldState & 0x13F0) && (newState & 0x13F0)) {
        m_state = 0;
        lbl_802A9180 = p3dFind<tSkeleton>("apu")->m_unk14->m_unk224;
        Passenger::InitStatics();
        LoadConfig();
        m_state = 0;
        if (lbl_80269DA4.m_unk4 != 5) {
            StartGame();
        }
    }
    if ((oldState & 0x100) && (newState & 0x20)) {
        fn_80080514(m_passenger, 10, m_passenger, 0, 0);
    }
}

// 0x80098528
void TripManager::OnLeave(FlowServer* server, int id, unsigned int oldState,
                          unsigned int newState, int userData) {
    int mode = lbl_80269DA4.m_unk4;
    if (mode != 4 && (oldState & 0x13F0) && !(newState & 0x13F0) && mode != 5) {
        EndGame();
    }
}

// 0x80098574
// NONMATCHING: stack frame 0x20 smaller; this/data/settings registers permuted and case 0x19 keeps &pos in a register
void TripManager::HandleEvent(int id, void* data, unsigned int userData) {
    if (lbl_80269DA4.m_unk4 == 4) {
        if (id == 0x2C) {
            m_state = 4;
        }
        return;
    }
    switch (id) {
    case 0x18: {
        m_state = 1;
        Passenger* passenger = *(Passenger**)data;
        fn_80080514(passenger, 8, passenger, 0, 0);
        break;
    }
    case 0x1A:
        if (m_passenger) {
            fn_80080514(m_passenger, 0x1B, m_passenger, 0, 0);
        }
        break;
    case 0x1B:
        if (m_passenger) {
            fn_80080514(m_passenger, 0x1A, m_passenger, 0, 0);
        }
        break;
    case 0x1C: {
        if (m_state != 4) {
            m_state = 3;
        }
        Passenger* passenger = *(Passenger**)data;
        fn_80080514(passenger, 9, passenger, 0, 0);
        break;
    }
    case 0x19: {
        m_state = 2;
        rmt::Vector pos;
        for (Passenger** it = m_passengers.begin(); it != m_passengers.end(); it++) {
            Passenger* passenger = *it;
            if (passenger != m_passenger && passenger != m_previous) {
                pos = *passenger->GetPosition();
                lbl_8026A92C.Add(passenger->m_cellObject, &pos);
            }
        }
        lbl_80269D14.PopState(true);
        break;
    }
    case 0x1E: {
        Passenger* passenger = *(Passenger**)data;
        if (m_state == 0) {
            PF(passenger)->m_unkD8 = PF(passenger)->m_unkD9 = false;
        }
        ReplacePassenger(passenger, (TriggerLocator*)passenger->GetPickup());
        break;
    }
    case 0x1D: {
        for (Passenger** it = m_passengers.begin(); it != m_passengers.end(); it++) {
            Passenger* passenger = *it;
            int i;
            for (i = 0; i < lbl_80269DA4.fn_8001825C(); i++) {
                GetPhiz(&lbl_8026AA48[i])->RemoveMoveable(passenger);
            }
            for (i = 0; i < 2; i++) {
                if (lbl_8026AE20[i].m_phiz) {
                    lbl_8026AE20[i].m_phiz->RemoveMoveable(passenger);
                }
            }
            lbl_8026A92C.Remove(Cell(passenger));
        }
        if (m_state != 4) {
            m_state = 0;
        }
        m_lastCharacter = m_passenger->GetCharacter();
        m_previous = m_passenger;
        m_passenger = 0;
        if (lbl_80269DA4.m_unk4 != 5) {
            ShowPickups(true);
        }
        lbl_80269D14.PopState(true);
        break;
    }
    case 0x20: {
        for (Passenger** it = m_passengers.begin(); it != m_passengers.end(); it++) {
            Passenger* passenger = *it;
            int i;
            for (i = 0; i < lbl_80269DA4.fn_8001825C(); i++) {
                GetPhiz(&lbl_8026AA48[i])->RemoveMoveable(passenger);
            }
            for (i = 0; i < 2; i++) {
                if (lbl_8026AE20[i].m_phiz) {
                    lbl_8026AE20[i].m_phiz->RemoveMoveable(passenger);
                }
            }
            lbl_8026A92C.Remove(Cell(passenger));
        }
        if (m_state != 4) {
            m_state = 0;
        }
        TL(m_passenger->GetDestination())->m_flags &= ~1;
        ReplacePassenger(m_passenger, (TriggerLocator*)m_passenger->GetPickup());
        m_lastCharacter = m_passenger->GetCharacter();
        PF(m_passenger)->m_unkD9 = false;
        PF(m_passenger)->m_unkD8 = false;
        m_passenger = 0;
        ShowPickups(true);
        break;
    }
    case 0x39:
        m_state = 4;
        if (lbl_80269DA4.m_unk4 != 5) {
            *(int*)&lbl_80269DA4.m_pad6C[0] = fn_80018A7C() - m_startTime;
            *(int*)&lbl_80269DA4.m_pad6C[4] = m_collisions;
            lbl_80269D14.ResetState(0x200, true);
        }
        break;
    case 0x50:
    case 0x51:
        m_state = 4;
        break;
    case 0xB:
        if (m_state != 4) {
            Vehicle* vehicle = *(Vehicle**)data;
            if (vehicle == 0 || vehicle->GetPlayerIndex() == GetPlayer()) {
                if (m_rideType == 3) {
                    m_goalCount++;
                }
                m_collisions++;
            }
        }
        break;
    case 0xC:
        if (m_state != 4) {
            Vehicle* vehicle = *(Vehicle**)data;
            if (vehicle == 0 || vehicle->GetPlayerIndex() == GetPlayer()) {
                if (m_rideType == 2) {
                    m_goalCount++;
                }
                m_collisions++;
            }
        }
        break;
    case 0x9:
        if (m_state != 4) {
            Vehicle** vehicles = (Vehicle**)data;
            if (vehicles[0]->GetPlayerIndex() == GetPlayer() || vehicles[1]->GetPlayerIndex() == GetPlayer()) {
                if (m_rideType == 2) {
                    AiVehicle* ai = dynamic_cast<AiVehicle*>(vehicles[0]);
                    if (ai && !ai->m_counted) {
                        m_goalCount++;
                        m_collisions++;
                        ai->m_counted = true;
                    }
                    ai = dynamic_cast<AiVehicle*>(vehicles[1]);
                    if (ai && !ai->m_counted) {
                        m_goalCount++;
                        m_collisions++;
                        ai->m_counted = true;
                    }
                }
            }
        }
        break;
    case 0x14:
        if (((Vehicle*)data)->GetPlayerIndex() == GetPlayer() && m_passenger) {
            fn_80080514(m_passenger, 0x13, m_passenger, 0, 0);
        }
        lbl_802A918C = fn_80018A7C();
        break;
    case 0x13:
        if (((Vehicle*)data)->GetPlayerIndex() == GetPlayer() && m_passenger) {
            fn_80080514(m_passenger, 0x14, m_passenger, 0, 0);
        }
        if ((float)(fn_80018A7C() - lbl_802A918C) > 1000.0f * lbl_802A914C && data) {
            int player = ((Vehicle*)data)->m_player;
            lbl_80269D84.TriggerEvent(0x24, &player);
        }
        break;
    case 0x23:
        if (GetPlayer() == *(int*)data) {
            Passenger* passenger = lbl_8026A434.GetPassenger();
            fn_80080514(passenger, 0x19, passenger, 0, 0);
        }
        break;
    case 0x25:
        GetPlayer();
        break;
    }
}

// 0x80098CBC
void TripManager::StartGame() {
    fn_800FF944(fn_80018A7C());
    lbl_8026A700.CreatePlayerView(0);
    InitCharacters();
    SpawnPassengers();
    unsigned int time = s_onePlayerBaseTime;
    switch (lbl_80269DA4.m_unkC) {
    case 0:
        time = s_easyBaseTimeMultiplier * s_onePlayerBaseTime;
        m_dollarsPerSecond = s_dollarsPerSecondEasy;
        m_dollarsMultiplier = s_dollarsMultiplierEasy;
        break;
    case 1:
        time = s_normalBaseTimeMultiplier * s_onePlayerBaseTime;
        m_dollarsPerSecond = s_dollarsPerSecondMedium;
        m_dollarsMultiplier = s_dollarsMultiplierMedium;
        break;
    case 2:
        time = s_hardBaseTimeMultiplier * s_onePlayerBaseTime;
        m_dollarsPerSecond = s_dollarsPerSecondHard;
        m_dollarsMultiplier = s_dollarsMultiplierHard;
        break;
    }
    lbl_8026A41C.m_time = time;
    lbl_8026A41C.m_countDown = true;
    if (lbl_80269DA4.m_unk4 != 3) {
        lbl_8026A41C.m_running = true;
    }
    lbl_80269DA4.m_unk1C = 0;
    m_money = 0.0f;
    m_state = 0;
    m_collisions = 0;
    m_pickups = 0;
    m_dropoffs = 0;
    m_startTime = fn_80018A7C();
    m_passenger = 0;
    m_lastCharacter = -1;
}

// 0x80098E64
void TripManager::EndGame() {
    for (unsigned int i = 0; i < m_passengers.size(); i++) {
        Passenger* passenger = m_passengers[i];
        fn_8015A4C0(RemoveDraw(passenger));
    }
    m_passengers.clear();
    m_characters.clear();
    lbl_8026A41C.m_running = false;
    m_passenger = 0;
}

// 0x80098F10
// NONMATCHING: stack frame 0x18 smaller and the registers shifted by one (original keeps `this` in r31 and the pickup index unscaled)
void TripManager::SpawnPassengers() {
    tInventory* inventory = p3dInventory();
    fn_80150674(inventory, "Locators");
    EntityIterator it(inventory->m_sections[inventory->m_current]);
    tEntity* entity = fn_8014723C(&it);
    std::vector<PickupLocator*> pickups;
    int count = 0;
    for (; entity; entity = fn_80147264(&it)) {
        if (dynamic_cast<Locator*>(entity)) {
            count++;
        }
    }
    pickups.reserve(count);
    for (entity = fn_8014723C(&it); entity; entity = fn_80147264(&it)) {
        Locator* locator = dynamic_cast<Locator*>(entity);
        if (locator && ((LocatorTyped*)locator)->GetType() == 0x10) {
            pickups.push_back(dynamic_cast<PickupLocator*>(locator));
        }
    }
    fn_80150754(inventory);
    m_passengers.reserve(pickups.size());
    while (pickups.size()) {
        unsigned int index = fn_800FF94C() % pickups.size();
        PickupLocator* pickup = pickups[index];
        PickupQuery query;
        query.m_pickup = pickup;
        query.m_found = true;
        int tries = 0;
        int slot;
        rmt::Vector& position = pickup->m_position;
        do {
            query.m_destination = ChooseDestination(pickup);
            slot = ChooseCharacter(pickup);
            query.m_character = m_characters[slot].m_character;
            query.m_found = false;
            lbl_8026A92C.ForEach(0x10, CheckPickup, &query, false, 0, position.x, position.z,
                                 250.0f);
            tries++;
        } while (query.m_found == true && tries < 5);
        m_characters[slot].m_count++;
        Passenger* passenger = new Passenger(query.m_character);
        AddPassenger(passenger, pickup, query.m_destination);
        TL(pickup)->m_flags |= 1;
        pickups.erase(pickups.begin() + index);
    }
}

// 0x800991C4
void TripManager::AddPassenger(Passenger* passenger, TriggerLocator* pickup,
                               Locator* destination) {
    passenger->Reset(pickup, destination);
    passenger->AddRef();
    m_passengers.push_back(passenger);
    int unused; // frame filler
    DrawPassenger* draw = new DrawPassenger(passenger);
    cViewDisplay* view = lbl_8026A700.m_playerViews[0];
    passenger->m_unk94 = view->Add(draw, 0xC, 0x13F0);
}

inline tSafeEntityCasterBase::tSafeEntityCasterBase() {}

// 0x80099274
// NONMATCHING: stack frame 0x40 smaller and the registers shifted by one; the logic matches
DropoffLocator* TripManager::ChooseDestination(TriggerLocator* pickup) {
    DropoffLocator* dropoffs[32];
    int neighbourhood = TL(pickup)->m_id / 100;
    unsigned int count = TL(pickup)->m_numDropoffs;
    int current = lbl_80269DA4.m_unk18;
#ifdef PORT
    if (port_world() && port_world_zone() >= 0) {
        current = port_world_zone(); // PORT_WORLD: the location the player is in now
    }
#endif
    int next = current + 1;
    if (next == 6) {
        next = 0;
    }
    int numHome = 0;
    int numNext = 0;
    int lastNext = -2;
    unsigned int i;
    for (i = 0; i < count; i++) {
        fn_80150674(p3dInventory(), "Locators");
        dropoffs[i] = p3dFindUID<DropoffLocator>(fn_800A6A28(pickup, i));
        fn_80150754(p3dInventory());
        int kind = fn_800A6AD8(dropoffs[i]);
        if (kind == 1) {
            numHome++;
        } else if (kind == 2) {
            lastNext = i;
            numNext++;
        }
    }
    int index = -2;
    if (numHome == 1) {
        do {
            index = fn_800FF94C() % count;
        } while (fn_800A6AD8(dropoffs[index]) == 1);
    } else if (numNext == 1) {
        if (neighbourhood == next) {
            index = lastNext;
        } else {
            do {
                index = fn_800FF94C() % count;
            } while (fn_800A6AD8(dropoffs[index]) == 2);
        }
    } else if (numHome == 0 && numNext == 0) {
        index = fn_800FF94C() % count;
    }
    TL(pickup)->m_dropoff = index;
    return dropoffs[index];
}

// 0x80099464
// NONMATCHING: stack frame 0x50 smaller (unexplained inline locals); code otherwise identical
void TripManager::Update(FlowServer* server, int id, unsigned int elapsed, unsigned int mask,
                         int userData) {
    for (Passenger** it = m_passengers.begin(); it != m_passengers.end(); it++) {
        (*it)->Update(elapsed);
    }
    switch (m_state) {
    case 0:
        if (fn_800B4EA0(lbl_8026AA48[0].m_vehicle) < s_stopSpeedThreshold) {
            TripTrigger* trigger = fn_800A976C(&lbl_8026AE9C[0], 0x10);
            if (trigger && fn_800A7B34(trigger)) {
                PickUp(trigger->GetLocator());
            }
        }
        break;
    case 2:
        m_tripTime += elapsed;
        if (lbl_80269DA4.m_unk4 != 5) {
            m_money += (m_dollarsPerSecond / 1000.0f) * elapsed;
            unsigned int dollars = m_money;
            lbl_80269DA4.m_unk1C += dollars;
            m_money -= dollars;
        }
        if (!(fn_800B4EA0(lbl_8026AA48[0].m_vehicle) > s_stopSpeedThreshold) &&
            fn_800A9738(&lbl_8026AE9C[0], TL(m_passenger->GetDestination())->m_volume->m_unk8)) {
            DropOff(m_passenger);
        }
        break;
    case 1:
        s_messageTimer += elapsed;
        if (s_messageTimer > 7000) {
            Passenger* passenger = m_passenger;
            lbl_80269D84.TriggerEvent(0x19, &passenger);
            fn_80080514(m_passenger, 0x21, m_passenger, 0, 0);
            s_messageTimer = 0;
        }
        break;
    case 3:
        s_messageTimer += elapsed;
        if (s_messageTimer > 7000) {
            fn_80080514(m_passenger, 0x11, m_passenger, 0, 0);
            fn_80080514(m_passenger, 0xE, m_passenger, 0, 0);
            s_messageTimer = 0;
        }
        break;
    case 4:
        break;
    }
    if (m_removed) {
        int i;
        for (i = 0; i < lbl_80269DA4.fn_8001825C(); i++) {
            GetPhiz(&lbl_8026AA48[i])->RemoveMoveable(m_removed);
        }
        for (i = 0; i < 2; i++) {
            if (lbl_8026AE20[i].m_phiz) {
                lbl_8026AE20[i].m_phiz->RemoveMoveable(m_removed);
            }
        }
        lbl_8026A92C.Remove(Cell(m_removed));
        RemoveDraw(m_removed);
        fn_8015A4C0(m_removed);
        m_removed = 0;
    }
}

// 0x800997C4
void TripManager::PickUp(PickupLocator* pickup) {
    m_passenger = TL(pickup)->m_passenger;
    int mode = lbl_80269DA4.m_unk4;
    if (mode == 3) {
        lbl_802A91A8 = false;
    }
    if (mode == 5) {
        fn_8009E22C(&lbl_8026A538, pickup);
        return;
    }
    m_pickups++;
    int base = TL(pickup)->m_time * 1000;
    TripTimerConfig* config;
    switch (lbl_80269DA4.m_unkC) {
    case 0:
        config = &s_easy;
        break;
    case 1:
        config = &s_normal;
        break;
    case 2:
        config = &s_hard;
        break;
    default:
        config = &s_normal;
        break;
    }
    float distance = lbl_8026A9CC.GetDistance(EntityUID(pickup),
                                              GetUID(m_passenger->GetDestination()), false);
    int time = distance * config->GetGameScale(m_pickups);
    time += base;
    if (time < config->m_gameMin) {
        time = config->m_gameMin;
    } else if (time > config->m_gameMax) {
        time = config->m_gameMax;
    }
    lbl_8026A41C.m_time += time;
    int tripTime = distance * config->GetTripScale(m_pickups);
    tripTime += base;
    if (tripTime < config->m_tripMin) {
        tripTime = config->m_tripMin;
    } else if (tripTime > config->m_tripMax) {
        tripTime = config->m_tripMax;
    }
    Passenger::SetTimeLimit(tripTime);
    if (tripTime > (int)lbl_8026A41C.m_time) {
        lbl_8026A41C.m_time = tripTime;
    }
    ShowPickups(false);
    TL(m_passenger->GetDestination())->m_flags |= 1;
    if (m_pickups % 3 == 0) {
        switch (lbl_8026A5A4.GetCharacterDBPtr(m_passenger->GetCharacter())->GetRidePref()) {
        case 0:
            m_rideType = 2;
            break;
        case 1:
            m_rideType = 3;
            break;
        case 2:
            if (fn_800FF94C() % 2 == 0) {
                m_rideType = 2;
            } else {
                m_rideType = 3;
            }
            break;
        }
    } else {
        m_rideType = 1;
    }
    m_goalCount = 0;
    m_style = 0;
    for (int i = 0; i < 2; i++) {
        TripAiCar* car = &lbl_8026AE20[i];
        AiVehicle* ai = dynamic_cast<AiVehicle*>(car->m_vehicle);
        if (ai) {
            ai->m_counted = false;
        }
    }
    if (m_rideType == 2) {
        m_goal = s_safeCollisionGoal;
    } else if (m_rideType == 3) {
        m_goal = distance * (s_destructiveCollisionGoal * s_destructiveCollisionGoalMultiplier) /
                 1000.0f;
    }
    ((TripCar*)lbl_8026AA48[0].m_vehicle)->m_unk394 = 0.0f;
    m_money = 0.0f;
    m_tripTime = 0;
    s_messageTimer = 0;
    UpdateHighlights();
    Passenger* passenger = m_passenger;
    lbl_80269D84.TriggerEvent(0x18, &passenger);
    lbl_80269D14.PushState(0x80, true);
}

// 0x80099BEC
void TripManager::DropOff(Passenger* passenger) {
    if (lbl_80269DA4.m_unk4 == 5) {
        fn_8009E27C(&lbl_8026A538, passenger);
        return;
    }
    m_dropoffs++;
    TL(passenger->GetDestination())->m_flags &= ~1;
    m_fare = (unsigned int)(m_dollarsMultiplier * (lbl_802A917C * m_dollarsPerSecond));
    m_bonus = 0;
    if (m_rideType == 3) {
        if (m_goalCount >= m_goal) {
            m_style = 1;
            m_bonus = s_tripBonusRoadRage;
            m_rating = 5;
        }
    } else if (m_rideType == 2) {
        if (m_goalCount < m_goal) {
            m_style = 2;
            m_bonus = s_tripBonusSafe;
            m_rating = 5;
        }
    }
    if (m_bonus == 0) {
        switch (Passenger::GetRating()) {
        case 0:
            m_style = 3;
            m_bonus = s_tripBonusFast;
            m_rating = 3;
            break;
        case 1:
            m_style = 4;
            m_bonus = s_tripBonusNormal;
            m_rating = 1;
            break;
        case 2:
            m_style = 5;
            m_bonus = s_tripBonusSlow;
            m_rating = 0;
            break;
        }
    }
    Passenger* dropped = passenger;
    lbl_80269D84.TriggerEvent(0x1C, &dropped);
    lbl_80269D14.PushState(0x100, true);
    s_messageTimer = 0;
}

// 0x80099DB4
// NONMATCHING: stack frame 8 smaller, query field offsets +4, a `mr r5,r3` copy of the destination and the slot/position registers swapped
void TripManager::ReplacePassenger(Passenger* passenger, TriggerLocator* pickup) {
    if (lbl_80269DA4.m_unk4 == 5) {
        return;
    }
    int slot;
    PickupQuery query;
    rmt::Vector& position = pickup->m_position;
    query.m_pickup = pickup;
    query.m_found = true;
    int tries = 0;
    do {
        query.m_destination = ChooseDestination(pickup);
        slot = ChooseCharacter(pickup);
        query.m_character = m_characters[slot].m_character;
        if (query.m_character != passenger->GetCharacter()) {
            query.m_found = false;
            lbl_8026A92C.ForEach(0x10, CheckPickup, &query, false, 0, position.x, position.z,
                                 250.0f);
        }
        tries++;
    } while (query.m_found == true && tries < 5);
    m_characters[slot].m_count++;
    if (query.m_character != passenger->GetCharacter()) {
        Passenger* replacement = new Passenger(query.m_character);
        replacement->AddRef();
        replacement->Reset(pickup, query.m_destination);
        DrawPassenger* draw = new DrawPassenger(replacement);
        cViewDisplay* view = lbl_8026A700.m_playerViews[0];
        replacement->m_unk94 = view->Add(draw, 0xC, 0x13F0);
        for (unsigned int i = 0; i < m_passengers.size(); i++) {
            if (m_passengers[i] == passenger) {
                m_passengers[i] = replacement;
                break;
            }
        }
        m_removed = passenger;
        if (m_state != 2 && m_state != 1) {
            TL(pickup)->m_flags |= 1;
        }
    } else {
        passenger->Place(pickup, query.m_destination);
    }
}

// 0x80099FE8
// NONMATCHING: stack frame 0x10 smaller and `cmpw r3,r0` operand order not reproduced
void TripManager::ShowPickups(bool show) {
    for (Passenger** it = m_passengers.begin(); it < m_passengers.end(); it++) {
        Passenger* passenger = *it;
        Locator* pickup = passenger->GetPickup();
        if (show == true) {
            if (passenger->GetCharacter() != m_lastCharacter) {
                TL(pickup)->m_flags |= 1;
            } else {
                TL(pickup)->m_flags &= ~1;
            }
        } else {
            TL(pickup)->m_flags &= ~1;
        }
    }
}

// 0x8009A0A8
// NONMATCHING: stack frame 0x10 smaller
void TripManager::UpdateHighlights() {
    if (lbl_80269DA4.m_unk4 == 5) {
        return;
    }
    for (Passenger** it = m_passengers.begin(); it < m_passengers.end(); it++) {
        Passenger* passenger = *it;
        int character = passenger->GetCharacter();
        if (character == m_passenger->GetCharacter() && passenger != m_passenger) {
            PF(passenger)->m_unkD8 = PF(passenger)->m_unkD9 = false;
        }
        if (character == m_lastCharacter) {
            PF(passenger)->m_unkD8 = PF(passenger)->m_unkD9 = true;
        }
    }
}

// 0x8009A188
int TripManager::GetDestinationId() {
    return m_passenger->GetDestination()->m_unk10;
}

// 0x8009A1BC
Passenger* TripManager::GetPassenger() {
    if (lbl_80269DA4.m_unk4 == 4) {
        return fn_8009B1A0(&lbl_8026A4B8);
    }
    return m_passenger;
}

// 0x8009A200
NavPlayer* TripManager::GetCarrier() {
    if (lbl_80269DA4.m_unk4 == 4) {
        return fn_8009B178(&lbl_8026A4B8);
    }
    int player = GetPlayer();
    if (player >= 0) {
        return &lbl_8026AA48[player];
    }
    return 0;
}

// 0x8009A264
int TripManager::GetPlayer() {
    if (lbl_80269DA4.m_unk4 == 4) {
        return lbl_8026A4B8.m_carrier;
    }
    if (m_passenger && lbl_802A916C) {
        return lbl_802A916C->m_player;
    }
    return -1;
}

// 0x8009A2B0
void TripManager::InitCharacters() {
    int characters[29] = {
        0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22,
        24, 25, 26, 27, 28, 29,
    };
    m_characters.reserve(29);
    for (int i = 0; i < 29; i++) {
        int character = characters[i];
        if (!lbl_8026A5A4.fn_8000B5C8(character)) {
            CharacterSlot slot;
            slot.m_character = character;
            slot.m_count = 0;
            m_characters.push_back(slot);
        }
    }
}

// 0x8009A368
// NONMATCHING: m_characters[i] indexing gives add+lwz instead of lwzx and the push_back temporary sits 4 bytes higher
int TripManager::ChooseCharacter(TriggerLocator* pickup) {
    int set = pickup->m_unk10 / 100;
    int index = pickup->m_unk10 % 100 - 1;
    std::vector<int> candidates;
    candidates.reserve(m_characters.size());
    for (unsigned int i = 0; i < m_characters.size(); i++) {
        if (lbl_8026A5A4.GetCharacterDBPtr(m_characters[i].m_character)->GetDestination(set,
                                                                                       index)) {
            candidates.push_back(i);
        }
    }
    int count = candidates.size();
    if (count > 0) {
        int fewest = 999999;
        for (int k = 0; k < count; k++) {
            if (m_characters[candidates[k]].m_count <= fewest) {
                fewest = m_characters[candidates[k]].m_count;
            }
        }
        int chosen;
        do {
            chosen = candidates[fn_800FF94C() % count];
        } while (fewest != m_characters[chosen].m_count);
        return chosen;
    }
    return fn_800FF94C() % m_characters.size();
}

// 0x8009A4EC
bool TripManager::fn_8009A4EC() {
    if (m_pickups > 15) {
        return true;
    }
    return false;
}

// 0x8009A508
// NONMATCHING: stack frame 0x10 smaller and the first two float subtractions are scheduled differently
void TripManager::CheckPickup(void* context, CellObject* object) {
    PickupQuery* query = (PickupQuery*)context;
    PickupLocator* pickup = (PickupLocator*)object->m_object;
    if (pickup != query->m_pickup && (TL(pickup)->m_flags & 1) >= 1 &&
        query->m_character == TL(pickup)->m_passenger->GetCharacter()) {
        rmt::Vector d;
        d.Sub(query->m_pickup->m_position, pickup->m_position);
        float distance = d.Magnitude();
        if (distance < 250.0f) {
            query->m_found = true;
        }
    }
}

// 0x8009A5CC
bool TripManager::IsRunning() {
    int mode = lbl_80269DA4.m_unk4;
    if (mode == 2 || mode == 5) {
        if (m_state == 4 || lbl_8026A41C.m_time < 100) {
            return false;
        }
        return true;
    }
    if (m_state == 4) {
        return false;
    }
    return true;
}

// 0x8009A634
// (__sinit_TripManager_cpp)

// The weak tail of the TU.
// @rename 0x8009A670 @4@HandleEvent__11TripManagerFiPvUi
// @rename 0x8009A678 @4@__dt__11TripManagerFv
// @rename 0x8009A680 __free__Q23std88vector<Q211TripManager13CharacterSlot,Q23std41allocator<Q211TripManager13CharacterSlot>>Fv
// @rename 0x8009A6D8 clear__Q23std88vector<Q211TripManager13CharacterSlot,Q23std41allocator<Q211TripManager13CharacterSlot>>Fv
// @rename 0x8009A710 push_back__Q23std88vector<Q211TripManager13CharacterSlot,Q23std41allocator<Q211TripManager13CharacterSlot>>FRCQ211TripManager13CharacterSlot
// @rename 0x8009A8A8 reserve__Q23std88vector<Q211TripManager13CharacterSlot,Q23std41allocator<Q211TripManager13CharacterSlot>>FUl
// @rename 0x8009A9DC __free__Q23std30vector<i,Q23std12allocator<i>>Fv
// @rename 0x8009AA34 push_back__Q23std30vector<i,Q23std12allocator<i>>FRCi
// @rename 0x8009ABB4 reserve__Q23std30vector<i,Q23std12allocator<i>>FUl
// @rename 0x8009ACE0 OnUpdate2__11TripManagerFP10FlowServeriUiUiUiUii
// @rename 0x8009ACE4 OnInput__11TripManagerFP10FlowServeriUiUii
// @rename 0x8009ACEC Cast__35tSafeEntityCaster<14DropoffLocator>FP7tEntity
