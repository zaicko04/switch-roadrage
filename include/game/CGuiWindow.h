#ifndef GAME_CGUIWINDOW_H
#define GAME_CGUIWINDOW_H

// The CGuiWindow TU: .text 0x8004BFA8-0x8004C6C4, .data 0x8020B348-0x8020B3B0 (it is compiled
// in src/game/CNis.cpp for now, see the UNIT-NOTE there).
//
// The other GUI headers carry CGuiWindow stand-ins under the guard GAME_CGUIWINDOW_TODO_GUI2;
// this header defines that guard, so include it first to get the full declaration.

#include "sr/CArray.h"

// TODO(header): CGuiEntity (TU 0x8001BF0C-0x8001BF74, see CGuiHudCtf.cpp)
// vtable: { dtor, HandleMessage (pure) }
#ifndef GAME_CGUIENTITY_TODO_GUI2
#define GAME_CGUIENTITY_TODO_GUI2
class CGuiEntity {
public:
    CGuiEntity(CGuiEntity* parent);
    virtual ~CGuiEntity();
    virtual void HandleMessage(int message, unsigned int param1, unsigned int param2) = 0; // +0xC

    void fn_8001BF6C(CGuiEntity* parent); // SetParent

    CGuiEntity* m_parent; // 0x4
};
#endif
// end TODO(header)

class CGuiSequencer;

// Window states (m_state)
enum {
    kGuiWindowHidden = 0,
    kGuiWindowOpening = 1, // the "open" sequencers are running
    kGuiWindowOpen = 2,
    kGuiWindowPaused = 3,
    kGuiWindowClosing = 4  // the "close" sequencers are running
};

// Window messages (HandleMessage)
enum {
    kGuiMsgUpdate = 0x0,
    kGuiMsgOpen = 0x21,
    kGuiMsgClose = 0x22,
    kGuiMsgClosed = 0x23, // sent to the parent once the window has closed
    kGuiMsgPause = 0x24,
    kGuiMsgResume = 0x25
};

// vtable 0x8020B36C: { dtor, HandleMessage, Reset (pure), Show (pure), Hide (pure) }. size 0x24
#ifndef GAME_CGUIWINDOW_TODO_GUI2
#define GAME_CGUIWINDOW_TODO_GUI2
class CGuiWindow : public CGuiEntity {
public:
    CGuiWindow(int id, CGuiEntity* parent);                                             // 0x8004BFA8
    virtual ~CGuiWindow();                                                              // 0x8004C018
    virtual void HandleMessage(int message, unsigned int param1, unsigned int param2); // 0x8004C0A0
    virtual void Reset() = 0; // +0x10: called on kGuiMsgOpen (starts the opening sequencers)
    virtual void Show() = 0;  // +0x14: called once the window is open
    virtual void Hide() = 0;  // +0x18: called on kGuiMsgClose (starts the closing sequencers)

    void AddSequencer(CGuiSequencer* sequencer); // 0x8004C288
    void ClearSequencers();                      // 0x8004C2D0
    bool UpdateSequencers();                     // 0x8004C3BC (true once all have finished)
    int GetId() { return m_id; }

    int m_state;                              // 0x8
    int m_savedState;                         // 0xC (state before kGuiMsgPause)
    sr::CArray<CGuiSequencer*> m_sequencers;  // 0x10
    int m_id;                                 // 0x20
};
#endif

#endif
