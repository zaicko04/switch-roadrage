#ifndef GAME_CGUISYSTEM_H
#define GAME_CGUISYSTEM_H

#include "game/CGuiManagerFrontEnd.h"
#include "game/CGuiManagerInGame.h"
#include "game/EventListener.h"
#include "game/CGuiForegroundRenderer.h"
#include "game/CGui3DRenderer.h"
#include "game/CGuiBackgroundRenderer.h"

#include "game/Task.h"

// TODO(header): Scrooby (front-end library; only the slots used here)
namespace Scrooby {
class ResourceManagerCallback {
public:
    virtual ~ResourceManagerCallback() {} // weak copy 0x8004B1B8 in the CGuiSystem TU
    virtual void OnResourceLoadComplete() = 0;
};

class LoadProjectCallback {
public:
    virtual void OnProjectLoadComplete(Project* project) = 0;
};

class ResourceManager {
public:
    virtual void vf08();
    virtual void LoadResources(Project* project, ResourceManagerCallback* callback); // +0xC
};

class App {
public:
    virtual void LoadProject(const char* name, LoadProjectCallback* callback); // +0x8
    virtual void vf0C();
    virtual void vf10();
    virtual void DrawBackground();                // +0x14
    virtual void DrawForeground();                // +0x18
    virtual void vf1C();
    virtual void vf20();
    virtual void vf24();
    virtual ResourceManager* GetResourceManager(); // +0x28
    virtual void vf2C();
    virtual void vf30();
    virtual void vf34();
    virtual void vf38();
    virtual void UnloadProject(Project* project); // +0x3C
};
} // namespace Scrooby
extern "C" Scrooby::App* fn_8011C568(); // Scrooby::App::GetInstance
extern "C" void fn_8011C59C();          // Scrooby::App::DeleteInstance
// end TODO(header)

// TODO(header): IRadCementLibrary (radcore; same block as in game/SimpleLoad.h)
#include "radcore/radcementlibrary.h" // IRadCementLibrary
// end TODO(header)

// TODO(header): the object LoadManager hands to CGuiSystem::SetUnk50 (slot 0x8 takes an int)
class CGuiSystemUnk50 {
public:
    virtual void vf08(int arg);
};
// end TODO(header)

class tLightGroup;
class tCamera;
namespace Scenegraph {
class Scenegraph;
}

// Passed to the GUI managers as their CGuiManagerUnk24 (slot 0x8 takes the loaded state).
class IGuiLoadingCallback {
public:
    virtual void fn_8004AAB0(int state) = 0;
};

// The GUI system: loads the Scrooby projects (front end / in-game) and their RCF libraries,
// owns the two GUI managers and forwards messages to the active one. A Task that follows the
// game loop's state changes. The global instance is lbl_8026A1E4.
// vtable 0x8020AEB8. size 0x6C
class CGuiSystem : public CGuiEntity,
                   public Task,
                   public EventListener,
                   public IGuiLoadingCallback,
                   public Scrooby::LoadProjectCallback,
                   public Scrooby::ResourceManagerCallback {
public:
    CGuiSystem();
    virtual ~CGuiSystem();
    virtual void HandleMessage(int message, unsigned int param1, unsigned int param2);

    virtual const char* GetName() { return "GuiSystem"; }
    virtual void OnUpdate(FlowServer* server, int id, unsigned int elapsedMs, unsigned int flush, unsigned int state, int userData);
    virtual void OnUpdate2(FlowServer* server, int id, unsigned int param, unsigned int y, unsigned int a, unsigned int b, int userData);
    virtual void OnEnter(FlowServer* server, int id, unsigned int oldState, unsigned int newState, int userData);
    virtual bool OnInput(FlowServer* server, int id, unsigned int oldState, unsigned int newState, int userData);
    virtual void OnLeave(FlowServer* server, int id, unsigned int oldState, unsigned int newState, int userData);
    virtual void HandleEvent(int id, void* data, unsigned int userData);
    virtual void fn_8004AAB0(int state);
    virtual void OnProjectLoadComplete(Scrooby::Project* project);
    virtual void OnResourceLoadComplete();

    void fn_80049FB4();
    void SetUnk50(CGuiSystemUnk50* p) ; // 0x8004AD20
    void DrawScene();                    // 0x8004AD28
    void fn_8004AD60(int param);
    void LoadFrontEnd();                 // 0x8004ADEC
    void ReloadFrontEnd();               // 0x8004AE3C
    void LoadInGame();                   // 0x8004AE8C
    void fn_8004AF2C();                  // registers the front-end RCF libraries
    void fn_8004B030();                  // registers the in-game RCF library

    // 0x00 CGuiEntity, 0x08 Task, 0x0C EventListener, 0x14 IGuiLoadingCallback,
    // 0x18 LoadProjectCallback, 0x1C ResourceManagerCallback
    CGuiForegroundRenderer m_foreground; // 0x20
    CGui3DRenderer m_3d;                 // 0x24
    CGuiBackgroundRenderer m_background; // 0x2C
    Scenegraph::Scenegraph* m_scene;     // 0x30 "RoadScene"
    tLightGroup* m_lights;               // 0x34 "RoadLight"
    tCamera* m_camera;                   // 0x38 "RoadCamera"
    int m_state;                         // 0x3C
    CGuiManagerFrontEnd* m_frontEnd;     // 0x40
    CGuiManagerInGame* m_inGame;         // 0x44
    Scrooby::App* m_app;                 // 0x48
    Scrooby::Project* m_project;         // 0x4C
    CGuiSystemUnk50* m_unk50;            // 0x50
    int m_unk54;                         // 0x54 (other TUs read it as the next front-end screen)
    unsigned int m_elapsed;              // 0x58
    IRadCementLibrary* m_libraries[3];   // 0x5C
    bool m_unk68;                        // 0x68
};

#endif
