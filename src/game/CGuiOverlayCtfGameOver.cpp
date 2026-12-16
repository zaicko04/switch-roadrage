// The CGuiOverlayCtfGameOver TU: .text 0x80024FFC-0x80025618 (no __sinit), .data 0x80207330-0x80207440.
#include "game/CGuiOverlayCtfGameOver.h"

static const int kCtfGameOverId = 0x1F;

// 0x80024FFC
CGuiOverlayCtfGameOver::CGuiOverlayCtfGameOver(Scrooby::Screen* screen, CGuiEntity* parent)
    : CGuiOverlay(screen, parent, kCtfGameOverId) {
    Scrooby::Page* page = m_screen->GetPage("CtfHud");
    m_layer = page->GetLayer("OverlayGameOver");
    m_group = page->GetGroup("grpGameOver");
    m_winnerName = page->GetText("txtWinnerName");
    m_winnerNameShadow = page->GetText("txtWinnerNameShadow");
    m_wins = page->GetText("txtWins");
    m_winsShadow = page->GetText("txtWinsShadow");
    m_winnerScores = page->GetText("txtWinnerScores");
    m_winnerScoresShadow = page->GetText("txtWinnerScoresShadow");
    page->SetVisible(true);
    m_layer->SetVisible(false);
}

// 0x80025188
CGuiOverlayCtfGameOver::~CGuiOverlayCtfGameOver() {
}

// 0x800251EC
void CGuiOverlayCtfGameOver::HandleMessage(int message, unsigned int param1, unsigned int param2) {
    CGuiOverlay::HandleMessage(message, param1, param2);
}

// The reference-returning accessor costs the 8-byte slot that gives the original frame (0x78).
static inline int& FlagCarrierRef(CtfManagerView* c) { return c->m_flagCarrier; }

// 0x8002520C
// NONMATCHING: the three SetColour arg copies sit 8 bytes lower than in the original (0x10-0x18 vs
// 0x18-0x20; the original has its extra 8-byte slot below them) and winner/carrier get r28/r29
// swapped; logic identical
void CGuiOverlayCtfGameOver::Reset() {
    const tColour black(0, 0, 0);
    m_winnerNameShadow->SetColour(black);
    m_winsShadow->SetColour(black);
    m_winnerScoresShadow->SetColour(black);

    char buf[64];
    CtfManagerView* ctf = &lbl_8026A4B8;
    int winner = ctf->m_flagCarrier;
    int& carrier = FlagCarrierRef(ctf);
    sprintf(buf, lbl_8027ADAC.GetString(0x1B), winner + 1);
    m_winnerName->SetString(0, buf);
    m_winnerNameShadow->SetString(0, buf);

    int score0 = ctf->m_scores[0] * 1000;
    int score1 = ctf->m_scores[1] * 1000;
    int high = score0;
    int low = score1;
    if (score0 < score1) {
        high = score1;
        low = score0;
    }
    sprintf(buf, lbl_8027ADAC.GetString(0x1C), high, low);
    m_winnerScores->SetString(0, buf);
    m_winnerScoresShadow->SetString(0, buf);

    int offset = 800;
    if (carrier == 1) {
        offset = -800;
    }
    m_layer->SetVisible(false);

    CGuiSequencer* seq = new CGuiSequencer(this);
    CGuiSequencerStep* step = new CGuiSequencerStep(m_layer, 1, seq);
    step->Move(0, 0, 0, offset);
    step->SetVisible(true);
    seq->AddStep(step);
    step = new CGuiSequencerStep(m_layer, 600, seq);
    step->Move(0, 0, offset, 0);
    seq->AddStep(step);
    for (int i = 0; i < 3; i++) {
        step = new CGuiSequencerStep(m_layer, 600, seq);
        step->SetVisible(false);
        seq->AddStep(step);
        step = new CGuiSequencerStep(m_layer, 200, seq);
        step->SetVisible(true);
        seq->AddStep(step);
    }
    step = new CGuiSequencerStep(m_layer, 5000, seq);
    seq->AddStep(step);
    AddSequencer(seq);
    fn_8006F3C8(0x32);
}

// 0x80025594
void CGuiOverlayCtfGameOver::Show() {
    HandleMessage(0x22, 0, 0);
}

// 0x800255CC
void CGuiOverlayCtfGameOver::Hide() {
    lbl_8026A1E4.m_nextScreen = 2;
    m_parent->HandleMessage(0x1A, 0, 0);
}
