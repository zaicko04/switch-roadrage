#ifndef GAME_CGUISCREENBACKGROUND_H
#define GAME_CGUISCREENBACKGROUND_H

#include "game/CGuiScreen.h"

// Lets headers that carried a TODO(header) stand-in for this class skip it.
#ifndef GAME_CGUISCREENBACKGROUND_TODO
#define GAME_CGUISCREENBACKGROUND_TODO
#endif

// A front-end screen drawn over the animated background page "Backgrnd": drifting clouds
// ("spt_Cloud_1".."spt_Cloud_N", shared by every instance) and the blinking "LogoGlow".
// Reset() slides the page's "grp_StreetSign" group and the screen's title in; Hide() slides
// them out. TU 0x80032230-0x80032DF8, vtable 0x80208698. size 0x40
class CGuiScreenBackground : public CGuiScreen {
public:
    CGuiScreenBackground(Scrooby::Screen* screen, CGuiEntity* parent, int id); // 0x80032230
    virtual ~CGuiScreenBackground();                                            // 0x800324BC
    virtual void HandleMessage(int message, unsigned int param1, unsigned int param2); // 0x80032558
    virtual void Reset(); // 0x80032834
    virtual void Show();  // 0x80032B34
    virtual void Hide();  // 0x80032B38
    virtual Scrooby::Drawable* GetTitle() = 0; // +0x1C (meaning guessed)

    void Update(unsigned int elapsed); // 0x800325CC (message 0)
    // Shows the "Icons" page groups: bit 0 "Accept", bit 1 "Back", bit 2 "Options".
    void fn_80032CAC(int unk); // 0x80032CAC

    unsigned int m_time;             // 0x38
    Scrooby::Drawable* m_logoGlow;   // 0x3C
};

#endif
