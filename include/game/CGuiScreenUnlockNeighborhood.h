#ifndef GAME_CGUISCREENUNLOCKNEIGHBORHOOD_H
#define GAME_CGUISCREENUNLOCKNEIGHBORHOOD_H

#include "game/CGuiScreenChooseLocation.h"
#include "game/CGuiMenu.h"

// Shows the newly unlocked neighborhood (the last unlocked location): its picture animates
// through three frames every 1.5 s, three times, then the front end moves on to screen 0x10.
// TU .text 0x80047EC4-0x80048218, vtable 0x8020AA68. size 0xB8
class CGuiScreenUnlockNeighborhood : public CGuiScreenChooseLocation {
public:
    CGuiScreenUnlockNeighborhood(Scrooby::Screen* screen, CGuiEntity* parent, int id); // 0x80047EC4
    virtual ~CGuiScreenUnlockNeighborhood(); // 0x80047F20
    virtual void HandleMessage(int message, unsigned int param1, unsigned int param2); // 0x80047F84
    virtual void Reset(); // 0x800480CC
    virtual void Show();  // 0x80048194
    virtual void Hide();  // 0x800481B4

    int m_cycles; // 0xB4 animation cycles shown so far
};

#endif
