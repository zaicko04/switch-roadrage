// UNIT-NOTE: the TrafficManager TU: .text 0x80093368-0x800950CC (__sinit 0x80094F9C, .ctors;
// weak tail 0x80095084-0x800950CC = the provisional unit game/TrafficManager_2.cpp: the
// EventListener thunks, rmt::Matrix ctor, PhFind<PhObj>, GetName, OnInput), .data
// 0x802133F0-0x802136F0, .sdata 0x802A2E18-0x802A2EE4, .sbss 0x802A9210-0x802A9220,
// .bss 0x8027C2A0-0x8027C2D0.
#ifdef PORT
#include "game/Lane.h" // before game/Traffic.h, replacing its Lane stand-in
#endif
#include "game/TrafficManager.h"
#include "game/CellObject.h"
#include "game/CGameSettings.h"
#include "game/DrawTraffic.h"

// TODO(header): MSL C library
extern "C" int sprintf(char* buf, const char* format, ...);
extern "C" void fn_800FF944(unsigned int seed); // srand
extern "C" int fn_800FF94C();                   // rand
// end TODO(header)

// TODO(header): radmath helpers
extern "C" float fn_80087A30(const rmt::Vector* v); // MagnitudeSqr
extern "C" void fn_801A3EA0(rmt::Vector* v);        // Normalize
// end TODO(header)

int fn_80018A7C();

extern "C" EventManager lbl_80269D84;

// TODO(header): Traffic::AddToGrid takes the car's name (unused); game/Traffic.h declares it
// without arguments, so it is called through its symbol here.
extern "C" void AddToGrid__7TrafficFv(Traffic* traffic, const char* name);
// end TODO(header)

// TODO(header): tWorldObject methods (pure3d tWorldObject; game/tMoveableObject.h carries a
// stand-in without them)
class tWorldDrawable;
extern "C" void SetProperties__12tWorldObjectFPCc(tWorldObject* object, const char* properties);
extern "C" void SetDrawable__12tWorldObjectFP14tWorldDrawable(tWorldObject* object,
                                                              tDrawable* drawable);
class tWorldObjectSlots {
public:
    virtual ~tWorldObjectSlots();
    virtual void vf0C();
    virtual void vf10();
    virtual void vf14();
    virtual void vf18();
    virtual void vf1C();
    virtual void vf20();
    virtual void vf24();
    virtual void SetPhysics(PhObj* physics); // 0x28
};
// end TODO(header)

#ifdef PORT
// GCC lays the real Lane's vtable out differently (the interface overriders are not appended at
// the end as CodeWarrior does), so the slot-numbered stand-in below can't describe it.
typedef Lane TrafficLane; // (game/Lane.h, included first)
#else
// TODO(header): Lane (game/Lane.cpp): the slots called through the spawn point's lane
class TrafficLane {
public:
    virtual ~TrafficLane();
    virtual void vf0C();
    virtual void vf10();
    virtual void vf14();
    virtual void vf18();
    virtual void vf1C();
    virtual void vf20();
    virtual void vf24();
    virtual void vf28();
    virtual void vf2C();
    virtual void vf30();
    virtual void vf34();
    virtual void vf38();
    virtual void vf3C();
    virtual void vf40();
    virtual void vf44();
    virtual void vf48();
    virtual void vf4C();
    virtual void vf50();
    virtual void vf54();
    virtual void vf58();
    virtual void vf5C();
    virtual void vf60();
    virtual void vf64();
    virtual void vf68();
    virtual void vf6C();
    virtual float GetDensity();                        // 0x70
    virtual void vf74();
    virtual void vf78();
    virtual void vf7C();
    virtual void vf80();
    virtual void vf84();
    virtual void vf88();
    virtual void vf8C();
    virtual void RemoveTraffic(Traffic* traffic);      // 0x90
    virtual void vf94();
    virtual bool AddTraffic(Traffic* traffic, float t); // 0x98
};
#endif
// end TODO(header)

// TODO(header): the traffic spawn points registered in the grid (Locator_2 TU)
struct TrafficSpawnInfo {
    unsigned char m_pad0[0x18];
    unsigned int m_type;   // 0x18
    TrafficLane* m_lane;   // 0x1C
};
class TrafficSpawnPoint {
public:
    void* m_unk0;              // 0x0
    rmt::Vector m_position;    // 0x4
    unsigned int m_t;          // 0x10 position along the lane
};
extern "C" TrafficSpawnInfo* fn_800A6CFC(TrafficSpawnPoint* point);
// end TODO(header)

// TODO(header): LaneManager (game/LaneManager.cpp, global lbl_8026ABDC)
class LaneManager;
extern "C" LaneManager lbl_8026ABDC;
extern "C" void fn_800973E8(LaneManager* manager, Traffic* traffic);
extern "C" void fn_80097428(LaneManager* manager, unsigned int elapsed);
extern "C" bool fn_800974D0(LaneManager* manager, rmt::Vector* pos);
// end TODO(header)

// TODO(header): cGridManager (only ForEach; see game/cGridManager.h)
class cGridManager {
public:
    void ForEach(unsigned int mask, void (*callback)(void*, CellObject*), void* context,
                 bool sameWorld, int world, float x, float z, float radius);
    unsigned char m_pad0[0x100];
};
extern "C" cGridManager lbl_8026A92C;
// end TODO(header)

// TODO(header): cRenderEngine / cViewDisplay (game/cRenderEngine.h, game/cViewDisplay.h; their
// Task block conflicts with the one above)
class cViewDisplay {
public:
    int Add(IRenderable* renderable, int priority, unsigned int mask);
    IRenderable* Remove(int id);
};
class cRenderEngine {
public:
    void CreatePlayerView(int player);
    cViewDisplay* GetPlayerView(int player) { return m_playerViews[player]; }
    unsigned char m_pad0[0x1C];
    cViewDisplay* m_playerViews[2]; // 0x1C
};
extern "C" cRenderEngine lbl_8026A700;
// end TODO(header)

// TODO(header): the players (lbl_8026AA48, stride 0x30), their cars and cameras, and the AI
// players (lbl_8026AE20, stride 0x38)
class tCamera {
public:
    virtual void vf08();
#ifdef PORT
    virtual void port_dtor_slot_vf08(); // GCC's second destructor slot
#endif
    virtual void vf0C();
    virtual void vf10();
    virtual void vf14();
    virtual void vf18();
    virtual void SetFar(float f);                                    // 0x1C
    virtual float GetFar();                                          // 0x20
    virtual void vf24();
    virtual void vf28();
    virtual void vf2C();
    virtual void vf30();
    virtual void vf34();
    virtual void vf38();
    virtual void vf3C();
    virtual void vf40();
    virtual bool IsVisible(rmt::Vector* pos);                        // 0x44
    virtual bool IsSphereVisible(rmt::Vector* center, float radius); // 0x48
};
extern "C" void fn_801558CC(tCamera* camera, rmt::Vector* out); // GetWorldPosition
class tPlayerDrawable {
public:
    virtual void vf08();
#ifdef PORT
    virtual void port_dtor_slot_vf08(); // GCC's second destructor slot
#endif
    virtual void vf0C();
    virtual void vf10();
    virtual void vf14();
    virtual void vf18();
    virtual rmt::Matrix* GetTransform(); // 0x1C
    const rmt::Vector& GetVelocity() { return m_velocity; }
    unsigned char m_pad4[0xAC];
    rmt::Vector m_velocity; // 0xB0
};
struct tPlayerCar {
    tPlayerDrawable* GetDrawable() { return m_drawable; }
    unsigned char m_pad0[0x128];
    tPlayerDrawable* m_drawable; // 0x128
};
extern "C" void fn_800B29B4(tPlayerCar* car, rmt::Vector* out); // GetPosition
struct tView {
    tCamera* GetCamera() { return m_camera; }
    unsigned char m_pad0[0x8];
    tCamera* m_camera; // 0x8
};
struct tPlayerInfo {
    tPlayerCar* GetCar() { return m_car; }
    unsigned char m_pad0[0xC];
    tPlayerCar* m_car; // 0xC
    tView* m_view;     // 0x10
    unsigned char m_pad14[0x1C];
};
extern "C" tPlayerInfo lbl_8026AA48[2];

struct tAIDriver {
    unsigned char m_pad0[0x60];
    bool m_active; // 0x60
};
extern "C" bool fn_800BB95C(tAIDriver* driver);
extern "C" void fn_800BAC2C(tAIDriver* driver, TrafficSpawnPoint* point);
struct tAIPlayer {
    bool IsActive() { return m_driver ? m_driver->m_active : false; }
    bool IsDone() { return m_driver ? fn_800BB95C(m_driver) : true; }

    unsigned char m_pad0[0xC];
    tPlayerCar* m_car;     // 0xC
    unsigned char m_pad10[0x24];
    tAIDriver* m_driver;   // 0x34
};
extern "C" tAIPlayer lbl_8026AE20[2];
// end TODO(header)

// TODO(header): pure3d inventory lookup (see game/Passenger_2.cpp)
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
inline T* FindByUID(tInventory* inventory, unsigned long long uid) {
    tSafeEntityCaster<T> caster;
    T* result = (T*)inventory->Find(&caster, uid);
    return result;
}
template <class T>
inline T* FindByName(tInventory* inventory, const char* name) {
    return FindByUID<T>(inventory, fn_80146F38(name));
}
template <class T>
inline T* p3dFind(const char* name) {
    return FindByName<T>((*fn_801402F0())->m_inventory, name);
}
class tDrawable : public tEntity {};
class SimpsonGeometry : public tDrawable {};
// end TODO(header)

// TODO(header): physics lookups and parameters (see game/Passenger_2.cpp)
extern "C" PhObj* fn_80131530(int type, tInventory* inventory, unsigned long long uid);
template <class T>
T* PhFind(int type, tInventory* inventory, unsigned long long uid) {
    return (T*)fn_80131530(type, inventory, uid);
}
extern "C" void fn_801285C4(void* obj, int mode);
inline PhObj* FindPhysicsByName(tInventory* inventory, const char* name) {
    return PhFind<PhObj>(7, inventory, fn_80146F38(name));
}
inline PhObj* FindPhysics(const char* name) {
    return FindPhysicsByName((*fn_801402F0())->m_inventory, name);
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
static rmt::Vector s_unkVector3(4.3f, 1.4f, -9.08f);

// Tuning globals (some are read by the Traffic TU).
extern "C" {
extern bool lbl_802A2E18;
extern float lbl_802A2E1C;
extern float lbl_802A2E20;
extern float lbl_802A2E24;
extern float lbl_802A2E28;
extern float lbl_802A2E2C;
extern float lbl_802A2E30;
extern float lbl_802A2E34;
extern float lbl_802A2E38;
extern unsigned int lbl_802A2E3C;
extern int lbl_802A2E40;
extern int lbl_802A2E44;
extern float lbl_802A2E48;
extern int lbl_802A2E4C;
extern bool lbl_802A9214;
extern float lbl_802A9218;
extern int lbl_802A921C;
}
bool lbl_802A2E18 = true;    // presets enabled
float lbl_802A2E1C = 300.0f; // far plane while populating
float lbl_802A2E20 = 34.0f;
float lbl_802A2E24 = 100.0f;
float lbl_802A2E28 = 60.0f;
float lbl_802A2E2C = 3.0f;   // look-ahead scale below which the spawn centre moves ahead
float lbl_802A2E30 = -0.5f;  // spawn cone (dot with the car's heading)
float lbl_802A2E34 = 20.0f;  // follow distance
float lbl_802A2E38 = 1.0f;
unsigned int lbl_802A2E3C = 500; // Populate period (ms)
int lbl_802A2E40 = 15;       // cars spawned per Populate
int lbl_802A2E44 = 5;        // active cars above which nothing spawns
float lbl_802A2E48 = 200.0f;
int lbl_802A2E4C = 25;       // number of traffic cars

static TrafficSettings s_settings[5] = {
    { 75, 25, 0, 0, 15.0f, 1.0f, 34.0f, 225.0f },
    { 75, 25, 0, 0, 20.0f, 2.0f, 34.0f, 225.0f },
    { 55, 45, 0, 0, 15.0f, 1.0f, 34.0f, 225.0f },
    { 75, 25, 0, 0, 15.0f, 1.0f, 34.0f, 225.0f },
    { 85, 15, 0, 0, 25.0f, 4.0f, 130.0f, 225.0f },
};
static TrafficSettings* s_presets[4] = { &s_settings[1], &s_settings[2], &s_settings[3],
                                         &s_settings[4] };

bool lbl_802A9214;
int lbl_802A921C = lbl_802A2E4C;
float lbl_802A9218 = 50.0f + lbl_802A2E1C; // spawn radius

static TrafficType s_cars[7] = {
    { lbl_802A921C / 5 + 1, "sedan1" },
    { lbl_802A921C / 5 + 1, "sedan2" },
    { lbl_802A921C / 5 + 1, "sedan3" },
    { lbl_802A921C / 5 + 1, "wagon" },
    { lbl_802A921C / 5 + 1, "sportcar" },
    { lbl_802A921C / 5 + 1, "compact" },
    { 1, "policecar" },
};
static TrafficType s_vans[3] = {
    { lbl_802A921C / 10 + 3, "minivan" },
    { 1, "cubevan" },
    { 1, "ambulance" },
};
static TrafficType s_trucks[1] = {
    { lbl_802A921C / 30 + 1, "cubevan" },
};

// 0x80093368
// NONMATCHING: frame 0x28 vs 0x20 (the handbook's open 8-byte ctor gap), and the target passes &s_settings[4] as one relocation with addend 0x80 where we emit addi 0x80; code otherwise identical
TrafficManager::TrafficManager() : m_elapsed(0), m_timer(0), m_free(0), m_count(0) {
    m_drawTraffic = 0;
    m_viewIds[0] = -1;
    m_viewIds[1] = -1;
    lbl_80269D84.AddListener(this, 1, 0);
    lbl_80269D84.AddListener(this, 0x42, 0);
    SetSettings(&s_settings[4]);
}

// 0x800934B8
TrafficManager::~TrafficManager() {}

// 0x80093538
void TrafficManager::SetSettings(TrafficSettings* settings) {
    if (!lbl_802A2E18) {
        return;
    }
    m_settings = settings;
    lbl_802A2E34 = settings->m_followDist;
    lbl_802A2E38 = settings->m_unk14;
    lbl_802A2E20 = settings->m_unk18;
    lbl_802A2E48 = settings->m_unk1C;
    if (lbl_802A2E20 < lbl_802A2E34) {
        lbl_802A2E20 = lbl_802A2E34;
    }
    CGameSettings* gameSettings = &lbl_80269DA4;
    if (gameSettings->m_unk4 == 4 && lbl_802A2E20 < lbl_802A2E48) {
        lbl_802A2E20 = lbl_802A2E48;
    }
}

// The race info carried by event 0x42.
struct TrafficEventInfo {
    unsigned int m_flags; // 0x0
    int m_unk4;           // 0x4
};
struct TrafficEvent {
    unsigned char m_pad0[0x38];
    TrafficEventInfo m_info; // 0x38
};

// 0x800935A8
void TrafficManager::HandleEvent(int id, void* data, unsigned int userData) {
    switch (id) {
    case 0x42: {
        TrafficEventInfo* info = &((TrafficEvent*)data)->m_info;
        if (info->m_unk4 < 2) {
            unsigned int flags = info->m_flags;
            if (flags & 0x400) {
                SetSettings(&s_settings[1]);
            } else if (flags & 0x800) {
                SetSettings(&s_settings[2]);
            } else if (flags & 0x1000) {
                SetSettings(&s_settings[3]);
            } else if (flags & 0x2000) {
                SetSettings(&s_settings[4]);
            }
        }
        break;
    }
    case 1:
        break;
    }
}

// 0x800937CC
void TrafficManager::Init() {
    fn_800FF944(fn_80018A7C());
    fn_80093804();
}

// 0x80093804
void TrafficManager::fn_80093804() {}

inline void TrafficManager::UpdatePlayers() {
    int i;
    tPlayerInfo* player = lbl_8026AA48;
    for (i = 0; i < m_numPlayers; i++, player++) {
        m_cameras[i] = player->m_view->GetCamera();
        fn_801558CC(m_cameras[i], &m_cameraPositions[i]);
        fn_800B29B4(player->m_car, &m_positions[i]);
        m_transforms[i] = *player->GetCar()->GetDrawable()->GetTransform();
        const rmt::Vector& velocity = player->m_car->GetDrawable()->GetVelocity();
        m_velocities[i].x = velocity.x;
        m_velocities[i].y = velocity.y;
        m_velocities[i].z = velocity.z;
    }
}

// 0x80093808
// NONMATCHING: register allocation in the inlined player update (the loop counter is r27 in the target, r30 here); frame and instructions otherwise identical
void TrafficManager::OnUpdate(FlowServer* server, int id, unsigned int elapsed, unsigned int run,
                              unsigned int mask, int userData) {
    m_elapsed += elapsed;
    if ((unsigned char)run) {
        UpdatePlayers();
        m_timer += m_elapsed;
        if (m_timer > lbl_802A2E3C) {
            m_spawned = 0;
            Populate();
            m_timer = 0;
        }
        fn_80097428(&lbl_8026ABDC, m_elapsed);
        m_elapsed = 0;
    }
}

// 0x800939AC
void TrafficManager::OnUpdate2(FlowServer* server, int id, unsigned int elapsed, unsigned int run,
                               unsigned int a, unsigned int b, int userData) {
    if (((a & 0x13F0) && (b & 0x20)) || ((a & 0x20) && (b & 0x13F0))) {
        OnUpdate(server, id, elapsed, run, a, userData);
    }
}

// 0x800939FC
void TrafficManager::Release(Traffic* traffic) {
    Lane* lane = traffic->m_lane;
    lane->RemoveTraffic(traffic);
    fn_800973E8(&lbl_8026ABDC, traffic);
    m_count++;
}

// 0x80093A64
void TrafficManager::AddFree(Traffic* traffic) {
    if (m_free) {
        m_free->m_unk17C = traffic;
        traffic->m_follow = m_free;
        traffic->m_unk17C = 0;
        m_free = traffic;
    } else {
        m_free = traffic;
    }
}

// 0x80093A94
Traffic* TrafficManager::PopFree() {
    Traffic* traffic;
    if ((traffic = m_free) != 0) {
        m_free = (Traffic*)traffic->m_follow;
        if (m_free != 0) {
            m_free->m_unk17C = 0;
        }
    }
    return traffic;
}

inline Traffic* NewTraffic(int i) {
    Traffic* traffic = new Traffic(i);
    return traffic;
}

// 0x80093AC4
// NONMATCHING: register allocation only: the target keeps this in r31 and the loop counters/pointers in r26-r30 in a different order; frame and instruction stream otherwise identical
void TrafficManager::OnEnter(FlowServer* server, int id, unsigned int oldState,
                             unsigned int newState, int userData) {
    if (!(oldState & 0x13F0) && (newState & 0x13F0)) {
        m_numPlayers = lbl_80269DA4.fn_8001825C();
        UpdatePlayers();
        lbl_802A2E4C = lbl_802A921C;
        if (lbl_80269DA4.fn_80017A8C(2)) {
            lbl_802A2E4C = 0;
        }
        int i;
        for (i = 0; i < lbl_802A2E4C; i++) {
            Traffic* traffic = NewTraffic(i);
            char name[12];
            sprintf(name, "traffic%d", i % 3 + 1);
            AddToGrid__7TrafficFv(traffic, name);
            SetProperties__12tWorldObjectFPCc(traffic, "big,sparks,traffic");
            traffic->Deactivate();
            fn_80080484(traffic);
            AddFree(traffic);
        }
        CreateModels();
        m_drawTraffic = new DrawTraffic();
        cRenderEngine* engine = &lbl_8026A700;
        for (i = 0; i < m_numPlayers; i++) {
            engine->CreatePlayerView(i);
            m_viewIds[i] = engine->GetPlayerView(i)->Add(m_drawTraffic, 0xE, 0x13F0);
        }
        int spawnCount = lbl_802A2E40;
        lbl_802A2E40 = lbl_802A2E4C / 2;
        m_count = 0;
        for (i = 0; i < m_numPlayers; i++) {
            m_player = i;
            float farPlane = m_cameras[i]->GetFar();
            m_cameras[i]->SetFar(30.0f);
            SpawnAround(&m_positions[i], &m_positions[i], lbl_802A9218);
            m_cameras[i]->SetFar(farPlane);
        }
        lbl_802A2E40 = spawnCount;
    }
}

// 0x80093E58
void TrafficManager::CreateModels() {
    int i;
    int j;
    m_cars = new TrafficModel**[7];
    for (i = 0; i < 7; i++) {
        m_cars[i] = new TrafficModel*[s_cars[i].m_count];
        for (j = 0; j < s_cars[i].m_count; j++) {
            m_cars[i][j] = new TrafficModel();
        }
    }
    m_unk104 = new TrafficModel***;
    *m_unk104 = m_cars;
    m_vans = new TrafficModel**[3];
    for (i = 0; i < 3; i++) {
        m_vans[i] = new TrafficModel*[s_vans[i].m_count];
        for (j = 0; j < s_vans[i].m_count; j++) {
            m_vans[i][j] = new TrafficModel();
        }
    }
    m_unk10C = new TrafficModel***;
    *m_unk10C = m_vans;
    m_trucks = new TrafficModel**[1];
    for (i = 0; i < 1; i++) {
        m_trucks[i] = new TrafficModel*[s_trucks[i].m_count];
        for (j = 0; j < s_trucks[i].m_count; j++) {
            m_trucks[i][j] = new TrafficModel();
        }
    }
    m_unk114 = new TrafficModel***;
    *m_unk114 = m_trucks;

    for (i = 0; i < 7; i++) {
        for (j = 0; j < s_cars[i].m_count; j++) {
            m_cars[i][j]->Load(s_cars[i].m_name);
        }
    }
    for (i = 0; i < 3; i++) {
        for (j = 0; j < s_vans[i].m_count; j++) {
            m_vans[i][j]->Load(s_vans[i].m_name);
        }
    }
    for (i = 0; i < 1; i++) {
        for (j = 0; j < s_trucks[i].m_count; j++) {
            m_trucks[i][j]->Load(s_trucks[i].m_name);
        }
    }
}

// 0x8009419C
void TrafficManager::DestroyModels() {
    int i;
    int j;
    for (i = 0; i < 7; i++) {
        for (j = 0; j < s_cars[i].m_count; j++) {
            delete m_cars[i][j];
        }
        delete[] m_cars[i];
    }
    delete[] m_cars;
    for (i = 0; i < 3; i++) {
        for (j = 0; j < s_vans[i].m_count; j++) {
            delete m_vans[i][j];
        }
        delete[] m_vans[i];
    }
    delete[] m_vans;
    for (i = 0; i < 1; i++) {
        for (j = 0; j < s_trucks[i].m_count; j++) {
            delete m_trucks[i][j];
        }
        delete[] m_trucks[i];
    }
    delete[] m_trucks;
    delete m_unk104;
    delete m_unk10C;
    delete m_unk114;
}

// 0x80094304
void TrafficManager::OnLeave(FlowServer* server, int id, unsigned int oldState,
                             unsigned int newState, int userData) {
    if ((oldState & 0x13F0) && !(newState & 0x13F0)) {
        cRenderEngine* engine = &lbl_8026A700;
        for (int i = 0; i < 2; i++) {
            if (m_viewIds[i] != 0xFFFFFFFF) {
                IRenderable* renderable = engine->GetPlayerView(i)->Remove(m_viewIds[i]);
                if (i == 0) {
                    delete renderable;
                }
            }
        }
        for (int i = 0; i < m_numPlayers; i++) {
            m_viewIds[i] = -1;
        }
        DeleteTraffic();
        DestroyModels();
    }
}

// 0x800943EC
void TrafficManager::DeleteTraffic() {
    Traffic* traffic = m_free;
    while (traffic) {
        Traffic* next = (Traffic*)traffic->m_follow;
        delete traffic;
        traffic = next;
    }
    m_free = 0;
}

// TODO(header): rmt::Vector in-place operators (the header stand-in lacks them)
inline void VectorScale(rmt::Vector& v, float s) {
    v.x *= s;
    v.y *= s;
    v.z *= s;
}
inline void VectorAdd(rmt::Vector& v, rmt::Vector a) {
    v.x += a.x;
    v.y += a.y;
    v.z += a.z;
}
// end TODO(header)

#ifdef PORT
extern "C" float port_drawdist(int kind);
// Draw distance: traffic is drawn out to 200 * the actors factor (DrawTraffic.cpp). Cars spawn only
// where the camera does not see them within the populate far plane (300), up to 50 beyond it, so
// past 300 the population moves out with the drawing (else cars would appear in view).
inline void PortTrafficRange() {
    float draw = 200.0f * port_drawdist(1);
    lbl_802A2E1C = draw > 300.0f ? draw : 300.0f;
    lbl_802A9218 = 50.0f + lbl_802A2E1C;
}
#endif

// 0x80094458
// NONMATCHING: the target keeps ahead on the stack and loads it before the look-ahead test (fmr of the radius in both branches), its frame is 0x70 vs 0x68 and center/ahead are swapped on the stack; several distinct rewrites tried
void TrafficManager::Populate() {
#ifdef PORT
    PortTrafficRange();
#endif
    for (int i = 0; i < m_numPlayers; i++) {
        rmt::Vector center = m_positions[i];
        rmt::Vector ahead = m_velocities[i];
        float mag = ahead.Magnitude();
        float radius = lbl_802A9218;
        float scale = radius * 0.5f / mag;
        VectorScale(ahead, scale);
        if (scale < lbl_802A2E2C) {
            VectorAdd(center, ahead);
        }
        m_player = i;
        float farPlane = m_cameras[m_player]->GetFar();
        m_cameras[m_player]->SetFar(lbl_802A2E1C);
        SpawnAround(&center, &center, radius);
        m_cameras[m_player]->SetFar(farPlane);
    }
}

// 0x80094620
void TrafficManager::SpawnAround(rmt::Vector* pos, rmt::Vector* center, float radius) {
    if (m_free != 0 && m_count <= lbl_802A2E44) {
        lbl_8026A92C.ForEach(0x8000, SpawnCallback, this, false, 0, center->x, center->z, radius);
    }
}

// 0x8009468C
// NONMATCHING: frame 0x78 vs 0x40 (more inline temporaries in the target), f-register numbering of the dot product, and the target keeps &lbl_8026AE20[1].m_driver in r29
void TrafficManager::SpawnCallback(void* context, CellObject* cell) {
    TrafficManager* manager = (TrafficManager*)context;
    if (manager->m_spawned >= lbl_802A2E40) {
        return;
    }
    if (manager->m_free == 0) {
        return;
    }
    TrafficSpawnPoint* point = (TrafficSpawnPoint*)cell->m_object;
    if (fn_800A6CFC(point)->m_type < 4) {
        return;
    }
    rmt::Vector pos;
    pos.x = point->m_position.x;
    pos.y = point->m_position.y;
    pos.z = point->m_position.z;
    rmt::Vector d;
    rmt::Vector* pd = &d;
    int player = manager->m_player;
    pd->Sub(pos, manager->m_cameraPositions[player]);
    float distSqr = fn_80087A30(pd);
    if (manager->m_cameras[player]->IsSphereVisible(&pos, 5.0f)) {
        return;
    }
    if (distSqr < lbl_802A9218 * lbl_802A9218) {
        fn_801A3EA0(pd);
        float* heading = manager->m_transforms[player].m[2];
        if (d.x * heading[0] + d.y * heading[1] + d.z * heading[2] > lbl_802A2E30 ||
            distSqr < 900.0f) {
            if (manager->CanSpawn(point)) {
                if (!lbl_802A9214) {
                    tAIPlayer* ai = &lbl_8026AE20[1];
                    if (!ai->IsActive() && !ai->IsDone()) {
                        tAIDriver* driver = ai->m_driver;
                        if (driver) {
                            fn_800BAC2C(driver, point);
                        }
                        return;
                    }
                }
                manager->Spawn(manager->m_free, point);
                manager->m_spawned++;
            }
        }
    }
}

// 0x800948A0
// NONMATCHING: frame 0x70 vs 0x58 with a different stack order of the vectors, and the ok flag / point registers are swapped (r29/r30); code otherwise identical
bool TrafficManager::CanSpawn(TrafficSpawnPoint* point) {
    bool ok = false;
    if (fn_800A6CFC(point)->m_lane->GetDensity() < 1.0f) {
        rmt::Vector* p = &point->m_position;
        rmt::Vector pos;
        pos.x = p->x;
        pos.y = p->y;
        pos.z = p->z;
        ok = true;
        for (int i = 0; i < m_numPlayers; i++) {
            rmt::Vector d;
            d.Sub(m_positions[i], pos);
            if (fn_80087A30(&d) < 100.0f) {
                ok = false;
                break;
            }
        }
        if (ok) {
            tAIPlayer* ai = lbl_8026AE20;
            for (int i = 0; i < 2; i++, ai++) {
                if (ai->IsActive()) {
                    rmt::Vector aiPos;
                    fn_800B29B4(ai->m_car, &aiPos);
                    rmt::Vector d;
                    d.Sub(aiPos, pos);
                    if (fn_80087A30(&d) < 225.0f) {
                        ok = false;
                        break;
                    }
                }
            }
            if (ok) {
                ok = fn_800974D0(&lbl_8026ABDC, &pos);
            }
        }
    }
    return ok;
}

// 0x80094A60
bool TrafficManager::Spawn(Traffic* traffic, TrafficSpawnPoint* point) {
    bool ok = false;
    if (AssignModel(traffic)) {
        unsigned int t = point->m_t;
        ok = fn_800A6CFC(point)->m_lane->AddTraffic(traffic, t);
    }
    return ok;
}

// 0x80094AF0
bool TrafficManager::AssignModel(Traffic* traffic) {
    int r = fn_800FF94C() % (m_settings->m_cars + m_settings->m_vans + m_settings->m_trucks);
    int count = 0;
    TrafficModel** models = 0;
    int limit = m_settings->m_cars;
    if (r < limit) {
        int i = fn_800FF94C() % 7;
        count = s_cars[i].m_count;
        models = m_cars[i];
    } else if (r < (limit += m_settings->m_vans)) {
        int i = fn_800FF94C() % 3;
        count = s_vans[i].m_count;
        models = m_vans[i];
    } else if (r < (limit += m_settings->m_trucks)) {
        int numTypes = 1;
        int i = fn_800FF94C() % numTypes;
        count = s_trucks[i].m_count;
        models = m_trucks[i];
    }
    TrafficModel* model = FindFree(count, models);
    if (model) {
        model->Attach(traffic);
        return true;
    }
    return false;
}

// 0x80094C54
TrafficModel* TrafficManager::FindFree(int count, TrafficModel** models) {
    int i;
    for (i = 0; i < count; i++) {
        if (!models[i]->m_used) {
            break;
        }
    }
    if (i >= count) {
        return 0;
    }
    return models[i];
}

// 0x80094CA0
void TrafficModel::Attach(Traffic* traffic) {
    m_used = true;
    m_phys->m_owner = traffic;
    ((tWorldObjectSlots*)traffic)->SetPhysics(m_phys);
    traffic->m_unk180 = this;
    SetDrawable__12tWorldObjectFP14tWorldDrawable(traffic, m_drawable);
}

// 0x80094D0C
void TrafficModel::Detach(Traffic* traffic) {
    m_used = false;
    traffic->m_unk180 = 0;
}

// 0x80094D1C
// NONMATCHING: frame 0xD8 vs 0x98 (the same pure3d-lookup inline-temporary gap as Passenger_2.cpp); code identical
void TrafficModel::Load(const char* name) {
    char buf[32];
    sprintf(buf, "%s_chassis", name);
    PhObj* phys = FindPhysics(buf);
    if (m_phys == 0) {
        PhObj* object = phys->GetObject();
        m_phys = object;
        m_phys->AddRef();
        object->m_owner = this;
        fn_801285C4(object->m_unk3C, 6);
        object->SetMode(2);
        PhDynObjParam* param = new PhDynObjParam(1.0f);
        param->SetUnk(18.0f);
        object->SetDynParam(param);
    }
    if (m_drawable == 0) {
        sprintf(buf, "%s", name);
        m_drawable = p3dFind<tDrawable>(name);
        if (m_drawable) {
            m_drawable->AddRef();
        }
    }
    sprintf(buf, "%s_shadow", name);
    m_shadow = p3dFind<SimpsonGeometry>(buf);
}

// 0x80094F30
TrafficModel::~TrafficModel() {
    if (m_drawable) {
        fn_8015A4C0(m_drawable);
    }
    if (m_phys) {
        fn_8015A4C0(m_phys);
    }
}

// @rename 0x80094F9C __sinit_TrafficManager_cpp

// (merged from game/TrafficManager_2.cpp)
// @rename 0x80095084 @4@HandleEvent__14TrafficManagerFiPvUi
// @rename 0x8009508C @4@__dt__14TrafficManagerFv
// @rename 0x80095094 __ct__Q23rmt6MatrixFv
// @rename 0x80095098 PhFind<5PhObj>__FiP10tInventoryUx
// @rename 0x800950B8 GetName__14TrafficManagerFv
// @rename 0x800950C4 OnInput__14TrafficManagerFP10FlowServeriUiUii
