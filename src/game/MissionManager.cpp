// The MissionManager TU: .text 0x8009DBE4-0x8009F4B0, .data 0x80214978-0x80214C98.
// UNIT-NOTE: one TU spans the provisional units game/MissionManager.cpp (0x8009DBE4-0x8009F164),
// game/MissionManager_2.cpp (0x8009F164-0x8009F268: __sinit, the MI thunks and the weak Mission
// ctor), game/DestructiveTripMission.cpp (0x8009F268-0x8009F4AC: DestructiveTripMission's weak
// inlines) and game/MissionManager_3.cpp (0x8009F4AC-0x8009F4B0: weak MissionManager::OnUpdate2).
#include "game/MissionManager.h"
#include "game/CGameSettings.h"
#include "game/CGameTimer.h"

extern "C" int sprintf(char* buf, const char* fmt, ...);
extern "C" int strcmp(const char* a, const char* b);
extern "C" char* strcpy(char* dst, const char* src);
extern "C" int atoi(const char* s);

// TODO(header): MSL ctype (__ctype_map = lbl_801FE4F8)
extern "C" unsigned char lbl_801FE4F8[256];
inline int isalpha(int c) { return lbl_801FE4F8[(unsigned char)c] & 0xC0; }
// end TODO(header)

// TODO(header): pure3d context / inventory (only the slots used here)
class tInventory {
public:
    virtual void vf08();
#ifdef PORT
    virtual void port_dtor_slot_vf08(); // GCC's second destructor slot
#endif
    virtual void vf0C();
    virtual void Store(tEntity* object);  // 0x10
    virtual void Remove(tEntity* object); // 0x14
};
struct tContextMM {
    tInventory* m_inventory; // 0x0
};
extern "C" tContextMM** fn_801402F0();
inline tContextMM* p3dContext() {
    tContextMM* context = *fn_801402F0();
    return context;
}
// the same lookup with a named result local (LoadMission needs its frame slot)
inline tInventory* p3dInventory2() {
    tContextMM* context = p3dContext();
    tInventory* inventory = context->m_inventory;
    tInventory* r = inventory;
    return r;
}
inline tInventory* p3dInventory() {
    tContextMM* context = p3dContext();
    tInventory* inventory = context->m_inventory;
    return inventory;
}
extern "C" unsigned long long fn_80146F38(const char* name); // tName::MakeUID
extern "C" void fn_80146EEC(tEntity* entity, const char* name); // tEntity::SetName
// end TODO(header)

// TODO(header): globals used here
extern "C" EventManager lbl_80269D84;
extern "C" CGameTimer lbl_8026A41C;
extern "C" cRenderEngine lbl_8026A700;
extern "C" unsigned char lbl_8026A434[0x84]; // TripManager
extern "C" void fn_80099FE8(void* tripManager, int arg);
extern "C" void fn_80098E64(void* tripManager);
// Accessors for the game singletons (each keeps a local, as the originals did).
inline CGameTimer* GetGameTimer() {
    CGameTimer* timer = &lbl_8026A41C;
    return timer;
}
inline CGameSettings* GetGameSettings() {
    CGameSettings* settings = &lbl_80269DA4;
    return settings;
}
class Passenger {
public:
    static void InitStatics();
};
// end TODO(header)

// Reads the next token as a number (keeps `def` when it is a word).
// the same read without the named result (DestructionMission::Load's "count" has no slot for it)
inline int ReadIntRaw(ScriptReader* s, char* buf, int def) {
    int n = def;
    s->Next();
    s->GetToken(buf, 128);
    if (!isalpha(buf[0])) {
        n = atoi(buf);
    }
    return n;
}
inline int ReadInt(ScriptReader* s, char* buf, int def) {
    int n = def;
    s->Next();
    s->GetToken(buf, 128);
    if (!isalpha(buf[0])) {
        n = atoi(buf);
    }
    int r = n; // named result: one frame slot per call site
    return r;
}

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

// 0x8009DBE4
MissionManager::~MissionManager() {
    if (m_mission) {
        fn_8015A4C0(m_mission);
        m_mission = 0;
    }
}

// 0x8009DC7C
void MissionManager::RegisterEvents() {
    lbl_80269D84.AddListener(this, 0x1C, 0);
    lbl_80269D84.AddListener(this, 0xB, 0);
    lbl_80269D84.AddListener(this, 0x2, 0);
    lbl_80269D84.AddListener(this, 0x50, 0);
    lbl_80269D84.AddListener(this, 0x51, 0);
    lbl_80269D84.AddListener(this, 0x39, 0);
    lbl_80269D84.AddListener(this, 0x49, 0);
}

// 0x8009DD40
void MissionManager::OnUpdate(FlowServer* server, int id, unsigned int elapsed, unsigned int y,
                              unsigned int mask, int userData) {
    if (m_mission) {
        m_mission->Update(elapsed / 1000.0f);
    }
}

// 0x8009DD98
bool MissionManager::OnInput(FlowServer* server, int id, unsigned int oldState,
                             unsigned int newState, int userData) {
    return true;
}

// 0x8009DDA0
void MissionManager::OnEnter(FlowServer* server, int id, unsigned int oldState,
                             unsigned int newState, int userData) {
    if (!(oldState & 0x13F0) && (newState & 0x13F0) && lbl_80269DA4.m_unk4 == 5) {
        StartMission();
    }
}

// 0x8009DDE4
void MissionManager::StartMission() {
    lbl_8026A700.CreatePlayerView(0);
    fn_80099FE8(lbl_8026A434, 0);
    m_mission->Start();
    CGameTimer* timer = GetGameTimer();
    timer->m_time = m_mission->m_timeLimit * 1000.0f;
    timer->m_countDown = true;
    timer->m_running = true;
    lbl_8026A700.CreatePlayerView(0);
    Passenger::InitStatics();
}

// 0x8009DE88
bool MissionManager::LoadMission(int index) {
    char name[32];
    sprintf(name, "mission%d", index + 1);
    m_missionUID = fn_80146F38(name);
    tMissionScriptLoader loader;
    tInventory* inventory = p3dInventory2();
    const char* file = "missions.seq";
    loader.LoadFile(file, inventory);
    bool r = m_mission != 0;
    return r;
}

// (0x8009DF48: the implicit ~tMissionScriptLoader, generated after its first use)
// @rename 0x8009DF48 __dt__20tMissionScriptLoaderFv

// 0x8009DFAC
void MissionManager::OnLeave(FlowServer* server, int id, unsigned int oldState,
                             unsigned int newState, int userData) {
    if ((oldState & 0x13F0) && !(newState & 0x13F0)) {
        if (m_mission) {
            p3dInventory()->Remove(m_mission);
            lbl_80269DA4.m_unk10 = 0;
            fn_8015A4C0(m_mission);
            m_mission = 0;
        }
        fn_80098E64(lbl_8026A434);
    }
}

// 0x8009E040
void MissionManager::HandleEvent(int id, void* data, unsigned int userData) {
    if (m_mission) {
        switch (id) {
        case 0x50:
            lbl_8026A41C.m_running = false;
            lbl_80269DA4.m_unkCC = GetGameSettings()->m_unkCC + 1;
            break;
        case 0x51:
            lbl_8026A41C.m_running = false;
            lbl_80269DA4.m_unkCC = 0;
            break;
        case 0x2:
            if ((((unsigned int*)data)[0] & 0x10) && (((unsigned int*)data)[1] & 0x20)) {
                Mission* mission = m_mission;
                lbl_80269D84.TriggerEvent(0x4F, &mission);
            }
            break;
        case 0xB:
        case 0x1C:
            if (m_mission->IsRunning()) {
                m_mission->HandleEvent(id, data, userData);
                if (m_mission->IsComplete() && !m_mission->IsRunning()) {
                    Mission* mission = m_mission;
                    lbl_80269D84.TriggerEvent(0x51, &mission);
                }
            }
            break;
        case 0x39:
            fn_8009CED8(m_mission);
            break;
        case 0x49:
            if (lbl_80269DA4.m_unk4 == 5 && GetGameSettings()->fn_800183D0() == 1) {
                fn_8009CED8(m_mission);
            }
            break;
        }
    }
}

// 0x8009E22C
void MissionManager::fn_8009E22C(int arg) {
    TripMission* trip = dynamic_cast<TripMission*>(m_mission);
    if (trip) {
        fn_8009D714(trip, arg);
    }
}

// 0x8009E27C
void MissionManager::fn_8009E27C(int arg) {
    TripMission* trip = dynamic_cast<TripMission*>(m_mission);
    if (trip) {
        fn_8009D7A4(trip, arg);
        int a = arg;
        lbl_80269D84.TriggerEvent(0x1C, &a);
    }
}

// 0x8009E2E4
int tMissionScriptLoader::Process(ScriptReader* s) {
    while (s->More()) {
        if (!s->Find("missionscript")) {
            continue;
        }
        char token[128];
        s->GetToken(token, 128);
        if (strcmp(token, "missionscript") != 0) {
            continue;
        }
        Mission* mission = LoadMission(s);
        if (!mission) {
            continue;
        }
        p3dInventory()->Store(mission);
        lbl_8026A538.SetMission(mission);
        break;
    }
    return 0;
}

// 0x8009E3E8
// two of the three typed `new` results go through named locals (one 4-byte slot each; which two is
// not determined by the code)
Mission* tMissionScriptLoader::LoadMission(ScriptReader* s) {
    char key[128];
    char value[128];
    char name[128];
    bool named = false;
    s->GetToken(key, 128);
    if (strcmp(key, "missionscript") != 0) {
        return 0;
    }
    if (!s->Find("{")) {
        return 0;
    }
    Mission* mission = 0;
    while (s->More()) {
        s->Next();
        s->GetToken(key, 128);
        if (strcmp("type", key) == 0) {
            if (named) {
                s->Next();
                s->GetToken(value, 128);
                if (strcmp(value, "destruction") == 0) {
                    DestructionMission* m = new DestructionMission;
                    mission = m;
                } else if (strcmp(value, "passenger") == 0) {
                    TripMission* m = new TripMission;
                    mission = m;
                } else if (strcmp(value, "passengerdestruction") == 0) {
                    mission = new DestructiveTripMission;
                }
                if (mission) {
                    fn_80146EEC(mission, name);
                } else {
                    return 0;
                }
            } else {
                return 0;
            }
        } else if (strcmp("name", key) == 0) {
            s->Next();
            s->GetToken(value, 128);
            unsigned long long uid = lbl_8026A538.m_missionUID;
            if (uid == fn_80146F38(value)) {
                strcpy(name, value);
                named = true;
            } else {
                return 0;
            }
        } else if (strcmp("carstart", key) == 0) {
            if (!mission) {
                return 0;
            }
            s->Next();
            s->GetToken(value, 128);
            mission->m_startUID = fn_80146F38(value);
        } else if (strcmp("region", key) == 0) {
            if (!mission) {
                return 0;
            }
            s->Next();
            s->GetToken(value, 128);
            fn_8009CF64(mission, value);
        } else if (strcmp("vehicleid", key) == 0) {
            if (!mission) {
                return 0;
            }
            int vehicleId = 0;
            s->Next();
            s->GetToken(value, 128);
            if (!isalpha(value[0])) {
                vehicleId = atoi(value);
            }
            mission->m_vehicleId = vehicleId;
        } else if (strcmp("actions", key) == 0) {
            if (!mission) {
                return 0;
            }
            if (!mission->Load(s)) {
                fn_8015A4C0(mission);
                return 0;
            }
        } else if (strcmp("}", key) == 0) {
            break;
        }
    }
    if (!s->More()) {
        fn_8015A4C0(mission);
        return 0;
    }
    return mission;
}

// 0x8009E7F4
bool DestructionMission::Load(ScriptReader* s) {
    char key[128];
    char value[128];
    s->GetToken(key, 128);
    if (strcmp(key, "actions") != 0) {
        return false;
    }
    if (!s->Find("{")) {
        return false;
    }
    while (s->More()) {
        s->Next();
        s->GetToken(key, 128);
        if (strcmp("object", key) == 0) {
            s->Next();
            s->GetToken(value, 128);
            m_object = fn_80146F38(value);
        } else if (strcmp("count", key) == 0) {
            m_total = ReadIntRaw(s, value, 5);
        } else if (strcmp("time", key) == 0) {
            m_timeLimit = ReadInt(s, value, 30);
        } else if (strcmp("}", key) == 0) {
            break;
        }
    }
    if (!s->More()) {
        fn_8015A4C0(this);
        return false;
    }
    return true;
}

// 0x8009E9E8
bool TripMission::Load(ScriptReader* s) {
    char key[128];
    char value[128];
    int index = 0;
    s->GetToken(key, 128);
    if (strcmp(key, "actions") != 0) {
        return false;
    }
    if (!s->Find("{")) {
        return false;
    }
    m_total = s->Count("trip");
    m_trips = new Trip*[m_total];
    for (unsigned int i = 0; i < m_total; i++) {
        m_trips[i] = 0;
    }
    while (s->More()) {
        s->Next();
        s->GetToken(key, 128);
        if (strcmp("trip", key) == 0) {
            Trip* trip = LoadTrip(s, index);
            if (trip) {
                fn_8009D81C(this, index, trip);
                index++;
            }
        } else if (strcmp("time", key) == 0) {
            m_timeLimit = ReadInt(s, value, 30);
        } else if (strcmp("}", key) == 0) {
            break;
        }
    }
    if (!s->More()) {
        fn_8015A4C0(this);
        return false;
    }
    return true;
}

// 0x8009EBD4
Trip* TripMission::LoadTrip(ScriptReader* s, int index) {
    char key[128];
    char value[128];
    s->GetToken(key, 128);
    if (strcmp(key, "trip") != 0) {
        return 0;
    }
    if (!s->Find("{")) {
        return 0;
    }
    Trip* trip = new Trip;
    while (s->More()) {
        s->Next();
        s->GetToken(key, 128);
        if (strcmp("pickup", key) == 0) {
            s->Next();
            s->GetToken(value, 128);
            trip->m_pickup = fn_80146F38(value);
        } else if (strcmp("dropoff", key) == 0) {
            s->Next();
            s->GetToken(value, 128);
            trip->m_dropoff = fn_80146F38(value);
        } else if (strcmp("passenger_id", key) == 0) {
            int id = ReadInt(s, value, 0);
            trip->m_passengerId = id;
        } else if (strcmp("}", key) == 0) {
            break;
        }
    }
    if (!s->More()) {
        fn_8015A4C0(this);
        return 0;
    }
    return trip;
}

// 0x8009EDB8
bool DestructiveTripMission::Load(ScriptReader* s) {
    char key[128];
    char value[128];
    int index = 0;
    s->GetToken(key, 128);
    if (strcmp(key, "actions") != 0) {
        return false;
    }
    if (!s->Find("{")) {
        return false;
    }
    m_total = s->Count("trip");
    m_trips = new Trip*[m_total];
    for (unsigned int i = 0; i < m_total; i++) {
        m_trips[i] = 0;
    }
    while (s->More()) {
        s->Next();
        s->GetToken(key, 128);
        if (strcmp("object", key) == 0) {
            s->Next();
            s->GetToken(value, 128);
            if (m_destruction) {
                fn_8015A4C0(m_destruction);
            }
            m_destruction = new DestructionMission;
            m_destruction->m_object = fn_80146F38(value);
        } else if (strcmp("count", key) == 0) {
            if (!m_destruction) {
                return false;
            }
            m_destruction->m_total = ReadInt(s, value, 5);
        } else if (strcmp("trip", key) == 0) {
            Trip* trip = LoadTrip(s, index);
            if (trip) {
                fn_8009D81C(this, index, trip);
                index++;
            }
        } else if (strcmp("time", key) == 0) {
            m_timeLimit = ReadInt(s, value, 30);
        } else if (strcmp("}", key) == 0) {
            break;
        }
    }
    if (!s->More()) {
        fn_8015A4C0(this);
        return false;
    }
    return true;
}

// 0x8009F0A4
const char* MissionManager::GetRegion() {
    return m_mission->m_region;
}

// 0x8009F0B0
int MissionManager::GetVehicleId() {
    return m_mission->m_vehicleId;
}

// 0x8009F0BC
DestructionMission::~DestructionMission() {}

// Known-identity callee in another unit:
// @rename 0x8009D550 __dt__11TripMissionFv

// (merged from game/MissionManager_2.cpp)
// @rename 0x8009F164 __sinit_MissionManager_cpp
// @rename 0x8009F1A0 @8@OnLeave__14MissionManagerFP10FlowServeriUiUii
// @rename 0x8009F1A8 @8@OnInput__14MissionManagerFP10FlowServeriUiUii
// @rename 0x8009F1B0 @8@OnEnter__14MissionManagerFP10FlowServeriUiUii
// @rename 0x8009F1B8 @8@OnUpdate2__14MissionManagerFP10FlowServeriUiUiUiUii
// @rename 0x8009F1C0 @8@OnUpdate__14MissionManagerFP10FlowServeriUiUiUii
// @rename 0x8009F1C8 @8@__dt__14MissionManagerFv
// @rename 0x8009F1D0 @16@HandleEvent__18DestructionMissionFiPvUi
// @rename 0x8009F1D8 @16@__dt__18DestructionMissionFv
// @rename 0x8009F1E0 @16@HandleEvent__11TripMissionFiPvUi
// @rename 0x8009F1E8 @16@__dt__22DestructiveTripMissionFv
// @rename 0x8009F1F0 __ct__7MissionFv
// (merged from game/DestructiveTripMission.cpp)
// @rename 0x8009F268 IsComplete__22DestructiveTripMissionFv
// @rename 0x8009F2FC IsFailed__22DestructiveTripMissionFv
// @rename 0x8009F354 IsRunning__22DestructiveTripMissionFv
// @rename 0x8009F3F4 SetFailed__22DestructiveTripMissionFb
// @rename 0x8009F428 __dt__22DestructiveTripMissionFv
// (merged from game/MissionManager_3.cpp)
// @rename 0x8009F4AC OnUpdate2__14MissionManagerFP10FlowServeriUiUiUiUii
