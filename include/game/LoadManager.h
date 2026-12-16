#ifndef GAME_LOADMANAGER_H
#define GAME_LOADMANAGER_H

#include "game/Task.h"
#include "game/CGuiSystem.h"

class tView;
class tCamera;
class tSprite;
class tDrawable;
class tMultiController;

// Draws the boot logos (EA / Fox) and the loading screen while the game loads. A Task that
// listens to the game-state events and is the CGuiSystem's loading callback.
// vtable 0x8020C240. size 0x44
class LoadManager : public Task, public EventListener, public IGuiLoadingCallback {
public:
    LoadManager();
    virtual ~LoadManager();
    void Init();
    virtual void OnUpdate(FlowServer* server, int id, unsigned int elapsedMs, unsigned int y, unsigned int state, int userData);
    virtual void OnUpdate2(FlowServer* server, int id, unsigned int elapsedMs, unsigned int y, unsigned int a, unsigned int b, int userData);
    virtual void OnEnter(FlowServer* server, int id, unsigned int oldState, unsigned int newState, int userData);
    virtual bool OnInput(FlowServer* server, int id, unsigned int oldState, unsigned int newState, int userData);
    virtual void OnLeave(FlowServer* server, int id, unsigned int oldState, unsigned int newState, int userData);
    virtual void HandleEvent(int id, void* data, unsigned int userData);
    virtual void fn_8004AAB0(int state);
    virtual const char* GetName() { return "LoadManager"; }

    void LoadLogos();                                 // 0x8004FE18
    void UnloadLogos();                               // 0x800500F0
    void UpdateLogos(unsigned int elapsedMs);         // 0x80050160
    void DrawLogos();                                 // 0x800501B0
    void LoadLoadScreen();                            // 0x8005041C
    void UnloadLoadScreen();                          // 0x80050884
    void UpdateLoadScreen(unsigned int elapsedMs);    // 0x8005090C
    void DrawLoadScreen();                            // 0x80050978
    void DrawSprite(tSprite* sprite, float x, float y); // 0x80050AF0

    // 0x0 Task, 0x4 EventListener, 0xC IGuiLoadingCallback
    bool m_active;                  // 0x10
    unsigned int m_elapsed;         // 0x14 logo time (ms)
    bool m_logosDone;               // 0x18
    bool m_guiLoaded;               // 0x19
    int m_mode;                     // 0x1C 1 logos, 2/3 load screen
    tView* m_view;                  // 0x20
    tCamera* m_camera;              // 0x24
    tSprite* m_logo0;               // 0x28 (released, never loaded)
    tSprite* m_eaLogo;              // 0x2C
    tSprite* m_foxLogo;             // 0x30
    tSprite* m_logo;                // 0x34
    tSprite* m_loadText;            // 0x38
    tDrawable* m_shape;             // 0x3C
    tMultiController* m_controller; // 0x40
};

#endif
