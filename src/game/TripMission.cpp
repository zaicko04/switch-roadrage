// UNIT-NOTE: the TripMission TU is .text 0x8009CE10-0x8009DBE4, .data 0x80214678-0x80214860
// (.sdata 0x802A3120-0x802A3134, .sdata2 0x802AA958-0x802AA964, header statics bss 0x8027C588 /
// sbss 0x802A9270). The provisional units game/TripMission.cpp (this file, 0x8009CE10-0x8009DA64,
// ending with the __sinit at 0x8009DA28), game/Mission.cpp (0x8009DA64, the ~Mission
// EventListener thunk), game/TripMission_2.cpp (0x8009DA6C-0x8009DB7C: thunks and the weak
// Mission::SetFailed / IsRunning / ~Mission) and pure3d/tSafeEntityCaster_PickupLocator_.cpp
// (0x8009DB7C-0x8009DBE4: the weak tSafeEntityCaster<PickupLocator> / <CarStartLocator>::Cast)
// are this one TU; the other three #include this file.
// The data starts with a "Comment Frequency" string no code here references (a stripped tuning
// registration).
#include "game/Mission.h"
#include "game/TripManager.h"
#include "game/CNavArrow.h"
#include "game/CGameSettings.h"
#include "game/GameLoopInfo.h"
#include "game/DialogManager.h"
#include "game/CellObject.h"
#include "game/cGridManager.h"

// TODO(header): pure3d inventory (safe entity casts)
struct tContext;
extern "C" tContext** fn_801402F0(); // p3d::context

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

class tInventory {
public:
    virtual void vf08();
#ifdef PORT
    virtual void port_dtor_slot_vf08(); // GCC's second destructor slot
#endif
    virtual tEntity* Find(tSafeEntityCasterBase* caster, unsigned long long uid); // 0xC

    template <class T>
    T* FindUID(unsigned long long uid) {
        tSafeEntityCaster<T> caster;
        return (T*)Find(&caster, uid);
    }
};

struct tContext {
    tInventory* m_inventory; // 0x0
};

inline tContext** p3dPlat() { tContext** p = fn_801402F0(); return p; }
inline tContext* p3dCtx() { return *p3dPlat(); }
inline tInventory* p3dInv() { tInventory* i = p3dCtx()->m_inventory; return i; }
template <class T>
inline T* p3dFind(unsigned long long uid) {
    T* r = p3dInv()->FindUID<T>(uid);
    return r;
}
// end TODO(header)

// TODO(header): the locator types (game/Locator.cpp)
class DropoffLocator : public TriggerLocator {};
class CarStartLocator : public Locator {
public:
    unsigned char m_pad20[0x18];
    float m_rotation; // 0x38
};
struct TriggerLocatorData {
    unsigned char m_pad0[0x20];
    unsigned int m_flags; // 0x20 (bit 0: active, bit 6: destructible target)
};
#define TL(locator) ((TriggerLocatorData*)(locator))
inline unsigned int TestFlag(TriggerLocator* locator, unsigned int flag) {
    return TL(locator)->m_flags & flag;
}
inline void ClearFlag(TriggerLocator* locator, unsigned int flag) {
    TL(locator)->m_flags &= ~flag;
}
// end TODO(header)

// TODO(header): the DestructiveTripMission overrides defined in this TU (game/DestructiveTripMission.h
// does not declare them yet)
class DestructiveTripMission : public TripMission {
public:
    DestructiveTripMission() { m_destruction = 0; }
    virtual ~DestructiveTripMission() {
        if (m_destruction) {
            fn_8015A4C0(m_destruction);
            m_destruction = 0;
        }
    }
    virtual bool IsComplete() { return Mission::IsComplete() && m_destruction->IsComplete(); }
    virtual bool IsFailed() { return Mission::IsFailed() || m_destruction->IsFailed(); }
    virtual bool IsRunning() { return Mission::IsRunning() && m_destruction->IsRunning(); }
    virtual bool Load(ScriptReader* s);
    virtual void Update(float dt);
    virtual void Start();
    virtual void HandleEvent(int id, void* data, unsigned int userData);
    virtual void SetFailed(bool failed) {
        Mission::SetFailed(failed);
        m_destruction->SetFailed(failed);
    }

    DestructionMission* m_destruction; // 0x48
};
// end TODO(header)

// TODO(header): the tWorldObject virtuals used here (game/tWorldObject.h declares them, but
// game/tMoveableObject.h, pulled in by Passenger.h, still carries an older tWorldObject stand-in)
class WorldObjectV {
public:
    virtual ~WorldObjectV();                                  // 0x8
    virtual void Display();                                   // 0xC
    virtual void Update(float dt);                            // 0x10
    virtual void SetFullTransform(const rmt::Matrix* matrix); // 0x14
    virtual const rmt::Vector* GetPosition();                 // 0x18
    virtual rmt::Matrix* GetTransform();                      // 0x1C
    virtual void SetPosition(const rmt::Vector* pos);         // 0x20
    virtual void SetTransform(const rmt::Matrix* matrix);     // 0x24
    virtual void vf28();
    virtual void vf2C();
    virtual void vf30();
    virtual void vf34();
    virtual int vf38();
    virtual bool vf3C();
    virtual bool vf40();
    virtual void vf44();
    virtual void SetCellObject(CellObject* object);           // 0x48
    virtual bool vf4C();                                      // 0x4C already destroyed
    virtual void vf50();                                      // 0x50 destroy
    virtual unsigned long long GetTypeUID();                  // 0x54
};
struct WorldObjectEvent {
    void* m_unk0;           // 0x0
    WorldObjectV* m_object; // 0x4
};
// end TODO(header)

// TODO(header): other TUs
extern "C" int strlen(const char* s);
extern "C" char* strcpy(char* dst, const char* src);
extern "C" void fn_8009FB44(NavPlayer* player, rmt::Vector* position, float rotation); // place car
extern "C" void fn_8006F370(const char* name);                                       // play sound
struct PlayerTriggers {
    unsigned char m_pad0[0x158];
};
extern "C" PlayerTriggers lbl_8026AE9C[2];
#ifdef PORT
// TriggerVolumeTracker::RemoveVolumeAt(Vector*, unsigned int): PowerPC passes a struct "by value"
// as a pointer to a copy; x86 copies it onto the stack. The callee only reads it.
extern "C" void fn_800A9C00(PlayerTriggers* self, const rmt::Vector* position, unsigned int mask);
#else
extern "C" void fn_800A9C00(PlayerTriggers* self, rmt::Vector position, unsigned int mask);
#endif
extern "C" EventManager lbl_80269D84;
extern "C" GameLoop lbl_80269D14;
extern "C" TripManager lbl_8026A434;
extern "C" DialogManager lbl_8026AD9C;
extern "C" cGridManager lbl_8026A92C;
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

unsigned int s_commentFrequency = 3;

// 0x8009CE10
void Mission::Start() {
    float rotation = 0.0f;
    rmt::Vector position(rotation, rotation, rotation);
    CarStartLocator* start = p3dFind<CarStartLocator>(m_startUID);
    if (start) {
        position.x = start->m_position.x;
        position.y = start->m_position.y;
        position.z = start->m_position.z;
        rotation = start->m_rotation;
    }
    fn_8009FB44(lbl_8026AA48, &position, rotation);
}

// 0x8009CED4
void Mission::Update(float dt) {}

// 0x8009CED8
void Mission::Fail() {
    if (IsRunning() && !IsComplete()) {
        SetFailed(true);
        Mission* self = this;
        lbl_80269D84.TriggerEvent(0x50, &self);
    }
}

// 0x8009CF64
void Mission::SetRegion(const char* region) {
    int length = strlen(region) + 1;
    m_region = new char[length];
    strcpy(m_region, region);
}

// 0x8009CFB8
// NONMATCHING: frame 0x68 vs 0x78 (caster/position slots 0x18/0x10 low); the inlined Mission::Start carries more inline slots here than the p3dFind chain gives
void DestructionMission::Start() {
    Mission::Start();
}

// 0x8009D084
void DestructionMission::Update(float dt) {}

// 0x8009D088
// NONMATCHING: frame 0x40 vs 0x68; the target keeps the locator in r31 and addresses the flags at +0x20, ours CSEs &flags
void DestructionMission::ClearTrigger(void* position, CellObject* cell) {
    TriggerLocator* locator = (TriggerLocator*)cell->m_object;
    const rmt::Vector* pos = (const rmt::Vector*)position;
    float dx = pos->x - locator->m_position.x;
    float dz = pos->z - locator->m_position.z;
    rmt::Vector delta(dx, 0.0f, dz);
    if (locator && TestFlag(locator, 0x40) >= 1 && delta.Magnitude() <= 5.0f) {
        ClearFlag(locator, 0x40);
        ClearFlag(locator, 1);
    }
}

// 0x8009D120
// NONMATCHING: object/position registers r29/r28 swapped (target r28/r29)
void DestructionMission::HandleEvent(int id, void* data, unsigned int userData) {
    switch (id) {
    case 0xB: {
        if (lbl_8026A434.m_state == 4) {
            return;
        }
        WorldObjectV* object = ((WorldObjectEvent*)data)->m_object;
        if (object->GetTypeUID() != m_object) {
            return;
        }
        if (object->vf4C()) {
            return;
        }
        fn_8006F370("bonus");
        m_completed++;
        object->vf50();
        const rmt::Vector* position = object->GetPosition();
        lbl_8026A92C.ForEach(0x4000000, ClearTrigger, (void*)position, false, 0,
                             object->GetPosition()->x, object->GetPosition()->z, 5.0f);
#ifdef PORT
        fn_800A9C00(lbl_8026AE9C, object->GetPosition(), 0x4000000);
#else
        fn_800A9C00(lbl_8026AE9C, *object->GetPosition(), 0x4000000);
#endif
        if (m_completed % s_commentFrequency == 0 && m_completed != m_total) {
            lbl_8026AD9C.fn_8008F068(lbl_80269DA4.fn_800183D0());
        }
        break;
    }
    }
}

// 0x8009D2EC
// NONMATCHING: frame right; caster slots 0x10 low and position 4 low (inlined Mission::Start/p3dFind slot layout)
void TripMission::Start() {
    Mission::Start();
    if (m_trips && m_trips[0]) {
        m_trips[0]->m_unk8 = p3dFind<PickupLocator>(m_trips[0]->m_pickup);
        m_trips[0]->m_unk8->AddRef();
        m_trips[0]->m_unk18 = p3dFind<DropoffLocator>(m_trips[0]->m_dropoff);
        m_trips[0]->m_unk18->AddRef();
        TL(m_trips[0]->m_unk8)->m_flags |= 1;
    }
    for (unsigned int i = 0; i < m_total; i++) {
        if (m_trips[i]) {
            m_trips[i]->m_unk20 = new Passenger(m_trips[i]->m_passengerId);
            m_trips[i]->m_unk20->AddRef();
            lbl_8026A434.AddPassenger(m_trips[i]->m_unk20, m_trips[i]->m_unk8, m_trips[i]->m_unk18);
        }
    }
}

// 0x8009D550
TripMission::~TripMission() {
    for (unsigned int i = 0; i < m_total; i++) {
        if (m_trips[i]) {
            delete m_trips[i];
            m_trips[i] = 0;
        }
    }
    delete[] m_trips;
    m_trips = 0;
}

// 0x8009D644
Trip::~Trip() {
    if (m_unk8) {
        fn_8015A4C0(m_unk8);
    }
    if (m_unk18) {
        fn_8015A4C0(m_unk18);
    }
    if (m_unk20) {
        fn_8015A4C0(m_unk20);
    }
    m_unk8 = 0;
    m_unk18 = 0;
}

// 0x8009D6CC
void TripMission::Update(float dt) {}

// 0x8009D6D0
void TripMission::HandleEvent(int id, void* data, unsigned int userData) {
    switch (id) {
    case 0x1C:
        m_completed++;
        if (m_completed < m_total) {
            TL(m_trips[m_completed]->m_unk8)->m_flags |= 1;
        }
        break;
    }
}

// 0x8009D714
void TripMission::OnPickup(PickupLocator* pickup) {
    Passenger* passenger = (Passenger*)pickup->m_unk98;
    Passenger::SetTimeLimit(-1);
    lbl_8026A434.ShowPickups(false);
    TL(passenger->GetDestination())->m_flags |= 1;
    Passenger* data = passenger;
    lbl_80269D84.TriggerEvent(0x18, &data);
    lbl_80269D14.PushState(0x80, true);
}

// 0x8009D7A4
void TripMission::OnDropoff(Passenger* passenger) {
    TL(passenger->GetDestination())->m_flags &= ~1;
    Passenger* data = passenger;
    lbl_80269D84.TriggerEvent(0x1C, &data);
    lbl_80269D14.PushState(0x100, true);
}

// 0x8009D81C
void TripMission::SetTrip(unsigned int index, Trip* trip) {
    if (m_trips && index < m_total) {
        if (m_trips[index]) {
            delete m_trips[index];
        }
        m_trips[index] = trip;
    }
}

// 0x8009D8D8
PickupLocator* TripMission::GetCurrentPickup() {
    Trip* trip = GetTrip(m_completed);
    if (trip) {
        return trip->m_unk8;
    }
    return 0;
}

// 0x8009D91C
DropoffLocator* TripMission::GetLastDropoff() {
    Trip* trip = GetTrip(m_completed - 1);
    if (trip) {
        return trip->m_unk18;
    }
    return 0;
}

// 0x8009D964
void DestructiveTripMission::Start() {
    TripMission::Start();
}

// 0x8009D984
void DestructiveTripMission::Update(float dt) {
    TripMission::Update(dt);
    m_destruction->Update(dt);
}

// 0x8009D9B4
void DestructiveTripMission::HandleEvent(int id, void* data, unsigned int userData) {
    TripMission::HandleEvent(id, data, userData);
    m_destruction->HandleEvent(id, data, userData);
}

// 0x8009DA28
// (__sinit_TripMission_cpp)

// (merged from game/Mission.cpp)
// @rename 0x8009DA64 @16@__dt__7MissionFv
// (merged from game/TripMission_2.cpp)
// @rename 0x8009DA6C @16@HandleEvent__11TripMissionFiPvUi
// @rename 0x8009DA74 @16@__dt__11TripMissionFv
// @rename 0x8009DA7C SetFailed__7MissionFb
// @rename 0x8009DA84 IsRunning__7MissionFv
// @rename 0x8009DAEC __dt__7MissionFv
// (merged from pure3d/tSafeEntityCaster_PickupLocator_.cpp)
// @rename 0x8009DB7C Cast__34tSafeEntityCaster<13PickupLocator>FP7tEntity
// @rename 0x8009DBB0 Cast__36tSafeEntityCaster<15CarStartLocator>FP7tEntity
