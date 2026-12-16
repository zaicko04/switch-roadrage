#ifndef GAME_MISSION_H
#define GAME_MISSION_H

// The single-player missions. The TripMission TU: .text 0x8009CE10-0x8009DBE4 (provisional units
// game/TripMission.cpp, game/Mission.cpp, game/TripMission_2.cpp and
// pure3d/tSafeEntityCaster_PickupLocator_.cpp), .data 0x80214678-0x80214860.
// The ctors and the Load methods are in the MissionManager TU (src/game/MissionManager.cpp).

#include "game/Passenger.h"
#include "game/EventListener.h"

class ScriptReader;
class CellObject;

// Keeps game/DestructiveTripMission.h from declaring its own copies of these classes.
#ifndef GAME_MISSION_TODO_MM
#define GAME_MISSION_TODO_MM

// vtable 0x802147CC, size 0x40. Vtable slots (Mission*): 0x8 dtor, 0x1C IsComplete, 0x20 IsFailed,
// 0x24 IsRunning, 0x28 Load, 0x2C Update, 0x30 Start, 0x34 HandleEvent (appended EventListener
// override), 0x38 SetFailed.
class Mission : public tEntity, public EventListener {
public:
    Mission() {
        m_unk18 = 0.0f;
        m_timeLimit = 0.0f;
        m_completed = 0;
        m_total = 0;
        m_failed = false;
        m_region = 0;
        m_vehicleId = 0;
    }
    virtual ~Mission() {
        if (m_region) {
            delete[] m_region;
            m_region = 0;
        }
    }
    virtual bool IsComplete() {
        if (!IsFailed() && m_completed >= m_total) {
            return true;
        }
        return false;
    }
    virtual bool IsFailed() { return m_failed; }
    virtual bool IsRunning() {
        if (!IsFailed() && !IsComplete()) {
            return true;
        }
        return false;
    }
    virtual bool Load(ScriptReader* s) = 0;
    virtual void Update(float dt);
    virtual void Start();
    virtual void HandleEvent(int id, void* data, unsigned int userData) = 0;
    virtual void SetFailed(bool failed) { m_failed = failed; }

    void Fail();
    void SetRegion(const char* region);

    float m_unk18;                 // 0x18
    float m_timeLimit;             // 0x1C seconds
    int m_completed;               // 0x20
    unsigned int m_total;          // 0x24
    unsigned long long m_startUID; // 0x28 "carstart" locator
    bool m_failed;                 // 0x30
    char* m_region;                // 0x34
    int m_vehicleId;               // 0x38
#ifdef PORT
    // 0x3C-0x40 is tail padding (8-byte aligned by tEntity uid): CodeWarrior never reuses it, GCC would.
    unsigned char port_tail3C[4];
#endif
};

class DropoffLocator;

// One pickup/dropoff leg of a TripMission (size 0x28).
struct Trip {
    Trip() {
        m_unk8 = 0;
        m_unk18 = 0;
        m_passengerId = 0;
        m_unk20 = 0;
    }
    ~Trip();

    unsigned long long m_pickup;  // 0x0 locator uid
    PickupLocator* m_unk8;        // 0x8
    unsigned long long m_dropoff; // 0x10 locator uid
    DropoffLocator* m_unk18;      // 0x18
    int m_passengerId;            // 0x1C character
    Passenger* m_unk20;           // 0x20
};

// vtable 0x80214700, size 0x48
class TripMission : public Mission {
public:
    TripMission() { m_trips = 0; }
    virtual ~TripMission();
    virtual bool Load(ScriptReader* s);
    virtual void Update(float dt);
    virtual void Start();
    virtual void HandleEvent(int id, void* data, unsigned int userData);

    Trip* LoadTrip(ScriptReader* s, int index);
    void OnPickup(PickupLocator* pickup);
    void OnDropoff(Passenger* passenger);
    void SetTrip(unsigned int index, Trip* trip);
    PickupLocator* GetCurrentPickup();
    DropoffLocator* GetLastDropoff();
    Trip* GetTrip(unsigned int index) {
        if (index < m_total && m_trips) {
            return m_trips[index];
        }
        return 0;
    }

    Trip** m_trips; // 0x40
#ifdef PORT
    // 0x44-0x48 is tail padding (8-byte aligned by tEntity uid): CodeWarrior never reuses it, GCC would.
    unsigned char port_tail44[4];
#endif
};

// size 0x48. Its dtor (the key function) and Load live in the MissionManager TU.
class DestructionMission : public Mission {
public:
    DestructionMission() { m_object = 0; }
    virtual ~DestructionMission();
    virtual bool Load(ScriptReader* s);
    virtual void Update(float dt);
    virtual void Start();
    virtual void HandleEvent(int id, void* data, unsigned int userData);

    static void ClearTrigger(void* position, CellObject* cell);

    unsigned long long m_object; // 0x40 type uid of the objects to destroy
};

#endif

#endif
