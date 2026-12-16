// The CGuiScreenMainMenu TU: .text 0x8003D6E0-0x8003E114, .data 0x802097E8-0x80209980.
// UNIT-NOTE: the provisional units CGuiScreenMainMenu.cpp (0x8003D6E0-0x8003E0AC),
// CGuiScreenMainMenu_2.cpp (0x8003E0AC-0x8003E10C, this TU's __sinit) and CGuiScreenMainMenu_3.cpp
// (0x8003E10C-0x8003E114, the weak inline GetMenu emitted with the vtable) are this one TU; the
// other two files #include this one.
#include "game/CGuiScreenMainMenu.h"
#include "game/CGameControllerSystem.h"

// TODO(header): sound wrapper (CSoundWrapper_2 unit); plays a front-end sound
extern "C" void fn_8006F3C8(int sound);
// end TODO(header)

// TODO(header): CGuiWindow member at 0x8004C3BC (after AddSequencer); false swallows the message
// end TODO(header)

// TODO(header): globals used here
extern "C" CGameControllerSystem lbl_8026A11C;
extern "C" int lbl_802A1298; // id of the screen to return to from the options screen
struct CGuiSystemView {
    unsigned char m_pad0[0x28];
    bool m_unk28; // 0x28
};
extern "C" CGuiSystemView lbl_8026A1E4;
// end TODO(header)

// Header-level statics seen in many game TUs (each TU has its own copy).
// TODO(header): rmt::Vector (radmath); unknown types whose constructors store -1 / a colour
#include "radmath/radmath.hpp"
struct UnkHandle {
    UnkHandle() : m_id(-1) {}
    int m_id; // 0x0
};
// end TODO(header)
static rmt::Vector s_unkVector0(0.0f, 1.0f, 0.0f);
static UnkHandle s_unkHandle;
static rmt::Vector s_unkVector1(0.0f, 0.0f, 0.0f);
static rmt::Vector s_unkVector2(0.0f, 0.0f, 0.0f);
static tColour s_unkColour0(0xFFFFFFFF);
static tColour s_unkColour1(0xFFFFFFFF);
static tColour s_unkColour2(0xFFFFFFFF);
static tColour s_unkColour3(0xFF7F7F7F);
static tColour s_colourEnabled(0xFFFFFFFF);
static tColour s_colourDisabled(0xFF7F7F7F);

// Small accessors. The original evidently read these through inline helpers: each inlined helper
// that returns a value through a temporary leaves its own stack slot, and the frame sizes of the
// functions below depend on which helper each call site uses.
static inline int GetSelection(CGuiMenu* menu) {
    return menu->m_selection;
}

static inline Scrooby::Text* GetText(Scrooby::Screen* screen, const char* name) {
    return screen->GetPage("MainMenu")->GetText(name);
}

static inline int GetControllerCount() {
    return lbl_8026A11C.fn_80006038();
}

static inline int CountControllers() {
    int count = lbl_8026A11C.fn_80006038();
    return count;
}

enum {
    kMainMenuId = 2,
};

// 0x8003D6E0
CGuiScreenMainMenu::CGuiScreenMainMenu(Scrooby::Screen* screen, CGuiEntity* parent)
    : CGuiScreenMenu(screen, parent, kMainMenuId) {
    m_settings = 0;
    m_menu = 0;
    m_help[0] = 0;
    m_help[1] = 0;
    m_help[2] = 0;
    m_settings = &lbl_80269DA4;
    m_menu = new CGuiMenu(this);
    Scrooby::Page* page = m_screen->GetPage("MainMenu");
    Scrooby::Drawable* item;
    item = page->GetText("txt_RoadRage");
    m_menu->AddItem(item, true);
    item = page->GetText("txt_SundayDrive");
    m_menu->AddItem(item, true);
    item = page->GetText("txt_Mission");
    m_menu->AddItem(item, true);
    item = page->GetText("txt_Head2Head");
    m_menu->AddItem(item, true);
    item = page->GetText("txt_Options");
    m_menu->AddItem(item, true);
    m_help[0] = page->GetText("mtxt_HelpText");
    m_help[1] = page->GetText("mtxt_HelpText2");
    m_help[2] = page->GetText("mtxt_HelpText3");
}

// 0x8003D95C
CGuiScreenMainMenu::~CGuiScreenMainMenu() {
    delete m_menu;
}

// 0x8003D9E0
// NONMATCHING: reloc names only.
void CGuiScreenMainMenu::HandleMessage(int message, unsigned int param1, unsigned int param2) {
    if (m_state == 1 || m_state == 2) {
        if (message > 1 && message < 16 && !UpdateSequencers()) {
            return;
        }
        switch (message) {
        case 11: {
            fn_8006F3C8(0);
            int selection = GetSelection(m_menu);
            switch (selection) {
            case kRoadRage:
                m_settings->m_unk120[0] = param1;
                m_settings->m_unk4 = 2;
                m_parent->HandleMessage(0x1E, 5, 0);
                break;
            case kSundayDrive:
                m_settings->m_unk120[0] = param1;
                m_settings->m_unk4 = 3;
                m_parent->HandleMessage(0x1E, 5, 0);
                break;
            case kHead2Head:
                m_settings->m_unk120[0] = param1;
                m_settings->m_unk4 = 4;
                m_parent->HandleMessage(0x1E, 3, 0);
                break;
            case kMission:
                m_settings->m_unk120[0] = param1;
                m_settings->m_unk4 = 5;
                m_parent->HandleMessage(0x1E, 8, 0);
                break;
            case kOptions:
                lbl_802A1298 = GetId();
                m_parent->HandleMessage(0x1E, 0xF, 0);
                break;
            }
            break;
        }
        case 9:
            fn_8006F3C8(0);
            lbl_802A1298 = GetId();
            m_parent->HandleMessage(0x1E, 0xF, 0);
            break;
        case 14: {
            Scrooby::Text* text = GetText(m_screen, "txt_Head2Head");
            if (CountControllers() > 1) {
                text->SetColour(s_colourEnabled);
            }
            break;
        }
        case 15: {
            Scrooby::Text* text = GetText(m_screen, "txt_Head2Head");
            if (CountControllers() < 2) {
                text->SetColour(s_colourDisabled);
                if (GetSelection(m_menu) == kHead2Head) {
                    m_menu->SetSelection(kRoadRage);
                }
            }
            break;
        }
        }
    }
    CGuiScreenMenu::HandleMessage(message, param1, param2);
}

// 0x8003DD08
Scrooby::Drawable* CGuiScreenMainMenu::GetTitle() {
    return m_screen->GetPage("MainMenu")->GetSprite("MainMenu");
}

// 0x8003DD70
void CGuiScreenMainMenu::OnSelectionChanged(int selection) {
    if (GetSelection(m_menu) == kHead2Head && GetControllerCount() < 2) {
        if (m_help[0]->GetIndex() > kHead2Head) {
            m_menu->SelectPrevious();
        } else {
            m_menu->SelectNext();
        }
    }
    m_help[0]->SetIndex(GetSelection(m_menu));
    m_help[1]->SetIndex(GetSelection(m_menu));
    m_help[2]->SetIndex(GetSelection(m_menu));
}

// 0x8003DE58
void CGuiScreenMainMenu::Reset() {
    lbl_8026A1E4.m_unk28 = true;
    fn_80032CAC(5);
    CGuiScreenMenu::Reset();
    switch (lbl_80269DA4.m_unk4) {
    case 0:
    case 1:
    case 2:
        m_menu->SetSelection(kRoadRage);
        break;
    case 3:
        m_menu->SetSelection(kSundayDrive);
        break;
    case 4:
        m_menu->SetSelection(kHead2Head);
        break;
    case 5:
        m_menu->SetSelection(kMission);
        break;
    }
    lbl_80269DA4.m_unk120[0] = -1;
    lbl_80269DA4.m_unk120[1] = -1;
    Scrooby::Text* text = m_screen->GetPage("MainMenu")->GetText("txt_Head2Head");
    if (CountControllers() < 2) {
        text->SetColour(s_colourDisabled);
        if (GetSelection(m_menu) == kHead2Head) {
            m_menu->SetSelection(kRoadRage);
        }
    } else {
        text->SetColour(s_colourEnabled);
    }
    m_help[0]->SetIndex(GetSelection(m_menu));
    m_help[1]->SetIndex(GetSelection(m_menu));
    m_help[2]->SetIndex(GetSelection(m_menu));
}

// 0x8003E06C
void CGuiScreenMainMenu::Show() {
    CGuiScreenMenu::Show();
}

// 0x8003E08C
void CGuiScreenMainMenu::Hide() {
    CGuiScreenMenu::Hide();
}

// @rename 0x8003E0AC __sinit_CGuiScreenMainMenu_cpp
// @rename 0x8003E10C GetMenu__18CGuiScreenMainMenuFv

// (merged from game/CGuiScreenMainMenu_2.cpp)
// @rename 0x8003E0AC __sinit_CGuiScreenMainMenu_cpp
// (merged from game/CGuiScreenMainMenu_3.cpp)
// @rename 0x8003E10C GetMenu__18CGuiScreenMainMenuFv
