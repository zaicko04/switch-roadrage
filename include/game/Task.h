#ifndef GAME_TASK_H
#define GAME_TASK_H

// Task: the base class of the game's per-frame "tasks" (managers registered with a FlowServer;
// FlowServer::Add takes them as FlowClient*, whose slot layout Task shares: see
// game/FlowServer.h). Task has no base class (__RTTI__4Task has no base list).
//
// vtable __vt__4Task 0x80202FCC (size 0x24):
//   0x08 ~Task          weak, out-of-line copy 0x800068E4 (CGameControllerSystem TU)
//   0x0C OnUpdate       pure (0)
//   0x10 OnUpdate2      pure (0)
//   0x14 OnEnter        pure (0)
//   0x18 OnInput        pure (0)
//   0x1C OnLeave        pure (0)
//   0x20 GetName        weak, 0x80006930 (li r3,0; blr)
// The constructor is inline (it only stores the vtable). sizeof(Task) == 4.
//
// Slot arguments, as FlowServer passes them:
//   OnUpdate(server, id, x, y, mask, userData)       x is the elapsed time in ms; the low byte of
//                                                    y is a "run this frame" flag (users test it
//                                                    with clrlwi. r,r,24)
//   OnUpdate2(server, id, x, y, a, b, userData)
//   OnEnter/OnInput/OnLeave(server, id, oldState, newState, userData)
class FlowServer;

class Task {
public:
    Task() {}
    virtual ~Task() {}
    virtual void OnUpdate(FlowServer* server, int id, unsigned int x, unsigned int y,
                          unsigned int mask, int userData) = 0;
    virtual void OnUpdate2(FlowServer* server, int id, unsigned int x, unsigned int y,
                           unsigned int a, unsigned int b, int userData) = 0;
    virtual void OnEnter(FlowServer* server, int id, unsigned int oldState, unsigned int newState,
                         int userData) = 0;
    virtual bool OnInput(FlowServer* server, int id, unsigned int oldState, unsigned int newState,
                         int userData) = 0;
    virtual void OnLeave(FlowServer* server, int id, unsigned int oldState, unsigned int newState,
                         int userData) = 0;
    virtual const char* GetName() { return 0; }
};

#endif
