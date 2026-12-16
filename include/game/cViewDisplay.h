#ifndef GAME_CVIEWDISPLAY_H
#define GAME_CVIEWDISPLAY_H

#include "game/Task.h"
#include "game/cRenderEngine.h"

class IRenderable;
class tView;
class tCamera;
class tLight;
class tLightGroup;

// One render view of the render engine: a Pure3D tView with its camera and sun lights, and a
// FlowServer of cDrawObjects (one per registered IRenderable) that is updated with the render
// pass mask when the view is drawn. vtable 0x8020D8E8. size 0xA8
class cViewDisplay : public Task {
public:
    cViewDisplay();
    virtual ~cViewDisplay();
    void Render(unsigned int mask);
    void Init();
    void SetCamera(tCamera* camera);
    void fn_8005E830(int value);
    void LoadLights();
    void ReleaseLights();
    void AddLight(tLight* light);
    void ClearLights();
    int Add(IRenderable* renderable, int priority, unsigned int mask);
    IRenderable* Remove(int id);

    virtual void OnUpdate(FlowServer* server, int id, unsigned int x, unsigned int y,
                          unsigned int mask, int userData) {
        Render(mask);
    }
    virtual void OnUpdate2(FlowServer* server, int id, unsigned int x, unsigned int y,
                           unsigned int a, unsigned int b, int userData) {}
    virtual void OnEnter(FlowServer* server, int id, unsigned int oldState, unsigned int newState,
                         int userData) {}
    virtual bool OnInput(FlowServer* server, int id, unsigned int oldState, unsigned int newState,
                         int userData) {
        return true;
    }
    virtual void OnLeave(FlowServer* server, int id, unsigned int oldState, unsigned int newState,
                         int userData) {}

    // 0x0 Task vptr
    tView* m_view;          // 0x4
    tCamera* m_camera;      // 0x8
    FlowServer m_flow;      // 0xC
    tLightGroup* m_lights;  // 0xA0 "SunLightGroup"
    bool m_unkA4;           // 0xA4 apply the render engine's fog
};

// Fog parameters used by cViewDisplay::Render (set by cRenderEngine::SetFog).
extern "C" float lbl_802A1D48; // fog near
extern "C" float lbl_802A1D4C; // fog far
extern "C" int lbl_802A8FFC;   // fog red
extern "C" int lbl_802A9000;   // fog green
extern "C" int lbl_802A9004;   // fog blue

#endif
