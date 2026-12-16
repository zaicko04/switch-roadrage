#ifndef GAME_CGAMETIMER_H
#define GAME_CGAMETIMER_H

#include "game/FlowServer.h"

#include "game/Task.h"

// A millisecond game clock driven by the task update: counts up, or (in count-down mode) counts
// down to zero and then raises event 0x39. The CGameTimer TU: .text 0x8007B550-0x8007B690,
// .data 0x802106E8-0x80210748. vtable 0x80210700, size 0xC
class CGameTimer : public Task {
public:
    CGameTimer();
    virtual ~CGameTimer();
    void fn_8007B5E0();
    virtual void OnUpdate(FlowServer* server, int id, unsigned int elapsed, unsigned int y,
                          unsigned int mask, int userData);
    virtual void OnUpdate2(FlowServer* server, int id, unsigned int x, unsigned int y,
                           unsigned int a, unsigned int b, int userData);
    virtual void OnEnter(FlowServer* server, int id, unsigned int oldState, unsigned int newState,
                         int userData);
    virtual bool OnInput(FlowServer* server, int id, unsigned int oldState, unsigned int newState,
                         int userData);
    virtual void OnLeave(FlowServer* server, int id, unsigned int oldState, unsigned int newState,
                         int userData);

    // 0x0 Task vptr
    bool m_running;      // 0x4
    bool m_countDown;    // 0x5
    bool m_paused;       // 0x6
    unsigned int m_time; // 0x8 milliseconds
};

#endif
