// The CGuiSpinningDigits TU: .text 0x80048E68-0x800496CC.
// UNIT-NOTE: game/unk_80049690.cpp (0x80049690-0x800496CC) is this TU's __sinit (the header-level
// statics below); it #includes this file. CGuiSpinningDigits::SetDuration is an inline virtual;
// its weak copy was kept from the CGuiScreenProgress TU (0x80044C38).
#include "game/CGuiWindow.h"
#include "game/CGuiSequencerAction.h"
#include "game/CGuiSpinningDigits.h"

extern "C" int sprintf(char* buf, const char* fmt, ...);
extern "C" char* strcpy(char* dst, const char* src);
extern "C" int fn_800FF94C();                           // rand
extern "C" double fn_80102C0C(double x, double y);      // pow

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

// The number base, read from four separate initialised variables (0x802A1528-0x802A1534); the
// original probably had a local static or macro per use.
static int s_base0 = 10;
static int s_base1 = 10;
static int s_base2 = 10;
static int s_base3 = 10;

// 0x80048E68
CGuiSpinningDigits::CGuiSpinningDigits(CGuiWindow* owner, Scrooby::Page* page, const char* format) {
    m_owner = owner;
    m_page = page;
    strcpy(m_format, format);
    m_duration = 1000;
    for (int i = 0; i < kNumDigits; i++) {
        m_digits[i] = kBlank;
        char name[24];
        sprintf(name, m_format, i);
        Scrooby::Sprite* sprite = m_page->GetSprite(name);
        if (sprite != 0) {
            sprite->SetVisible(false);
        }
    }
}

// 0x80048F3C
CGuiSpinningDigits::~CGuiSpinningDigits() {}

// 0x80048F88
void CGuiSpinningDigits::Reset() {
    SetValue(0, true);
}

// 0x80048FBC
void CGuiSpinningDigits::SetValue(int value) {
    SetValue(value, true);
}

// 0x80048FEC
// NONMATCHING: register allocation in the sprite loop and the 1.2f/int-to-float constants (the
// original reloads them for the last loop); the frame layout needs the unused padding below
void CGuiSpinningDigits::SetValue(int value, bool immediate) {
    int digits[kNumDigits];
    bool changed[16];
    char name[24];
    int i;
    int unused[4]; // never referenced; keeps the original frame layout

    for (i = 0; i < kNumDigits; i++) {
        if ((i + 1) % 4 == 0) {
            if (value >= fn_80102C0C(s_base0, (i / 4 + 1) * 3)) {
                digits[i] = kSeparator;
            } else {
                digits[i] = kBlank;
            }
        } else {
            int index = GetDigitIndex(i);
            if (value >= fn_80102C0C(s_base1, index)) {
                digits[i] = (int)(value / fn_80102C0C(s_base2, index)) % 10;
            } else if (i != 0 && value >= fn_80102C0C(s_base3, index - 1)) {
                if (digits[i - 1] == kSeparator || digits[i - 1] == kBlank) {
                    digits[i - 1] = kMinus;
                    digits[i] = kBlank;
                } else {
                    digits[i] = kMinus;
                }
            } else {
                digits[i] = kBlank;
            }
        }
    }

    int last = -1;
    for (i = 0; i < kNumDigits; i++) {
        if (immediate || (digits[i] == kSeparator && m_digits[i] == kSeparator)) {
            changed[i] = false;
        } else if (digits[i] != kBlank || m_digits[i] != kBlank) {
            changed[i] = true;
            last = i;
        } else {
            changed[i] = false;
        }
    }

    for (i = 0; i < kNumDigits; i++) {
        m_digits[i] = digits[i];
    }

    for (i = 0; i < kNumDigits; i++) {
        sprintf(name, m_format, i);
        Scrooby::Sprite* sprite = m_page->GetSprite(name);
        if (sprite != 0) {
            if (changed[i]) {
                sprite->SetVisible(true);
                CGuiSequencer* sequencer = new CGuiSequencer(m_owner);
                int steps = (int)(1.2f * (float)(last + 1 - i)) * 3;
                int duration = m_duration / steps;
                CGuiSequencerAction* action;
                for (int j = 0; j < steps; j++) {
                    action = new CGuiSequencerAction(sprite, duration, sequencer);
                    action->SetSpriteIndex(fn_800FF94C() % 10 + kSpinFirst);
                    sequencer->AddStep(action);
                }
                action = new CGuiSequencerAction(sprite, 0, sequencer);
                if (m_digits[i] == kBlank) {
                    action->SetVisible(false);
                } else {
                    action->SetVisible(true);
                    action->SetSpriteIndex(m_digits[i]);
                }
                sequencer->AddStep(action);
                m_owner->AddSequencer(sequencer);
            } else if (m_digits[i] == kBlank) {
                sprite->SetVisible(false);
            } else {
                sprite->SetVisible(true);
                sprite->SetIndex(m_digits[i]);
            }
        }
    }
}

// 0x800495FC
bool CGuiSpinningDigits::IsSpinning() {
    bool spinning = false;
    if (m_owner != 0) {
        bool busy = !m_owner->UpdateSequencers();
        if (busy) {
            spinning = true;
        }
    }
    return spinning;
}

// 0x8004964C
int GetDigitIndex(int position) {
    if ((position + 1) % 4 == 0) {
        return -1;
    }
    return position % 4 + (position / 4) * 3;
}

// (merged from game/unk_80049690.cpp)
// @rename 0x80049690 __sinit_CGuiSpinningDigits_2_cpp
