#ifndef GAME_CGUIMANAGERINGAME_H
#define GAME_CGUIMANAGERINGAME_H

#include "game/CGuiManager.h"

// The in-game (HUD and overlays) GUI manager. Uses the "ingame" project screen, or
// "ctfgame" in capture-the-flag games. size 0x2C
class CGuiManagerInGame : public CGuiManager {
public:
    CGuiManagerInGame(Scrooby::Project* project, CGuiManagerUnk24* unk, CGuiEntity* parent);
    virtual ~CGuiManagerInGame();
    virtual void HandleMessage(int message, unsigned int param1, unsigned int param2);
    virtual void Populate();
    virtual void OnGotoScreenComplete();

    int m_active; // 0x28: set once the screen is up; messages are forwarded to the windows then
};

#endif
