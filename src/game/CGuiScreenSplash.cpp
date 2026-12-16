// The CGuiScreenSplash TU: .text 0x8004736C-0x800478B0 (0x80047874 is its __sinit), .sdata
// 0x802A1440-0x802A1470.
#include "game/CGuiScreenSplash.h"

// TODO(header): front-end globals used here
struct UnkFrontEndInfoSplash {
    unsigned char m_pad0[0x28];
    bool m_unk28; // 0x28
};
extern "C" UnkFrontEndInfoSplash lbl_8026A1E4;
extern "C" bool lbl_802A8E94;
extern "C" void fn_8006F3C8(int sound); // plays a front-end sound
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

// 0x8004736C
CGuiScreenSplash::CGuiScreenSplash(Scrooby::Screen* screen, CGuiEntity* parent)
    : CGuiScreen(screen, parent, 1) {
    m_box = m_screen->GetPage("Splash")->GetSprite("PSBox");
}

// 0x800473E4
CGuiScreenSplash::~CGuiScreenSplash() {
}

// 0x80047448
void CGuiScreenSplash::HandleMessage(int message, unsigned int param1, unsigned int param2) {
    if (m_state == 1 || m_state == 2) {
        switch (message) {
        case 5: // (empty cases; they shape the original's compare chain)
            break;
        case 6:
            fn_8006F3C8(0);
            lbl_802A8E94 = false;
            m_parent->HandleMessage(0x1E, 0x11, 0);
            break;
        case 7:
            break;
        }
    }
    CGuiScreen::HandleMessage(message, param1, param2);
}

// 0x80047500
void CGuiScreenSplash::Reset() {
    lbl_8026A1E4.m_unk28 = false;
    m_box->Scale(0.0f);
    m_box->SetVisible(true);

    // zoom in while spinning and fading in
    CGuiSequencer* sequencer = new CGuiSequencer(this);
    CGuiSequencerAction* action = new CGuiSequencerAction(m_box, 600, sequencer);
    action->Scale(0.0f, 1.0f, 0.0f, 1.0f);
    action->RotateZ(-1.0f, 0.0f);
    action->Fade(0.0f, 1.0f);
    sequencer->AddStep(action);
    AddSequencer(sequencer);

    // then wobble forever
    sequencer = new CGuiSequencer(this);
    action = new CGuiSequencerAction(m_box, 3000, sequencer);
    sequencer->AddStep(action);
    action = new CGuiSequencerAction(m_box, 100, sequencer);
    action->RotateZ(-0.05f, 0.0f);
    sequencer->AddStep(action);
    action = new CGuiSequencerAction(m_box, 100, sequencer);
    action->RotateZ(0.0f, 0.05f);
    sequencer->AddStep(action);
    action = new CGuiSequencerAction(m_box, 100, sequencer);
    action->RotateZ(0.05f, 0.0f);
    sequencer->AddStep(action);
    sequencer->m_loops = -1;
    sequencer->m_loopsLeft = -1;
    AddSequencer(sequencer);
}

// 0x8004778C
void CGuiScreenSplash::Show() {
}

// 0x80047790
void CGuiScreenSplash::Hide() {
    // shrink away, spinning, while dropping off the bottom
    CGuiSequencer* sequencer = new CGuiSequencer(this);
    CGuiSequencerAction* action = new CGuiSequencerAction(m_box, 500, sequencer);
    action->Scale(1.0f, 0.0f, 1.0f, 0.0f);
    action->Move(0, 0, 0, 479);
    action->RotateZ(0.0f, 3.0f);
    sequencer->AddStep(action);
    AddSequencer(sequencer);
}

// @rename 0x80047874 __sinit_CGuiScreenSplash_cpp
