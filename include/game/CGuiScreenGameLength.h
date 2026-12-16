#ifndef GAME_CGUISCREENGAMELENGTH_H
#define GAME_CGUISCREENGAMELENGTH_H

// CGuiScreen.h first: it carries the fullest Scrooby stand-ins (shared include guards).
#include "game/CGuiScreen.h"
#include "game/CGuiScreenBackground.h"
#include "game/CGuiScreenMenu.h"
#include "game/CGameSettings.h"

// TODO(header): CGuiWindow helpers (0x8004BFA8-0x8004C3EC) and globals shared by the screens
#ifndef GAME_CGUISCREEN_EXTERNS_TODO_GUISCR
#define GAME_CGUISCREEN_EXTERNS_TODO_GUISCR
extern "C" void fn_8006F3C8(int sound);           // play a front-end sound
extern "C" void fn_8006F474(int sound);           // stop a front-end sound
extern "C" int lbl_802A1298;                      // id of the screen that asked for "back"
extern "C" int sprintf(char* buf, const char* fmt, ...);
#endif
// end TODO(header)

// TODO(header): CGuiSpinningDigits (TU around 0x80048E68, vtable 0x8020ABAC): a row of
// "mspt_Digit%d" sprites that spin for a while. Not a CGuiEntity.
#ifndef GAME_CGUISPINNINGDIGITS_TODO_GUISCR
#define GAME_CGUISPINNINGDIGITS_TODO_GUISCR
class CGuiSpinningDigits {
public:
    CGuiSpinningDigits(CGuiWindow* owner, Scrooby::Page* page, const char* format); // 0x80048E68
    virtual ~CGuiSpinningDigits(); // 0x80048F3C
    virtual void vf0C();
    virtual void vf10();
    virtual void vf14();
    virtual void Start(int value, int unk); // +0x18 (meaning guessed)
    virtual bool IsSpinning();              // +0x1C (meaning guessed)

    unsigned char m_pad4[0x4C];
};
#endif
// end TODO(header)

// The "game length" front-end screen: picks the game time (5000, 10000 or 15000).
// vtable 0x802092CC. size 0x5C
class CGuiScreenGameLength : public CGuiScreenMenu {
public:
    CGuiScreenGameLength(Scrooby::Screen* screen, CGuiEntity* parent);
    virtual ~CGuiScreenGameLength();
    virtual void HandleMessage(int message, unsigned int param1, unsigned int param2);
    virtual void Reset();
    virtual void Show();
    virtual void Hide();
    virtual Scrooby::Drawable* GetTitle();
    virtual CGuiMenu* GetMenu() { return m_menu; }
    virtual void OnSelectionChanged(int index);

    CGameSettings* m_settings;     // 0x48
    CGuiMenu* m_menu;              // 0x4C
    Scrooby::Text* m_helpText;     // 0x50
    CGuiSpinningDigits* m_digits;  // 0x54
    bool m_spinning;               // 0x58
};

#endif
