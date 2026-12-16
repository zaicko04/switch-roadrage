#ifndef GAME_CGUIOVERLAYBURNSBONUS_H
#define GAME_CGUIOVERLAYBURNSBONUS_H

#include "game/CGuiOverlay.h"

// "Time plus" overlay (page "TimePlus"): adds two seconds to the game timer and flashes
// the bonus text. size 0x28
class CGuiOverlayBurnsBonus : public CGuiOverlay {
public:
    CGuiOverlayBurnsBonus(Scrooby::Screen* screen, CGuiEntity* parent);
    virtual ~CGuiOverlayBurnsBonus();
    virtual void HandleMessage(int message, unsigned int param1, unsigned int param2);
    virtual void Reset();
    virtual void Show();
    virtual void Hide();
};

#endif
