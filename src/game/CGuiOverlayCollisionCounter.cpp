// The CGuiOverlayCollisionCounter TU: .text 0x800239FC-0x80024204, .data 0x80206F38-0x802070A8.
#include "game/CGuiOverlayCollisionCounter.h"

extern "C" int sprintf(char* buf, const char* fmt, ...);

// TODO(header): sound wrapper (CSoundWrapper_2 unit)
extern "C" void fn_8006F3C8(int sound);
// end TODO(header)

static const int kCollisionCounterId = 0x18;

// 0x800239FC
CGuiOverlayCollisionCounter::CGuiOverlayCollisionCounter(Scrooby::Screen* screen, CGuiEntity* parent)
    : CGuiOverlay(screen, parent, kCollisionCounterId), m_count(0) {
    Scrooby::Page* page = m_screen->GetPage("OvCollis");
    m_layer = page->GetLayer("CollisionCounter");
    m_group = page->GetGroup("grpCollisionCounter");
    m_prompt = page->GetText("txtCollisionText");
    m_promptShadow = page->GetText("txtCollisionTextShadow");
    m_count = page->GetText("txtCollisionCount");
    m_countShadow = page->GetText("txtCollisionCountShadow");
    m_completeGroup = page->GetGroup("grpCollisionComplete");
    m_complete = page->GetText("txtCollisionComplete");
    m_completeShadow = page->GetText("txtCollisionCompleteShadow");
    page->SetVisible(true);
    m_layer->SetVisible(false);
}

// 0x80023BAC
CGuiOverlayCollisionCounter::~CGuiOverlayCollisionCounter() {
}

// 0x80023C10
void CGuiOverlayCollisionCounter::HandleMessage(int message, unsigned int param1, unsigned int param2) {
    if (m_state == 2) {
        switch (message) {
        case 0:
            if (!m_done) {
                int count = lbl_8026A434.GetGoalCount();
                int target = lbl_8026A434.GetGoalTarget();
                if (count > target) {
                    count = target;
                }
                if (m_lastCount != count) {
                    m_lastCount = count;
                    char buf[64];
                    sprintf(buf, "%d/%d", count, target);
                    m_count->SetString(0, buf);
                    m_countShadow->SetString(0, buf);
                    if (count == target && !m_done) {
                        m_completeGroup->SetVisible(true);
                        CGuiSequencer* seq = new CGuiSequencer(this);
                        CGuiSequencerStep* step = new CGuiSequencerStep(m_layer, 600, seq);
                        step->SetVisible(false);
                        seq->AddStep(step);
                        step = new CGuiSequencerStep(m_layer, 200, seq);
                        step->SetVisible(true);
                        seq->AddStep(step);
                        seq->m_unk24 = 2;
                        seq->m_unk20 = 2;
                        AddSequencer(seq);
                        fn_8006F3C8(0x23);
                        m_done = true;
                    }
                }
            }
            break;
        }
    }
    CGuiOverlay::HandleMessage(message, param1, param2);
}

// 0x80023E04
void CGuiOverlayCollisionCounter::Reset() {
    m_lastCount = -1;
    m_done = false;
    m_promptShadow->SetColour(0, 0, 0);
    m_countShadow->SetColour(0, 0, 0);
    m_completeShadow->SetColour(0, 0, 0);
    m_completeGroup->SetVisible(false);
    char buf[32];
    int unused; // unknown 4-byte local (the buf offset needs it)
    sprintf(buf, "0/%d", lbl_8026A434.GetGoalTarget());
    m_count->SetString(0, buf);
    m_countShadow->SetString(0, buf);
    m_group->SetVisible(false);
    CGuiSequencer* seq = new CGuiSequencer(this);
    CGuiSequencerStep* step = new CGuiSequencerStep(m_group, 200, seq);
    step->SetVisible(true);
    seq->AddStep(step);
    step = new CGuiSequencerStep(m_group, 600, seq);
    step->SetVisible(false);
    seq->AddStep(step);
    seq->m_unk24 = 2;
    seq->m_unk20 = 2;
    AddSequencer(seq);
    m_layer->SetVisible(true);
}

// 0x80024028
void CGuiOverlayCollisionCounter::Show() {
    CGuiSequencer* seq = new CGuiSequencer(this);
    CGuiSequencerStep* step = new CGuiSequencerStep(m_group, 200, seq);
    step->SetVisible(true);
    seq->AddStep(step);
    AddSequencer(seq);
}

// 0x800240D8
void CGuiOverlayCollisionCounter::Hide() {
    m_layer->SetVisible(false);
    if (lbl_8026A434.m_unk28 == 1) {
        CGuiSequencer* seq = new CGuiSequencer(this);
        CGuiSequencerStep* step = new CGuiSequencerStep(m_layer, 200, seq);
        step->SetVisible(true);
        seq->AddStep(step);
        step = new CGuiSequencerStep(m_layer, 600, seq);
        step->SetVisible(false);
        seq->AddStep(step);
        seq->m_unk24 = 2;
        seq->m_unk20 = 2;
        AddSequencer(seq);
    }
}
