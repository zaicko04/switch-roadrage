#ifndef GAME_CGUISCREENMISSIONS_H
#define GAME_CGUISCREENMISSIONS_H

// CGuiScreen.h first: it carries the fullest Scrooby stand-ins (shared include guards).
#include "game/CGuiScreen.h"
#include "game/CGuiScreenBackground.h"

// The "missions" front-end screen (page "Mission"): left/right step through the ten missions,
// accept starts the selected one if it is unlocked. TU 0x8003E7C4-0x8003EED8, vtable 0x80209B90.
// size 0x7C
class CGuiScreenMissions : public CGuiScreenBackground {
public:
    CGuiScreenMissions(Scrooby::Screen* screen, CGuiEntity* parent); // 0x8003E7C4
    virtual ~CGuiScreenMissions();                                            // 0x8003E908
    virtual void HandleMessage(int message, unsigned int param1, unsigned int param2); // 0x8003E96C
    virtual void Reset(); // 0x8003EDCC
    virtual void Show();  // 0x8003EE40
    virtual void Hide();  // 0x8003EE60
    virtual Scrooby::Drawable* GetTitle(); // 0x8003ED04

    bool IsUnlocked(int mission); // 0x8003ED5C

    Scrooby::Text* m_missionNum;     // 0x40
    Scrooby::Text* m_helpTexts[8];   // 0x44
    Scrooby::Sprite* m_missionImage; // 0x64 ("mspt_Missions", one frame per mission)
    Scrooby::Sprite* m_left;         // 0x68
    Scrooby::Sprite* m_right;        // 0x6C
    Scrooby::Sprite* m_locked;       // 0x70
    int m_mission;                   // 0x74
    bool m_dirty;                    // 0x78
};

#endif
