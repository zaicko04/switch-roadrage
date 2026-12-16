#ifndef SCROOBY_FEPROJECTLOADER_H
#define SCROOBY_FEPROJECTLOADER_H

// FeProjectLoader: loads a front-end project. Either a Pure3D file (the project chunks are read by
// FeProjectChunkHandler) or the XML files: the project file, then each screen file (its pages),
// then each page file (resources, layers and drawing elements), and finally the resources.
// TU .text 0x8010DD24-0x8011022C (the adjustor thunks at the end), .data 0x802485A0-0x80248DA0
// (vtable __vt__15FeProjectLoader 0x80248D40, AsyncFileLoaderCallback vtable 0x80248D90).
// Layout: AsyncFileLoaderCallback 0x0, Scrooby::ResourceManagerCallback 0x4,
// Scrooby::GotoScreenCallback 0x8, FeAllocatesMemory (empty) 0x10, own data 0x10-0x2C.
// New virtuals are appended after the GotoScreenCallback part of the vtable (dtor,
// OnResourceLoadComplete, OnGotoScreenComplete).

#include "scrooby/FeAllocatesMemory.h"
#include "scrooby/AsyncFileLoader.h"
#include "scrooby/Project.h"

class XMLTree;
class FeProject;
class FePage;
class FeScreen;
class FeOwner;
struct tLinearTableIterator;

class FeProjectLoader : public AsyncFileLoaderCallback,
                        public Scrooby::ResourceManagerCallback,
                        public Scrooby::GotoScreenCallback,
                        public FeAllocatesMemory {
public:
    enum State { LOADING_PROJECT, LOADING_SCREENS, LOADING_PAGES };

    FeProjectLoader();          // 0x8010DD24
    virtual ~FeProjectLoader(); // 0x8010DDE8

    void LoadProjectFile(const char* filename);           // 0x8010DE84
    virtual void OnLoadComplete(int size, char* buffer); // 0x8010DF54
    virtual void OnResourceLoadComplete();               // 0x8010E01C

    void OnPageLoaded(int size, char* buffer);                    // 0x8010E068
    void LoadResources(XMLTree* node, FePage* page);              // 0x8010E1C0
    void LoadLayers(XMLTree* node, FePage* page);                 // 0x8010E680
    void LoadDrawingElements(XMLTree* node, FeOwner* owner);      // 0x8010E82C
    void LoadGroup(XMLTree* node, FeOwner* owner);                // 0x8010EA3C
    void LoadPolygon(XMLTree* node, FeOwner* owner);              // 0x8010EB4C
    void LoadSprite(XMLTree* node, FeOwner* owner);               // 0x8010EDA4
    void LoadText(XMLTree* node, FeOwner* owner);                 // 0x8010F18C
    void LoadMovie(XMLTree* node, FeOwner* owner);                // 0x8010F600
    void LoadPure3dObject(XMLTree* node, FeOwner* owner);         // 0x8010F85C
    void LoadPage(FePage* page);                                  // 0x8010FAB8
    void OnScreenLoaded(int size, char* buffer);                  // 0x8010FB5C
    void LoadScreen(FeScreen* screen);                            // 0x8010FD8C
    void LoadProject(char* buffer, int size);                     // 0x8010FE30
    void OnProjectLoaded(int size, char* buffer);                 // 0x80110040
    virtual void OnGotoScreenComplete();                          // 0x801101E0
    void SetCallback(void (*callback)(bool loading));             // 0x8011020C

    int m_state;                      // 0x10 (State)
    int m_isPure3dFile;               // 0x14 (-1 until known)
    AsyncFileLoader* m_loader;        // 0x18
    FeProject* m_project;             // 0x1C
    tLinearTableIterator* m_screens;       // 0x20 (screen being loaded)
    tLinearTableIterator* m_pages;         // 0x24 (page being loaded)
    void (*m_callback)(bool loading); // 0x28 (called around each file)
};

#endif
