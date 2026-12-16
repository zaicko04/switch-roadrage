#ifndef GAME_PEDESTRIANMANAGER_H
#define GAME_PEDESTRIANMANAGER_H

// The PedestrianManager TU is .text 0x80087A54-0x80088B54 (provisional units
// game/PedestrianManager_3.cpp and _4.cpp). The global instance is lbl_8026AD20, defined in the
// CGameSettings TU (see game/PedestrianManager.cpp, which also holds the weak dtor 0x800192B0).

#include "game/Task.h"
#include "game/cRenderEngine.h"

// TODO(header): IRenderable (vtable 0x80205A94)
#ifndef GAME_IRENDERABLE_DECLARED
#define GAME_IRENDERABLE_DECLARED
class IRenderable {
public:
    virtual ~IRenderable() {}
    virtual void Display() = 0;
};
#endif
// end TODO(header)

class CellObject;

// Keeps a pool of 10 pedestrians and places them at the pedestrian locators near the players:
// each frame it walks the grid cells around every player car and moves a free pedestrian to a
// visible locator; pedestrians that no player can see any more are taken out of the grid again.
// Draws them (with their shadows) in every player view. vtable 0x80211F34, size 0x18
class PedestrianManager : public Task, public IRenderable {
public:
    virtual ~PedestrianManager() {}
    virtual void OnUpdate(FlowServer* server, int id, unsigned int x, unsigned int y,
                          unsigned int mask, int userData);                         // 0x80087A58
    virtual void OnUpdate2(FlowServer* server, int id, unsigned int x, unsigned int y,
                           unsigned int a, unsigned int b, int userData);           // 0x80087AA8
    virtual void OnEnter(FlowServer* server, int id, unsigned int oldState, unsigned int newState,
                         int userData);                                             // 0x80087AAC
    virtual bool OnInput(FlowServer* server, int id, unsigned int oldState, unsigned int newState,
                         int userData) {
        return true;
    }
    virtual void OnLeave(FlowServer* server, int id, unsigned int oldState, unsigned int newState,
                         int userData);                                             // 0x80087CD8
    virtual const char* GetName() { return "Pedestrian Manager Task"; }
    virtual void Display(); // 0x80088628

    void fn_80087A54();
    void Update(unsigned int ms);                               // 0x80087DFC
    static void Spawn(void* context, CellObject* object);       // 0x80088190 (grid callback)
    static void AddModel(const char* name);                     // 0x800883F8 (LocatorLoader)

    // 0x0 Task vptr, 0x4 IRenderable vptr
    float m_dt;            // 0x8 seconds of the last update
    unsigned int m_ms;     // 0xC accumulated milliseconds
    unsigned int m_viewIds[2]; // 0x10 the renderable ids in the player views
};

#endif
