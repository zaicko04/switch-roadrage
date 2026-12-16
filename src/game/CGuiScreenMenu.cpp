// The CGuiScreenMenu TU: .text 0x8003E114-0x8003E7C4, vtable 0x80209A2C.
#include "game/CGuiScreenMenu.h"
#include "msl/math.h" // MSL float math (fn_801034A4 sinf & co.)

// TODO(header): MSL sinf? (0x801034A4)
// end TODO(header)

// TODO(header): sound wrapper (CSoundWrapper_2 unit); plays a front-end sound
extern "C" void fn_8006F3C8(int sound);
// end TODO(header)

// Header-level statics seen in many game TUs (each TU has its own copy).
// TODO(header): rmt::Vector (radmath); unknown types whose constructors store -1
#include "radmath/radmath.hpp"
struct UnkHandle {
    UnkHandle() : m_id(-1) {}
    int m_id; // 0x0
};
struct UnkColour {
    UnkColour(unsigned int c) : m_colour(c) {}
    unsigned int m_colour; // 0x0
};
// end TODO(header)
static rmt::Vector s_unkVector0(0.0f, 1.0f, 0.0f);
static UnkHandle s_unkHandle;
static rmt::Vector s_unkVector1(0.0f, 0.0f, 0.0f);
static rmt::Vector s_unkVector2(0.0f, 0.0f, 0.0f);
static UnkColour s_unkColour0(0xFFFFFFFF);
static UnkColour s_unkColour1(0xFFFFFFFF);

// An accessor the original evidently used: reading m_selection directly schedules the load
// before the vtable load of the OnSelectionChanged call.
static inline int GetSelection(CGuiMenu* menu) {
    return menu->m_selection;
}

// 0x8003E114
CGuiScreenMenu::CGuiScreenMenu(Scrooby::Screen* screen, CGuiEntity* parent, int id)
    : CGuiScreenBackground(screen, parent, id) {
    m_timer = 0;
    m_lastSelection = -1;
}

// 0x8003E160
CGuiScreenMenu::~CGuiScreenMenu() {
}

// 0x8003E1C4
void CGuiScreenMenu::HandleMessage(int message, unsigned int param1, unsigned int param2) {
    if (m_state == 1 || m_state == 2) {
        CGuiMenu* menu = GetMenu();
        switch (message) {
        case 4:
            if (menu != 0) {
                fn_8006F3C8(1);
                menu->SelectNext();
                OnSelectionChanged(GetSelection(menu));
            }
            break;
        case 2:
            if (menu != 0) {
                fn_8006F3C8(1);
                menu->SelectPrevious();
                OnSelectionChanged(GetSelection(menu));
            }
            break;
        case 0:
            Update(param1);
            break;
        }
    }
    CGuiScreenBackground::HandleMessage(message, param1, param2);
}

// 0x8003E2E8
void CGuiScreenMenu::Update(unsigned int elapsed) {
    m_timer += elapsed;
    if (m_state == 2) {
        UpdateSelection(elapsed);
    }
}

// 0x8003E320
void CGuiScreenMenu::Reset() {
    CGuiMenu* menu = GetMenu();
    CGuiSequencer* sequencer;
    CGuiSequencerStep* step;
    if (menu != 0) {
        menu->Reset();
        for (int i = 0; i < menu->m_items.Count(); i++) {
            Scrooby::Drawable* item = menu->GetItem(i);
            if (item != 0) {
                sequencer = new CGuiSequencer(this);
                step = new CGuiSequencerStep(item, i * 50, sequencer);
                step->Scale(0.0f, 0.0f, 0.0f, 0.0f);
                sequencer->AddStep(step);
                step = new CGuiSequencerStep(item, 66, sequencer);
                step->Scale(0.0f, 1.25f, 0.0f, 1.25f);
                sequencer->AddStep(step);
                step = new CGuiSequencerStep(item, 33, sequencer);
                step->Scale(1.25f, 1.0f, 1.25f, 1.0f);
                sequencer->AddStep(step);
                AddSequencer(sequencer);
            }
        }
    }
    CGuiScreenBackground::Reset();
}

// 0x8003E4B0
void CGuiScreenMenu::Show() {
    CGuiScreenBackground::Show();
}

// 0x8003E4D0
void CGuiScreenMenu::Hide() {
    CGuiMenu* menu = GetMenu();
    CGuiSequencer* sequencer;
    CGuiSequencerStep* step;
    if (menu != 0) {
        for (int i = 0; i < menu->m_items.Count(); i++) {
            Scrooby::Drawable* item = menu->GetItem(i);
            if (item != 0) {
                sequencer = new CGuiSequencer(this);
                step = new CGuiSequencerStep(item, 100, sequencer);
                step->Scale(1.0f, 0.0f, 1.0f, 0.0f);
                sequencer->AddStep(step);
                AddSequencer(sequencer);
            }
        }
    }
    CGuiScreenBackground::Hide();
}

// 0x8003E5B8
void CGuiScreenMenu::UpdateSelection(unsigned int elapsed) {
    int selection;
    CGuiMenu* menu = GetMenu();
    rmt::Matrix identity;
    identity.Identity();
    int unused; // unknown 4 bytes of locals (the frame layout needs them)
    selection = menu->m_selection;
    m_timer += elapsed;
    if (m_lastSelection != -1 && m_lastSelection != selection) {
        if (m_lastSelection >= 0 && m_lastSelection < menu->m_items.Count()) {
            menu->GetItem(m_lastSelection)->SetTransform(identity);
        }
        m_timer = 600;
    }
    m_lastSelection = selection;
    Scrooby::Drawable* item = menu->GetItem(m_lastSelection);
    float t = (float)(m_timer % 1200) / 1200.0f;
    float pulse = (1.05f - 0.9f) * fn_801034A4(3.1415927f * t);
    float scale = 0.9f + pulse;
    int width;
    int height;
    item->GetBoundingBoxSize(width, height);
    item->SetTransform(identity);
    item->Translate(0, -height / 2);
    item->Scale(scale);
    item->Translate(0, height / 2);
}

// 0x8003E780
// @rename 0x801A1F58 Identity__Q23rmt6MatrixFv
