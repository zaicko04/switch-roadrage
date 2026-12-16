#ifndef GAME_CGUISCREENSPLASH_H
#define GAME_CGUISCREENSPLASH_H

#include "game/CGuiSequencerAction.h"
#include "game/CGuiScreen.h"

// The splash screen (front-end screen 0): the "PSBox" sprite of page "Splash" spins and zooms in,
// then wobbles until a button press (message 6) moves on to screen 0x11.
// TU 0x8004736C-0x800478B0, vtable 0x8020A79C. size 0x3C
class CGuiScreenSplash : public CGuiScreen {
public:
    CGuiScreenSplash(Scrooby::Screen* screen, CGuiEntity* parent); // 0x8004736C
    virtual ~CGuiScreenSplash();                                    // 0x800473E4
    virtual void HandleMessage(int message, unsigned int param1, unsigned int param2); // 0x80047448
    virtual void Reset(); // 0x80047500
    virtual void Show();  // 0x8004778C
    virtual void Hide();  // 0x80047790

    Scrooby::Sprite* m_box; // 0x38
};

#endif
