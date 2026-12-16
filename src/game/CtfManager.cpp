// UNIT-NOTE: the CtfManager TU is .text 0x8009AD20-0x8009CE10: this file (0x8009AD20-0x8009C6FC,
// ending with the __sinit at 0x8009C6C0) and the provisional unit game/CtfManager_2.cpp
// (0x8009C6FC-0x8009CE10: the EventListener thunks, the weak std::vector<LocatorEntry> /
// std::vector<PassengerEntry> members and the inline Task slots 2 and 4), which #includes this
// file. .data 0x802144D0-0x80214678, .sdata 0x802A30A8-0x802A30DC, .sdata2 0x802AA948-0x802AA958,
// .rodata 0x801FD0B0 (the passenger ids), header statics bss 0x8027C560 / sbss 0x802A9268.
// The std::vector<int> members it uses (0x8009A9DC dtor, 0x8009AA34 push_back, 0x8009ABB4
// reserve) and tSafeEntityCaster<tSkeleton>::Cast (0x800823E8) were kept from earlier TUs by the
// linker.
#include "game/CtfManager.h"
#include "game/Passenger.h"
#include "game/DrawPassenger.h"
#include "game/CGameSettings.h"
#include "game/CNavManager.h"

// TODO(header): MSL C library
extern "C" void fn_800FF944(unsigned int seed); // srand
extern "C" int fn_800FF94C();                   // rand
// end TODO(header)

// TODO(header): pure3d inventory (tEntityTable iterator, sections, safe entity casts)
extern "C" unsigned long long fn_80146F38(const char* name); // tName::MakeUID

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

class tEntityTable;
struct tEntityTableIterator {
    unsigned char m_pad0[0x8];
};
extern "C" void fn_801471C8(tEntityTableIterator* self, tEntityTable* table); // ctor
extern "C" void fn_801471E8(tEntityTableIterator* self, short flags);         // dtor
extern "C" tEntity* fn_8014723C(tEntityTableIterator* self);                  // First
extern "C" tEntity* fn_80147264(tEntityTableIterator* self);                  // Next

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

class tSkeleton : public tEntity {
public:
    unsigned char m_pad10[0x4];
    tAIDrawData* m_unk14; // 0x14
};
// end TODO(header)

// TODO(header): TriggerLocator (game/TriggerLocator.cpp): the trigger flags and the marker drawn
// at the locator
struct TriggerMarker {
    unsigned char m_pad0[0x20];
    rmt::Vector m_position; // 0x20
    float m_scale;          // 0x2C

    void GetPosition(rmt::Vector* out) {
        out->x = m_position.x;
        out->y = m_position.y;
        out->z = m_position.z;
    }
    void SetPosition(rmt::Vector pos) {
        m_position.x = pos.x;
        m_position.y = pos.y;
        m_position.z = pos.z;
    }
};
struct TriggerDrawable {
    unsigned char m_pad0[0x8];
    TriggerMarker* m_marker; // 0x8
};
struct TriggerLocatorData {
    unsigned char m_pad0[0x20];
    unsigned int m_flags;         // 0x20 (bit 0: active)
    unsigned char m_pad24[0xC];
    TriggerDrawable* m_drawable;  // 0x30
};
inline TriggerLocatorData* TL(Locator* locator) { return (TriggerLocatorData*)locator; }
class LocatorTyped : public tEntity {
public:
    virtual unsigned int GetType(); // 0xC
};
// end TODO(header)

// TODO(header): rmt::Vector component-wise copy and operator-=
inline void VectorCopy(rmt::Vector& to, const rmt::Vector& from) {
    to.x = from.x;
    to.y = from.y;
    to.z = from.z;
}
inline rmt::Vector& VectorSubAssign(rmt::Vector& a, const rmt::Vector& b) {
    a.x -= b.x;
    a.y -= b.y;
    a.z -= b.z;
    return a;
}
// end TODO(header)

// UID helper over tEntity::GetUID (the local sets the caller's frame).
inline unsigned long long EntityUID(tEntity* entity) {
    unsigned long long uid = entity->GetUID();
    return uid;
}

// TODO(header): Passenger field 0xD9 (shown in the CTF game)
inline bool& PassengerD9(Passenger* passenger) { return *((bool*)passenger + 0xD9); }
// end TODO(header)

// TODO(header): Vehicle (only the player index) and the collision event (id 9) payload
struct CtfVehicle {
    unsigned char m_pad0[0x114];
    int m_player; // 0x114
};
struct CtfCollision {
    CtfVehicle* m_a;          // 0x0
    CtfVehicle* m_b;          // 0x4
    unsigned char m_pad8[0xC];
    float m_impulse;          // 0x14
};
// end TODO(header)

// TODO(header): per-player trigger volume tracking (lbl_8026AE9C, stride 0x158)
struct PlayerTriggers {
    unsigned char m_pad0[0x158];
};
extern "C" PlayerTriggers lbl_8026AE9C[2];
extern "C" bool fn_800A9738(PlayerTriggers* self, TriggerMarker* marker); // is inside
extern "C" tEntity* fn_800A9F2C(PlayerTriggers* self);                    // nearest road node
// end TODO(header)

// TODO(header): globals of other TUs
extern "C" EventManager lbl_80269D84;
extern "C" CNavManager lbl_8026A9CC;
extern "C" cRenderEngine lbl_8026A700;
extern "C" CtfVehicle* lbl_802A916C; // vehicle carrying the CTF passenger
extern "C" float lbl_802A9180;
extern "C" bool lbl_802A91A8;
// end TODO(header)

// TODO(header): DBLoader (game/DBLoader.h declares its own Task)
class CharacterDB {
public:
    bool GetDestination(int set, int i);
};
class DBLoader {
public:
    CharacterDB* GetCharacterDBPtr(int pos);
    bool fn_8000B5C8(int id);

    unsigned char m_pad0[0x128]; // size 0x128
};
extern "C" DBLoader lbl_8026A5A4;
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

float s_minStealImpulse = 12.0f;
float s_stealDelay = 2.0f;
int s_smallLead = 2;
float s_smallLeadHandicap = 0.15f;
int s_bigLead = 3;
float s_bigLeadHandicap = 0.3f;
float s_minPickupDistance = 400.0f;
float s_maxPickupDistance = 1200.0f;
float s_pickupShareTolerance = 0.1f;
float s_minDropoffDistance = 500.0f;
float s_maxDropoffDistance = 1500.0f;
float s_toleranceStep = 0.1f;

// 0x8009AD20
CtfManager::CtfManager()
    : m_pickup(0), m_dropoff(0), m_passenger(0), m_prevPassenger(0), m_stealTimer(0), m_elapsed(0) {}

// 0x8009ADB8
CtfManager::~CtfManager() {}

// 0x8009AE68
void CtfManager::Init() {
    lbl_80269D84.AddListener(this, 9, 0);
}

// 0x8009AEA8
// NONMATCHING: frame 0x58 vs 0x98; caster-base vtable register order
void CtfManager::OnEnter(FlowServer* server, int id, unsigned int oldState, unsigned int newState,
                         int userData) {
    if (lbl_80269DA4.m_unk4 == 4 && !(oldState & 0x13F0) && (newState & 0x13F0)) {
        lbl_802A9180 = p3dFind<tSkeleton>("apu")->m_unk14->m_unk224;
        m_pickups.reserve(256);
        m_dropoffs.reserve(128);
        Passenger::InitStatics();
        StartGame();
    }
}

// 0x8009AF8C
void CtfManager::OnLeave(FlowServer* server, int id, unsigned int oldState, unsigned int newState,
                         int userData) {
    if (lbl_80269DA4.m_unk4 == 4 && (oldState & 0x13F0) && !(newState & 0x13F0)) {
        EndGame();
    }
}

// 0x8009AFD0
void CtfManager::OnUpdate(FlowServer* server, int id, unsigned int elapsed, unsigned int frame,
                          unsigned int mask, int userData) {
    m_elapsed += elapsed;
    if ((unsigned char)frame && lbl_80269DA4.m_unk4 == 4) {
        Update(server, id, m_elapsed, mask, userData);
        m_elapsed = 0;
    }
}

// 0x8009B03C
// NONMATCHING: frame 0x50 vs 0x80 (inline locals in the original)
void CtfManager::HandleEvent(int id, void* data, unsigned int userData) {
    if (lbl_80269DA4.m_unk4 != 4) {
        return;
    }
    switch (id) {
    case 9: {
        if (m_state != 2) {
            return;
        }
        CtfCollision* collision = (CtfCollision*)data;
        NavVehicle* carrier = lbl_8026AA48[m_carrier].GetVehicle();
        if (carrier != (NavVehicle*)collision->m_a && carrier != (NavVehicle*)collision->m_b) {
            return;
        }
        if (collision->m_a->m_player >= 2 || collision->m_b->m_player >= 2) {
            return;
        }
        {
            if (rmt::Abs(collision->m_impulse) < s_minStealImpulse) {
                return;
            }
            if (m_stealTimer > 0) {
                return;
            }
            m_stealTimer = (int)(s_stealDelay * 1000.0f);
            if (carrier == (NavVehicle*)collision->m_a) {
                m_carrier = collision->m_b->m_player;
            } else {
                m_carrier = collision->m_a->m_player;
            }
            lbl_802A916C = (CtfVehicle*)lbl_8026AA48[m_carrier].GetVehicle();
            lbl_80269D84.TriggerEvent(0x2B, carrier);
        }
        break;
    }
    }
}

// 0x8009B178
NavPlayer* CtfManager::GetCarrier() {
    if (m_carrier != -1) {
        return &lbl_8026AA48[m_carrier];
    }
    return 0;
}

// 0x8009B1A0
Passenger* CtfManager::GetPassenger() {
    if (m_state == 2) {
        return m_passenger;
    }
    return 0;
}

// 0x8009B1BC
void CtfManager::StartGame() {
    fn_800FF944(fn_80018A7C());
    for (int i = 0; i < lbl_80269DA4.fn_8001825C(); i++) {
        m_scores[i] = 0;
    }
    m_pickup = 0;
    m_dropoff = 0;
    m_prevDropoff = 0;
    m_passenger = 0;
    m_prevPassenger = 0;
    m_stealTimer = 0;
    m_state = 0;
    m_carrier = -1;
    NewRound();
}

// 0x8009B250
void CtfManager::EndGame() {
    m_pickups.clear();
    m_dropoffs.clear();
    for (unsigned int i = 0; i < m_passengers.size(); i++) {
        Passenger* passenger = m_passengers[i].m_passenger;
        for (int j = 0; j < lbl_80269DA4.fn_8001825C(); j++) {
            cViewDisplay* view = lbl_8026A700.m_playerViews[j];
            IRenderable* draw = view->Remove(m_passengers[i].m_draw[j]);
            delete draw;
        }
        fn_8015A4C0(passenger);
    }
    m_passengers.clear();
}

// 0x8009B330
// NONMATCHING: frame 0x50 vs 0xA0; pickup marker load order
void CtfManager::Update(FlowServer* server, int id, int elapsed, unsigned int mask, int userData) {
    if (m_stealTimer > elapsed) {
        m_stealTimer -= elapsed;
    } else {
        m_stealTimer = 0;
    }
    if (m_passenger) {
        m_passenger->Update(elapsed);
    }
    if (m_prevPassenger) {
        m_prevPassenger->Update(elapsed);
    }
    switch (m_state) {
    case 1: {
        TriggerMarker* marker = TL(m_pickup)->m_drawable->m_marker;
        for (int i = 0; i < lbl_80269DA4.fn_8001825C(); i++) {
            if (fn_800A9738(&lbl_8026AE9C[i], marker)) {
                OnPickup(i);
                return;
            }
        }
        break;
    }
    case 2:
        if (fn_800A9738(&lbl_8026AE9C[m_carrier], TL(m_dropoff)->m_drawable->m_marker)) {
            OnDropoff();
        }
        break;
    }
}

// 0x8009B478
// NONMATCHING: dropoff delta kept in memory and pickup position loaded first in the target; register allocation and frame differ
void CtfManager::NewRound() {
    float pickupDistance[2][256];
    float dropoffDistance[2][128];

    m_state = 1;
    m_carrier = -1;
    if (m_pickups.size() == 0) {
        LoadPickups();
        if (m_pickups.size() == 0) {
            return;
        }
    }
    if (m_dropoffs.size() == 0) {
        LoadDropoffs();
        if (m_pickups.size() == 0) {
            return;
        }
    }
    if (m_passengers.size() == 0) {
        LoadPassengers();
        if (m_passengers.size() == 0) {
            return;
        }
    }

    int lead = m_scores[0] - m_scores[1];
    int leader;
    if (lead > 0) {
        leader = 0;
    } else if (lead < 0) {
        lead = -lead;
        leader = 1;
    } else {
        leader = 0;
    }
    float handicap;
    if (lead >= s_bigLead) {
        handicap = s_bigLeadHandicap;
    } else if (lead >= s_smallLead) {
        handicap = s_smallLeadHandicap;
    } else {
        handicap = 0.0f;
    }
    for (int i = 0; i < lbl_80269DA4.fn_8001825C(); i++) {
        ComputeDistances(i, pickupDistance[i], dropoffDistance[i]);
    }

    // Pick a pickup both players can reach in a fair share of the total distance.
    float rangeSlack = 0.0f;
    float shareSlack = rangeSlack;
    int nearer;
    int farther;
    bool chosen = false;
    do {
        std::vector<int> candidates;
        candidates.reserve(m_pickups.size());
        float low = 1.0f - rangeSlack;
        float high = 1.0f + rangeSlack;
        int inRange = 0;
        for (unsigned int i = 0; i < m_pickups.size(); i++) {
            bool reject = false;
            float total = 0.0f;
            for (int p = 0; p < lbl_80269DA4.fn_8001825C(); p++) {
                float distance = pickupDistance[p][i];
                if (distance < s_minPickupDistance * low || distance > s_maxPickupDistance * high) {
                    reject = true;
                    break;
                }
                total += distance;
            }
            if (!reject) {
                inRange++;
                float share = pickupDistance[leader][i] / total;
                if (rmt::Abs(share - (1.0f - share + handicap)) > s_pickupShareTolerance + shareSlack) {
                    reject = true;
                    if (lead < s_smallLead && fn_800FF94C() % 100 < 40) {
                        reject = false;
                    }
                }
            }
            if (!reject) {
                candidates.push_back(i);
            }
        }
        int count = candidates.size();
        if (count > 0) {
            int fewest = 999999;
            for (int k = 0; k < count; k++) {
                int candidate = candidates[k];
                if (m_pickups[candidate].m_uses <= fewest) {
                    fewest = m_pickups[candidate].m_uses;
                }
            }
            int pick;
            do {
                pick = candidates[fn_800FF94C() % count];
            } while (m_pickups[pick].m_uses != fewest);
            m_pickups[pick].m_uses++;
            chosen = true;
            m_pickup = m_pickups[pick].m_locator;
            if (pickupDistance[0][pick] < pickupDistance[1][pick]) {
                nearer = 0;
                farther = 1;
            } else {
                nearer = 1;
                farther = 0;
            }
        } else if (inRange == 0) {
            rangeSlack += s_toleranceStep;
        } else {
            shareSlack += s_toleranceStep;
        }
    } while (!chosen);

    // Pick a dropoff, usually closer to the trailing player.
    float noneSlack = 0.0f;
    float rejectSlack = noneSlack;
    float slack = noneSlack;
    chosen = false;
    rmt::Vector position0;
    rmt::Vector position1;
    fn_800B29B4(lbl_8026AA48[0].m_vehicle, &position0);
    fn_800B29B4(lbl_8026AA48[1].m_vehicle, &position1);
    VectorSubAssign(position0, position1);
    position0.Magnitude();
    do {
        std::vector<int> candidates;
        candidates.reserve(m_dropoffs.size());
        float low = 1.0f - slack;
        float high = 1.0f + slack;
        int considered = 0;
        int accepted = 0;
        for (unsigned int i = 0; i < m_dropoffs.size(); i++) {
            float nearDistance = dropoffDistance[nearer][i];
            bool reject = false;
            float farDistance = dropoffDistance[farther][i];
            considered++;
            if (fn_800FF94C() % 100 < 5) {
                reject = false;
            } else if (lead >= s_bigLead) {
                if (nearDistance > farDistance) {
                    reject = true;
                }
                if (fn_800FF94C() % 100 < 10) {
                    reject = !reject;
                }
            } else if (lead >= s_smallLead) {
                if (nearDistance > farDistance) {
                    reject = true;
                }
                if (fn_800FF94C() % 100 < 25) {
                    reject = !reject;
                }
            } else if (nearDistance < farDistance) {
                reject = false;
            }
            if (!reject) {
                accepted++;
                rmt::Vector delta;
                VectorCopy(delta, m_dropoffs[i].m_locator->m_position);
                VectorSubAssign(delta, m_pickup->m_position);
                float distance = delta.Magnitude();
                if (distance < s_minDropoffDistance * low || distance > s_maxDropoffDistance * high) {
                    reject = true;
                }
            }
            if (!reject) {
                candidates.push_back(i);
            }
        }
        int count = candidates.size();
        if (count > 0) {
            int fewest = 999999;
            for (int k = 0; k < count; k++) {
                int candidate = candidates[k];
                if (m_dropoffs[candidate].m_uses <= fewest) {
                    fewest = m_dropoffs[candidate].m_uses;
                }
            }
            int pick;
            do {
                pick = candidates[fn_800FF94C() % count];
            } while (m_dropoffs[pick].m_uses != fewest);
            m_dropoffs[pick].m_uses++;
            TriggerLocator* dropoff = m_dropoffs[pick].m_locator;
            if (dropoff == m_prevDropoff) {
                chosen = false;
            } else {
                chosen = true;
                m_prevDropoff = m_dropoff;
                m_dropoff = dropoff;
            }
        } else if (considered == 0) {
            noneSlack += s_toleranceStep;
        } else if (accepted == 0) {
            rejectSlack += s_toleranceStep;
        } else {
            slack += s_toleranceStep;
        }
    } while (!chosen);

    int index = ChoosePassenger();
    m_passenger = m_passengers[index].m_passenger;
    if (m_passengers[index].m_uses++ == 0) {
        m_passenger->Reset(m_pickup, m_dropoff);
    } else {
        m_passenger->Place(m_pickup, m_dropoff);
        fn_80080514(m_passenger, 0xA, m_passenger, 0, 0);
    }
    PassengerD9(m_passenger) = true;
    TriggerMarker* marker = TL(m_pickup)->m_drawable->m_marker;
    m_markerScale = marker->m_scale;
    marker->m_scale = 10.0f;
    marker->GetPosition(&m_markerPosition);
    marker->SetPosition(m_pickup->m_position);
    TL(m_pickup)->m_flags |= 1;
    lbl_80269D84.TriggerEvent(0x28, 0);
}

// 0x8009BD18
// NONMATCHING: frame 0xE8 vs 0xF0; init scheduling of the second node loop
void CtfManager::ComputeDistances(int player, float* pickupDistance, float* dropoffDistance) {
    unsigned int j;
    tEntity* node = fn_800A9F2C(&lbl_8026AE9C[player]);
    if (node) {
        for (unsigned int i = 0; i < m_pickups.size(); i++) {
            pickupDistance[i] = lbl_8026A9CC.GetDistance(EntityUID(m_pickups[i].m_locator), EntityUID(node), true);
        }
        for (j = 0; j < m_dropoffs.size(); j++) {
            dropoffDistance[j] = lbl_8026A9CC.GetDistance(EntityUID(m_dropoffs[j].m_locator), EntityUID(node), true);
        }
    } else {
        rmt::Vector position;
        rmt::Vector delta;
        fn_800B29B4(lbl_8026AA48[player].m_vehicle, &position);
        for (unsigned int k = 0; k < m_pickups.size(); k++) {
            delta.Sub(m_pickups[k].m_locator->m_position, position);
            pickupDistance[k] = delta.Magnitude();
        }
        for (j = 0; j < m_dropoffs.size(); j++) {
            delta.Sub(m_dropoffs[j].m_locator->m_position, position);
            dropoffDistance[j] = delta.Magnitude();
        }
    }
}

// 0x8009BF18
// NONMATCHING: frame 0x38 vs 0x80
void CtfManager::LoadPickups() {
    fn_80150674(p3dInventory(), "Locators");
    tInventory* inventory = p3dInventory();
    tEntityTableIterator it;
    fn_801471C8(&it, inventory->m_sections[inventory->m_current]);
    for (tEntity* entity = fn_8014723C(&it); entity != 0; entity = fn_80147264(&it)) {
        TriggerLocator* locator = (TriggerLocator*)entity;
        if (((LocatorTyped*)locator)->GetType() == 0x10 ||
            ((LocatorTyped*)locator)->GetType() == 0x1000 ||
            ((LocatorTyped*)locator)->GetType() == 0x20000) {
            if ((int)lbl_8026A9CC.m_solver.FindNode(locator->GetUID())->m_edges.size() != 0) {
                m_pickups.push_back(LocatorEntry(locator, 0));
            }
        }
    }
    fn_80150754(p3dInventory());
    fn_801471E8(&it, -1);
}

// 0x8009C068
// NONMATCHING: frame 0x30 vs 0x78
void CtfManager::LoadDropoffs() {
    fn_80150674(p3dInventory(), "Locators");
    tInventory* inventory = p3dInventory();
    tEntityTableIterator it;
    fn_801471C8(&it, inventory->m_sections[inventory->m_current]);
    for (tEntity* entity = fn_8014723C(&it); entity != 0; entity = fn_80147264(&it)) {
        TriggerLocator* locator = (TriggerLocator*)entity;
        if (((LocatorTyped*)locator)->GetType() == 0x20) {
            m_dropoffs.push_back(LocatorEntry(locator, 0));
        }
    }
    fn_80150754(p3dInventory());
    fn_801471E8(&it, -1);
}

// 0x8009C154
// NONMATCHING: frame 0x50 vs 0x80; register choices
void CtfManager::OnPickup(int player) {
    m_state = 2;
    m_carrier = player;
    TL(m_pickup)->m_flags &= ~1;
    TriggerMarker* marker = TL(m_pickup)->m_drawable->m_marker;
    marker->m_scale = m_markerScale;
    marker->SetPosition(m_markerPosition);
    m_pickup = 0;
    TL(m_dropoff)->m_flags |= 1;
    m_stealTimer = (int)(s_stealDelay * 1000.0f);
    lbl_802A916C = (CtfVehicle*)lbl_8026AA48[m_carrier].m_vehicle;
    lbl_802A91A8 = false;
    fn_80080514(m_passenger, 0x21, m_passenger, 0, 0);
    if ((m_scores[m_carrier] + 1) * 1000 == lbl_80269DA4.m_unk8) {
        m_lastDelivery = true;
    } else {
        m_lastDelivery = false;
    }
    lbl_80269D84.TriggerEvent(0x29, 0);
}

// 0x8009C2A0
void CtfManager::OnDropoff() {
    m_scores[m_carrier]++;
    ((TriggerLocatorData*)m_dropoff)->m_flags &= ~1;
    m_dropoff = 0;
    fn_80080514(m_passenger, 0x15, m_passenger, 0, 0);
    if (m_prevPassenger) {
        PassengerD9(m_prevPassenger) = false;
    }
    m_prevPassenger = m_passenger;
    m_passenger = 0;
    if (m_scores[m_carrier] * 1000 < lbl_80269DA4.m_unk8) {
        lbl_80269D84.TriggerEvent(0x2A, 0);
        m_state = 1;
        m_carrier = -1;
        NewRound();
    } else {
        m_state = 0;
        lbl_80269D84.TriggerEvent(0x2C, 0);
    }
}

// 0x8009C3A8
void CtfManager::LoadPassengers() {
    int characters[29] = {
        0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22,
        24, 25, 26, 27, 28, 29,
    };
    m_passengers.reserve(29);
    for (int i = 0; i < 29; i++) {
        int character = characters[i];
        if (!lbl_8026A5A4.fn_8000B5C8(character)) {
            Passenger* passenger = new Passenger(character);
            passenger->AddRef();
            PassengerD9(passenger) = false;
            PassengerEntry entry(passenger);
            for (int j = 0; j < lbl_80269DA4.fn_8001825C(); j++) {
                DrawPassenger* draw = new DrawPassenger(passenger);
                cViewDisplay* view = lbl_8026A700.m_playerViews[j];
                entry.m_draw[j] = view->Add(draw, 0xC, 0x13F0);
            }
            m_passengers.push_back(entry);
        }
    }
}

// 0x8009C50C
// NONMATCHING: frame size and register allocation
int CtfManager::ChoosePassenger() {
    int destination = m_dropoff->m_unk10;
    int set = destination / 100;
    int index = destination % 100 - 1;
    std::vector<int> candidates;
    candidates.reserve(m_passengers.size());
    for (unsigned int i = 0; i < m_passengers.size(); i++) {
        Passenger* passenger = m_passengers[i].m_passenger;
        if (passenger != m_prevPassenger &&
            lbl_8026A5A4.GetCharacterDBPtr(passenger->GetCharacter())->GetDestination(set, index)) {
            candidates.push_back(i);
        }
    }
    int chosen = 0;
    int count = candidates.size();
    if (count > 0) {
        int fewest = 999999;
        for (int k = 0; k < count; k++) {
            int candidate = candidates[k];
            if (m_passengers[candidate].m_uses <= fewest) {
                chosen = candidate;
                fewest = m_passengers[candidate].m_uses;
            }
        }
    } else {
        int fewest = 999999;
        for (unsigned int i = 0; i < m_passengers.size(); i++) {
            if (m_passengers[i].m_passenger != m_prevPassenger && m_passengers[i].m_uses <= fewest) {
                chosen = i;
                fewest = m_passengers[i].m_uses;
            }
        }
    }
    return chosen;
}

// 0x8009C6C0
// (__sinit_CtfManager_cpp)

// (merged from game/CtfManager_2.cpp)
// @rename 0x8009C6FC @4@HandleEvent__10CtfManagerFiPvUi
// @rename 0x8009C704 @4@__dt__10CtfManagerFv
// @rename 0x8009C70C __free__Q23std84vector<Q210CtfManager12LocatorEntry,Q23std39allocator<Q210CtfManager12LocatorEntry>>Fv
// @rename 0x8009C764 clear__Q23std84vector<Q210CtfManager12LocatorEntry,Q23std39allocator<Q210CtfManager12LocatorEntry>>Fv
// @rename 0x8009C79C push_back__Q23std84vector<Q210CtfManager12LocatorEntry,Q23std39allocator<Q210CtfManager12LocatorEntry>>FRCQ210CtfManager12LocatorEntry
// @rename 0x8009C934 reserve__Q23std84vector<Q210CtfManager12LocatorEntry,Q23std39allocator<Q210CtfManager12LocatorEntry>>FUl
// @rename 0x8009CA68 __free__Q23std88vector<Q210CtfManager14PassengerEntry,Q23std41allocator<Q210CtfManager14PassengerEntry>>Fv
// @rename 0x8009CAC0 clear__Q23std88vector<Q210CtfManager14PassengerEntry,Q23std41allocator<Q210CtfManager14PassengerEntry>>Fv
// @rename 0x8009CAF8 push_back__Q23std88vector<Q210CtfManager14PassengerEntry,Q23std41allocator<Q210CtfManager14PassengerEntry>>FRCQ210CtfManager14PassengerEntry
// @rename 0x8009CCC0 reserve__Q23std88vector<Q210CtfManager14PassengerEntry,Q23std41allocator<Q210CtfManager14PassengerEntry>>FUl
// @rename 0x8009CE04 OnInput__10CtfManagerFP10FlowServeriUiUii
// @rename 0x8009CE0C OnUpdate2__10CtfManagerFP10FlowServeriUiUiUiUii
