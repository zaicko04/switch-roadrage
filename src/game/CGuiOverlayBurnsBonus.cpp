// The CGuiOverlayBurnsBonus TU: .text 0x800235A0-0x800239FC, .data 0x80206E60-0x80206F38.
#include "game/CGuiOverlayBurnsBonus.h"

extern "C" int sprintf(char* buf, const char* fmt, ...);

// TODO(header): sound wrapper (CSoundWrapper_2 unit)
extern "C" void fn_8006F3C8(int sound);
// end TODO(header)

static const int kBurnsBonusId = 0x16;

// 0x800235A0
CGuiOverlayBurnsBonus::CGuiOverlayBurnsBonus(Scrooby::Screen* screen, CGuiEntity* parent)
    : CGuiOverlay(screen, parent, kBurnsBonusId) {
    m_screen->GetPage("TimePlus")->SetVisible(false);
}

// 0x8002361C
CGuiOverlayBurnsBonus::~CGuiOverlayBurnsBonus() {
}

// 0x80023680
void CGuiOverlayBurnsBonus::HandleMessage(int message, unsigned int param1, unsigned int param2) {
    CGuiOverlay::HandleMessage(message, param1, param2);
}

// 0x800236A0
void CGuiOverlayBurnsBonus::Reset() {
    lbl_8026A41C.m_timeMs += 2000;
    if (lbl_8026A434.fn_8009A1BC()) {
        fn_80085F78(2.0f);
    }
    fn_8006F3C8(0x20);
    Scrooby::Page* page = m_screen->GetPage("TimePlus");
    Scrooby::Group* group;
    page->SetVisible(true);
    {
        Scrooby::Text* text = page->GetText("txtTimeBonus");
        Scrooby::Text* shadow = page->GetText("txtTimeBonusShadow");
        char buf[64];
        sprintf(buf, lbl_8027ADAC.GetString(0x1E), 2);
        text->SetString(0, buf);
        shadow->SetString(0, buf);
        text->SetColour(255, 255, 255);
        shadow->SetColour(0, 0, 0);
    }
    group = page->GetGroup("grpTimeBonus");
    group->SetVisible(true);
    group->SetAlpha(1.0f);
    group->ResetTransform();
    group->SetVisible(false);
    CGuiSequencer* seq = new CGuiSequencer(this);
    CGuiSequencerStep* step = new CGuiSequencerStep(group, 150, seq);
    step->SetVisible(true);
    seq->AddStep(step);
    step = new CGuiSequencerStep(group, 300, seq);
    step->SetVisible(false);
    seq->AddStep(step);
    seq->m_unk24 = 4;
    seq->m_unk20 = 4;
    AddSequencer(seq);
}

// 0x80023974
void CGuiOverlayBurnsBonus::Show() {
    HandleMessage(0x22, 0, 0);
}

// 0x800239AC
void CGuiOverlayBurnsBonus::Hide() {
    m_screen->GetPage("TimePlus")->SetVisible(false);
}
