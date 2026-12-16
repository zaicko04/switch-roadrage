// The CGuiScreenUnlock TU: .text 0x800478B0-0x80047EC4, .sdata 0x802A1470-0x802A14A8, .sbss
// 0x802A8F18-0x802A8F20.
// UNIT-NOTE: game/CGuiScreenUnlock_2.cpp (0x80047E78, the __sinit) and game/CGuiScreenUnlock_3.cpp
// (0x80047EB4-0x80047EC4, the EventListener-in-CGuiScreenUnlock thunks, emitted after the
// __sinit) belong to this TU; both #include this file.
#include "game/CGuiScreenUnlock.h"
#include "game/CGameSettings.h"

// TODO(header): front-end globals used here
extern "C" void fn_8006F3C8(int sound); // play a front-end sound
extern "C" int lbl_802A13E0;            // the front end's next mode/screen selector
struct GuiFlowViewUnlock {
    unsigned char m_pad0[0x28];
    bool m_unk28; // 0x28
};
extern "C" GuiFlowViewUnlock lbl_8026A1E4;
extern "C" EventManager lbl_80269D84;
// end TODO(header)

// TODO(header): CNisPlayer (movie player, global instance lbl_8026A2CC)
struct CNisPlayer;
extern "C" CNisPlayer lbl_8026A2CC;
extern "C" void fn_8004D060(CNisPlayer* self); // stop
extern "C" void fn_8004CE64(CNisPlayer* self, int unk);
extern "C" void fn_8004CE6C(CNisPlayer* self, int clip, bool loop); // play a driver clip
// end TODO(header)

// Header-level statics seen in many game TUs (each TU has its own copy).
// TODO(header): rmt::Vector, unknown 8-byte handle
#include "radmath/radmath.hpp"
struct UnkHandle {
    UnkHandle() : m_id(-1) {}
    int m_id;   // 0x0
    int m_unk4; // 0x4
};
// end TODO(header)
static rmt::Vector s_unkVector0(0.0f, 1.0f, 0.0f);
static UnkHandle s_unkHandle;
static rmt::Vector s_unkVector1(0.0f, 0.0f, 0.0f);
static rmt::Vector s_unkVector2(0.0f, 0.0f, 0.0f);

bool lbl_802A8F1C;

// 0x800478B0
CGuiScreenUnlock::CGuiScreenUnlock(Scrooby::Screen* screen, CGuiEntity* parent)
    : CGuiScreenChooseCharacter(screen, parent, 0xD) {
}

// 0x80047908
CGuiScreenUnlock::~CGuiScreenUnlock() {
}

// 0x80047980
void CGuiScreenUnlock::HandleMessage(int message, unsigned int param1, unsigned int param2) {
    if (m_state == 2 && m_playing) {
        switch (message) {
        case 0:
            if (m_clipDone) {
                m_playing = false;
                m_clipDone = false;
                lbl_802A13E0 = 2;
                m_parent->HandleMessage(0x1E, 0x10, 0);
            }
            break;
        default:
            return;
        }
    }
    CGuiScreenChooseCharacter::HandleMessage(message, param1, param2);
}

// 0x80047A4C
void CGuiScreenUnlock::OnSelect(int character) {
    if (!lbl_802A8F1C && !m_autoSelect) {
        fn_8006F3C8(0);
    }
    if (!lbl_802A8F1C) {
        lbl_80269DA4.SetUnlocked(character, true);
    }
    fn_80032CAC(0);
    if (lbl_802A8F1C) {
        character = 0x15;
        m_driverName->SetVisible(false);
        m_vehicleName->SetVisible(false);
    }
    m_playing = true;
    m_clipDone = false;
    fn_8004CE64(&lbl_8026A2CC, 0);
    fn_8004CE6C(&lbl_8026A2CC, character, true);
}

// 0x80047B58
void CGuiScreenUnlock::HandleEvent(int id, void* data, unsigned int userData) {
    switch (id) {
    case 0x40:
        fn_8004D060(&lbl_8026A2CC);
        m_clipDone = true;
        break;
    }
}

// 0x80047BA0
void CGuiScreenUnlock::Reset() {
    lbl_80269D84.AddListener(this, 0x40, 0);
    m_playing = false;
    m_clipDone = false;
    lbl_8026A1E4.m_unk28 = true;
    if (lbl_802A8F1C) {
        m_sign->SetIndex(4);
    } else {
        m_sign->SetIndex(2);
    }
    SetUnk44(false);
    SetUnk45(false);
    if (lbl_802A8F1C) {
        SetUnk45(true);
    }
    CGuiScreenChooseCharacter::Reset();

    int character;
    if (!lbl_802A8F1C) {
        int count = 0;
        for (int i = 0; i < 18; i++) {
            if (m_icons[i] != 0) {
                character = m_grid[i / 6][i % 6];
                count++;
            }
        }
        if (count == 1) {
            m_autoSelect = true;
        } else {
            m_autoSelect = false;
        }
    }
    if (lbl_802A8F1C || m_autoSelect) {
        fn_80032CAC(0);
    } else {
        fn_80032CAC(1);
    }
    if (m_autoSelect) {
        OnSelect(character);
    }
}

// 0x80047E08
void CGuiScreenUnlock::Show() {
    CGuiScreenChooseCharacter::Show();
}

// 0x80047E28
void CGuiScreenUnlock::Hide() {
    CGuiScreenChooseCharacter::Hide();
    lbl_80269D84.RemoveAll(this);
    lbl_802A8F1C = false;
}

// (merged from game/CGuiScreenUnlock_2.cpp)
// @rename 0x80047E78 __sinit_CGuiScreenUnlock_cpp
// (merged from game/CGuiScreenUnlock_3.cpp)
// @rename 0x80047EB4 @6712@HandleEvent__16CGuiScreenUnlockFiPvUi
// @rename 0x80047EBC @6712@__dt__16CGuiScreenUnlockFv
