#ifndef GAME_CRENDERENGINE_H
#define GAME_CRENDERENGINE_H

#include "game/FlowServer.h"

#include "game/Task.h"

class cViewDisplay;

// Fog setting of the render engine (table of 6 in .data 0x8020D290).
struct cFogSetting {
    float m_near; // 0x0
    float m_far;  // 0x4
    int m_red;    // 0x8
    int m_green;  // 0xC
    int m_blue;   // 0x10
};

// Pure3D start-up parameters kept by the engine (resolution, pddi library, app name).
struct cRenderInitData {
    cRenderInitData() {}
    void SetDefaults() {
        m_width = 640;
        m_height = 480;
        m_bpp = 32;
    }
    void SetHeight(int height) { m_height = height; }
    int m_width;          // 0x0
    int m_height;         // 0x4
    int m_bpp;            // 0x8
    char m_pddiLib[128];  // 0xC
    char m_appName[128];  // 0x8C
};

// The renderer: creates the Pure3D context, installs the chunk loaders and owns the view
// displays (FlowClients registered in its own FlowServer). Global instance in .bss.
// vtable 0x8020D400, size 0x220
class cRenderEngine : public Task {
public:
    void SetFog(bool enable, int index);
    cRenderEngine();
    virtual ~cRenderEngine();
    void Init();
    void InitPure3D();
    void InstallLoaders();
    virtual void OnUpdate(FlowServer* server, int id, unsigned int x, unsigned int y,
                          unsigned int mask, int userData);
    virtual void OnUpdate2(FlowServer* server, int id, unsigned int x, unsigned int y,
                           unsigned int a, unsigned int b, int userData);
    virtual void OnEnter(FlowServer* server, int id, unsigned int oldState, unsigned int newState,
                         int userData);
    virtual bool OnInput(FlowServer* server, int id, unsigned int oldState, unsigned int newState,
                         int userData) {
        return true;
    }
    virtual void OnLeave(FlowServer* server, int id, unsigned int oldState, unsigned int newState,
                         int userData);
    virtual const char* GetName() { return "Render Engine"; }
    void CreateView0();
    void CreateView1();
    void CreateView2();
    void CreateView3();
    void CreatePlayerView(int player);
    void DestroyPlayerView(int player);
    void CreatePlayerOverlay(int player);
    void DestroyPlayerOverlay(int player);
    void DestroyView8();
    void Render();
    cViewDisplay* AddView(int priority, unsigned int mask, int* outId);
    void RemoveView(int id);
    cRenderInitData* GetInitData() {
        cRenderInitData* data = &m_init;
        return data;
    }

    // 0x0 Task vptr
    void* m_platform;           // 0x4
    void* m_context;            // 0x8
    cViewDisplay* m_views[4];           // 0xC
    cViewDisplay* m_playerViews[2];     // 0x1C
    cViewDisplay* m_playerOverlays[2];  // 0x24
    cViewDisplay* m_view8;              // 0x2C
    int m_viewIds[4];           // 0x30
    int m_playerViewIds[2];     // 0x40
    int m_playerOverlayIds[2];  // 0x48
    int m_view8Id;              // 0x50
    FlowServer m_flow;          // 0x54
    int m_unkE8;                // 0xE8
    int m_unkEC;                // 0xEC
    int m_unkF0;                // 0xF0
    int m_playerHandles[2];     // 0xF4
    int m_unkFC;                // 0xFC
    int m_unk100;               // 0x100
    int m_unk104;               // 0x104
    int m_frame;                // 0x108
    cRenderInitData m_init;     // 0x10C
    bool m_fogEnabled;          // 0x218
    int m_fogIndex;             // 0x21C
};

#endif
