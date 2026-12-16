// The CGuiOverlayPickupWarning TU: .text 0x80027FF8-0x80028444, .data 0x80207A00-0x80207AE8.
// No __sinit.
#include "game/CGuiOverlayPickupWarning.h"

// TODO(header): GUI sequencer step setters (0x80048218-0x80048984), not in CGuiOverlay.h yet
extern "C" void fn_80048948(CGuiSequencerStep* step, int flags);
// end TODO(header)

static const int kPickupWarningId = 0x14;

// 0x80027FF8
CGuiOverlayPickupWarning::CGuiOverlayPickupWarning(Scrooby::Screen* screen, CGuiEntity* parent)
    : CGuiOverlay(screen, parent, kPickupWarningId) {
    m_screen->GetPage("PickWarn")->SetVisible(false);
}

// 0x80028074
CGuiOverlayPickupWarning::~CGuiOverlayPickupWarning() {
}

// 0x800280D8
void CGuiOverlayPickupWarning::HandleMessage(int message, unsigned int param1, unsigned int param2) {
    CGuiOverlay::HandleMessage(message, param1, param2);
}

// 0x800280F8
void CGuiOverlayPickupWarning::Reset() {
    Scrooby::Page* page = m_screen->GetPage("PickWarn");
    Scrooby::Text* text = page->GetText("txtPickupWarning");
    Scrooby::Text* shadow = page->GetText("txtPickupWarningShadow");
    text->SetColour(196, 34, 34);
    shadow->SetColour(230, 230, 230);
    Scrooby::Group* group = page->GetGroup("grpPickupWarning");
    group->SetVisible(false);
    page->SetVisible(true);
    CGuiSequencer* seq = new CGuiSequencer(this);
    CGuiSequencerStep* step = new CGuiSequencerStep(group, 10000, seq);
    step->SetVisible(true);
    fn_80048948(step, 0x19);
    seq->AddStep(step);
    AddSequencer(seq);
}

// 0x800282AC
void CGuiOverlayPickupWarning::Show() {
    Scrooby::Group* group = m_screen->GetPage("PickWarn")->GetGroup("grpPickupWarning");
    CGuiSequencer* seq = new CGuiSequencer(this);
    CGuiSequencerStep* step = new CGuiSequencerStep(group, 200, seq);
    step->SetVisible(true);
    seq->AddStep(step);
    step = new CGuiSequencerStep(group, 600, seq);
    step->SetVisible(false);
    seq->AddStep(step);
    seq->m_unk24 = 6;
    seq->m_unk20 = 6;
    AddSequencer(seq);
}

// 0x800283F4
void CGuiOverlayPickupWarning::Hide() {
    m_screen->GetPage("PickWarn")->SetVisible(false);
}
