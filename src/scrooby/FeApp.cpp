// The FeApp TU (Scrooby's application object and its 2D renderer): .text 0x80104900-0x801053E0,
// inside the unsplit library range before scrooby/FeBoundedDrawable.cpp. Data: vtables
// __vt__8Fe2DCore 0x8024616C and __vt__5FeApp 0x802462CC, .sbss 0x802A97E8 (the Fe2DCore),
// 0x802A97F0 (the FeApp), 0x802A97F4 (drawing flag), .sdata2 0x802AB458 / 0x802AB45C.
//
// Not in the GameCube build's splits yet (the port compiles every unit under src/): written
// for the port, from the original code, in the decomp's style.
//
// FeApp implements Scrooby::App: it owns the project loader, the resource manager, the screen
// resolution and up to ten loaded projects, and draws through Fe2DCore (Pure2D::Core).

// @rename 0x8011DEE0 __nw__17FeAllocatesMemoryFUli

#include "scrooby/FeOwner.h"
#include "scrooby/FeProjectLoader.h"
#include "scrooby/FeScreenResolution.h"
#include "scrooby/FeProject.h"
#include "scrooby/FeResourceManager.h"
#include "scrooby/FeProjectChunkHandler.h"
#include "scrooby/App.h"

#include "pure3d/tPlatform.h"
#include "pure3d/tContext.h"

// TODO(header): pure3d tLoadManager / tP3DFileHandler (pure3d/tLoadManager.h brings the real
// tChunkHandler, which clashes with the stand-in in scrooby/FeProjectChunkHandler.h)
class tP3DFileHandler {
public:
    tChunkHandler* AddHandler(tChunkHandler* handler); // 0x80151FF8
};
class tLoadManager {
public:
    tP3DFileHandler* GetP3DHandler(); // 0x80152B44
};
// end TODO(header)

// TODO(header): pure3d tName (pure3d/tEntity.h clashes with the Scrooby tEntity stand-in)
class tName {
public:
    static tUID MakeUID(const char* name); // 0x80146F38
};
// end TODO(header)

// TODO(header): Scrooby::LoadProjectCallback (as game/CGuiSystem.h has it)
namespace Scrooby {
class LoadProjectCallback {
public:
    virtual void OnProjectLoadComplete(Project* project) = 0; // +0x08
};
} // namespace Scrooby
// end TODO(header)

// TODO(header): Pure2D::Interface / Pure2D::Core (declared in scrooby/Pure2D_Core.cpp; the
// virtuals must stay in that order, Fe2DCore's vtable is built from them)
class tFont;
class tSprite;
class tDrawable;
namespace rmt {
class Vector;
}
namespace Pure2D {

class Interface {
public:
    virtual tFont* LoadFont(const char* name, void* a, void* b) = 0;                  // +0x08
    virtual void ReleaseFont(tFont* font) = 0;                                       // +0x0C
    virtual int AddDrawable(FeDrawable* owner) = 0;                                  // +0x10
    virtual int AddPure3d(FeDrawable* owner, const char* name) = 0;                  // +0x14
    virtual int AddSprite(FeSprite* sprite, tSprite* image) = 0;                     // +0x18
    virtual int AddText(float scale, FeDrawable* text, tFont* font, const char* string) = 0; // +0x1C
    virtual int AddPoly(FeDrawable* polygon, int count, const rmt::Vector* points,
                        const tColour* colours) = 0;                                 // +0x20
    virtual void Remove(int index) = 0;                                              // +0x24
    virtual void RemoveAll() = 0;                                                    // +0x28
    virtual void Link(int parent, int child) = 0;                                    // +0x2C
    virtual int LoadEffect(const char* name) = 0;                                    // +0x30
    virtual void ApplyEffect(int effect, int index) = 0;                             // +0x34
    virtual void RemoveEffect(int effect) = 0;                                       // +0x38
    virtual void RemoveAllEffects() = 0;                                             // +0x3C
    virtual void UpdateEffect(int effect) = 0;                                       // +0x40
    virtual void EnableEffect(int effect, bool enable) = 0;                          // +0x44
};

struct DrawColour : public tColour {
    DrawColour(); // 0x801170D4 (white)
};

// size 0x420
class Core : public Interface {
public:
    struct Entry {
        bool m_used;           // 0x0
        tDrawable* m_drawable; // 0x4
        unsigned char m_pad8[0x14];
    };

    Core(); // 0x80115854

    virtual tFont* LoadFont(const char* name, void* a, void* b);
    virtual void ReleaseFont(tFont* font);
    virtual int AddDrawable(FeDrawable* owner);
    virtual int AddPure3d(FeDrawable* owner, const char* name);
    virtual int AddSprite(FeSprite* sprite, tSprite* image);
    virtual int AddText(float scale, FeDrawable* text, tFont* font, const char* string);
    virtual int AddPoly(FeDrawable* polygon, int count, const rmt::Vector* points,
                        const tColour* colours);
    virtual void Remove(int index);
    virtual void RemoveAll();
    virtual void Link(int parent, int child);
    virtual int LoadEffect(const char* name);
    virtual void ApplyEffect(int effect, int index);
    virtual void RemoveEffect(int effect);
    virtual void RemoveAllEffects();
    virtual void UpdateEffect(int effect);
    virtual void EnableEffect(int effect, bool enable);
    void Draw(float minZ, float maxZ); // 0x801166C8
    void DrawRange(tUID from, tUID to); // 0x80116778
    void DrawToDivider();               // 0x80116840
    void DrawFromDivider();             // 0x801168E4
    void Begin();                       // 0x801169B0
    void End();                         // 0x80116BE4
    virtual ~Core();                    // 0x801158E0 (last slot)

    unsigned int m_count; // 0x4
    Entry* m_entries;     // 0x8
    unsigned char m_padC[0x420 - 0xC];
};

} // namespace Pure2D
// end TODO(header)

// Scrooby's Pure2D renderer (a singleton). vtable 0x8024616C, size 0x420
class Fe2DCore : public Pure2D::Core, public FeAllocatesMemory {
public:
    Fe2DCore();          // 0x80104990
    virtual ~Fe2DCore(); // 0x801049CC

    static Fe2DCore* GetInstance(); // 0x80104900
    static void DeleteInstance();   // 0x80104948

    tDrawable* GetDrawable(int index); // 0x80104A28

    static Fe2DCore* s_instance; // 0x802A97E8
};

// vtable 0x802462CC, size 0x44
class FeApp : public Scrooby::App, public FeAllocatesMemory {
public:
    FeApp();          // 0x80104B20
    virtual ~FeApp(); // 0x80104C44 (+0x44)

    virtual void LoadProject(const char* name, Scrooby::LoadProjectCallback* callback); // +0x08
    virtual void Draw();                                                       // +0x0C
    virtual void vf10();                                                       // +0x10
    virtual void DrawBackground();                                             // +0x14
    virtual void DrawForeground();                                             // +0x18
    virtual void DrawRange(const char* from, const char* to);                 // +0x1C
    virtual void DrawRange(tUID from, tUID to);                               // +0x20
    virtual Scrooby::Project* GetCurrentProject();                             // +0x24
    virtual Scrooby::ResourceManager* GetResourceManager();                    // +0x28
    virtual bool IsProjectReady();                                             // +0x2C
    virtual void vf30();                                                       // +0x30 (sets m_unk19)
    virtual void UpdateResources();                                            // +0x34
    virtual void SetLanguage(int language);                                    // +0x38
    virtual void UnloadProject(Scrooby::Project* project);                     // +0x3C
    virtual void SetLoadCallback(void (*callback)(bool loading));              // +0x40
    virtual void DrawOwner(FeOwner* owner);                                    // +0x48
    virtual void DrawOwner(FeOwner* owner, int part);                          // +0x4C
    virtual Scrooby::Project* GetProject();                                    // +0x50
    virtual void LoadAll(Scrooby::ResourceManagerCallback* callback);          // +0x54

    static FeApp* GetInstance();  // 0x80104A3C
    static void DeleteInstance(); // 0x80104AD8

    int GetScreenHeight();                                   // 0x80104AC0
    int GetScreenWidth();                                    // 0x80104ACC
    FeResourceManager* GetFeResourceManager();               // 0x80105090
    void ClearUnk19();                                       // 0x801051E8
    void OnProjectLoaded(Scrooby::Project* project);         // 0x801051F4

    static FeApp* s_instance; // 0x802A97F0
    static bool s_drawing;    // 0x802A97F4 (FeProject defers screen changes while set)

    Fe2DCore* m_core;                         // 0x4
    FeScreenResolution* m_resolution;         // 0x8
    FeProjectLoader* m_loader;                // 0xC
    FeResourceManager* m_resourceManager;     // 0x10
    Scrooby::LoadProjectCallback* m_callback; // 0x14
    bool m_loading;                           // 0x18
    bool m_unk19;                             // 0x19
    FeProject* m_projects[10];                // 0x1C
};

// 0x802A97E8
Fe2DCore* Fe2DCore::s_instance;
// 0x802A97F0
FeApp* FeApp::s_instance;
// 0x802A97F4
bool FeApp::s_drawing;
#ifdef PORT
// FeProject reads this through its GameCube name (extern "C" lbl_802A97F4).
PORT_ALIAS("lbl_802A97F4", "_ZN5FeApp9s_drawingE");
#endif

// 0x80104900
Fe2DCore* Fe2DCore::GetInstance() {
    if (s_instance == 0) {
        s_instance = new (lbl_802A4D4C) Fe2DCore;
    }
    return s_instance;
}

// 0x80104948
void Fe2DCore::DeleteInstance() {
    if (s_instance != 0) {
        delete s_instance;
        s_instance = 0;
    }
}

// 0x80104990
Fe2DCore::Fe2DCore() {}

// 0x801049CC
Fe2DCore::~Fe2DCore() {}

// 0x80104A28
tDrawable* Fe2DCore::GetDrawable(int index) {
    return m_entries[index].m_drawable;
}

// 0x80104A3C
FeApp* FeApp::GetInstance() {
    if (s_instance == 0) {
        s_instance = new (lbl_802A4D4C) FeApp;
    }
    return s_instance;
}

// 0x80104A84
Scrooby::Project* FeApp::GetCurrentProject() {
    return m_projects[0];
}

// 0x80104A98
Scrooby::Project* FeApp::GetProject() {
    return m_projects[0];
}

// 0x80104AAC
Scrooby::ResourceManager* FeApp::GetResourceManager() {
    return m_resourceManager;
}

// 0x80104AC0
int FeApp::GetScreenHeight() {
    return m_resolution->GetHeight();
}

// 0x80104ACC
int FeApp::GetScreenWidth() {
    return m_resolution->GetWidth();
}

// 0x80104AD8
void FeApp::DeleteInstance() {
    if (s_instance != 0) {
        delete s_instance;
        s_instance = 0;
    }
}

// 0x80104B20
FeApp::FeApp() {
    m_core = 0;
    m_resolution = 0;
    m_callback = 0;
    m_loading = false;
    m_unk19 = false;
    for (int i = 0; i < 10; i++) {
        m_projects[i] = 0;
    }
    m_resourceManager = new (lbl_802A4D4C) FeResourceManager;
    m_core = Fe2DCore::GetInstance();
    m_resolution = new (lbl_802A4D4C) FeScreenResolution;
    m_loader = new (lbl_802A4D4C) FeProjectLoader;
    tPlatform::Get()->GetContext()->GetLoadManager()->GetP3DHandler()->AddHandler(
        new Scrooby::FeProjectChunkHandler);
}

// 0x80104C44
FeApp::~FeApp() {
    UnloadProject(GetCurrentProject());
    for (int i = 0; i < 10; i++) {
        delete m_projects[i];
        m_projects[i] = 0;
    }
    delete m_resourceManager;
    Fe2DCore::DeleteInstance();
    delete m_resolution;
    delete m_loader;
}

// 0x80104D7C
void FeApp::DrawRange(tUID from, tUID to) {
    if (GetCurrentProject() != 0) {
        Fe2DCore::GetInstance()->DrawRange(from, to);
    }
}

// 0x80104DE0
void FeApp::DrawRange(const char* from, const char* to) {
    if (GetCurrentProject() != 0) {
        tUID fromUID = tName::MakeUID(from);
        tUID toUID = tName::MakeUID(to);
        Fe2DCore::GetInstance()->DrawRange(fromUID, toUID);
    }
}

// 0x80104E5C
void FeApp::Draw() {
    if (GetCurrentProject() != 0) {
        s_drawing = true;
        Fe2DCore::GetInstance()->Draw(0.1f, 1.0f);
        s_drawing = false;
    }
}

// 0x80104EB0
void FeApp::vf10() {}

// 0x80104EB4
void FeApp::DrawOwner(FeOwner* owner) {
    DrawOwner(owner, 2);
}

// 0x80104EE4
void FeApp::DrawOwner(FeOwner* owner, int part) {
    Fe2DCore::GetInstance()->Begin();
    GetInstance()->GetFeResourceManager()->MarkParent(owner, 0);
    Pure2D::DrawColour colour;
    switch (part) {
    case 0:
        owner->DrawBeforeDivider(colour);
        break;
    case 1:
        owner->DrawAfterDivider(colour);
        break;
    case 2:
        owner->DrawDirect(colour);
        break;
    }
    Fe2DCore::GetInstance()->End();
}

// 0x80104FE0
void FeApp::DrawBackground() {
    if (GetCurrentProject() != 0) {
        s_drawing = true;
        GetFeResourceManager()->LoadNext();
        Fe2DCore::GetInstance()->DrawToDivider();
        s_drawing = false;
    }
}

// 0x80105044
void FeApp::DrawForeground() {
    if (GetCurrentProject() != 0) {
        s_drawing = true;
        Fe2DCore::GetInstance()->DrawFromDivider();
        s_drawing = false;
    }
}

// 0x80105090
FeResourceManager* FeApp::GetFeResourceManager() {
    return m_resourceManager;
}

// 0x80105098
bool FeApp::IsProjectReady() {
    Scrooby::Project* project = GetCurrentProject();
    if (project == 0) {
        return false;
    }
    if (project->IsLoading()) {
        return false;
    }
    return true;
}

// 0x801050F8
void FeApp::LoadProject(const char* name, Scrooby::LoadProjectCallback* callback) {
    if (!m_loading) {
        Scrooby::Project* project = GetCurrentProject();
        if (project != 0) {
            UnloadProject(project);
        }
        GetInstance()->ClearUnk19();
        m_loading = true;
        m_callback = callback;
        m_loader->LoadProjectFile(name);
    }
}

// 0x801051AC
void FeApp::LoadAll(Scrooby::ResourceManagerCallback* callback) {
    m_resourceManager->LoadAll(callback);
}

// 0x801051DC
void FeApp::vf30() {
    m_unk19 = true;
}

// 0x801051E8
void FeApp::ClearUnk19() {
    m_unk19 = false;
}

// 0x801051F4
void FeApp::OnProjectLoaded(Scrooby::Project* project) {
    for (int i = 0; i < 10; i++) {
        if (m_projects[i] == 0) {
            m_projects[i] = dynamic_cast<FeProject*>(project);
            break;
        }
    }
    m_loading = false;
    if (m_callback != 0) {
        m_callback->OnProjectLoadComplete(project);
    }
    m_callback = 0;
}

// 0x80105298
void FeApp::UpdateResources() {
    m_resourceManager->Update();
}

// 0x801052BC
void FeApp::SetLanguage(int language) {
    m_resourceManager->SetLanguage(language);
    m_resourceManager->LoadNext();
}

// 0x801052F4
void FeApp::UnloadProject(Scrooby::Project* project) {
    if (project != 0) {
        m_resourceManager->UnloadProject(project);
        for (int i = 0; i < 10; i++) {
            if (static_cast<Scrooby::Project*>(m_projects[i]) == project) {
                delete m_projects[i];
                m_projects[i] = 0;
                break;
            }
        }
        Fe2DCore::DeleteInstance();
    }
}

// 0x801053A0
void FeApp::SetLoadCallback(void (*callback)(bool loading)) {
    m_loader->SetCallback(callback);
    m_resourceManager->SetLoadCallback(callback);
}
