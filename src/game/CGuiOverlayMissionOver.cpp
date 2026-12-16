// UNIT-NOTE: the CGuiOverlayMissionOver TU: .text 0x800262A4-0x8002740C (code here, __sinit in
// CGuiOverlayMissionOver_2.cpp; the MI thunks (0x80027398, 0x800273A0) and the weak
// Mission::IsComplete/IsFailed copies (0x800273A8, 0x80027404) that follow it sit at the start
// of the provisional unit game/CGuiOverlayOnePlayerCountdown.cpp), .data 0x80207680-0x802077F8.
#include "game/CGuiOverlayMissionOver.h"

// Header-level statics seen in many game TUs (each TU's __sinit initialises its own copy).
// TODO(header): unknown 8-byte type whose ctor sets its first word to -1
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

static const int kMissionOverId = 0x21;

// 0x800262A4
// NONMATCHING: stack only: the colours and their by-value copies sit 4 bytes lower than in the
// original (4 more bytes below them there; unused named locals land above the copies instead).
CGuiOverlayMissionOver::CGuiOverlayMissionOver(Scrooby::Screen* screen, CGuiEntity* parent)
    : CGuiWindow(kMissionOverId, parent), m_screen(screen), m_resultLayer(0), m_resultGroup(0),
      m_result(0), m_resultShadow(0), m_background(0), m_unplugged(0), m_completedLayer(0),
      m_failedLayer(0), m_finishedLayer(0), m_mode(0) {
    Scrooby::Page* page = m_screen->GetPage("MissOver");
    page->SetVisible(false);
    m_resultLayer = page->GetLayer("MissionResult");
    m_resultGroup = page->GetGroup("grpMissionResult");
    m_result = page->GetText("mtxtMissionResult");
    m_resultShadow = page->GetText("mtxtMissionResultShadow");
    const tColour black(0, 0, 0);
    m_resultShadow->SetColour(black);
    m_background = page->GetLayer("MenuBackground");
    m_unplugged = page->GetLayer("ControllerUnplugged");
    m_completedLayer = page->GetLayer("MenuCompleted");
    m_failedLayer = page->GetLayer("MenuFailed");
    m_finishedLayer = page->GetLayer("MenuFinished");

    m_completedMenu = new CGuiMenuStatic(this);
    Scrooby::Text* item = page->GetText("txtPlayNext");
    m_completedMenu->AddItem(item);
    item = page->GetText("txtQuit");
    m_completedMenu->AddItem(item);
    m_failedMenu = new CGuiMenuStatic(this);
    m_failedMenu->AddItem(page->GetText("txtRetry"));
    m_failedMenu->AddItem(page->GetText("txtQuitFail"));
    Scrooby::Text* skip = page->GetText("txtSkip");
    if (lbl_80269DA4.m_unkCC >= 4 && lbl_80269DA4.fn_800183D0() != 9) {
        m_failedMenu->AddItem(skip);
    } else {
        skip->SetVisible(false);
    }

    const tColour white(255, 255, 255);
    m_completedMenu->SetColour(white);
    m_failedMenu->SetColour(white);
    const tColour orange(246, 218, 0);
    m_completedMenu->SetSelectedColour(orange);
    m_failedMenu->SetSelectedColour(orange);

    m_unplugged->SetVisible(false);
    m_resultLayer->SetVisible(false);
    m_background->SetVisible(false);
    m_completedLayer->SetVisible(false);
    m_failedLayer->SetVisible(false);
    m_finishedLayer->SetVisible(false);
    page->SetVisible(true);
    lbl_80269D84.AddListener(this, 0x3E, 0);
    lbl_80269D84.AddListener(this, 0x3D, 0);
}

// 0x800267C4
CGuiOverlayMissionOver::~CGuiOverlayMissionOver() {
    delete m_completedMenu;
    delete m_failedMenu;
    lbl_80269D84.RemoveListener(this, 0x3E);
    lbl_80269D84.RemoveListener(this, 0x3D);
}

// 0x800268BC
// The named switch operand gives the original's extra 8-byte stack slot.
void CGuiOverlayMissionOver::HandleEvent(int id, void* data, unsigned int userData) {
    if (m_mode != 0) {
        int event = id;
        switch (event) {
        case 0x3E:
            if ((int)data == lbl_80269DA4.fn_80017948(0)) {
                m_savedMode = m_mode;
                m_mode = 1;
                m_completedLayer->SetVisible(false);
                m_failedLayer->SetVisible(false);
                m_finishedLayer->SetVisible(false);
                m_unplugged->SetVisible(true);
                m_background->SetVisible(true);
            }
            break;
        case 0x3D:
            if ((int)data == lbl_80269DA4.fn_80017948(0)) {
                m_mode = m_savedMode;
                if (m_state == 2) {
                    switch (m_mode) {
                    case 2:
                        m_completedLayer->SetVisible(true);
                        break;
                    case 3:
                        m_failedLayer->SetVisible(true);
                        break;
                    case 4:
                        m_finishedLayer->SetVisible(true);
                        break;
                    }
                } else {
                    m_background->SetVisible(false);
                }
                m_unplugged->SetVisible(false);
            }
            break;
        }
    }
}

// 0x80026AB8
void CGuiOverlayMissionOver::HandleMessage(int message, unsigned int param1, unsigned int param2) {
    if (m_state == 2) {
        switch (message) {
        case 2:
        case 4:
        case 0xB:
            if (param1 != lbl_80269DA4.fn_80017948(0)) {
                return;
            }
        }
        switch (m_mode) {
        case 2:
            m_completedMenu->HandleMessage(message, param1, param2);
            break;
        case 3:
            m_failedMenu->HandleMessage(message, param1, param2);
            break;
        }
        switch (message) {
        case 0xB:
            if (param1 == lbl_80269DA4.fn_80017948(0)) {
                OnSelect();
                break;
            }
            return;
        case 2:
        case 4:
            if (param1 == lbl_80269DA4.fn_80017948(0)) {
                if (m_mode != 4) {
                    fn_8006F3C8(0x24);
                }
                break;
            }
            return;
        }
    }
    CGuiWindow::HandleMessage(message, param1, param2);
}

// 0x80026C40
void CGuiOverlayMissionOver::OnSelect() {
    int pad[2]; // frame filler (8 bytes of dead stack in the original; a scalar is not allocated)
    fn_8006F3C8(0x25);
    if (m_mode == 2) {
        lbl_80269DA4.fn_800183E8();
        switch (m_completedMenu->m_selection) {
        case 0:
            fn_800C7584(lbl_8027ACC0, 100);
            fn_8006E4F8(lbl_8026A0A0, 1);
            lbl_802A13E0 = 8;
            lbl_8026A1E4.m_nextScreen = 0x10;
            m_parent->HandleMessage(0x1A, 0, 0);
            break;
        case 1:
            fn_800C7584(lbl_8027ACC0, 100);
            fn_8006E4F8(lbl_8026A0A0, 1);
            lbl_802A13E0 = 2;
            lbl_8026A1E4.m_nextScreen = 0x10;
            m_parent->HandleMessage(0x1A, 0, 0);
            break;
        }
    } else if (m_mode == 3) {
        switch (m_failedMenu->m_selection) {
        case 0:
            fn_800C7584(lbl_8027ACC0, 100);
            fn_8006E4F8(lbl_8026A0A0, 1);
            m_parent->HandleMessage(0x28, 0, 0);
            break;
        case 1:
            fn_800C7584(lbl_8027ACC0, 100);
            fn_8006E4F8(lbl_8026A0A0, 1);
            lbl_8026A1E4.m_nextScreen = 2;
            m_parent->HandleMessage(0x1A, 0, 0);
            break;
        case 2:
            fn_800C7584(lbl_8027ACC0, 100);
            fn_8006E4F8(lbl_8026A0A0, 1);
            lbl_80269DA4.fn_800183E8();
            lbl_802A13E0 = 8;
            lbl_8026A1E4.m_nextScreen = 0x10;
            m_parent->HandleMessage(0x1A, 0, 0);
            break;
        }
    } else if (m_mode == 4) {
        if (lbl_80269DA4.fn_800183E0() < 10) {
            lbl_80269DA4.fn_800183E8();
            lbl_802A8F1C = true;
            lbl_8026A1E4.m_nextScreen = 0xD;
        } else {
            lbl_8026A1E4.m_nextScreen = 8;
        }
        m_parent->HandleMessage(0x1A, 0, 0);
    }
}

// 0x80026F10
void CGuiOverlayMissionOver::Reset() {
    Mission* mission = lbl_8026A538.m_mission;
    if (mission->IsComplete()) {
#ifdef PORT
        m_result->SetIndex(0);
#else
        m_result->tvf18(false);
#endif
#ifdef PORT
        m_resultShadow->SetIndex(0);
#else
        m_resultShadow->tvf18(false);
#endif
        if (lbl_80269DA4.fn_800183D0() == 9) {
            m_mode = 4;
            if (lbl_80269DA4.fn_800183E0() == 10) {
                m_screen->GetPage("MissOver")->GetText("txtFinished2")->SetVisible(false);
            }
        } else {
            m_mode = 2;
        }
    } else {
#ifdef PORT
        m_result->SetIndex(1);
#else
        m_result->tvf18(true);
#endif
#ifdef PORT
        m_resultShadow->SetIndex(1);
#else
        m_resultShadow->tvf18(true);
#endif
        m_mode = 3;
    }

    CGuiSequencer* seq = new CGuiSequencer(this);
    m_resultGroup->Translate(0, 800);
    CGuiSequencerStep* step = new CGuiSequencerStep(m_resultGroup, 600, seq);
    step->Move(0, 0, 800, 0);
    seq->AddStep(step);
    for (int i = 0; i < 3; i++) {
        step = new CGuiSequencerStep(m_resultGroup, 600, seq);
        step->SetVisible(false);
        seq->AddStep(step);
        step = new CGuiSequencerStep(m_resultGroup, 200, seq);
        step->SetVisible(true);
        seq->AddStep(step);
    }
    step = new CGuiSequencerStep(m_resultGroup, 5000, seq);
    step->SetVisible(false);
    seq->AddStep(step);
    AddSequencer(seq);
    m_resultLayer->SetVisible(true);
}

// 0x80027230
void CGuiOverlayMissionOver::Show() {
    m_background->SetVisible(true);
    switch (m_mode) {
    case 2:
        m_completedLayer->SetVisible(true);
        break;
    case 3:
        m_failedLayer->SetVisible(true);
        break;
    case 4:
        m_finishedLayer->SetVisible(true);
        break;
    }
    lbl_80269D14.ResetState(0x1000, true);
}

// 0x8002730C
void CGuiOverlayMissionOver::Hide() {
    m_screen->GetPage("MissOver")->SetVisible(false);
}

// (merged from game/CGuiOverlayMissionOver_2.cpp)
// @rename 0x8002735C __sinit_CGuiOverlayMissionOver_cpp
// MI thunks and weak Mission inlines at the end of the TU (0x80027398-0x8002740C)
// @rename 0x80027398 @36@HandleEvent__22CGuiOverlayMissionOverFiPvUi
// @rename 0x800273A0 @36@__dt__22CGuiOverlayMissionOverFv
// @rename 0x800273A8 IsComplete__7MissionFv
// @rename 0x80027404 IsFailed__7MissionFv
