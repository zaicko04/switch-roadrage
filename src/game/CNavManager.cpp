// The CNavManager TU: .text 0x8007C7B8-0x8007DE1C, .data 0x80210858-0x80210990 (the viewport
// table, the TripMission/Mission/EventListener RTTI, the vtable, "Nav Manager"), .sdata
// 0x802A2690-0x802A26EC, .bss 0x8027BD20, .sbss 0x802A90B0.
// UNIT-NOTE: 0x8007C778 (the first function of this provisional unit) is the weak
// NavEdge::~NavEdge of the NavSolver TU (game/NavSolver.cpp); this TU starts at 0x8007C7B8.
// game/CNavManager_2.cpp (0x8007DDE4-0x8007DDF4) holds the EventListener thunks,
// game/Passenger.cpp (0x8007DDF4-0x8007DE04) two weak Passenger accessors called here, and
// game/CNavManager_3.cpp (0x8007DE04-0x8007DE1C) the weak inline virtuals; they #include this
// file.
#include "game/CNavManager.h"
#include "game/CNavMap.h"
#include "game/cViewDisplay.h"
#include "game/CGameSettings.h"

extern "C" float sqrtf(float x);
extern "C" void fn_8006F3C8(int sound); // play a front-end sound
extern "C" void fn_80164624(tView* view, float x0, float y0, float x1, float y1); // set window

extern "C" EventManager lbl_80269D84;
extern "C" cRenderEngine lbl_8026A700;

// TODO(header): Pure3D tRefCounted / tEntity
class tRefCounted {
public:
    virtual ~tRefCounted();
    int m_refCount; // 0x4
};

class tEntity : public tRefCounted {
public:
    unsigned long long GetUID() { return m_uid; }
    // The same accessor with a named result: three call sites in HandleEventTrip and one in HandleEventCtf need its extra
    // frame slot (which inline the original used there is unknown).
    unsigned long long GetUIDn() {
        unsigned long long uid = m_uid;
        return uid;
    }
    unsigned long long m_uid; // 0x8
};
// end TODO(header)

// TODO(header): Locator (game), its trigger volume
struct LocatorVolume {
    unsigned char m_pad0[0x8];
    int m_unk8; // 0x8
};
class Locator : public tEntity {
public:
    virtual unsigned int GetFlags(); // 0xC
    unsigned char m_pad10[0x4];
    rmt::Vector m_position;  // 0x14
    unsigned char m_pad20[0x10];
    LocatorVolume* m_volume; // 0x30
};
// end TODO(header)

// TODO(header): Passenger (vtable 0x80211600); only the two inline accessors used here
class Passenger {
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
    virtual void vf70();
    virtual void vf74();
    virtual void vf78();
    virtual void vf7C();
    virtual void vf80();
    virtual void vf84();
    virtual Locator* GetPickup() { return m_pickup; } // 0x88
    virtual void vf8C();
    virtual Locator* GetDestination() { return m_destination; } // 0x90

    unsigned char m_pad4[0x114];
    Locator* m_pickup;      // 0x118
    Locator* m_destination; // 0x11C
};
// end TODO(header)

// TODO(header): Mission / TripMission (game missions; RTTI only)
class Mission : public tEntity, public EventListener {
public:
    unsigned char m_pad18[0x10];
    unsigned long long m_unk28; // 0x28 uid of the mission's start locator
};
class TripMission : public Mission {
public:
    Locator* GetCurrentPickup(); // 0x8009D8D8 (returns PickupLocator*)
    Locator* GetLastDropoff();   // 0x8009D91C (returns DropoffLocator*)
};
// end TODO(header)

// TODO(header): MissionManager (lbl_8026A538), TripManager (lbl_8026A434), CTF manager
// (lbl_8026A4B8), trigger volume trackers (lbl_8026AE9C)
struct MissionManagerNav {
    unsigned char m_pad0[0xC];
    Mission* m_mission; // 0xC
    unsigned char m_pad10[0x1C];
};
extern "C" MissionManagerNav lbl_8026A538;

struct TripManagerNav {
    unsigned char m_pad0[0x84];
};
extern "C" TripManagerNav lbl_8026A434;
extern "C" int fn_8009A264(TripManagerNav* trips);        // player with a passenger
extern "C" Passenger* fn_8009A1BC(TripManagerNav* trips); // current passenger

struct CtfManagerNav {
    unsigned char m_pad0[0x40];
    int m_unk40;        // 0x40 player holding the flag
    Locator* m_unk44;   // 0x44 flag locator
    Locator* m_unk48;   // 0x48 base locator
    unsigned char m_pad4C[0x34];
};
extern "C" CtfManagerNav lbl_8026A4B8;
extern "C" NavPlayer* fn_8009B178(CtfManagerNav* ctf); // player holding the flag

struct TriggerVolumeTrackerNav {
    unsigned char m_pad0[0x144];
    Locator* m_unk144; // 0x144
    unsigned char m_pad148[0x10];
};
extern "C" TriggerVolumeTrackerNav lbl_8026AE9C[4];
extern "C" Locator* fn_800A9F24(TriggerVolumeTrackerNav* tracker); // current locator
extern "C" bool fn_800A9738(TriggerVolumeTrackerNav* tracker, int volume);
// end TODO(header)

// The arrow's offset in camera space (read by CNavArrow::Update).
extern "C" float lbl_802A9098;
extern "C" float lbl_802A909C;
extern "C" float lbl_802A90A0;

// The map viewports: x, y and size of the one-player, two-player and two-player wide layouts.
static int s_viewports[3][5] = {
    {45, 50, 50, 20, 350},
    {165, 375, 165, 165, 165},
    {125, 125, 125, 125, 125},
};

static float s_lookAhead = 100.0f;
static float s_nearDistance = 250.0f;
static int s_blinkTime = 150;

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

inline int GetGameMode() { return lbl_80269DA4.m_unk4; }

// The screen height through an int accessor with a named result (its frame slot is in
// SetViewport); which cRenderEngine inline the original used is unknown.
inline int NavScreenHeight() {
    int h = lbl_8026A700.m_init.m_height;
    return h;
}

// 0x8007C7B8
float CNavManager::GetDistance(unsigned long long to, unsigned long long from, bool direct) {
    m_solver.SetStart(from);
    return m_solver.GetDistance(to, direct);
}

// 0x8007C828
void CNavManager::OnUpdate(FlowServer* server, int id, unsigned int x, unsigned int y,
                           unsigned int mask, int userData) {
    unsigned int e = m_elapsed;
    e += x;
    m_elapsed = e;
    if ((unsigned char)y) {
        switch (GetGameMode()) {
        case 2:
        case 3:
        case 5:
            UpdateSingle(server, id, m_elapsed);
            break;
        case 4:
            UpdateCtf(server, id, m_elapsed);
            break;
        }
        m_elapsed = 0;
    }
}

// 0x8007C8B4
// NONMATCHING: frame 0xa0 vs 0x80 and a different induction-variable/register layout of the player loops
void CNavManager::OnEnter(FlowServer* server, int id, unsigned int oldState,
                          unsigned int newState, int userData) {
    if (!(oldState & 0x13F0) && (newState & 0x13F0)) {
        for (int i = 0; i < lbl_80269DA4.fn_8001825C(); i++) {
            m_arrows[i] = new CNavArrow(&lbl_8026AA48[i]);
            lbl_8026A700.CreatePlayerView(i);
            m_arrowIds[i] = lbl_8026A700.m_playerViews[i]->Add(m_arrows[i], 4, 0x13F0);
            m_sound[i] = true;
            m_blinkTimer[i] = 0;
            m_blinkOn[i] = true;
            if (GetGameMode() == 4) {
                m_state[i] = 1;
                if (lbl_80269DA4.fn_80017A8C(0x80)) {
                    lbl_802A9098 = 0.0f;
                    lbl_802A909C = 1.7f;
                    lbl_802A90A0 = 5.5f;
                } else {
                    lbl_802A9098 = 0.0f;
                    lbl_802A909C = 1.1f;
                    lbl_802A90A0 = 7.5f;
                }
            } else {
                m_state[i] = 0;
                lbl_802A9098 = 0.0f;
                lbl_802A909C = 2.0f;
                lbl_802A90A0 = 5.5f;
                m_arrows[i]->m_visible = false;
            }
        }
        for (int j = 0; j < lbl_80269DA4.fn_8001825C(); j++) {
            m_maps[j] = new CNavMap(&lbl_8026AA48[j]);
            lbl_8026A700.CreatePlayerOverlay(j);
            m_mapIds[j] = lbl_8026A700.m_playerOverlays[j]->Add(m_maps[j], 0xE, 0x13F0);
        }
        if (lbl_80269DA4.fn_8001825C() == 1) {
            SetViewport(lbl_8026A700.m_playerOverlays[0]->m_view, s_viewports[0][0],
                        s_viewports[1][0], s_viewports[2][0], s_viewports[2][0]);
        } else if (lbl_80269DA4.fn_80017A8C(0x80)) {
            for (int k = 0; k < lbl_80269DA4.fn_8001825C(); k++) {
                SetViewport(lbl_8026A700.m_playerOverlays[k]->m_view, s_viewports[0][k + 3],
                            s_viewports[1][k + 3], s_viewports[2][k + 3], s_viewports[2][k + 3]);
            }
        } else {
            for (int k = 0; k < lbl_80269DA4.fn_8001825C(); k++) {
                SetViewport(lbl_8026A700.m_playerOverlays[k]->m_view, s_viewports[0][k + 1],
                            s_viewports[1][k + 1], s_viewports[2][k + 1], s_viewports[2][k + 1]);
            }
        }
        m_solver.Build();
    }
}

// 0x8007CBD8
// NONMATCHING: frame 8 bytes larger and the two induction pointers are formed in the other order
void CNavManager::OnLeave(FlowServer* server, int id, unsigned int oldState,
                          unsigned int newState, int userData) {
    if ((oldState & 0x13F0) && !(newState & 0x13F0)) {
        m_solver.Clear();
        for (int i = 0; i < lbl_80269DA4.fn_8001825C(); i++) {
            lbl_8026A700.m_playerViews[i]->Remove(m_arrowIds[i]);
            m_arrowIds[i] = -1;
            if (m_arrows[i]) {
                delete m_arrows[i];
                m_arrows[i] = 0;
            }
            lbl_8026A700.m_playerOverlays[i]->Remove(m_mapIds[i]);
            m_mapIds[i] = -1;
            if (m_maps[i]) {
                delete m_maps[i];
                m_maps[i] = 0;
            }
        }
    }
}

// 0x8007CCEC
void CNavManager::HandleEvent(int id, void* data, unsigned int userData) {
    switch (GetGameMode()) {
    case 2:
    case 3:
        HandleEventSingle(id, data, userData);
        break;
    case 4:
        HandleEventCtf(id, data, userData);
        break;
    case 5:
        HandleEventTrip(id, data, userData);
        break;
    }
}

// 0x8007CD4C
CNavManager::CNavManager() {
    m_elapsed = 0;
    m_distance = 0.0f;
    for (int i = 0; i < 2; i++) {
        m_state[i] = 0;
        m_arrows[i] = 0;
        m_arrowIds[i] = -1;
        m_maps[i] = 0;
        m_mapIds[i] = -1;
    }
}

// 0x8007CDE8
void CNavManager::Init() {
    lbl_80269D84.AddListener(this, 0x18, 0);
    lbl_80269D84.AddListener(this, 0x19, 0);
    lbl_80269D84.AddListener(this, 0x1C, 0);
    lbl_80269D84.AddListener(this, 0x1D, 0);
    lbl_80269D84.AddListener(this, 0x20, 0);
    lbl_80269D84.AddListener(this, 0x39, 0);
    lbl_80269D84.AddListener(this, 0x28, 0);
    lbl_80269D84.AddListener(this, 0x29, 0);
    lbl_80269D84.AddListener(this, 0x2A, 0);
    lbl_80269D84.AddListener(this, 0x2B, 0);
    lbl_80269D84.AddListener(this, 0x2C, 0);
    lbl_80269D84.AddListener(this, 0x4F, 0);
}

// 0x8007CFBC
CNavManager::~CNavManager() {
    for (int i = 0; i < 2; i++) {
        if (m_arrows[i]) {
            delete m_arrows[i];
        }
        if (m_maps[i]) {
            delete m_maps[i];
        }
    }
}

// 0x8007D0B8
void CNavManager::SetViewport(tView* view, int x, int y, int w, int h) {
    float width = lbl_8026A700.GetInitData()->m_width;
    float height = NavScreenHeight();
    float left = x / width;
    float right = left + w / width;
    float top = (height - y) / height;
    float bottom = top + h / height;
    fn_80164624(view, left, top, right, bottom);
}

// 0x8007D188
void CNavManager::HandleEventSingle(int id, void* data, unsigned int userData) {
    switch (id) {
    case 0x18: {
        Passenger* passenger = *(Passenger**)data;
        m_solver.SetStart(passenger->GetDestination()->GetUID());
        m_solver.SetEnd(passenger->GetPickup()->GetUID());
        m_arrows[0]->m_reset = true;
        m_distance = m_solver.GetEndDistance();
        break;
    }
    case 0x19:
        m_state[0] = 2;
        m_arrows[0]->m_visible = true;
        break;
    case 0x1C:
    case 0x20:
        m_state[0] = 0;
        m_arrows[0]->m_visible = false;
        m_solver.m_start = 0;
        break;
    case 0x39:
        m_maps[0]->m_visible = false;
        break;
    }
}

// 0x8007D298
void CNavManager::HandleEventCtf(int id, void* data, unsigned int userData) {
    switch (id) {
    case 0x28:
        m_solver.SetStart(lbl_8026A4B8.m_unk44->GetUIDn());
        for (int i = 0; i < lbl_80269DA4.fn_8001825C(); i++) {
            m_state[i] = 1;
            ResetPlayer(i);
        }
        break;
    case 0x29:
        m_solver.SetStart(lbl_8026A4B8.m_unk48->GetUID());
        for (int i = 0; i < lbl_80269DA4.fn_8001825C(); i++) {
            if (i == lbl_8026A4B8.m_unk40) {
                m_state[i] = 2;
            } else {
                m_state[i] = 3;
            }
            ResetPlayer(i);
        }
        break;
    case 0x2A:
        break;
    case 0x2B:
        for (int i = 0; i < lbl_80269DA4.fn_8001825C(); i++) {
            if (i == lbl_8026A4B8.m_unk40) {
                m_state[i] = 2;
            } else {
                m_state[i] = 3;
            }
            ResetPlayer(i);
        }
        break;
    case 0x2C:
        for (int i = 0; i < lbl_80269DA4.fn_8001825C(); i++) {
            m_state[i] = 0;
            m_arrows[i]->m_visible = false;
            m_maps[i]->m_visible = false;
        }
        break;
    }
}

// 0x8007D46C
void CNavManager::HandleEventTrip(int id, void* data, unsigned int userData) {
    switch (id) {
    case 0x4F: {
        TripMission* mission = dynamic_cast<TripMission*>(*(Mission**)data);
        if (mission) {
            Locator* destination = mission->GetLastDropoff();
            Locator* target = mission->GetCurrentPickup();
            if (target && destination) {
                m_solver.SetStart(lbl_8026A538.m_mission->m_unk28);
                m_solver.SetEnd(target->GetUID());
                m_arrows[0]->m_reset = true;
                m_distance = m_solver.GetEndDistance();
                m_state[0] = 2;
                m_arrows[0]->m_visible = true;
            }
            if (target) {
                rmt::Vector position;
                const rmt::Vector& src = target->m_position;
                position = src;
                m_arrows[0]->SetTarget(&position);
                m_arrows[0]->m_reset = true;
            }
        }
        break;
    }
    case 0x1C:
    case 0x20:
        m_state[0] = 0;
        m_arrows[0]->m_visible = false;
        m_solver.m_start = 0;
        break;
    case 0x1D: {
        TripMission* mission = dynamic_cast<TripMission*>(lbl_8026A538.m_mission);
        if (mission) {
            Locator* destination = mission->GetLastDropoff();
            Locator* target = mission->GetCurrentPickup();
            if (target && destination) {
                m_solver.SetStart(target->GetUIDn());
                m_solver.SetEnd(destination->GetUIDn());
                m_arrows[0]->m_reset = true;
                m_distance = m_solver.GetEndDistance();
                m_state[0] = 2;
                m_arrows[0]->m_visible = true;
            }
        }
        break;
    }
    case 0x18:
        if (dynamic_cast<TripMission*>(lbl_8026A538.m_mission)) {
            m_arrows[0]->m_visible = false;
            Passenger* passenger = *(Passenger**)data;
            m_solver.SetStart(passenger->GetDestination()->GetUID());
            m_solver.SetEnd(passenger->GetPickup()->GetUIDn());
            m_arrows[0]->m_reset = true;
            m_distance = m_solver.GetEndDistance();
        }
        break;
    case 0x19:
        m_state[0] = 2;
        m_arrows[0]->m_visible = true;
        break;
    }
}

// 0x8007D724
void CNavManager::UpdateSingle(FlowServer* server, int id, unsigned int elapsed) {
    if (m_state[0] == 2) {
        UpdatePlayer(0, elapsed);
    }
}

// 0x8007D758
// NONMATCHING: frame 0x68 vs 0x58 and both Vector locals 0xC lower (missing inline temporaries); code identical
void CNavManager::UpdateCtf(FlowServer* server, int id, unsigned int elapsed) {
    if (!lbl_80269DA4.fn_80017A8C(2)) {
        for (int i = 0; i < lbl_80269DA4.fn_8001825C(); i++) {
            switch (m_state[i]) {
            case 1:
            case 2:
                UpdatePlayer(i, elapsed);
                break;
            case 3: {
                rmt::Vector position;
                fn_800B29B4(fn_8009B178(&lbl_8026A4B8)->GetVehicle(), &position);
                rmt::Vector target;
                rmt::Vector* pt = &target;
                *pt = position;
                m_arrows[i]->SetTarget(pt);
                m_arrows[i]->m_reset = true;
                m_arrows[i]->Update();
                break;
            }
            }
        }
    }
}

// 0x8007D84C
// NONMATCHING: frame 0x188 vs 0x118 and float register allocation (the original keeps the look-ahead distance and the remaining distance in one register)
void CNavManager::UpdatePlayer(int player, unsigned int elapsed) {
    TriggerVolumeTrackerNav* tracker = &lbl_8026AE9C[player];
    Locator* locator = fn_800A9F24(tracker);
    if (locator) {
        if (locator->GetFlags() & 0x21200) {
            m_solver.SetEnd(locator->GetUID());
        } else if (locator->m_uid == m_solver.GetRouteLocator(1)->m_uid) {
            m_solver.SetEnd(locator->GetUID());
        }
    }
    if (player == fn_8009A264(&lbl_8026A434)) {
        Passenger* passenger = fn_8009A1BC(&lbl_8026A434);
        if (passenger && fn_800A9738(tracker, passenger->GetPickup()->m_volume->m_unk8)) {
            m_solver.SetEnd(passenger->GetPickup()->GetUID());
            lbl_8026AE9C[player].m_unk144 = passenger->GetPickup();
        }
    }

    rmt::Vector position;
    fn_800B29B4(lbl_8026AA48[player].m_vehicle, &position);
    rmt::Vector r0 = m_solver.GetRoutePoint(0);
    float x0 = r0.x;
    float y0 = r0.y;
    float z0 = r0.z;
    rmt::Vector r1 = m_solver.GetRoutePoint(1);
    float x1 = r1.x;
    float y1 = r1.y;
    float z1 = r1.z;
    float dx = x1 - position.x;
    float dy = y1 - position.y;
    float dz = z1 - position.z;
    float dist = sqrtf(dx * dx + dy * dy + dz * dz);
    rmt::Vector target;
    if (m_solver.GetEndDistance() > 1000000.0f) {
        m_solver.GetStartPosition(&target);
    } else if (dist > s_lookAhead) {
        float sx = x1 - x0;
        float sy = y1 - y0;
        float sz = z1 - z0;
        float t = (dist - s_lookAhead) / sqrtf(sx * sx + sy * sy + sz * sz);
        float u = 1.0f - t;
        x0 *= t;
        y0 *= t;
        z0 *= t;
        x1 *= u;
        y1 *= u;
        z1 *= u;
        target.x = x1 + x0;
        target.y = y1 + y0;
        target.z = z1 + z0;
    } else {
        dist = s_lookAhead - dist;
        if (m_solver.GetRouteLength() == 2) {
            target.x = x1;
            target.y = y1;
            target.z = z1;
        } else {
            for (int i = 2; i < m_solver.GetRouteLength(); i++) {
                x0 = x1;
                y0 = y1;
                z0 = z1;
                rmt::Vector r = m_solver.GetRoutePoint(i);
                x1 = r.x;
                y1 = r.y;
                z1 = r.z;
                float sx = x1 - x0;
                float sy = y1 - y0;
                float sz = z1 - z0;
                float seg = sqrtf(sx * sx + sy * sy + sz * sz);
                if (dist < seg) {
                    float t = dist / seg;
                    float u = 1.0f - t;
                    x1 *= t;
                    y1 *= t;
                    z1 *= t;
                    x0 *= u;
                    y0 *= u;
                    z0 *= u;
                    target.x = x1 + x0;
                    target.y = y1 + y0;
                    target.z = z1 + z0;
                    break;
                }
                dist -= seg;
                if (i + 1 == m_solver.GetRouteLength()) {
                    target.x = x1;
                    target.y = y1;
                    target.z = z1;
                }
            }
        }
    }

    rmt::Vector arrowTarget;
    arrowTarget = target;
    m_arrows[player]->SetTarget(&arrowTarget);
    m_arrows[player]->Update();

    rmt::Vector start;
    m_solver.GetStartPosition(&start);
    position.Sub(start);
    m_distance = sqrtf(position.MagnitudeSqr());

    if (m_solver.GetEndDistance() < s_nearDistance || m_distance < s_nearDistance * 0.5f) {
        m_blinkTimer[player] += elapsed;
        if (m_blinkTimer[player] > s_blinkTime) {
            if (m_blinkOn[player]) {
                m_arrows[player]->m_visible = false;
                m_blinkOn[player] = false;
            } else {
                m_arrows[player]->m_visible = true;
                m_blinkOn[player] = true;
            }
            m_blinkTimer[player] -= s_blinkTime;
        }
        if (m_sound[player]) {
            m_sound[player] = false;
            fn_8006F3C8(0x2C);
            lbl_80269D84.TriggerEvent(0x1B, 0);
        }
    } else {
        m_arrows[player]->m_visible = true;
        m_sound[player] = true;
        lbl_80269D84.TriggerEvent(0x1A, 0);
    }
}

// 0x8007DD7C
void CNavManager::ResetPlayer(int player) {
    m_sound[player] = true;
    m_blinkTimer[player] = 0;
    m_blinkOn[player] = true;
    m_arrows[player]->m_visible = true;
}

// @rename 0x8007DDA8 __sinit_CNavManager_cpp

// (merged from game/CNavManager_2.cpp)
// @rename 0x8007DDE4 @4@HandleEvent__11CNavManagerFiPvUi
// @rename 0x8007DDEC @4@__dt__11CNavManagerFv
// (merged from game/Passenger.cpp)
// @rename 0x8007DDF4 GetPickup__9PassengerFv
// @rename 0x8007DDFC GetDestination__9PassengerFv
// (merged from game/CNavManager_3.cpp)
// @rename 0x8007DE04 GetName__11CNavManagerFv
// @rename 0x8007DE10 OnUpdate2__11CNavManagerFP10FlowServeriUiUiUiUii
// @rename 0x8007DE14 OnInput__11CNavManagerFP10FlowServeriUiUii
