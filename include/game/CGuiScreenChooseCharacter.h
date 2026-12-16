#ifndef GAME_CGUISCREENCHOOSECHARACTER_H
#define GAME_CGUISCREENCHOOSECHARACTER_H

// CGuiScreen.h first: it carries the fullest Scrooby stand-ins (shared include guards).
#include "game/CGuiScreen.h"
#include "game/CGuiScreenBackground.h"
#include "game/EventListener.h"
#include "msl/list"
#include "msl/set"

class CGuiMenuStatic;

// TODO(header): Scrooby::Drawable with the slots the character grid needs that the shared
// stand-in leaves unnamed (+0x10, +0x20, +0x48). Same vtable as Scrooby::Drawable; reached
// by casting a Scrooby::Drawable* (or reference).
#ifndef SCROOBY_DRAWABLECC_TODO
#define SCROOBY_DRAWABLECC_TODO
#ifdef PORT
// Every slot named here is the real Drawable's at the same offset.
#include "port/scrooby_iface.h"
namespace Scrooby {
typedef Drawable DrawableCC;
}
#else
namespace Scrooby {
class DrawableCC {
public:
    virtual void vf08();
    virtual void vf0C();
    virtual void GetPosition(int& x, int& y);                        // +0x10
    virtual void GetBoundingBoxSize(int& width, int& height);        // +0x14
    virtual void GetBoundingBox(int& x1, int& y1, int& x2, int& y2); // +0x18
    virtual void vf1C();
    virtual bool IsVisible();                                        // +0x20 (meaning guessed)
    virtual void vf24();
    virtual void vf28();
    virtual void vf2C();
    virtual void vf30();
    virtual void vf34();
    virtual void Scale(float scale);                      // +0x38
    virtual void vf3C();
    virtual void SetAlpha(float alpha);                   // +0x40
    virtual void vf44();
    virtual void SetPosition(int x, int y);               // +0x48
    virtual void SetTransform(const rmt::Matrix& matrix); // +0x4C
    virtual void vf50();
    virtual void SetVisible(bool visible);                // +0x54
    virtual void Translate(int x, int y);                 // +0x58
};
}
#endif // PORT
#endif
// end TODO(header)

// The character selection grid shared by the one-player, two-player and attract-mode screens
// (vtable 0x80208A50, RTTI "CGuiScreenChooseCharacter"). Characters 0-16 are the regular
// drivers, 17-20 the holiday drivers and 26 means "none". The grid is 3 rows of 6 icons
// ("<Name>" sprites of the "ChButton" page; "L<Name>" is the locked variant).
// TU .text 0x800332D8-0x8003623C. size 0x1A38
class CGuiScreenChooseCharacter : public CGuiScreenBackground {
public:
    CGuiScreenChooseCharacter(Scrooby::Screen* screen, CGuiEntity* parent, int id); // 0x800332D8
    virtual ~CGuiScreenChooseCharacter();                                            // 0x80033668
    virtual void HandleMessage(int message, unsigned int param1, unsigned int param2); // 0x800336F0
    virtual void Reset(); // 0x8003522C
    virtual void Show();  // 0x800353DC
    virtual void Hide();  // 0x800353FC
    virtual Scrooby::Drawable* GetTitle() { return m_sign; } // +0x1C
    virtual bool IsSelectable(int character);     // +0x20 0x80033F2C
    virtual void OnSelect(int character) = 0;     // +0x24
    virtual void SetUnk44(bool value) { m_unk44 = value; } // +0x28
    virtual void SetUnk45(bool value) { m_unk45 = value; } // +0x2C
    virtual void BuildGrid();         // +0x30 0x80033FE8
    virtual void AnimateIconsIn();    // +0x34 0x80034CA8
    virtual void AnimateIconsOut();   // +0x38 0x80034E6C
    virtual void fn_80034F2C();       // +0x3C
    virtual void Exclude(int character); // +0x40 0x800350FC (greys out a character, 26 = none)

    bool IsCellVisible(int row, int col) {
        Scrooby::DrawableCC* icon;
        if (m_grid[row][col] != -1 && (icon = m_icons[row * 6 + col]) != 0 && icon->IsVisible()) {
            return true;
        }
        return false;
    }

    void LayoutAll(std::list<int>* lists);     // 0x80034200
    void LayoutSelectable(std::list<int>* lists); // 0x80034474
    void fn_8003484C();                        // picks the first usable cell if needed
    void InitIconPositions();                  // 0x8003498C
    void Pulse(int elapsed);                   // 0x80034AB8
    void SelectCharacterOf(int player);        // 0x80035340
    void SetPlayer(int player);                // 0x80035520
    void SetUnk12C(bool value);                // 0x80035534

    Scrooby::Sprite* m_sign;                   // 0x40 "2ChusCha" "mspt_signtext"
    bool m_unk44;                              // 0x44
    bool m_unk45;                              // 0x45
    int m_player;                              // 0x48
    Scrooby::Page* m_buttonPage;               // 0x4C "ChButton"
    Scrooby::Text* m_txtChoose;                // 0x50
    Scrooby::Text* m_txtSedan;                 // 0x54
    Scrooby::Text* m_txtCB4H;                  // 0x58
    Scrooby::Layer* m_homerMenu;               // 0x5C
    Scrooby::Layer* m_iconsLocked;             // 0x60
    Scrooby::Layer* m_iconsCharacters;         // 0x64
    Scrooby::Text* m_driverName;               // 0x68
    Scrooby::Text* m_vehicleName;              // 0x6C
    Scrooby::Text* m_acceptText;               // 0x70
    Scrooby::Text* m_backText;                 // 0x74
    Scrooby::Text* m_optionsText;              // 0x78
    Scrooby::DrawableCC* m_icons[18];          // 0x7C
    int m_count;                               // 0xC4
    std::set<int> m_excluded;                  // 0xC8
    int m_grid[3][6];                          // 0xD4
    int m_row;                                 // 0x11C
    int m_col;                                 // 0x120
    bool m_unk124;                             // 0x124
    bool m_homerMenuOpen;                      // 0x125
    CGuiMenuStatic* m_menu;                    // 0x128
    bool m_unk12C;                             // 0x12C
    bool m_unk12D;                             // 0x12D
    char m_names[25][0x100];                   // 0x12E
    unsigned int m_timer;                      // 0x1A30
    int m_lastSelection;                       // 0x1A34
};

// The attract-mode version: walks the grid by itself, playing each driver's clip
// (vtable 0x802089F8). size 0x1A48
class CGuiScreenChooseCharacterDemo : public CGuiScreenChooseCharacter, public EventListener {
public:
    CGuiScreenChooseCharacterDemo(Scrooby::Screen* screen, CGuiEntity* parent); // 0x8003553C
    virtual ~CGuiScreenChooseCharacterDemo();                                    // 0x80035A90
    virtual void HandleMessage(int message, unsigned int param1, unsigned int param2); // 0x800355A4
    virtual void Reset(); // 0x80035648
    virtual void Show();  // 0x80035784
    virtual void Hide();  // 0x800357DC
    virtual void OnSelect(int character); // 0x800355A0
    virtual void HandleEvent(int id, void* data, unsigned int userData); // 0x80035A74

    void Advance(); // 0x8003591C

    // 0x1A38 EventListener
    bool m_unk1A40;    // 0x1A40
    bool m_waiting;    // 0x1A41
    int m_waitTime;    // 0x1A44
};

extern "C" int lbl_802A0ED0;  // screen the demo returns to
extern "C" bool lbl_802A8E25; // set by the front end to leave the demo

#endif
