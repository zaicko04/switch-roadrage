#ifndef GAME_CGUIMANAGER_H
#define GAME_CGUIMANAGER_H

// CGuiEntity, CGuiWindow and sr::CArray come from the shared GUI headers.
#include "game/CGuiWindow.h"

// TODO(header): Scrooby (front-end library; only the slots used here)
namespace Scrooby {
class Screen;

class GotoScreenCallback {
public:
    GotoScreenCallback() : m_unk4(0) {}
    virtual void OnGotoScreenComplete() = 0;

    int m_unk4; // 0x4
};

class Project {
public:
    virtual void vf08();
    virtual void vf0C();
    virtual void vf10();
    virtual void vf14();
    virtual Screen* GetScreen(const char* name);                                // 0x18
    virtual void GotoScreen(const char* name, GotoScreenCallback* callback);   // 0x1C
};
} // namespace Scrooby
// end TODO(header)

// TODO(header): unknown object passed to CGuiManager's ctor (slot 0x8 takes an int)
class CGuiManagerUnk24 {
public:
    virtual void vf08(int arg);
};
// end TODO(header)

// Owns the GUI windows of one Scrooby project. size 0x28
// vtable: { dtor, HandleMessage (pure) }, GotoScreenCallback: { OnGotoScreenComplete (pure), Populate (pure) }
class CGuiManager : public CGuiEntity, public Scrooby::GotoScreenCallback {
public:
    CGuiManager(Scrooby::Project* project, CGuiManagerUnk24* unk, CGuiEntity* parent);
    virtual ~CGuiManager();
    virtual void Populate() = 0;

    CGuiWindow* FindWindow(int id);
    void AddWindow(CGuiWindow* window);

    sr::CArray<CGuiWindow*> m_windows; // 0x10
    Scrooby::Project* m_project;       // 0x20
    CGuiManagerUnk24* m_unk24;         // 0x24
};

#endif
