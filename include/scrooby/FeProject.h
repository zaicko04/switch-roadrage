#ifndef SCROOBY_FEPROJECT_H
#define SCROOBY_FEPROJECT_H

// FeProject: implementation of Scrooby::Project. Its children (FeParent) are the FeScreens; it also
// keeps a table of every FePage (pages are shared between screens) and a 32-entry ring of pending
// screen switches whose resources are loaded one at a time through the resource manager.
// TU .text 0x8010CE20-0x8010DD24 (scrooby/FeProject.cpp, virtual-base thunks at the end), vtable
// __vt__9FeProject 0x802484C0 (0xA4 bytes): FeParent part +0x0 { dtor }, FeEntity part +0xC,
// ResourceManagerCallback part +0x18 { dtor, OnResourceLoadComplete } followed by FeProject's own
// virtuals (the Project overriders + OnResourceLoadComplete, in declaration order), Project part
// +0x5C. Scrooby::Project vtable 0x80248564.
// Layout: FeParent 0x0 (its vbptr 0x0, vptr 0x4), FeEntity 0x10, ResourceManagerCallback 0x2C, vbptr
// to Scrooby::Project 0x30, own data 0x34-0x2C4, then the virtual bases Scrooby::Project 0x2C4,
// FeAllocatesMemory 0x2CC; size 0x2D0.

#include "scrooby/FeParent.h"
#include "scrooby/FeEntity.h"
#include "scrooby/FeScreen.h" // also the TODO(header) grow-string stand-in (FeStringBuffer)
#include "scrooby/FePage.h"
#include "scrooby/Project.h"

class FeProject : public virtual Scrooby::Project,
                  public FeParent,
                  public FeEntity,
                  public Scrooby::ResourceManagerCallback {
public:
    enum { MAX_PENDING = 32 };

    FeProject(const char* fileName); // 0x8010CE20
    virtual ~FeProject();            // 0x8010CFC8

    FeScreen* AddScreen(const char* name); // 0x8010D0C0
    FePage* GetPage(const char* name);     // 0x8010D120 (creates the page if it is new)
    FePage* AddPage(FePage* page);         // 0x8010D1CC

    // Scrooby::Project (declaration order = vtable order after the ResourceManagerCallback part).
    virtual Scrooby::Screen* GetCurrentScreen();                                      // 0x8010D200
    virtual Scrooby::Screen* GetScreen(const char* name);                             // 0x8010D8E8
    virtual Scrooby::Screen* GetScreen(tUID uid);                                     // 0x8010D928
    virtual void GotoScreen(const char* name, Scrooby::GotoScreenCallback* callback); // 0x8010D2C8
    virtual void GotoScreen(tUID uid, Scrooby::GotoScreenCallback* callback);         // 0x8010D378
    virtual void GotoScreen(Scrooby::Screen* screen, Scrooby::GotoScreenCallback* callback); // 0x8010D3D4
    virtual int GetNumberOfScreens();                                                 // 0x8010D214
    virtual void GotoScreenByIndex(int index, Scrooby::GotoScreenCallback* callback); // 0x8010D234
    virtual void LoadScreen(Scrooby::Screen* screen, Scrooby::GotoScreenCallback* callback); // 0x8010D5C0
    virtual void AddOverlay(Scrooby::Screen* screen);                                 // 0x8010D764
    virtual bool IsScreenLoaded(Scrooby::Screen* screen);                             // 0x8010D880
    virtual bool IsLoading();                                                         // 0x8010DC04

    // Scrooby::ResourceManagerCallback.
    virtual void OnResourceLoadComplete(); // 0x8010D968

    void SetString74(const char* string);     // 0x8010D42C
    void SetString44(const char* string);     // 0x8010D450
    void LoadResourceFile(const char* string); // 0x8010D474 (path + name -> resource manager)
    void SetScreen(FeScreen* screen, Scrooby::GotoScreenCallback* callback); // 0x8010D4F4
    void LoadNext();                          // 0x8010DA58
    void ActivateNextScreen();                // 0x8010DAE0

    // vbptr to Scrooby::Project 0x30
    FeStringBuffer m_fullPath;      // 0x34 (lPath::m_path of the project file)
    FeStringBuffer m_unk44;         // 0x44
    FeStringBuffer m_dir;           // 0x54 (directory of the project file)
    FeStringBuffer m_resourceFile;  // 0x64
    FeStringBuffer m_unk74;         // 0x74
    tLinearTable* m_pages;    // 0x84
    FeScreen* m_current;      // 0x88
    FeScreen* m_next;         // 0x8C
    Scrooby::GotoScreenCallback* m_callbacks[MAX_PENDING]; // 0x90
    FeScreen* m_queue[MAX_PENDING];                        // 0x110
    int m_head;               // 0x190
    int m_tail;               // 0x194
    bool m_loading;           // 0x198
    FeScreen* m_overlays[MAX_PENDING]; // 0x19C
    int m_numOverlays;        // 0x21C
    FeScreen* m_loaded[MAX_PENDING];   // 0x220
    int m_numLoaded;          // 0x2A0
    bool m_needsLoad[MAX_PENDING];     // 0x2A4
};

#endif
