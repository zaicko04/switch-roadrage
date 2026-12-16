#ifndef GAME_CGUIOVERLAYONEPLAYERCOUNTDOWN_H
#define GAME_CGUIOVERLAYONEPLAYERCOUNTDOWN_H

// (shared TODO(header) stand-ins for the overlays)
#include "game/CGuiOverlayCtfDestination.h"
#include "game/GameLoopInfo.h"

extern "C" GameLoop lbl_80269D14;

// Start-of-race traffic-light countdown (page "1CntDown" in game mode 4, else "CtfCntDn"),
// one light ("grpSign%d") per player.
// size 0x28
class CGuiOverlayOnePlayerCountdown : public CGuiOverlay {
public:
    CGuiOverlayOnePlayerCountdown(Scrooby::Screen* screen, CGuiEntity* parent);
    virtual ~CGuiOverlayOnePlayerCountdown();
    virtual void HandleMessage(int message, unsigned int param1, unsigned int param2);
    virtual void Reset();
    virtual void Show();
    virtual void Hide();
};

#endif
