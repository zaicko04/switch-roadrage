#ifndef GAME_GAMESTATEWATCHER_H
#define GAME_GAMESTATEWATCHER_H

#include "game/EventListener.h"

// TODO(header): IRadCementLibrary (radcore; same block as in game/SimpleLoad.h)
#include "radcore/radcementlibrary.h" // IRadCementLibrary
// end TODO(header)

// Event data of the state change events (0, 1, 2).
struct GameStateChange {
    unsigned int m_oldState; // 0x0
    unsigned int m_newState; // 0x4
};

// Watches game state changes (events 0-4) and loads/unloads the state-change resources
// (stechng.rcf). size 0xC; the global instance is lbl_8026AE08.
class GameStateWatcher : public EventListener {
public:
    GameStateWatcher();
    virtual ~GameStateWatcher();
    virtual void HandleEvent(int id, void* data, unsigned int userData);

    void Init();
    void OnStateChangeBegin(void* data);   // event 1
    void OnStateChangeEnd(void* data);     // event 2
    void OnStateCleanup(void* data);       // event 0
    void OnTaskLoad(void* data);           // event 3
    void OnEvent4(void* data);             // event 4

    IRadCementLibrary* m_library; // 0x8
};

// Heap statistics (fn_800C6788 returns them by value); fn_800197A4 returns m_unk1c.
struct HeapStats {
    int m_unk0[7];
    int m_unk1c; // 0x1c
    int m_unk20[2];
};

extern "C" GameStateWatcher lbl_8026AE08;

#endif
