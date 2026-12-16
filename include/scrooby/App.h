#ifndef SCROOBY_APP_H
#define SCROOBY_APP_H

// Scrooby::App: the public interface of the Scrooby front-end library, a singleton implemented
// by FeApp. TU .text 0x8011C50C-0x8011C5D0 (inside the provisional unit game/AsyncFileLoader.cpp),
// .data 0x8024B470-0x8024B4C8 (vtable 0x8024B480: 15 pure slots, then the dtor), .sdata
// 0x802A4CE0 (RTTI), .sbss 0x802A9818 (the instance).
// Slot names are those of game/CGuiSystem.h's stand-in.

namespace Scrooby {

class Project;
class ResourceManager;
class LoadProjectCallback;

class App {
public:
    App(); // 0x8011C50C

#ifdef PORT
    // The slots with FeApp's signatures (src/scrooby/FeApp.cpp): GCC only overrides an exact
    // match. Callers reach them by position, so the GameCube declarations below are equivalent.
    virtual void LoadProject(const char* name, LoadProjectCallback* callback) = 0; // +0x08
    virtual void Draw() = 0;                                                       // +0x0C
    virtual void vf10() = 0;                                                       // +0x10
    virtual void DrawBackground() = 0;                                             // +0x14
    virtual void DrawForeground() = 0;                                             // +0x18
    virtual void DrawRange(const char* from, const char* to) = 0;                 // +0x1C
    virtual void DrawRange(unsigned long long from, unsigned long long to) = 0;   // +0x20
    virtual Project* GetCurrentProject() = 0;                                      // +0x24
    virtual ResourceManager* GetResourceManager() = 0;                             // +0x28
    virtual bool IsProjectReady() = 0;                                             // +0x2C
    virtual void vf30() = 0;                                                       // +0x30
    virtual void UpdateResources() = 0;                                            // +0x34
    virtual void SetLanguage(int language) = 0;                                    // +0x38
    virtual void UnloadProject(Project* project) = 0;                              // +0x3C
    virtual void SetLoadCallback(void (*callback)(bool loading)) = 0;              // +0x40
#else
    virtual void LoadProject(const char* name, LoadProjectCallback* callback) = 0; // +0x08
    virtual void vf0C() = 0;
    virtual void vf10() = 0;
    virtual void DrawBackground() = 0;                // +0x14
    virtual void DrawForeground() = 0;                // +0x18
    virtual void vf1C() = 0;
    virtual void vf20() = 0;
    virtual void vf24() = 0;
    virtual ResourceManager* GetResourceManager() = 0; // +0x28
    virtual void vf2C() = 0;
    virtual void vf30() = 0;
    virtual void vf34() = 0;
    virtual void vf38() = 0;
    virtual void UnloadProject(Project* project) = 0; // +0x3C
    virtual void vf40() = 0;
#endif
    virtual ~App();                                   // +0x44 0x8011C51C

    static App* GetInstance();    // 0x8011C568 (creates the FeApp)
    static void DeleteInstance(); // 0x8011C59C
};

} // namespace Scrooby

#endif
