// UNIT-NOTE: the CGuiScreenChooseCharacterSinglePlayer TU is .text 0x8003623C-0x80036684 (its
// __sinit is the provisional unit unk_80036634.cpp), .data 0x80208AE8-0x80208C38. The first part
// of this provisional unit, 0x80035B80-0x8003623C, is the tail of the CGuiScreenChooseCharacter
// TU (Demo thunks, weak MSL set/list instances, inline accessors): its code lives in
// src/game/CGuiScreenChooseCharacter.cpp, which carries the same @renames.
#include "game/CGuiScreenChooseCharacterSinglePlayer.h"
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

// 0x8003623C
CGuiScreenChooseCharacterSinglePlayer::CGuiScreenChooseCharacterSinglePlayer(Scrooby::Screen* screen,
                                                                             CGuiEntity* parent)
    : CGuiScreenChooseCharacter(screen, parent, 5) {
}

// 0x8003627C
CGuiScreenChooseCharacterSinglePlayer::~CGuiScreenChooseCharacterSinglePlayer() {
}

// 0x800362E0
void CGuiScreenChooseCharacterSinglePlayer::HandleMessage(int message, unsigned int param1, unsigned int param2) {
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
                fn_8006F3C8(8);
                m_parent->HandleMessage(0x1E, 2, 0);
            }
            break;
        }
    }
    CGuiScreenChooseCharacter::HandleMessage(message, param1, param2);
}

// 0x800363EC
void CGuiScreenChooseCharacterSinglePlayer::OnSelect(int character) {
    if (IsSelectable(character)) {
        fn_8006F3C8(0);
        if (lbl_80269DA4.fn_80017A8C(0x1)) {
            character = 24;
        } else if (lbl_80269DA4.fn_80017A8C(0x4)) {
            character = 21;
        } else if (lbl_80269DA4.fn_80017A8C(0x20)) {
            character = 22;
        } else if (lbl_80269DA4.fn_80017A8C(0x40)) {
            character = 23;
        } else if (lbl_80269DA4.fn_80017A8C(0x800)) {
            character = 18;
        } else if (lbl_80269DA4.fn_80017A8C(0x1000)) {
            character = 19;
        } else if (lbl_80269DA4.fn_80017A8C(0x2000)) {
            character = 20;
        } else if (lbl_80269DA4.fn_80017A8C(0x4000)) {
            character = 17;
        }
        lbl_80269DA4.m_unk10 = character;
        m_parent->HandleMessage(0x1E, 4, 0);
    } else {
        fn_8006F3C8(6);
    }
}

// 0x80036564
void CGuiScreenChooseCharacterSinglePlayer::Reset() {
    lbl_8026A1E4.m_unk28 = true;
    fn_80032CAC(7);
    m_sign->SetIndex(0);
    SetUnk44(true);
    SetUnk45(false);
    CGuiScreenChooseCharacter::Reset();
}

// 0x800365F4
void CGuiScreenChooseCharacterSinglePlayer::Show() {
    CGuiScreenChooseCharacter::Show();
}

// 0x80036614
void CGuiScreenChooseCharacterSinglePlayer::Hide() {
    CGuiScreenChooseCharacter::Hide();
}

// Tail of the CGuiScreenChooseCharacter TU (see the UNIT-NOTE).
// Base-class functions called from here
// @rename 0x800332D8 __ct__25CGuiScreenChooseCharacterFPQ27Scrooby6ScreenP10CGuiEntityi
// @rename 0x80033668 __dt__25CGuiScreenChooseCharacterFv
// @rename 0x800336F0 HandleMessage__25CGuiScreenChooseCharacterFiUiUi
// @rename 0x8003522C Reset__25CGuiScreenChooseCharacterFv
// @rename 0x800353DC Show__25CGuiScreenChooseCharacterFv
// @rename 0x800353FC Hide__25CGuiScreenChooseCharacterFv
// @rename 0x80032CAC fn_80032CAC__20CGuiScreenBackgroundFi

// (merged from game/unk_80036634.cpp)
// @rename 0x80036634 __sinit_CGuiScreenChooseCharacterSinglePlayer_cpp
