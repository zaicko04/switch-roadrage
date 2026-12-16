#ifndef GAME_CGUIOVERLAYTRIPSTYLE_H
#define GAME_CGUIOVERLAYTRIPSTYLE_H

#include "game/CGuiOverlay.h"

// Trip style overlay (page "OvTripSt"): flashes the trip style text ("mtxtTripStyle*" multi-texts,
// line 1 or 0 picked by the trip's style).
// size 0x28
class CGuiOverlayTripStyle : public CGuiOverlay {
public:
    CGuiOverlayTripStyle(Scrooby::Screen* screen, CGuiEntity* parent);
    virtual ~CGuiOverlayTripStyle();
    virtual void HandleMessage(int message, unsigned int param1, unsigned int param2);
    virtual void Reset();
    virtual void Show();
    virtual void Hide();
};

#endif
