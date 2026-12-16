#ifndef GAME_TRIGGERVOLUMETRACKER_H
#define GAME_TRIGGERVOLUMETRACKER_H

// The TriggerVolumeTracker TU (src/game/TriggerVolumeTracker.cpp): .text 0x800A8CB4-0x800AA0A4.
// Its weak tail (an inline Vehicle virtual at 0x800AA090, then GetName at 0x800AA098) covers
// the provisional units game/Vehicle.cpp and game/TriggerVolumeTracker_2.cpp, which #include
// the source file. .data 0x80215D00-0x80215D64 (RTTI name, base list, vtable, task name).

#include "game/Task.h"
#include "game/TriggerVolume.h"
#include "game/cRenderEngine.h"

class Vehicle;
class Locator;
class CellObject;

// One per-type "volume the car is in" slot. Two element types, one per array: each array's
// __construct_array gets its own weak ctor (0x800A8EF8 for the event slots, 0x800A8EE8 for
// the sound slots).
struct TriggerSlot {
    TriggerSlot() : m_volume(0), m_seen(false) {}
    TriggerVolume* m_volume; // 0x0
    bool m_seen;             // 0x4 found again by this frame's grid query
};
struct SoundTriggerSlot : public TriggerSlot {
    SoundTriggerSlot() {}
};

// Tracks which trigger volumes one player's car is inside. Each frame (OnUpdate) it queries
// the world grid around the car; the event and camera-cut locators raise event 0x42 on entry
// and 0x43 on exit, ambient-sound locators start/stop their sound, and every other volume
// goes into the m_volumes list (with its locator type bits in m_flags) for that frame.
// Global instances lbl_8026AE9C[4] (defined in the PedestrianManager TU).
// vtable 0x80215D24, size 0x158
class TriggerVolumeTracker : public Task {
public:
    TriggerVolumeTracker();
    virtual ~TriggerVolumeTracker();
    virtual void OnUpdate(FlowServer* server, int id, unsigned int x, unsigned int y,
                          unsigned int mask, int userData);
    virtual void OnUpdate2(FlowServer* server, int id, unsigned int x, unsigned int y,
                           unsigned int a, unsigned int b, int userData);
    virtual void OnEnter(FlowServer* server, int id, unsigned int oldState, unsigned int newState,
                         int userData);
    virtual bool OnInput(FlowServer* server, int id, unsigned int oldState, unsigned int newState,
                         int userData);
    virtual void OnLeave(FlowServer* server, int id, unsigned int oldState, unsigned int newState,
                         int userData);
    virtual const char* GetName() { return "Trigger Volume Tracker Task"; }

    static void GridCallback(void* data, CellObject* object);
    void CheckVolume(TriggerVolume* volume);
    void Init(int player);
    void Setup();
    void UpdateWorldBox();
    bool TestVolume(TriggerVolume* volume);
    bool IsVolumeActive(TriggerVolume* volume);
    TriggerVolume* GetActiveVolume(unsigned int mask);
    bool AddToSlots(TriggerVolume* volume, TriggerSlot* slots);
    void EnterVolume(TriggerVolume* volume);
    void RemoveVolume(TriggerVolume* volume);
    TriggerVolume* RemoveVolumeAt(rmt::Vector* position, unsigned int type);
    void RemoveIndex(unsigned int index);
    void ExitEvent(TriggerVolume* volume);
    void ExitSound(TriggerVolume* volume);
    Locator* GetCurrentLocator();
    Locator* GetNearestLocator();
    void GetPosition(rmt::Vector* out);
    static void NearestCallback(void* data, CellObject* object);

    TriggerVolume* m_volumes[10];     // 0x4
    TriggerSlot m_eventSlots[10];     // 0x2C
    SoundTriggerSlot m_soundSlots[10]; // 0x7C
    unsigned int m_count;             // 0xCC
    int m_player;                     // 0xD0 (0-1 human, 2-3 AI)
    Vehicle* m_vehicle;               // 0xD4
    // The trigger box corners from the VehicleDB, then the same in world space. Separate
    // members, not arrays: an array of rmt::Vector would get a __construct_array call.
    rmt::Vector m_localBox0;          // 0xD8
    rmt::Vector m_localBox1;          // 0xE4
    rmt::Vector m_localBox2;          // 0xF0
    rmt::Vector m_localBox3;          // 0xFC
    rmt::Vector m_worldBox0;          // 0x108
    rmt::Vector m_worldBox1;          // 0x114
    rmt::Vector m_worldBox2;          // 0x120
    rmt::Vector m_worldBox3;          // 0x12C
    float m_radius;                   // 0x138 largest corner distance
    bool m_enabled;                   // 0x13C
    unsigned int m_flags;             // 0x140 locator type bits of m_volumes
    Locator* m_current;               // 0x144 last road locator (types 0x21200)
    rmt::Vector m_position;           // 0x148 the car position when m_current was set
    unsigned int m_unk154;            // 0x154
};

extern "C" TriggerVolumeTracker lbl_8026AE9C[4];

#endif
