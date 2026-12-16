// The GameStateWatcher TU: .text 0x800197A4-0x80019BDC, .data 0x80205C10-0x80205C98.
// UNIT-NOTE: the provisional unit GameStateWatcher.cpp (0x80019438-0x80019BA0) starts with five
// weak functions (0x80019438-0x800197A4: ~EventManager, the listener map's tree destroy() and
// constructor, two list<>::clear()) that belong to the preceding TU (the CGameSettings TU, see
// src/game/PedestrianManager.cpp, whose source reproduces them); this TU starts at 0x800197A4.
// Its __sinit (0x80019BA0) is the provisional unit unk_80019BA0.cpp, which #includes this file.
#include "game/GameStateWatcher.h"
#include "game/VehicleDB.h"

extern "C" int sprintf(char* s, const char* format, ...);
extern "C" void fn_801DA9AC(IRadCementLibrary** lib, const char* file, int, int, int);
extern "C" HeapStats fn_800C6788();

#include "game/Task.h"

// Event 3 data.
struct TaskLoadInfo {
    Task* m_task; // 0x0
    int m_id;     // 0x4
};
struct TaskLoadEvent {
    int m_unk0;              // 0x0
    int m_load;              // 0x4
    int m_unk8;              // 0x8
    TaskLoadInfo* m_info;    // 0xc
};

extern "C" EventManager lbl_80269D84;

// Header-level statics seen in many game TUs (each TU has its own copy).
// TODO(header): unknown type whose constructor sets its first word to -1
struct UnkHandle {
    UnkHandle() : m_id(-1) {}
    int m_id; // 0x0
};
// end TODO(header)
static rmt::Vector s_unkVector0(0.0f, 1.0f, 0.0f);
static UnkHandle s_unkHandle;
static rmt::Vector s_unkVector1(0.0f, 0.0f, 0.0f);
static rmt::Vector s_unkVector2(0.0f, 0.0f, 0.0f);

// 0x800197A4
extern "C" int fn_800197A4() {
    HeapStats stats = fn_800C6788();
    return stats.m_unk1c;
}

// 0x8001981C
GameStateWatcher::GameStateWatcher() {
    m_library = 0;
}

// 0x80019860
GameStateWatcher::~GameStateWatcher() {}

// 0x800198C4
void GameStateWatcher::Init() {
    lbl_80269D84.AddListener(this, 1, 0);
    lbl_80269D84.AddListener(this, 2, 0);
    lbl_80269D84.AddListener(this, 0, 0);
    lbl_80269D84.AddListener(this, 3, 0);
    lbl_80269D84.AddListener(this, 4, 0);
}

// 0x80019960
void GameStateWatcher::HandleEvent(int id, void* data, unsigned int) {
    switch (id) {
    case 1:
        OnStateChangeBegin(data);
        break;
    case 2:
        OnStateChangeEnd(data);
        break;
    case 0:
        OnStateCleanup(data);
        break;
    case 3:
        OnTaskLoad(data);
        break;
    case 4:
        OnEvent4(data);
        break;
    }
}

// 0x800199E0
void GameStateWatcher::OnStateChangeBegin(void* data) {
    GameStateChange* change = (GameStateChange*)data;
    if ((change->m_oldState & 0x13F0) == 0 && (change->m_newState & 0x13F0) != 0) {
        fn_801DA9AC(&m_library, "stechng.rcf", 0, 0, 0);
        m_library->WaitForCompletion();
    }
}

// 0x80019A50
void GameStateWatcher::OnStateChangeEnd(void* data) {
    GameStateChange* change = (GameStateChange*)data;
    if ((change->m_oldState & 0x13F0) == 0 && (change->m_newState & 0x13F0) != 0) {
        if (m_library) {
            m_library->Release();
            m_library = 0;
        }
    }
}

// 0x80019AB4
void GameStateWatcher::OnStateCleanup(void* data) {
    GameStateChange* change = (GameStateChange*)data;
    char buf[128];
    sprintf(buf, "State %d Cleanup complete!\n", change->m_oldState);
    if ((change->m_oldState & 0x13F0) == 0) {
        return;
    }
}

// 0x80019AFC
void GameStateWatcher::OnTaskLoad(void* data) {
    TaskLoadEvent* e = (TaskLoadEvent*)data;
    char buf[128];
    if (e->m_info->m_task->GetName() == 0) {
        sprintf(buf, "Task %d, Load %d", e->m_info->m_id, e->m_load);
    } else {
        sprintf(buf, "%s, Load %d", e->m_info->m_task->GetName(), e->m_load);
    }
}

// 0x80019B9C
void GameStateWatcher::OnEvent4(void*) {}

// (merged from game/unk_80019BA0.cpp)
// @rename 0x80019BA0 __sinit_GameStateWatcher_cpp
