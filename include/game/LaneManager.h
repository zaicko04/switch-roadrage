#ifndef GAME_LANEMANAGER_H
#define GAME_LANEMANAGER_H

#include "game/Task.h"
#include "game/cRenderEngine.h"
#include "game/Lane.h"

class CPrimGroupShadow;

// Builds a Lane (plus its child lanes) for every DirectionalSpline of the "Splines" inventory
// section when the game enters a race state, and a CrashLane as the last lane; drops them again
// when it leaves. The global instance is lbl_8026ABDC. vtable 0x80213AE0. size 0x14
class LaneManager : public Task {
public:
    LaneManager();
    virtual ~LaneManager();
    virtual void OnUpdate(FlowServer* server, int id, unsigned int x, unsigned int y,
                          unsigned int mask, int userData);
    virtual void OnUpdate2(FlowServer* server, int id, unsigned int x, unsigned int y,
                           unsigned int a, unsigned int b, int userData) {}
    virtual void OnEnter(FlowServer* server, int id, unsigned int oldState, unsigned int newState,
                         int userData) {}
    virtual bool OnInput(FlowServer* server, int id, unsigned int oldState, unsigned int newState,
                         int userData);
    virtual void OnLeave(FlowServer* server, int id, unsigned int oldState, unsigned int newState,
                         int userData);
    virtual const char* GetName() { return "LaneManager"; }

    void Load();
    void AddCrashTraffic(Traffic* traffic);
    void Update(unsigned int ms);
    bool IsClear(const rmt::Vector* pos);
    bool CheckCrash(const rmt::Vector* pos);
    void fn_800975B4();
    // implemented in the DrawTraffic TU
    void fn_80053170(CPrimGroupShadow* shadow);
    void fn_800534D0();

    static unsigned int GetNumLanes() { return DirectionalSpline::s_laneCount + 1; }

    Lane** m_lanes; // 0x4 GetNumLanes() lanes, the CrashLane last
    unsigned char m_pad8[0xC];
};

#endif
