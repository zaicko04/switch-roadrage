// UNIT-NOTE: the CGuiScreenChooseLocation TU: .text 0x80036F04-0x80037B38. unk_80037AD8.cpp
// (0x80037AD8) is its __sinit, and the first function of the provisional CGuiScreenCredits unit
// (0x80037B30, the weak inline GetMenu()) is emitted after it; unk_80037AD8.cpp #includes this
// file.
#include "game/CGuiScreenChooseLocation.h"
#include "game/CGameSettings.h"
#ifdef PORT
extern "C" char* getenv(const char* name);
#endif

// Header-level statics seen in many game TUs (each TU has its own copy).
// TODO(header): rmt::Vector, unknown 8-byte handle, 32-bit colour
#include "radmath/radmath.hpp"
struct UnkHandle {
    UnkHandle() : m_id(-1) {}
    int m_id;   // 0x0
    int m_unk4; // 0x4
};
struct UnkColour {
    UnkColour(unsigned int c) : m_c(c) {}
    unsigned int m_c;
};
// end TODO(header)
static rmt::Vector s_unkVector0(0.0f, 1.0f, 0.0f);
static UnkHandle s_unkHandle;
static rmt::Vector s_unkVector1(0.0f, 0.0f, 0.0f);
static rmt::Vector s_unkVector2(0.0f, 0.0f, 0.0f);
static UnkColour s_unkColour0(0xFFFFFFFF);
static UnkColour s_unkColour1(0xFFFFFFFF);
static UnkColour s_unkColour2(0xFFFFFFFF);
static UnkColour s_unkColour3(0xFF7F7F7F);

static const char s_locationNames[6][24] = {
    "Ever", "Moes", "Dam", "PowerPlant", "Downtown", "Mountains",
};
// The two-player game has four locations; menu index -> location.
static const int s_twoPlayerLocations[4] = { 0, 1, 3, 4 };

inline void SetLocation(int location) {
    int loc = location;
    lbl_80269DA4.m_unk18 = loc;
}

inline int GetSelection(CGuiMenu* menu) {
    return menu->m_selection;
}
inline int GetGameMode() {
    return lbl_80269DA4.m_unk4;
}
inline int GetSavedLocation() {
    return lbl_80269DA4.m_unk18;
}

// 0x80036F04
CGuiScreenChooseLocation::CGuiScreenChooseLocation(Scrooby::Screen* screen, CGuiEntity* parent, int id)
    : CGuiScreenMenu(screen, parent, id) {
    char buf[256];
    m_page = m_screen->GetPage("ChusLoc");
    m_layer = m_page->GetLayer("Location");
    m_layer2P = m_page->GetLayer("Location_2P");
    for (int i = 0; i < 6; i++) {
        for (int j = 0; j < 3; j++) {
            sprintf(buf, "%s%d", s_locationNames[i], j + 1);
            m_locations[i][j] = m_page->GetSprite(buf);
        }
    }
    m_locked = m_page->GetSprite("locked");
    m_title = m_page->GetSprite("mspt_Title");
}

// 0x80037060
CGuiScreenChooseLocation::~CGuiScreenChooseLocation() {
}

// 0x800370C4
void CGuiScreenChooseLocation::HandleMessage(int message, unsigned int param1, unsigned int param2) {
    if (m_state == 1 || m_state == 2) {
        if (message > 1 && message < 16) {
            if (message != 9 && message != 8 && param1 != lbl_80269DA4.fn_80017948(0)) {
                return;
            }
            if (!UpdateSequencers()) {
                return;
            }
        }
        switch (message) {
        case 0:
            m_timer += param1;
            if (m_animating) {
                if (m_timer > 1500) {
                    m_timer = 0;
                    m_frame++;
                    if (m_frame >= 3) {
                        m_frame = 0;
                    }
                    ShowLocation(GetLocation());
                }
            } else if (m_timer > 3000) {
                m_timer = 1500;
                m_animating = true;
            }
            break;
        case 2:
        case 4:
            ResetAnimation();
            break;
        case 8:
            fn_8006F3C8(8);
            if (lbl_80269DA4.fn_8001825C() == 1) {
                m_parent->HandleMessage(0x1E, 5, 0);
            } else {
                m_parent->HandleMessage(0x1E, 6, 0);
            }
            break;
        case 11:
            if (IsUnlocked(GetLocation())) {
                fn_8006F3C8(0);
                SetLocation(GetLocation());
                m_parent->HandleMessage(0x19, 0, 0);
            } else {
                fn_8006F3C8(6);
            }
            break;
        case 9:
            fn_8006F3C8(0);
            lbl_802A1298 = m_id;
            m_parent->HandleMessage(0x1E, 0xF, 0);
            break;
        }
    }
    CGuiScreenMenu::HandleMessage(message, param1, param2);
}

// 0x80037328
Scrooby::Drawable* CGuiScreenChooseLocation::GetTitle() {
    return m_title;
}

// 0x80037340
void CGuiScreenChooseLocation::OnSelectionChanged(int index) {
    ShowLocation(GetLocation());
}

static inline int GetInitialSelection(CGuiScreenChooseLocation* screen) {
    if (GetGameMode() == 4) {
        int selection;
        for (selection = 0; selection < 4; selection++) {
            if (s_twoPlayerLocations[selection] == GetSavedLocation()) {
                break;
            }
        }
        if (selection == 4 || !screen->IsUnlocked(selection)) {
            return 0;
        }
        return selection;
    } else {
        int selection = GetSavedLocation();
        if (!screen->IsUnlocked(selection)) {
            selection = 0;
        }
        return selection;
    }
}

// 0x80037378
// NONMATCHING: reloc names only (.data string labels).
void CGuiScreenChooseLocation::Reset() {
    m_menu = new CGuiMenu(this);
    if (GetGameMode() == 4) {
        m_layer->SetVisible(false);
        m_layer2P->SetVisible(true);
        m_menu->AddItem(m_page->GetText("txt_evergreen_2P"), true);
        m_menu->AddItem(m_page->GetText("txt_moes_2P"), true);
        m_menu->AddItem(m_page->GetText("txt_powerplant_2P"), true);
        m_menu->AddItem(m_page->GetText("txt_downtown_2P"), true);
    } else {
        m_layer->SetVisible(true);
        m_layer2P->SetVisible(false);
        m_menu->AddItem(m_page->GetText("txt_evergreen"), true);
        m_menu->AddItem(m_page->GetText("txt_moes"), true);
        m_menu->AddItem(m_page->GetText("txt_dam"), true);
        m_menu->AddItem(m_page->GetText("txt_powerplant"), true);
        m_menu->AddItem(m_page->GetText("txt_downtown"), true);
        m_menu->AddItem(m_page->GetText("txt_mountains"), true);
    }
    ResetAnimation();
    m_menu->ShowAll();
    m_screen->GetPage("ChusLoc");
    m_title->SetIndex(0);
    fn_80032CAC(7);
    m_menu->Reset();
    CGuiScreenMenu::Reset();
    GetTitle()->SetVisible(true);
    m_menu->SetSelection(GetInitialSelection(this));
    OnSelectionChanged(GetSelection(m_menu));
}

// 0x80037864
void CGuiScreenChooseLocation::Show() {
    CGuiScreenMenu::Show();
}

// 0x80037884
void CGuiScreenChooseLocation::Hide() {
    delete m_menu;
    m_menu = 0;
    CGuiScreenMenu::Hide();
}

// 0x800378DC
int CGuiScreenChooseLocation::GetLocation() {
    if (lbl_80269DA4.m_unk4 == 4) {
        return s_twoPlayerLocations[m_menu->m_selection];
    }
    return m_menu->m_selection;
}

// 0x8003791C
bool CGuiScreenChooseLocation::IsUnlocked(int location) {
#ifdef PORT
    // Development aid: PORT_UNLOCK_LOCATIONS=1 offers every starting location (testing each level).
    if (const char* e = getenv("PORT_UNLOCK_LOCATIONS")) {
        if (e[0] == '1') {
            return true;
        }
    }
#endif
    if (location < lbl_80269DA4.m_unk140 || lbl_80269DA4.fn_80017A8C(0x40000000)) {
        return true;
    }
    return false;
}

// 0x80037968
void CGuiScreenChooseLocation::ShowLocation(int location) {
    bool unlocked;
    if (IsUnlocked(location)) {
        unlocked = true;
    } else {
        unlocked = false;
    }
    for (int i = 0; i < 6; i++) {
        for (int j = 0; j < 3; j++) {
            if (i == location && j == GetFrame() && unlocked) {
                m_locations[i][j]->SetVisible(true);
            } else {
                m_locations[i][j]->SetVisible(false);
            }
        }
    }
    if (unlocked) {
        m_locked->SetVisible(false);
    } else {
        m_locked->SetVisible(true);
    }
}

// 0x80037AC4
void CGuiScreenChooseLocation::ResetAnimation() {
    m_timer = 0;
    m_frame = 0;
    m_animating = false;
}

// @rename 0x80037B30 GetMenu__24CGuiScreenChooseLocationFv
// CGuiScreenMenu / CGuiScreenBackground (vtable slots and ctors of known classes)
// @rename 0x8003E114 __ct__14CGuiScreenMenuFPQ27Scrooby6ScreenP10CGuiEntityi
// @rename 0x8003E160 __dt__14CGuiScreenMenuFv
// @rename 0x8003E1C4 HandleMessage__14CGuiScreenMenuFiUiUi
// @rename 0x8003E320 Reset__14CGuiScreenMenuFv
// @rename 0x8003E4B0 Show__14CGuiScreenMenuFv
// @rename 0x8003E4D0 Hide__14CGuiScreenMenuFv

// (merged from game/unk_80037AD8.cpp)
// @rename 0x80037AD8 __sinit_CGuiScreenChooseLocation_cpp
