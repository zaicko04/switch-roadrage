// The CGuiOverlayAvoidCounter TU: .text 0x80022DA0-0x800235A0, .data 0x80206D18-0x80206E60,
// .sdata 0x802A0A70-0x802A0AA0.
#include "game/CGuiOverlayAvoidCounter.h"

extern "C" int sprintf(char* buf, const char* fmt, ...);

// TODO(header): sound wrapper (CSoundWrapper_2 unit)
extern "C" void fn_8006F3C8(int sound);
// end TODO(header)

static const int kAvoidCounterId = 0x17;

// 0x80022DA0
CGuiOverlayAvoidCounter::CGuiOverlayAvoidCounter(Scrooby::Screen* screen, CGuiEntity* parent)
    : CGuiOverlay(screen, parent, kAvoidCounterId) {
    Scrooby::Page* page = m_screen->GetPage("OvCollis");
    m_layer = page->GetLayer("AvoidCounter");
    m_group = page->GetGroup("grpAvoidCounter");
    m_prompt = page->GetText("txtAvoidPrompt");
    m_promptShadow = page->GetText("txtAvoidPromptShadow");
    m_count = page->GetText("txtAvoidCount");
    m_countShadow = page->GetText("txtAvoidCountShadow");
    m_failedGroup = page->GetGroup("grpAvoidFailed");
    m_failed = page->GetText("txtAvoidFailed");
    m_failedShadow = page->GetText("txtAvoidFailedShadow");
    page->SetVisible(true);
    m_layer->SetVisible(false);
}

// 0x80022F48
CGuiOverlayAvoidCounter::~CGuiOverlayAvoidCounter() {
}

// 0x80022FAC
void CGuiOverlayAvoidCounter::HandleMessage(int message, unsigned int param1, unsigned int param2) {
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
                        m_failedGroup->SetVisible(true);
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
                        fn_8006F3C8(0x22);
                        m_done = true;
                    }
                }
            }
            break;
        }
    }
    CGuiOverlay::HandleMessage(message, param1, param2);
}

// 0x800231A0
void CGuiOverlayAvoidCounter::Reset() {
    m_lastCount = -1;
    m_done = false;
    m_promptShadow->SetColour(0, 0, 0);
    m_countShadow->SetColour(0, 0, 0);
    m_failedShadow->SetColour(0, 0, 0);
    m_failedGroup->SetVisible(false);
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

// 0x800233C4
void CGuiOverlayAvoidCounter::Show() {
    CGuiSequencer* seq = new CGuiSequencer(this);
    CGuiSequencerStep* step = new CGuiSequencerStep(m_group, 200, seq);
    step->SetVisible(true);
    seq->AddStep(step);
    AddSequencer(seq);
}

// 0x80023474
void CGuiOverlayAvoidCounter::Hide() {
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
