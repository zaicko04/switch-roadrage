#ifndef GAME_DESTRUCTIVETRIPMISSION_H
#define GAME_DESTRUCTIVETRIPMISSION_H

// A passenger (trip) mission that also asks for a destruction goal. Its code lives in the
// MissionManager TU (src/game/MissionManager.cpp): Load 0x8009EDB8 plus the weak inlines
// 0x8009F268-0x8009F428. vtable 0x80214AB4, size 0x50.

#include "game/EventListener.h"
#include "game/tWorldObject.h"

#include "game/ScriptReader.h"

// TODO(header): Mission (game/Mission.h; the TripMission TU 0x8009CE10-0x8009DB7C)
#ifndef GAME_MISSION_TODO_MM
#define GAME_MISSION_TODO_MM
// size 0x40; vtable slots (Mission*): 0x8 dtor, 0x1C IsComplete, 0x20 IsFailed, 0x24 IsRunning,
// 0x28 Load, 0x2C Update, 0x30 Start, 0x34 HandleEvent (appended EventListener override),
// 0x38 SetFailed. The ctor is emitted weak in the MissionManager TU (0x8009F1F0).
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
    virtual void HandleEvent(int id, void* data, unsigned int userData);
    virtual void SetFailed(bool failed) { m_failed = failed; }

    float m_unk18;                 // 0x18
    float m_timeLimit;             // 0x1C seconds
    int m_completed;               // 0x20
    unsigned int m_total;          // 0x24
    unsigned long long m_startUID; // 0x28 "carstart"
    bool m_failed;                 // 0x30
    char* m_region;                // 0x34
    int m_vehicleId;               // 0x38
#ifdef PORT
    // 0x3C-0x40 is tail padding (8-byte aligned by tEntity uid): CodeWarrior never reuses it, GCC would.
    unsigned char port_tail3C[4];
#endif
};
extern "C" void fn_8009CED8(Mission* mission);                     // fail the mission
extern "C" void fn_8009CF64(Mission* mission, const char* region); // set the region name

// One pickup/dropoff leg of a TripMission (size 0x28).
struct Trip {
    Trip() {
        m_unk8 = 0;
        m_unk18 = 0;
        m_passengerId = 0;
        m_unk20 = 0;
    }

    unsigned long long m_pickup;  // 0x0
    int m_unk8;                   // 0x8
    unsigned long long m_dropoff; // 0x10
    int m_unk18;                  // 0x18
    int m_passengerId;            // 0x1C
    int m_unk20;                  // 0x20
};

// size 0x48
class TripMission : public Mission {
public:
    TripMission() { m_trips = 0; }
    virtual ~TripMission(); // 0x8009D550
    virtual bool Load(ScriptReader* s);
    virtual void Update(float dt);
    virtual void Start();
    virtual void HandleEvent(int id, void* data, unsigned int userData);

    Trip* LoadTrip(ScriptReader* s, int index);

    Trip** m_trips; // 0x40
#ifdef PORT
    // 0x44-0x48 is tail padding (8-byte aligned by tEntity uid): CodeWarrior never reuses it, GCC would.
    unsigned char port_tail44[4];
#endif
};
extern "C" void fn_8009D714(TripMission* mission, int arg);
extern "C" void fn_8009D7A4(TripMission* mission, int arg);
extern "C" void fn_8009D81C(TripMission* mission, int index, Trip* trip); // AddTrip

// size 0x48. Its dtor (the key function) and Load live in the MissionManager TU.
class DestructionMission : public Mission {
public:
    DestructionMission() { m_object = 0; }
    virtual ~DestructionMission();
    virtual bool Load(ScriptReader* s);
    virtual void Update(float dt);
    virtual void Start();
    virtual void HandleEvent(int id, void* data, unsigned int userData);

    unsigned long long m_object; // 0x40
};
#endif
// end TODO(header)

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
    virtual void SetFailed(bool failed) {
        Mission::SetFailed(failed);
        m_destruction->SetFailed(failed);
    }

    DestructionMission* m_destruction; // 0x48
};

#endif
