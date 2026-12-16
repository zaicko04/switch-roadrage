#ifndef GAME_CGUISCREENPROGRESS_H
#define GAME_CGUISCREENPROGRESS_H

// CGuiScreen.h first: it carries the fullest Scrooby stand-ins (shared include guards).
#include "game/CGuiScreen.h"
#include "game/CGuiScreenBackground.h"
#include "game/CGuiMenuStatic.h"
#include "game/CGameSettings.h"

// TODO(header): CGuiSpinningDigits (TU around 0x80048E68, vtable 0x8020ABAC): a row of digit
// sprites that spin up to a value. Not a CGuiEntity. Same include guard as the stand-in in
// game/CGuiScreenGameLength.h; this one has the inline slot +0x14 (emitted weak at 0x80044C38).
#ifndef GAME_CGUISPINNINGDIGITS_TODO_GUISCR
#define GAME_CGUISPINNINGDIGITS_TODO_GUISCR
class CGuiSpinningDigits {
public:
    CGuiSpinningDigits(CGuiWindow* owner, Scrooby::Page* page, const char* format); // 0x80048E68
    virtual ~CGuiSpinningDigits();                     // 0x80048F3C
    virtual void Reset();                              // +0xC 0x80048F88 (meaning guessed)
    virtual void SetValue(int value);                  // +0x10 0x80048FBC (meaning guessed)
    virtual void SetDuration(int time) { m_duration = time; } // +0x14 (meaning guessed)
    virtual void Start(int value, int unk);            // +0x18 (meaning guessed)
    virtual bool IsSpinning();                         // +0x1C (meaning guessed)

    unsigned char m_pad4[0x48];
    int m_duration; // 0x4C
};
#endif
// end TODO(header)

// TODO(header): CGuiWindow helpers (0x8004BFA8-0x8004C3EC) and globals shared by the screens
#ifndef GAME_CGUISCREEN_EXTERNS_TODO_GUISCR
#define GAME_CGUISCREEN_EXTERNS_TODO_GUISCR
extern "C" void fn_8006F3C8(int sound);           // play a front-end sound
extern "C" void fn_8006F474(int sound);           // stop a front-end sound
extern "C" int lbl_802A1298;                      // id of the screen that asked for "back"
extern "C" int sprintf(char* buf, const char* fmt, ...);
#endif
// end TODO(header)

// The progress screen shown after a game (pages "Progress" and "progfrnt"): the money won spins
// onto the total, then the next car to unlock and the totals of cars / regions / missions are
// shown. When the total reaches a reward threshold the player picks a new vehicle or location
// (a CGuiMenuStatic "RewardMenu"); at 1000000 the game is won and everything is unlocked.
// TU 0x80042FE4-0x80044C40, vtable 0x8020A220. size 0xBC
class CGuiScreenProgress : public CGuiScreenBackground {
public:
    CGuiScreenProgress(Scrooby::Screen* screen, CGuiEntity* parent); // 0x80042FE4
    virtual ~CGuiScreenProgress();                                    // 0x800433D4
    virtual void HandleMessage(int message, unsigned int param1, unsigned int param2); // 0x800434F4
    virtual void Reset();                                              // 0x800447B0
    virtual void Show();                                               // 0x80044BB0
    virtual void Hide();                                               // 0x80044BDC
    virtual Scrooby::Drawable* GetTitle();                             // 0x80043498

    CGuiSpinningDigits* m_gainDigits;      // 0x40
    CGuiSpinningDigits* m_totalDigits;     // 0x44
    Scrooby::Sprite* m_background;         // 0x48 ("PScreen")
    Scrooby::Text* m_nextCarLabel;         // 0x4C
    Scrooby::Text* m_nextCarNumber;        // 0x50
    Scrooby::Text* m_needLabel;            // 0x54
    Scrooby::Text* m_needNumber;           // 0x58
    Scrooby::Text* m_carsLabel;            // 0x5C
    Scrooby::Text* m_carsNumber;           // 0x60
    Scrooby::Text* m_regionsLabel;         // 0x64
    Scrooby::Text* m_regionsNumber;        // 0x68
    Scrooby::Text* m_missionsLabel;        // 0x6C
    Scrooby::Text* m_missionsNumber;       // 0x70
    Scrooby::Text* m_chooseVehicle;        // 0x74
    Scrooby::Text* m_chooseLocation;       // 0x78
    Scrooby::Text* m_congratulations;      // 0x7C
    Scrooby::Group* m_newReward;           // 0x80
    Scrooby::Group* m_wonGame;             // 0x84
    Scrooby::Drawable* m_unlockedVehicle;  // 0x88 (layer)
    Scrooby::Drawable* m_unlockedLocation; // 0x8C (layer)
    Scrooby::Drawable* m_rewardMenu;       // 0x90 (layer)
    int m_phase;                           // 0x94
    int m_phaseTime;                       // 0x98
    Scrooby::Page* m_page;                 // 0x9C ("Progress")
    Scrooby::Page* m_frontPage;            // 0xA0 ("progfrnt")
    CGuiMenuStatic* m_menu;                // 0xA4
    unsigned char m_newCar;                // 0xA8 (a reward threshold was crossed; a bool stored unnormalised)
    bool m_won;                            // 0xA9 (the total reached 1000000)
    int m_total;                           // 0xAC
    int m_gain;                            // 0xB0
    int m_unkB4;                           // 0xB4
    bool m_menuShown;                      // 0xB8
    bool m_gainAdded;                      // 0xB9
};

#endif
