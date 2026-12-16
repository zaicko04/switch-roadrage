#ifndef GAME_CAIMESSAGEROUTER_H
#define GAME_CAIMESSAGEROUTER_H

#include "game/FlowServer.h"

#include "game/Task.h"

class tAIMoveableObject;

// A message for an AI object (tAIMoveableObject), queued or delivered by the router.
// size 0x10
struct AIMessage {
    tAIMoveableObject* m_target; // 0x0
    int m_unk4;                  // 0x4
    unsigned int m_time;         // 0x8 delivery time (game timer ms)
    unsigned int m_type;         // 0xC 0x80000002: state exit, 0x80000001: state enter
};

// Delivers AIMessages to AI objects. The global instance is lbl_8026A6D8 (constructed in the
// CGameSettings TU). vtable 0x80210D38
class CAIMessageRouter : public Task {
public:
    virtual ~CAIMessageRouter() {}
    virtual void OnUpdate(FlowServer* server, int id, unsigned int x, unsigned int y,
                          unsigned int mask, int userData) {}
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

    void fn_8008011C(AIMessage* message);
};

#endif
