#ifndef GAME_CGUIOVERLAYCTFGAMEOVER_H
#define GAME_CGUIOVERLAYCTFGAMEOVER_H

// (shared TODO(header) stand-ins for the overlays)
#include "game/CGuiOverlayCtfDestination.h"

// "Capture the flag" game-over overlay (page "CtfHud", layer "OverlayGameOver"): shows the
// winner and both scores, then blinks the layer.
// size 0x48
class CGuiOverlayCtfGameOver : public CGuiOverlay {
public:
    CGuiOverlayCtfGameOver(Scrooby::Screen* screen, CGuiEntity* parent);
    virtual ~CGuiOverlayCtfGameOver();
    virtual void HandleMessage(int message, unsigned int param1, unsigned int param2);
    virtual void Reset();
    virtual void Show();
    virtual void Hide();

    Scrooby::Layer* m_layer;             // 0x28
    Scrooby::Group* m_group;             // 0x2C
    Scrooby::Text* m_winnerName;         // 0x30
    Scrooby::Text* m_winnerNameShadow;   // 0x34
    Scrooby::Text* m_wins;               // 0x38
    Scrooby::Text* m_winsShadow;         // 0x3C
    Scrooby::Text* m_winnerScores;       // 0x40
    Scrooby::Text* m_winnerScoresShadow; // 0x44
};

#endif
