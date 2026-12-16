// UNIT-NOTE: the CGuiScreenMissions TU: .text 0x8003E7C4-0x8003EED8 (.data 0x80209A58-0x80209BB0).
// unk_8003EE80.cpp (0x8003EE80) is its __sinit and #includes this file.
#include "game/CGuiScreenMissions.h"
#include "game/CGameSettings.h"

// TODO(header): CGuiWindow helpers and globals shared by the screens
#ifndef GAME_CGUISCREEN_EXTERNS_TODO_GUISCR
#define GAME_CGUISCREEN_EXTERNS_TODO_GUISCR
extern "C" void fn_8006F3C8(int sound);           // play a front-end sound
extern "C" void fn_8006F474(int sound);           // stop a front-end sound
extern "C" int lbl_802A1298;                      // id of the screen that asked for "back"
extern "C" int sprintf(char* buf, const char* fmt, ...);
#endif
struct CGuiSystemView {
    unsigned char m_pad0[0x28];
    bool m_unk28; // 0x28
};
extern "C" CGuiSystemView lbl_8026A1E4;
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
static UnkColour s_unkColour2(0xFFFFFFFF);
static UnkColour s_unkColour3(0xFF7F7F7F);

inline void SetGameMode(int mode) {
    int value = mode;
    lbl_80269DA4.m_unk4 = value;
}

inline void SetLocation(int location) {
    lbl_80269DA4.m_unk18 = location;
}

// 0x8003E7C4
CGuiScreenMissions::CGuiScreenMissions(Scrooby::Screen* screen, CGuiEntity* parent)
    : CGuiScreenBackground(screen, parent, 8) {
    char buf[256];
    Scrooby::Page* page = m_screen->GetPage("Mission");
    m_missionNum = page->GetText("mtxt_MissionNum");
    for (int i = 0; i < 8; i++) {
        sprintf(buf, "mtxt_HelpText%d", i + 1);
        m_helpTexts[i] = page->GetText(buf);
    }
    m_missionImage = page->GetSprite("mspt_Missions");
    m_left = page->GetSprite("Left");
    m_right = page->GetSprite("Right");
    m_locked = page->GetSprite("locked");
}

// 0x8003E908
CGuiScreenMissions::~CGuiScreenMissions() {
}

// 0x8003E96C
void CGuiScreenMissions::HandleMessage(int message, unsigned int param1, unsigned int param2) {
    if (m_state == 1 || m_state == 2) {
        if (message > 1 && message < 16) {
            if (message != 9 && param1 != lbl_80269DA4.fn_80017948(0)) {
                return;
            }
            if (!UpdateSequencers()) {
                return;
            }
        }
        switch (message) {
        case 0:
            if (m_dirty) {
                bool unlocked = IsUnlocked(m_mission);
                m_locked->SetVisible(!unlocked);
                m_missionNum->SetIndex(m_mission);
                for (int i = 0; i < 8; i++) {
                    m_helpTexts[i]->SetIndex(m_mission);
                    m_helpTexts[i]->SetVisible(unlocked);
                }
                m_missionImage->SetIndex(m_mission);
                m_left->SetVisible(m_mission > 0);
                m_right->SetVisible(m_mission < 9);
                m_dirty = false;
            }
            break;
        case 8:
            fn_8006F3C8(8);
            m_parent->HandleMessage(0x1E, 2, 0);
            break;
        case 11:
            if (IsUnlocked(m_mission)) {
                fn_8006F3C8(0);
                SetGameMode(5);
                lbl_80269DA4.fn_800183D8(m_mission);
                switch (m_mission) {
                case 0:
                case 3:
                    SetLocation(1);
                    break;
                case 1:
                case 4:
                    SetLocation(3);
                    break;
                case 2:
                case 5:
                    SetLocation(2);
                    break;
                case 6:
                case 8:
                    SetLocation(4);
                    break;
                case 7:
                case 9:
                    SetLocation(5);
                    break;
                }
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
        case 5:
            if (m_mission > 0) {
                fn_8006F3C8(1);
                m_mission--;
                m_dirty = true;
            }
            break;
        case 3:
            if (m_mission < 9) {
                fn_8006F3C8(1);
                m_mission++;
                m_dirty = true;
            }
            break;
        }
    }
    CGuiScreenBackground::HandleMessage(message, param1, param2);
}

// 0x8003ED04
Scrooby::Drawable* CGuiScreenMissions::GetTitle() {
    return m_screen->GetPage("Mission")->GetSprite("TxtMsn");
}

// 0x8003ED5C
bool CGuiScreenMissions::IsUnlocked(int mission) {
    bool unlocked = true;
    if (mission > lbl_80269DA4.fn_800183E0() && !lbl_80269DA4.fn_80017A8C(0x40000000)) {
        unlocked = false;
    }
    return unlocked;
}

// 0x8003EDCC
void CGuiScreenMissions::Reset() {
    lbl_8026A1E4.m_unk28 = true;
    fn_80032CAC(7);
    m_mission = lbl_80269DA4.fn_800183D0();
    if (m_mission >= 10) {
        m_mission = 0;
    }
    m_dirty = true;
    CGuiScreenBackground::Reset();
}

// 0x8003EE40
void CGuiScreenMissions::Show() {
    CGuiScreenBackground::Show();
}

// 0x8003EE60
void CGuiScreenMissions::Hide() {
    CGuiScreenBackground::Hide();
}

// (merged from game/unk_8003EE80.cpp)
// @rename 0x8003EE80 __sinit_CGuiScreenMissions_cpp
