#ifndef GAME_DATALOADMANAGER_H
#define GAME_DATALOADMANAGER_H

// The DataLoadManager TU (src/game/DataLoadManager.cpp). Streams the DynamicDataObjs around the
// player: every update it collects the objects of the nearby grid cells (the candidates),
// sorts them by distance, loads the nearest unloaded one asynchronously ("<name>.p3d"), unloads
// sections no candidate needs any more and activates loaded objects.
// The global instance is lbl_8026B408 (PedestrianManager TU).

#include "game/Task.h"
#include "radmath/radmath.hpp"

class DynamicDataObj;
class CellObject;

// pure3d tLoadManager (async load callback; this class's AsyncDone vtable is 0x80204AD0 { Done })
#include "pure3d/tLoadManager.h"

// vtable 0x8021749C (Task part, AsyncDone part at +0x24), size 0xBBC0
class DataLoadManager : public Task, public tLoadManager::AsyncDone {
public:
    enum { MAX_OBJECTS = 2000 };

    // A section that has been loaded (or is being loaded) into the inventory.
    struct Section {
        unsigned long long m_uid; // 0x0 tName UID of the section name
        int m_state;              // 0x8 0 in use, 1 unused, 2 loading
        int m_unkC;               // 0xC
    };

    DataLoadManager();
    virtual ~DataLoadManager();
    void Init();
    virtual void OnUpdate(FlowServer* server, int id, unsigned int x, unsigned int y,
                          unsigned int mask, int userData);
    virtual void OnUpdate2(FlowServer* server, int id, unsigned int x, unsigned int y,
                           unsigned int a, unsigned int b, int userData);
    virtual void OnEnter(FlowServer* server, int id, unsigned int oldState, unsigned int newState,
                         int userData);
    virtual bool OnInput(FlowServer* server, int id, unsigned int oldState, unsigned int newState,
                         int userData);
    virtual void OnLeave(FlowServer* server, int id, unsigned int oldState, unsigned int newState,
                         int userData);

    void UpdateCandidates();
    void SortCandidates(DynamicDataObj** objects, int count, bool ascending);
    void LoadNext();
    void LoadAll();
    bool IsSectionLoaded(const char* name);
    void ActivateLoaded(int max);
    void AddLoaded(DynamicDataObj* object);
    void AddSection(const char* name);
    void ReleaseUnused(int max);
    void UnloadSections(int budget);
    int FindSection(unsigned long long uid);
    void RemoveSection(unsigned long long uid);
    void RemoveLoaded(int index);
    virtual void Done(int status, unsigned int id, void* userData);
    static void AddCandidate(void* context, CellObject* object);
    static int CompareAscending(const void* a, const void* b);
    static int CompareDescending(const void* a, const void* b);
    float GetDistance(DynamicDataObj* object);

    // 0x0 Task vptr, 0x4 AsyncDone vptr
    int m_loadedCount;                       // 0x8
    int m_candidateCount;                    // 0xC
    DynamicDataObj* m_candidates[MAX_OBJECTS]; // 0x10
    DynamicDataObj* m_loaded[MAX_OBJECTS];   // 0x1F50
    rmt::Vector m_lastPos;                   // 0x3E90
    int m_world;                             // 0x3E9C
    rmt::Vector m_start;                     // 0x3EA0 the level's start position
    int m_sectionCount;                      // 0x3EAC
    Section m_sections[MAX_OBJECTS];         // 0x3EB0
    rmt::Vector m_playerPos;                 // 0xBBB0
    int m_loading;                           // 0xBBBC
};

#endif
