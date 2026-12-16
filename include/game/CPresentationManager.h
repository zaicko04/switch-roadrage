#ifndef GAME_CPRESENTATIONMANAGER_H
#define GAME_CPRESENTATIONMANAGER_H

#include "game/EventListener.h"

#include "game/Task.h"

// Runs the presentation sequence shown before a race (the timed intro states 0-6) and forwards
// presentation-related events to the GUI system.
// size 0x18
class CPresentationManager : public Task, public EventListener {
public:
    CPresentationManager();
    virtual ~CPresentationManager();
    void Init();
    virtual void OnUpdate(FlowServer* server, int id, unsigned int elapsedMs, unsigned int y, unsigned int state, int userData);
    virtual void OnUpdate2(FlowServer* server, int id, unsigned int x, unsigned int y, unsigned int a, unsigned int b, int userData);
    virtual void OnEnter(FlowServer* server, int id, unsigned int oldState, unsigned int newState, int userData);
    virtual bool OnInput(FlowServer* server, int id, unsigned int oldState, unsigned int newState, int userData);
    virtual void OnLeave(FlowServer* server, int id, unsigned int oldState, unsigned int newState, int userData);
    virtual void HandleEvent(int id, void* data, unsigned int userData);

    // 0x0 Task, 0x4 EventListener
    bool m_unkC;    // 0xC
    float m_timer;  // 0x10
    int m_state;    // 0x14
};

#endif
