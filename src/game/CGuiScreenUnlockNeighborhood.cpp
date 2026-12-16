// The CGuiScreenUnlockNeighborhood TU: .text 0x80047EC4-0x80048218, .sdata 0x802A14A8-0x802A14F0,
// .sbss 0x802A8F20-0x802A8F30.
// UNIT-NOTE: game/unk_800481D4.cpp (0x800481D4-0x80048218) is this TU's __sinit (the header-level
// statics below); it #includes this file.
#include "game/CGuiScreenUnlockNeighborhood.h"
#include "game/CGameSettings.h"

// TODO(header): front-end globals used here
extern "C" int lbl_802A13E0; // the front end's next mode/screen selector
struct GuiFlowViewUnlockNbh {
    unsigned char m_pad0[0x28];
    bool m_unk28; // 0x28
};
extern "C" GuiFlowViewUnlockNbh lbl_8026A1E4;
// TODO(header): CGuiMenu: an inline selection accessor (probably CGuiMenu::GetSelection(); it is
// needed for the frame size)
inline int GetSelectionOf(CGuiMenu* menu) { return menu->m_selection; }
// end TODO(header)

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

// 0x80047EC4
CGuiScreenUnlockNeighborhood::CGuiScreenUnlockNeighborhood(Scrooby::Screen* screen,
                                                           CGuiEntity* parent, int id)
    : CGuiScreenChooseLocation(screen, parent, id) {
    Scrooby::Page* page = m_screen->GetPage("ChusLoc"); // unused
}

// 0x80047F20
CGuiScreenUnlockNeighborhood::~CGuiScreenUnlockNeighborhood() {
}

// 0x80047F84
void CGuiScreenUnlockNeighborhood::HandleMessage(int message, unsigned int param1,
                                                 unsigned int param2) {
    switch (message) {
    case 0:
        m_timer += param1;
        if (m_timer > 1500) {
            m_cycles++;
            if (m_cycles <= 3) {
                m_frame++;
                if (m_frame >= 3) {
                    m_frame = 0;
                }
                ShowLocation(GetSelectionOf(m_menu));
                m_timer = 0;
            }
        }
        if (m_cycles > 3) {
            lbl_802A13E0 = 2;
            m_parent->HandleMessage(0x1E, 0x10, 0);
        }
        CGuiScreenMenu::HandleMessage(message, param1, param2);
        break;
    case 2:
    case 3:
    case 4:
    case 5:
    case 8:
    case 9:
    case 10:
    case 11:
        break;
    default:
        CGuiScreenChooseLocation::HandleMessage(message, param1, param2);
        break;
    }
}

// 0x800480CC
void CGuiScreenUnlockNeighborhood::Reset() {
    lbl_8026A1E4.m_unk28 = true;
    fn_80032CAC(1);
    CGuiScreenChooseLocation::Reset();
    int location = lbl_80269DA4.m_unk140 - 1;
    ShowLocation(location);
    m_menu->SetSelection(location);
    fn_80032CAC(0);
    m_title->SetIndex(1);
    m_menu->ShowSelection();
    m_cycles = 0;
    m_timer = 0;
}

// 0x80048194
void CGuiScreenUnlockNeighborhood::Show() {
    CGuiScreenChooseLocation::Show();
}

// 0x800481B4
void CGuiScreenUnlockNeighborhood::Hide() {
    CGuiScreenChooseLocation::Hide();
}

// (merged from game/unk_800481D4.cpp)
// @rename 0x800481D4 __sinit_CGuiScreenUnlockNeighborhood_cpp
