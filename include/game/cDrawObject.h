#ifndef GAME_CDRAWOBJECT_H
#define GAME_CDRAWOBJECT_H

#include "game/Task.h"
#include "game/cRenderEngine.h"

class IRenderable;

// The FlowServer client a cViewDisplay creates for each registered IRenderable: an update with
// a render pass mask draws it. vtable 0x8020D840. size 0x8
class cDrawObject : public Task {
public:
    cDrawObject(IRenderable* renderable);
    virtual ~cDrawObject();
    virtual void OnUpdate(FlowServer* server, int id, unsigned int x, unsigned int y,
                          unsigned int mask, int userData);
    virtual void OnUpdate2(FlowServer* server, int id, unsigned int x, unsigned int y,
                           unsigned int a, unsigned int b, int userData);
    virtual void OnEnter(FlowServer* server, int id, unsigned int oldState, unsigned int newState,
                         int userData) {}
    virtual bool OnInput(FlowServer* server, int id, unsigned int oldState, unsigned int newState,
                         int userData) {
        return true;
    }
    virtual void OnLeave(FlowServer* server, int id, unsigned int oldState, unsigned int newState,
                         int userData) {}
    virtual const char* GetName() { return "DrawObject"; }

    // 0x0 Task vptr
    IRenderable* m_renderable; // 0x4
};

#endif
