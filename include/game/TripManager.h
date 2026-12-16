#ifndef GAME_TRIPMANAGER_H
#define GAME_TRIPMANAGER_H

// The TripManager TU: .text 0x800978BC-0x8009AD20 (the tail from 0x8009A670 holds the
// EventListener thunks, the weak std::vector<TripManager::CharacterSlot> / std::vector<int>
// members, the inline Task slots 2 and 4 and tSafeEntityCaster<DropoffLocator>::Cast),
// .data 0x80213C00-0x802144D0, .sdata 0x802A2FE0-0x802A30A8, .sdata2 0x802AA920-0x802AA948,
// .rodata 0x801FD038 (the passenger character ids), bss 0x8027C328, sbss 0x802A9230-0x802A9268.
// Runs the single-player taxi game (game modes 2, 3 and 5): spawns a passenger at every pickup
// locator, picks them up and drops them off, adds trip time and fares and decides the trip
// bonus. Its tunables are read from "trip.cfg".

#include "game/Task.h"
#include "game/Passenger.h"
#include "game/EventListener.h"
#include "game/cRenderEngine.h"
#include "msl/vector"

class CellObject;
class DropoffLocator;
struct NavPlayer;

// size 0x78, vtable 0x802143D4 (Task part) / 0x802143F8 (EventListener part). The global
// instance is lbl_8026A434 (constructed in the PedestrianManager TU).
class TripManager : public Task, public EventListener {
public:
    // A passenger character and how many passengers of it were spawned.
    struct CharacterSlot {
        CharacterSlot() {}
        CharacterSlot(const CharacterSlot& other)
            : m_character(other.m_character), m_count(other.m_count) {}

        int m_character; // 0x0
        int m_count;     // 0x4
    };

    TripManager();
    static void SetWrongWayAngle(float degrees);
    static void SetMission(const char* name);
    void LoadConfig();
    void Init();
    virtual ~TripManager();
    virtual void OnUpdate(FlowServer* server, int id, unsigned int elapsed, unsigned int frame,
                          unsigned int mask, int userData);
    virtual void OnUpdate2(FlowServer* server, int id, unsigned int x, unsigned int y,
                           unsigned int a, unsigned int b, int userData) {}
    virtual void OnEnter(FlowServer* server, int id, unsigned int oldState, unsigned int newState,
                         int userData);
    virtual bool OnInput(FlowServer* server, int id, unsigned int oldState, unsigned int newState,
                         int userData) {
        return true;
    }
    virtual void OnLeave(FlowServer* server, int id, unsigned int oldState, unsigned int newState,
                         int userData);
    virtual void HandleEvent(int id, void* data, unsigned int userData);

    void StartGame();
    void EndGame();
    void SpawnPassengers();
    void AddPassenger(Passenger* passenger, TriggerLocator* pickup, Locator* destination);
    DropoffLocator* ChooseDestination(TriggerLocator* pickup);
    void Update(FlowServer* server, int id, unsigned int elapsed, unsigned int mask,
                int userData);
    void PickUp(PickupLocator* pickup);
    void DropOff(Passenger* passenger);
    void ReplacePassenger(Passenger* passenger, TriggerLocator* pickup);
    void ShowPickups(bool show);
    void UpdateHighlights();
    int GetDestinationId();
    Passenger* GetPassenger();
    NavPlayer* GetCarrier();
    int GetPlayer();
    void InitCharacters();
    int ChooseCharacter(TriggerLocator* pickup);
    bool fn_8009A4EC();
    static void CheckPickup(void* context, CellObject* object);
    bool IsRunning();

    // 0x0 Task vptr, 0x4 EventListener
    std::vector<Passenger*> m_passengers;      // 0xC
    int m_state;                  // 0x18 0 looking, 1 picking up, 2 driving, 3 dropping off, 4 over
    Passenger* m_passenger;       // 0x1C the passenger in the car
    int m_lastCharacter;          // 0x20 character of the last passenger dropped off
    int m_rideType;               // 0x24 1 normal, 2 safe, 3 destructive
    int m_style;                  // 0x28 trip style shown by the bonus overlay
    int m_bonus;                  // 0x2C
    int m_fare;                   // 0x30
    int m_rating;                 // 0x34
    float m_dollarsPerSecond;     // 0x38
    float m_dollarsMultiplier;    // 0x3C
    float m_money;                // 0x40 fraction of a dollar not yet paid
    unsigned int m_tripTime;      // 0x44
    int m_goalCount;              // 0x48 collisions counted for the ride goal
    int m_goal;                   // 0x4C
    int m_collisions;             // 0x50
    int m_startTime;              // 0x54
    int m_pickups;                // 0x58
    int m_dropoffs;               // 0x5C
    unsigned int m_elapsed;       // 0x60
    std::vector<CharacterSlot> m_characters; // 0x64
    Passenger* m_removed;         // 0x70 passenger to remove on the next update
    Passenger* m_previous;        // 0x74 the passenger dropped off last
};

#endif
