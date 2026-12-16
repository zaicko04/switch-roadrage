// The CGuiOverlayOnePlayerGameOver TU: .text 0x80027A98-0x80027FF8 (no __sinit; MI thunks at
// 0x80027FE4/0x80027FEC, then the weak OnUpdate at 0x80027FF4), .data 0x802078E0-0x80207A00.
#include "game/CGuiOverlayOnePlayerGameOver.h"

static const int kOnePlayerGameOverId = 0x1E;

// 0x80027A98
CGuiOverlayOnePlayerGameOver::CGuiOverlayOnePlayerGameOver(Scrooby::Screen* screen,
                                                           CGuiEntity* parent)
    : CGuiOverlay(screen, parent, kOnePlayerGameOverId), m_unk2C(false) {
    m_screen->GetPage("OvGmOver")->SetVisible(false);
}

// 0x80027B30
CGuiOverlayOnePlayerGameOver::~CGuiOverlayOnePlayerGameOver() {
}

// 0x80027B9C
void CGuiOverlayOnePlayerGameOver::HandleMessage(int message, unsigned int param1,
                                                 unsigned int param2) {
    CGuiOverlay::HandleMessage(message, param1, param2);
}

// 0x80027BBC
// NONMATCHING: register allocation: the original keeps the CGuiSequencer new-result directly in r27 (group in r26), we copy it r26->r27
void CGuiOverlayOnePlayerGameOver::Reset() {
    Scrooby::Page* page = m_screen->GetPage("OvGmOver");
    Scrooby::Text* text = page->GetText("txtGameOver");
    tColour black(0, 0, 0);
    text->SetColour(black);
    Scrooby::Drawable* fader = page->GetPolygon("plyFader");
    fader->SetVisible(false);
    Scrooby::Group* group = page->GetGroup("grpGameOver");
    group->Translate(640, 0);

    CGuiSequencer* seq = new CGuiSequencer(this);
    CGuiSequencerStep* slideIn = new CGuiSequencerStep(group, 400, seq);
    slideIn->Move(640, 0, 0, 0);
    seq->AddStep(slideIn);
    CGuiSequencerStep* hold = new CGuiSequencerStep(group, 400, seq);
    seq->AddStep(hold);
    CGuiSequencerStep* drop = new CGuiSequencerStep(group, 200, seq);
    drop->Move(0, 0, 0, -135);
    seq->AddStep(drop);
    AddSequencer(seq);
    page->GetLayer("GameOver")->SetVisible(true);
    page->SetVisible(true);
}

// 0x80027E14
void CGuiOverlayOnePlayerGameOver::Show() {
}

// 0x80027E18
void CGuiOverlayOnePlayerGameOver::Hide() {
    Scrooby::Drawable* fader = m_screen->GetPage("OvGmOver")->GetPolygon("plyFader");
    fader->SetAlpha(0.0f);
    fader->SetVisible(true);
    CGuiSequencer* seq = new CGuiSequencer(this);
    CGuiSequencerStep* step = new CGuiSequencerStep(fader, 1500, seq);
    step->Fade(0.0f, 1.0f);
    step->SetCallback(this);
    seq->AddStep(step);
    AddSequencer(seq);
}

// 0x80027F4C
void CGuiOverlayOnePlayerGameOver::OnComplete() {
    if (lbl_80269DA4.m_unk4 == 2 && !(lbl_80269DA4.fn_80017AF4() & 0xBFFFFFF)) {
        lbl_8026A1E4.m_nextScreen = 9;
    } else {
        lbl_8026A1E4.m_nextScreen = 2;
    }
    m_parent->HandleMessage(0x1A, 0, 0);
}

// @rename 0x80027FE4 @40@OnComplete__28CGuiOverlayOnePlayerGameOverFv
// @rename 0x80027FEC @40@OnUpdate__28CGuiOverlayOnePlayerGameOverFf
// The weak inline OnUpdate (0x80027FF4) is not its own symbol in the split (the vtable refers
// to it as fn_80027FEC+0x8), so it shows as unpaired and the thunk compares as 12 bytes.
// @rename 0x80027FF4 OnUpdate__28CGuiOverlayOnePlayerGameOverFf
