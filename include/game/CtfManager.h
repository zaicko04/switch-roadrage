#ifndef GAME_CTFMANAGER_H
#define GAME_CTFMANAGER_H

// The CtfManager TU: .text 0x8009AD20-0x8009CE10 (provisional units game/CtfManager.cpp and
// game/CtfManager_2.cpp), .data 0x802144D0-0x80214678, .sdata 0x802A30A8-0x802A30DC,
// .sdata2 0x802AA948-0x802AA958, .rodata 0x801FD0B0 (the passenger character ids).
// "Capture the flag" mode (game mode 4, two players): a passenger waits at a pickup locator;
// whoever gets there first carries the passenger to a dropoff, the other player can steal it
// by ramming. Pickups and dropoffs are chosen so that neither player is favoured (a trailing
// player gets a handicap).

#include "game/Task.h"
#include "game/Passenger.h"
#include "game/CNavArrow.h"
#include "game/EventListener.h"
#include "game/cViewDisplay.h"
#include "msl/vector"

// size 0x70, vtable 0x80214584 (Task part) / 0x802145A8 (EventListener part)
class CtfManager : public Task, public EventListener {
public:
    // A pickup or dropoff locator and how often it has been used.
    struct LocatorEntry {
        LocatorEntry(TriggerLocator* locator, int uses) : m_locator(locator), m_uses(uses) {}

        TriggerLocator* m_locator; // 0x0
        int m_uses;         // 0x4
    };
    // A passenger with its DrawPassenger handle in each player's view.
    struct PassengerEntry {
        PassengerEntry(Passenger* passenger) : m_passenger(passenger), m_uses(0) {}

        Passenger* m_passenger; // 0x0
        int m_draw[2];          // 0x4 cViewDisplay ids
        int m_uses;             // 0xC
    };

    CtfManager();
    virtual ~CtfManager();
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

    void Init();
    NavPlayer* GetCarrier();
    Passenger* GetPassenger();
    void StartGame();
    void EndGame();
    void Update(FlowServer* server, int id, int elapsed, unsigned int mask, int userData);
    void NewRound();
    void ComputeDistances(int player, float* pickupDist, float* dropoffDist);
    void LoadPickups();
    void LoadDropoffs();
    void OnPickup(int player);
    void OnDropoff();
    void LoadPassengers();
    int ChoosePassenger();

    // 0x0 Task vptr, 0x4 EventListener
    std::vector<LocatorEntry> m_pickups;     // 0xC
    std::vector<LocatorEntry> m_dropoffs;    // 0x18
    std::vector<PassengerEntry> m_passengers; // 0x24
    int m_scores[2];                         // 0x30 deliveries per player
    bool m_lastDelivery;                     // 0x38 the carrier wins with this delivery
    int m_state;                             // 0x3C 0 idle, 1 waiting for a pickup, 2 carrying
    int m_carrier;                           // 0x40 player carrying the passenger (-1: none)
    TriggerLocator* m_pickup;                    // 0x44
    TriggerLocator* m_dropoff;                    // 0x48
    TriggerLocator* m_prevDropoff;                  // 0x4C
    Passenger* m_passenger;                  // 0x50
    Passenger* m_prevPassenger;              // 0x54
    int m_stealTimer;                        // 0x58 ms until the passenger can be stolen again
    unsigned int m_elapsed;                  // 0x5C
    float m_markerScale;                     // 0x60 saved pickup marker scale
    rmt::Vector m_markerPosition;            // 0x64 saved pickup marker position
};

#endif
