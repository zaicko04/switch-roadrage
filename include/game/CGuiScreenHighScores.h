#ifndef GAME_CGUISCREENHIGHSCORES_H
#define GAME_CGUISCREENHIGHSCORES_H

// CGuiScreen.h first: it carries the fullest Scrooby stand-ins (shared include guards).
#include "game/CGuiScreen.h"
#include "game/CGuiScreenBackground.h"

#include "game/CNameEntry.h"

// The high-score table screen; also takes the player's name for a new entry
// (vtable 0x80209340). size 0x120
class CGuiScreenHighScores : public CGuiScreenBackground {
public:
    CGuiScreenHighScores(Scrooby::Screen* screen, CGuiEntity* parent);
    virtual ~CGuiScreenHighScores();
    virtual void HandleMessage(int message, unsigned int param1, unsigned int param2);
    virtual void Reset();
    virtual void Show();
    virtual void Hide();
    virtual Scrooby::Drawable* GetTitle();

    static void FormatPlace(int place, char* out);

    int m_hsState;                   // 0x40 (0 show, 1 enter name, 2 saved, 3 leave)
    int m_timer;                     // 0x44
    bool m_newEntry;                 // 0x48
    int m_rank;                      // 0x4C
    char m_names[10][4];             // 0x50
    int m_scores[10];                // 0x78
    CNameEntry* m_entry;             // 0xA0
    bool m_dirty;                    // 0xA4
    Scrooby::Sprite* m_sign;         // 0xA8
    Scrooby::Text* m_nameText;       // 0xAC (the name being entered)
    Scrooby::Text* m_score;          // 0xB0
    Scrooby::Text* m_lrgScore;       // 0xB4
    Scrooby::Text* m_lrgScoreVal;    // 0xB8
    Scrooby::Text* m_congrats;       // 0xBC
    Scrooby::Text* m_placed;         // 0xC0
    Scrooby::Sprite* m_letterFrame;  // 0xC4
    Scrooby::Sprite* m_arrowFrame;   // 0xC8
    Scrooby::Sprite* m_endFrame;     // 0xCC
    Scrooby::Text* m_scoreTexts[10]; // 0xD0
    Scrooby::Text* m_nameTexts[10];  // 0xF8
};

#endif
