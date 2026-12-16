#ifndef GAME_CGUISCREENMAINMENU_H
#define GAME_CGUISCREENMAINMENU_H

#include "game/CGuiScreenMenu.h"
#include "game/CGameSettings.h"

// The front-end main menu (page "MainMenu"): Road Rage / Sunday Drive / Mission / Head-to-Head /
// Options. Head-to-Head is greyed out and skipped while fewer than two controllers are connected.
// vtable 0x80209958. size 0x5C
class CGuiScreenMainMenu : public CGuiScreenMenu {
public:
    enum Item {
        kRoadRage,
        kSundayDrive,
        kMission,
        kHead2Head,
        kOptions,
    };

    CGuiScreenMainMenu(Scrooby::Screen* screen, CGuiEntity* parent);
    virtual ~CGuiScreenMainMenu();
    virtual void HandleMessage(int message, unsigned int param1, unsigned int param2);
    virtual void Reset();
    virtual void Show();
    virtual void Hide();
    virtual Scrooby::Drawable* GetTitle();
    virtual CGuiMenu* GetMenu() { return m_menu; }
    virtual void OnSelectionChanged(int selection);

    CGameSettings* m_settings; // 0x48
    CGuiMenu* m_menu;          // 0x4C
    Scrooby::Text* m_help[3];  // 0x50 (one string per item in each)
};

#endif
