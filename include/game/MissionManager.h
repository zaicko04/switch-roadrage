#ifndef GAME_MISSIONMANAGER_H
#define GAME_MISSIONMANAGER_H

// The MissionManager TU: .text 0x8009DBE4-0x8009F4B0 (provisional units game/MissionManager.cpp,
// game/MissionManager_2.cpp, game/DestructiveTripMission.cpp, game/MissionManager_3.cpp),
// .data 0x80214978-0x80214C98. Loads "missionN" from missions.seq when the game enters mission
// mode, runs it, and forwards game events to it. The global instance is lbl_8026A538.

#include "game/Task.h"
#include "game/EventListener.h"
#include "game/cRenderEngine.h"
#include "game/DestructiveTripMission.h"

#include "pure3d/tScriptLoader.h"

// Loads the mission named by lbl_8026A538.m_missionUID out of a mission script.
// vtable 0x80214BF0, size 0x10
class tMissionScriptLoader : public tScriptLoader {
public:
    tMissionScriptLoader() {}
    virtual int Process(ScriptReader* s);
    Mission* LoadMission(ScriptReader* s);
};

// vtable 0x80214C50
class MissionManager : public EventListener, public Task {
public:
    virtual ~MissionManager();
    void RegisterEvents();
    virtual void OnUpdate(FlowServer* server, int id, unsigned int elapsed, unsigned int y,
                          unsigned int mask, int userData);
    virtual void OnUpdate2(FlowServer* server, int id, unsigned int x, unsigned int y,
                           unsigned int a, unsigned int b, int userData) {}
    virtual void OnEnter(FlowServer* server, int id, unsigned int oldState, unsigned int newState,
                         int userData);
    virtual bool OnInput(FlowServer* server, int id, unsigned int oldState, unsigned int newState,
                         int userData);
    virtual void OnLeave(FlowServer* server, int id, unsigned int oldState, unsigned int newState,
                         int userData);
    virtual void HandleEvent(int id, void* data, unsigned int userData);
    void StartMission();
    bool LoadMission(int index);
    void fn_8009E22C(int arg);
    void fn_8009E27C(int arg);
    const char* GetRegion();
    int GetVehicleId();

    void SetMission(Mission* mission) {
        if (m_mission) {
            fn_8015A4C0(m_mission);
        }
        m_mission = mission;
        m_mission->AddRef();
    }

    // 0x0 EventListener, 0x8 Task
    Mission* m_mission;                // 0xC
    unsigned long long m_missionUID;   // 0x10 uid of "missionN"
};

extern "C" MissionManager lbl_8026A538;

#endif
