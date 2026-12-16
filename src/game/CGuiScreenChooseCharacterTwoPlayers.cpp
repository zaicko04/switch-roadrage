// UNIT-NOTE: the CGuiScreenChooseCharacterTwoPlayers TU is .text 0x80036684-0x80036F04 (its
// __sinit is the provisional unit unk_80036EB4.cpp), .data 0x80208C38-0x80208D88.
#include "game/CGuiScreenChooseCharacterTwoPlayers.h"
#include "game/CGameSettings.h"

// TODO(header): CGuiWindow helpers and front-end globals shared by the screens
extern "C" void fn_8006F3C8(int sound);           // play a front-end sound
extern "C" int lbl_802A1298;                      // id of the screen that asked for "back"
struct GuiFlowView {
    unsigned char m_pad0[0x28];
    bool m_unk28; // 0x28
};
extern "C" GuiFlowView lbl_8026A1E4;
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
static UnkColour s_unkColour1(0xFF7F7F7F);

// TODO(header): CGameSettings driver setter (m_unk10/m_unk14 are the players' drivers); an
// inline call, it costs OnSelect's frame one slot.
static inline void SetDriver(int player, int character) {
    (&lbl_80269DA4.m_unk10)[player] = character;
}

// 0x80036684
CGuiScreenChooseCharacterTwoPlayers::CGuiScreenChooseCharacterTwoPlayers(Scrooby::Screen* screen,
                                                                         CGuiEntity* parent)
    : CGuiScreenChooseCharacter(screen, parent, 6) {
    m_firstChoice = 26;
}

// 0x800366CC
CGuiScreenChooseCharacterTwoPlayers::~CGuiScreenChooseCharacterTwoPlayers() {
}

// 0x80036730
void CGuiScreenChooseCharacterTwoPlayers::HandleMessage(int message, unsigned int param1, unsigned int param2) {
    if (m_state == 2) {
        if (message > 1 && message < 16 && !UpdateSequencers()) {
            return;
        }
        switch (message) {
        case 9:
            fn_8006F3C8(0);
            lbl_802A1298 = GetId();
            m_parent->HandleMessage(0x1E, 0xF, 0);
            break;
        case 8:
            if (!m_homerMenuOpen) {
                if (m_firstChoice == 26) {
                    fn_8006F3C8(8);
                    m_parent->HandleMessage(0x1E, 3, 0);
                } else {
                    // back to player 1's choice
                    SetUnk12C(true);
                    SetPlayer(0);
                    m_firstChoice = 26;
                    m_sign->SetIndex(0);
                    Exclude(m_firstChoice);
                    BuildGrid();
                    fn_80034F2C();
                    SelectCharacterOf(0);
                }
            }
            break;
        }
    }
    CGuiScreenChooseCharacter::HandleMessage(message, param1, param2);
}

// 0x800368D0
void CGuiScreenChooseCharacterTwoPlayers::OnSelect(int character) {
    bool selected = false;
    if (IsSelectable(character)) {
        fn_8006F3C8(0);
        selected = true;
    } else {
        fn_8006F3C8(6);
    }
    if (selected) {
        if (m_firstChoice == 26) {
            SetUnk12C(true);
            SetPlayer(1);
            if (lbl_80269DA4.fn_80017A8C(0x1) && lbl_80269DA4.fn_80017DA8(0x1) == 0) {
                m_firstChoice = 24;
            } else if (lbl_80269DA4.fn_80017A8C(0x4) && lbl_80269DA4.fn_80017DA8(0x4) == 0) {
                m_firstChoice = 21;
            } else if (lbl_80269DA4.fn_80017A8C(0x20) && lbl_80269DA4.fn_80017DA8(0x20) == 0) {
                m_firstChoice = 22;
            } else if (lbl_80269DA4.fn_80017A8C(0x40) && lbl_80269DA4.fn_80017DA8(0x40) == 0) {
                m_firstChoice = 23;
            } else if (lbl_80269DA4.fn_80017A8C(0x800) && lbl_80269DA4.fn_80017DA8(0x800) == 0) {
                m_firstChoice = 18;
            } else if (lbl_80269DA4.fn_80017A8C(0x1000) && lbl_80269DA4.fn_80017DA8(0x1000) == 0) {
                m_firstChoice = 19;
            } else if (lbl_80269DA4.fn_80017A8C(0x2000) && lbl_80269DA4.fn_80017DA8(0x2000) == 0) {
                m_firstChoice = 20;
            } else if (lbl_80269DA4.fn_80017A8C(0x4000) && lbl_80269DA4.fn_80017DA8(0x4000) == 0) {
                m_firstChoice = 17;
            } else {
                m_firstChoice = character;
            }
            m_sign->SetIndex(1);
            Exclude(m_firstChoice);
            BuildGrid();
            fn_80034F2C();
            SetDriver(0, m_firstChoice);
            SelectCharacterOf(1);
        } else {
            if (lbl_80269DA4.fn_80017A8C(0x1) && lbl_80269DA4.fn_80017DA8(0x1) == 1) {
                m_firstChoice = 24;
            } else if (lbl_80269DA4.fn_80017A8C(0x4) && lbl_80269DA4.fn_80017DA8(0x4) == 1) {
                m_firstChoice = 21;
            } else if (lbl_80269DA4.fn_80017A8C(0x20) && lbl_80269DA4.fn_80017DA8(0x20) == 1) {
                m_firstChoice = 22;
            } else if (lbl_80269DA4.fn_80017A8C(0x40) && lbl_80269DA4.fn_80017DA8(0x40) == 1) {
                m_firstChoice = 23;
            } else if (lbl_80269DA4.fn_80017A8C(0x800) && lbl_80269DA4.fn_80017DA8(0x800) == 1) {
                m_firstChoice = 18;
            } else if (lbl_80269DA4.fn_80017A8C(0x1000) && lbl_80269DA4.fn_80017DA8(0x1000) == 1) {
                m_firstChoice = 19;
            } else if (lbl_80269DA4.fn_80017A8C(0x2000) && lbl_80269DA4.fn_80017DA8(0x2000) == 1) {
                m_firstChoice = 20;
            } else if (lbl_80269DA4.fn_80017A8C(0x4000) && lbl_80269DA4.fn_80017DA8(0x4000) == 1) {
                m_firstChoice = 17;
            } else {
                m_firstChoice = character;
            }
            SetDriver(1, m_firstChoice);
            m_parent->HandleMessage(0x1E, 4, 0);
        }
    }
}

// 0x80036DDC
void CGuiScreenChooseCharacterTwoPlayers::Reset() {
    lbl_8026A1E4.m_unk28 = true;
    fn_80032CAC(7);
    m_firstChoice = 26;
    m_sign->SetIndex(0);
    SetUnk44(true);
    SetUnk45(false);
    CGuiScreenChooseCharacter::Reset();
}

// 0x80036E74
void CGuiScreenChooseCharacterTwoPlayers::Show() {
    CGuiScreenChooseCharacter::Show();
}

// 0x80036E94
void CGuiScreenChooseCharacterTwoPlayers::Hide() {
    CGuiScreenChooseCharacter::Hide();
}

// Base-class functions called from here
// @rename 0x800332D8 __ct__25CGuiScreenChooseCharacterFPQ27Scrooby6ScreenP10CGuiEntityi
// @rename 0x80033668 __dt__25CGuiScreenChooseCharacterFv
// @rename 0x800336F0 HandleMessage__25CGuiScreenChooseCharacterFiUiUi
// @rename 0x8003522C Reset__25CGuiScreenChooseCharacterFv
// @rename 0x80035340 SelectCharacterOf__25CGuiScreenChooseCharacterFi
// @rename 0x800353DC Show__25CGuiScreenChooseCharacterFv
// @rename 0x800353FC Hide__25CGuiScreenChooseCharacterFv
// @rename 0x80035520 SetPlayer__25CGuiScreenChooseCharacterFi
// @rename 0x80035534 SetUnk12C__25CGuiScreenChooseCharacterFb
// @rename 0x80032CAC fn_80032CAC__20CGuiScreenBackgroundFi

// (merged from game/unk_80036EB4.cpp)
// @rename 0x80036EB4 __sinit_CGuiScreenChooseCharacterTwoPlayers_cpp
