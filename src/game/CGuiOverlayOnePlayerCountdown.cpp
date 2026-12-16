// UNIT-NOTE: the CGuiOverlayOnePlayerCountdown TU: .text 0x8002740C-0x80027A98 (no __sinit),
// .data 0x802077F8-0x802078E0. The provisional unit also starts with the tail of the
// CGuiOverlayMissionOver TU (0x80027398-0x8002740C: its two MI thunks and the weak
// Mission::IsComplete/IsFailed copies); they are not compiled here.
#include "game/CGuiOverlayOnePlayerCountdown.h"

static const int kOnePlayerCountdownId = 0x1D;

#define GET_COUNTDOWN_PAGE(page)                                                                  if (lbl_80269DA4.m_unk4 != 4) {                                                                   page = m_screen->GetPage("1CntDown");                                                     } else {                                                                                          page = m_screen->GetPage("CtfCntDn");                                                     }

// 0x8002740C
CGuiOverlayOnePlayerCountdown::CGuiOverlayOnePlayerCountdown(Scrooby::Screen* screen,
                                                             CGuiEntity* parent)
    : CGuiOverlay(screen, parent, kOnePlayerCountdownId) {
    Scrooby::Page* page;
    GET_COUNTDOWN_PAGE(page);
    page->SetVisible(false);
}

// 0x800274B4
CGuiOverlayOnePlayerCountdown::~CGuiOverlayOnePlayerCountdown() {
}

// 0x80027518
void CGuiOverlayOnePlayerCountdown::HandleMessage(int message, unsigned int param1,
                                                  unsigned int param2) {
    CGuiOverlay::HandleMessage(message, param1, param2);
}

// 0x80027538
// NONMATCHING: reloc names only (CGuiSequencerStep vs CGuiSequencerAction names, .data labels); filler reproduces the dead stack word below buf
void CGuiOverlayOnePlayerCountdown::Reset() {
    char buf[32];
    int filler; // frame filler
    Scrooby::Page* page;
    GET_COUNTDOWN_PAGE(page);
    for (int i = 1; i <= lbl_80269DA4.fn_8001825C(); i++) {
        sprintf(buf, "grpSign%d", i);
        Scrooby::Drawable* sign = page->GetGroup(buf);
        sprintf(buf, "sptRed%d", i);
        Scrooby::Drawable* red = page->GetSprite(buf);
        sprintf(buf, "sptYellow%d", i);
        Scrooby::Drawable* yellow = page->GetSprite(buf);
        sprintf(buf, "sptGreen%d", i);
        Scrooby::Drawable* green = page->GetSprite(buf);
        red->SetVisible(false);
        yellow->SetVisible(false);
        green->SetVisible(false);

        CGuiSequencer* seq = new CGuiSequencer(this);
        CGuiSequencerStep* step = new CGuiSequencerStep(sign, 500, seq);
        step->Fade(0.0f, 1.0f);
        seq->AddStep(step);
        step = new CGuiSequencerStep(red, 650, seq);
        step->SetVisible(true);
        step->fn_80048948(0x16);
        seq->AddStep(step);
        step = new CGuiSequencerStep(yellow, 750, seq);
        step->SetVisible(true);
        step->fn_80048948(0x16);
        seq->AddStep(step);
        step = new CGuiSequencerStep(green, 850, seq);
        step->SetVisible(true);
        step->fn_80048948(0x17);
        seq->AddStep(step);
        AddSequencer(seq);
    }
    page->SetVisible(true);
}

// 0x8002788C
void CGuiOverlayOnePlayerCountdown::Show() {
    HandleMessage(0x22, 0, 0);
}

// 0x800278C4
void CGuiOverlayOnePlayerCountdown::Hide() {
    lbl_80269D14.ResetState(0x20, true);
    Scrooby::Page* page;
    GET_COUNTDOWN_PAGE(page);
    for (int i = 1; i <= lbl_80269DA4.fn_8001825C(); i++) {
        char buf[32];
        int filler; // frame filler
        sprintf(buf, "grpSign%d", i);
        Scrooby::Drawable* sign = page->GetGroup(buf);
        CGuiSequencer* seq = new CGuiSequencer(this);
        CGuiSequencerStep* step = new CGuiSequencerStep(sign, 500, seq);
        seq->AddStep(step);
        step = new CGuiSequencerStep(sign, 150, seq);
        step->Fade(1.0f, 0.0f);
        step->fn_800488E4(1.0f, 10.0f, 1.0f, 10.0f);
        step->Move(0, 0, 0, -100);
        step->SetVisible(false);
        seq->AddStep(step);
        AddSequencer(seq);
    }
}
