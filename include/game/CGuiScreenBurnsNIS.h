#ifndef GAME_CGUISCREENBURNSNIS_H
#define GAME_CGUISCREENBURNSNIS_H

#include "game/CGuiScreen.h"
#include "game/EventListener.h"

// Front-end screen 0xC: plays the Mr. Burns NIS (movie). Listens for event 0x40 (the NIS
// finished) and then, when the 0x10000000 settings flag is set, chains into the next clip
// (0xB..0x15) or leaves to the screen picked by the game mode (Exit()).
// TU 0x80032DF8-0x800332D8, vtable 0x80208744 (EventListener-in part at 0x80208760). size 0x54
class CGuiScreenBurnsNIS : public CGuiScreen, public EventListener {
public:
    CGuiScreenBurnsNIS(Scrooby::Screen* screen, CGuiEntity* parent); // 0x80032DF8
    virtual ~CGuiScreenBurnsNIS();                                    // 0x80032E58
    virtual void HandleEvent(int id, void* data, unsigned int userData); // 0x80033040
    virtual void HandleMessage(int message, unsigned int param1, unsigned int param2); // 0x80032ED0
    virtual void Reset(); // 0x8003309C
    virtual void Show();  // 0x800331C0
    virtual void Hide();  // 0x800331C4

    void Exit(); // 0x800331FC

    // 0x38 EventListener (vptr, m_manager)
    int m_nisState;       // 0x40 0 = playing, 1 = waiting for the game loop state 0x4000 to end
    bool m_finished;      // 0x44 the current clip has finished
    int m_clip;           // 0x48
    int m_width;          // 0x4C
    int m_height;         // 0x50
};

#endif
