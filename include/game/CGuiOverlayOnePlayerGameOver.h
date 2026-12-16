#ifndef GAME_CGUIOVERLAYONEPLAYERGAMEOVER_H
#define GAME_CGUIOVERLAYONEPLAYERGAMEOVER_H

// (shared TODO(header) stand-ins for the overlays)
#include "game/CGuiOverlayCtfDestination.h"

// One-player "game over" overlay (page "OvGmOver"): slides "txtGameOver" in, then fades the
// screen out ("plyFader") and returns to the front end.
// size 0x30
class CGuiOverlayOnePlayerGameOver : public CGuiOverlay, public IGuiSequencerCallback {
public:
    CGuiOverlayOnePlayerGameOver(Scrooby::Screen* screen, CGuiEntity* parent);
    virtual ~CGuiOverlayOnePlayerGameOver();
    virtual void HandleMessage(int message, unsigned int param1, unsigned int param2);
    virtual void Reset();
    virtual void Show();
    virtual void Hide();
#ifdef PORT
    virtual void OnUpdate(unsigned int, unsigned int, float t) {} // see CGuiOverlayCtfDestination.h
#else
    virtual void OnUpdate(float t) {}
#endif
    virtual void OnComplete();

    bool m_unk2C; // 0x2C
};

#endif
