#ifndef GAME_CGUIOVERLAYPICKUPWARNING_H
#define GAME_CGUIOVERLAYPICKUPWARNING_H

#include "game/CGuiOverlay.h"

// Pickup warning overlay (page "PickWarn"): a blinking "txtPickupWarning" text.
// size 0x28
class CGuiOverlayPickupWarning : public CGuiOverlay {
public:
    CGuiOverlayPickupWarning(Scrooby::Screen* screen, CGuiEntity* parent);
    virtual ~CGuiOverlayPickupWarning();
    virtual void HandleMessage(int message, unsigned int param1, unsigned int param2);
    virtual void Reset();
    virtual void Show();
    virtual void Hide();
};

#endif
