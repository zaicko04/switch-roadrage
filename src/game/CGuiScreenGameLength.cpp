// UNIT-NOTE: the CGuiScreenGameLength TU: .text 0x800398B4-0x8003A020 (the first six functions
// of this provisional unit, 0x800396E0-0x800398B4, are weak std::list members of the
// CGuiScreenCredits TU). CGuiScreenGameLength_2.cpp (0x80039FC0) is its __sinit and
// CGuiScreenGameLength_3.cpp (0x8003A018) the weak inline GetMenu() emitted after it; both
// #include this file.
#include "game/CGuiScreenGameLength.h"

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

static const int kGameLengthId = 3;

inline void SetGameLength(CGameSettings* settings, int length) {
    int value = length;
    settings->m_unk8 = value;
}

inline int GetSelection(CGuiMenu* menu) {
    return menu->m_selection;
}

// 0x800398B4
CGuiScreenGameLength::CGuiScreenGameLength(Scrooby::Screen* screen, CGuiEntity* parent)
    : CGuiScreenMenu(screen, parent, kGameLengthId) {
    char buf[24];
    m_digits = 0;
    m_spinning = false;
    m_settings = &lbl_80269DA4;
    m_menu = new CGuiMenu(this);
    Scrooby::Page* page = m_screen->GetPage("GmLength");
    for (int i = 1; i <= 3; i++) {
        sprintf(buf, "txt_Length%d", i);
        Scrooby::Drawable* item = page->GetText(buf);
        m_menu->AddItem(item, true);
    }
    m_helpText = page->GetText("mtxt_HelpText");
}

// 0x800399FC
CGuiScreenGameLength::~CGuiScreenGameLength() {
    delete m_menu;
    delete m_digits;
}

// 0x80039AA0
void CGuiScreenGameLength::HandleMessage(int message, unsigned int param1, unsigned int param2) {
    if (m_state == 1 || m_state == 2) {
        if (message > 1 && message < 16 && message != 9 && message != 8 &&
            param1 != lbl_80269DA4.fn_80017948(0)) {
            return;
        }
        switch (message) {
        case 0:
            if (m_spinning && !m_digits->IsSpinning()) {
                m_spinning = false;
                fn_8006F474(0xE);
                fn_8006F3C8(0xD);
            }
            break;
        case 8:
            fn_8006F3C8(8);
            m_parent->HandleMessage(0x1E, 2, 0);
            break;
        case 11:
            fn_8006F3C8(0);
            switch (m_menu->m_selection) {
            case 0:
                SetGameLength(m_settings, 5000);
                break;
            case 1:
                SetGameLength(m_settings, 10000);
                break;
            case 2:
                SetGameLength(m_settings, 15000);
                break;
            }
            m_parent->HandleMessage(0x1E, 6, 0);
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

// 0x80039CA0
Scrooby::Drawable* CGuiScreenGameLength::GetTitle() {
    return m_screen->GetPage("GmLength")->GetSprite("GmTxt");
}

// 0x80039CFC
void CGuiScreenGameLength::OnSelectionChanged(int index) {
    if (m_state == 2) {
        ClearSequencers();
        int length;
        switch (index) {
        case 0:
            length = 5000;
            break;
        case 1:
            length = 10000;
            break;
        case 2:
            length = 15000;
            break;
        default:
            length = 5000;
            break;
        }
        fn_8006F3C8(0xE);
        m_spinning = true;
        m_digits->Start(length, 0);
        m_helpText->SetIndex(index);
    }
}

// 0x80039DD0
void CGuiScreenGameLength::Reset() {
    fn_80032CAC(7);
    m_menu->Reset();
    Scrooby::Page* page = m_screen->GetPage("GmLength");
    m_digits = new CGuiSpinningDigits(this, page, "mspt_Digit%d");
    CGuiScreenMenu::Reset();
    switch (lbl_80269DA4.m_unk8) {
    case 5000:
        m_menu->SetSelection(0);
        break;
    case 10000:
        m_menu->SetSelection(1);
        break;
    case 15000:
        m_menu->SetSelection(2);
        break;
    default:
        m_menu->SetSelection(0);
        break;
    }
}

// 0x80039F14
void CGuiScreenGameLength::Show() {
    OnSelectionChanged(GetSelection(m_menu));
    CGuiScreenMenu::Show();
}

// 0x80039F5C
void CGuiScreenGameLength::Hide() {
    delete m_digits;
    m_digits = 0;
    m_spinning = false;
    fn_8006F474(0xE);
    CGuiScreenMenu::Hide();
}

// @rename 0x8003A018 GetMenu__20CGuiScreenGameLengthFv
// CGuiSpinningDigits: constructor of an RTTI-named class
// @rename 0x80048E68 __ct__18CGuiSpinningDigitsFP10CGuiWindowPQ27Scrooby4PagePCc

// (merged from game/CGuiScreenGameLength_2.cpp)
// @rename 0x80039FC0 __sinit_CGuiScreenGameLength_cpp
// (merged from game/CGuiScreenGameLength_3.cpp)
// @rename 0x8003A018 GetMenu__20CGuiScreenGameLengthFv
