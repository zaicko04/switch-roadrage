#ifndef GAME_CGUISCREENCHOOSELOCATION_H
#define GAME_CGUISCREENCHOOSELOCATION_H

// CGuiScreen.h first: it carries the fullest Scrooby stand-ins (shared include guards).
#include "game/CGuiScreen.h"
#include "game/CGuiScreenBackground.h"
#include "game/CGuiScreenMenu.h"

// TODO(header): CGuiWindow helpers (0x8004BFA8-0x8004C3EC) and globals shared by the screens
#ifndef GAME_CGUISCREEN_EXTERNS_TODO_GUISCR
#define GAME_CGUISCREEN_EXTERNS_TODO_GUISCR
extern "C" void fn_8006F3C8(int sound);           // play a front-end sound
extern "C" void fn_8006F474(int sound);           // stop a front-end sound
extern "C" int lbl_802A1298;                      // id of the screen that asked for "back"
extern "C" int sprintf(char* buf, const char* fmt, ...);
#endif
// end TODO(header)

// The "choose location" front-end screen (vtable 0x80208F60). size 0xB4
class CGuiScreenChooseLocation : public CGuiScreenMenu {
public:
    CGuiScreenChooseLocation(Scrooby::Screen* screen, CGuiEntity* parent, int id);
    virtual ~CGuiScreenChooseLocation();
    virtual void HandleMessage(int message, unsigned int param1, unsigned int param2);
    virtual void Reset();
    virtual void Show();
    virtual void Hide();
    virtual Scrooby::Drawable* GetTitle();
    virtual CGuiMenu* GetMenu() { return m_menu; }
    virtual void OnSelectionChanged(int index);

    int GetFrame() { return m_frame; }
    int GetLocation();
    bool IsUnlocked(int location);
    void ShowLocation(int location);
    void ResetAnimation();

    CGuiMenu* m_menu;                       // 0x48
    Scrooby::Page* m_page;                  // 0x4C
    Scrooby::Sprite* m_title;               // 0x50
    Scrooby::Sprite* m_locations[6][3];     // 0x54 (three animation frames per location)
    Scrooby::Sprite* m_locked;              // 0x9C
    Scrooby::Layer* m_layer;                // 0xA0
    Scrooby::Layer* m_layer2P;              // 0xA4
    int m_frame;                            // 0xA8
    unsigned int m_timer;                   // 0xAC
    bool m_animating;                       // 0xB0
#ifdef PORT
    // 0xB1-0xB4 is tail padding: CodeWarrior never reuses it, GCC would.
    unsigned char port_tailB1[3];
#endif
};

#endif
