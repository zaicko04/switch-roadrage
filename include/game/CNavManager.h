#ifndef GAME_CNAVMANAGER_H
#define GAME_CNAVMANAGER_H

#include "game/Task.h"
#include "game/NavSolver.h"
#include "game/CNavArrow.h"
#include "game/EventListener.h"
#include "game/cRenderEngine.h"

class CNavMap;
class tView;

// Shows each player the way to the current destination: owns the route solver, one CNavArrow
// (3D arrow) and one CNavMap (overlay map) per player, and follows the game events of the
// single-player (modes 2, 3, 5) and CTF (mode 4) games.
// The CNavManager TU: .text 0x8007C7B8-0x8007DE1C (the provisional units game/CNavManager_2.cpp,
// game/Passenger.cpp and game/CNavManager_3.cpp are its thunks and weak inlines),
// vtable 0x80210928, size 0x70
class CNavManager : public Task, public EventListener {
public:
    float GetDistance(unsigned long long to, unsigned long long from, bool direct);
    virtual void OnUpdate(FlowServer* server, int id, unsigned int x, unsigned int y,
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
    virtual const char* GetName() { return "Nav Manager"; }
    virtual void HandleEvent(int id, void* data, unsigned int userData);
    CNavManager();
    void Init();
    virtual ~CNavManager();
    void SetViewport(tView* view, int x, int y, int w, int h);
    void HandleEventSingle(int id, void* data, unsigned int userData);
    void HandleEventCtf(int id, void* data, unsigned int userData);
    void HandleEventTrip(int id, void* data, unsigned int userData);
    void UpdateSingle(FlowServer* server, int id, unsigned int elapsed);
    void UpdateCtf(FlowServer* server, int id, unsigned int elapsed);
    void UpdatePlayer(int player, unsigned int elapsed);
    void ResetPlayer(int player);

    // 0x0 Task, 0x4 EventListener
    NavSolver m_solver;        // 0xC
    int m_state[2];            // 0x30 0 off, 1 searching, 2 route to the target, 3 follow the flag
    CNavArrow* m_arrows[2];    // 0x38
    int m_arrowIds[2];         // 0x40 ids in the player views
    bool m_sound[2];           // 0x48 play the "arrived" sound on the next approach
    int m_blinkTimer[2];       // 0x4C
    bool m_blinkOn[2];         // 0x54
    CNavMap* m_maps[2];        // 0x58
    int m_mapIds[2];           // 0x60 ids in the player overlays
    unsigned int m_elapsed;    // 0x68
    float m_distance;          // 0x6C
};

#endif
