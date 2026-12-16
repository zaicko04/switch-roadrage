// The CGuiScreenProgress TU: .text 0x80042FE4-0x80044C40.
// UNIT-NOTE: the provisional unit game/CGuiSpinningDigits.cpp (0x80044C38-0x80044C40) is the weak
// inline CGuiSpinningDigits::SetDuration emitted after this TU's __sinit; it #includes this file.
#include "game/CGuiScreenProgress.h"

// TODO(header): CGuiSequencerStep slot not in the shared stand-in
extern "C" void fn_80048948(CGuiSequencerStep* step, int unk);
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

static const int kProgressScreenId = 0xB;

// The front end's reward state in the game settings (0 none, 1 vehicle, 2 location, 3 game won).
inline int& RewardState() {
    return *(int*)lbl_80269DA4.m_pad2EC;
}

// The selected reward (0 = vehicle, 1 = location).
inline int GetSelection(CGuiMenuStatic* menu) {
    return menu->m_selection;
}

inline int GetGain(CGuiScreenProgress* s) { return s->m_gain; }

// The number of regions unlocked.
inline int GetRegions() {
    return lbl_80269DA4.m_unk140;
}

// The money won in the last game.
inline int GetLastGain() {
    return lbl_80269DA4.m_unk1C;
}

// 0x80042FE4
CGuiScreenProgress::CGuiScreenProgress(Scrooby::Screen* screen, CGuiEntity* parent)
    : CGuiScreenBackground(screen, parent, kProgressScreenId) {
    m_unlockedVehicle = 0;
    m_unlockedLocation = 0;
    m_rewardMenu = 0;
    m_menu = 0;
    m_newCar = false;
    m_gainAdded = false;
    m_page = m_screen->GetPage("Progress");
    m_frontPage = m_screen->GetPage("progfrnt");
    m_gainDigits = new CGuiSpinningDigits(this, m_frontPage, "mspt_GainDigit%d");
    m_gainDigits->SetDuration(500);
    m_totalDigits = new CGuiSpinningDigits(this, m_frontPage, "mspt_TotalDigit%d");
    m_totalDigits->SetDuration(500);
    m_page = m_screen->GetPage("Progress");
    m_background = m_page->GetSprite("PScreen");
    m_nextCarLabel = m_page->GetText("String_NextCar");
    m_nextCarNumber = m_page->GetText("Number_NextCar");
    m_needLabel = m_page->GetText("String_Need");
    m_needNumber = m_page->GetText("Number_Need");
    m_carsLabel = m_page->GetText("String_Cars");
    m_carsNumber = m_page->GetText("Number_Cars");
    m_regionsLabel = m_page->GetText("String_Regions");
    m_regionsNumber = m_page->GetText("Number_Regions");
    m_missionsLabel = m_page->GetText("String_Missions");
    m_missionsNumber = m_page->GetText("Number_Missions");
    m_chooseVehicle = m_frontPage->GetText("ChooseVehicle");
    m_chooseLocation = m_frontPage->GetText("ChooseLocation");
    m_congratulations = m_frontPage->GetText("txt_Congratulations");
    m_newReward = m_frontPage->GetGroup("grp_NewReward");
    m_wonGame = m_frontPage->GetGroup("grp_WonGame");
    m_unlockedVehicle = m_frontPage->GetLayer("UnlockedVehicle");
    m_unlockedLocation = m_frontPage->GetLayer("UnlockedLocation");
    m_rewardMenu = m_frontPage->GetLayer("RewardMenu");
    m_menu = new CGuiMenuStatic(this);
    m_menu->AddItem(m_chooseVehicle);
    m_menu->AddItem(m_chooseLocation);
}

// 0x800433D4
CGuiScreenProgress::~CGuiScreenProgress() {
    delete m_gainDigits;
    delete m_totalDigits;
    delete m_menu;
}

// 0x80043498
Scrooby::Drawable* CGuiScreenProgress::GetTitle() {
    return m_screen->GetPage("Progress")->GetSprite("PgTxt");
}

// 0x800434F4
void CGuiScreenProgress::HandleMessage(int message, unsigned int param1, unsigned int param2) {
    CGuiSequencerStep* step;
    if (m_state == 1 || m_state == 2) {
        switch (message) {
        case 0:
        case 2:
        case 4:
        case 11:
            m_phaseTime += param1;
            switch (m_phase) {
            case 0:
                if (m_phaseTime > 750) {
                    m_phase = 2;
                    m_phaseTime = 0;
                    int gain = GetGain(this);
                    if (gain > 0) {
                        fn_8006F3C8(0xE);
                        m_gainDigits->Start(gain, 0);
                    }
                }
                break;
            case 2:
                if (!m_gainDigits->IsSpinning()) {
                    if (GetGain(this) > 0) {
                        fn_8006F474(0xE);
                        fn_8006F3C8(0xD);
                        CGuiSequencer* seq = new CGuiSequencer(this);
                        step = new CGuiSequencerStep(m_congratulations, 500, seq);
                        step->Scale(1.0f, 1.0f, 1.0f, 1.0f);
                        seq->AddStep(step);
                        AddSequencer(seq);
                    }
                    m_phase = 1;
                    m_phaseTime = 0;
                }
                break;
            case 1:
                if (UpdateSequencers()) {
                    m_phase = 3;
                    m_phaseTime = 0;
                    m_gainDigits->Start(0, 0);
                    if (!m_gainAdded) {
                        m_total += m_gain;
                        m_gainAdded = true;
                    }
                    if (m_total > 1000000) {
                        m_total = 1000000;
                    }
                    if (GetGain(this) > 0) {
                        fn_8006F3C8(0xE);
                        m_totalDigits->Start(m_total, 0);
                    }
                    lbl_80269DA4.m_unk24 = m_total;
                }
                break;
            case 3:
                if (!m_totalDigits->IsSpinning()) {
                    if (GetGain(this) > 0) {
                        fn_8006F474(0xE);
                        fn_8006F3C8(0xD);
                    }
                    if (m_newCar && !m_won) {
                        char buf[256];
                        fn_80018AF0(lbl_80269DA4.fn_80017A38(m_total), buf, true, ',');
                        m_nextCarNumber->SetString(0, buf);
                        m_congratulations->SetVisible(true);
                        m_newReward->SetVisible(true);
                        m_wonGame->SetVisible(false);
                        m_nextCarLabel->SetVisible(true);
                        m_nextCarNumber->SetVisible(true);
                        m_menuShown = false;
                        fn_8006F3C8(0xF);
                        CGuiSequencer* seq = new CGuiSequencer(this);
                        step = new CGuiSequencerStep(m_congratulations, 2000, seq);
                        step->Scale(1.0f, 1.0f, 1.0f, 1.0f);
                        seq->AddStep(step);
                        AddSequencer(seq);
                        if (GetRegions() == 6 || lbl_80269DA4.fn_800181DC() == 0x11) {
                            m_phase = 5;
                            m_phaseTime = 0;
                            m_congratulations->SetVisible(false);
                            m_newReward->SetVisible(false);
                            m_wonGame->SetVisible(false);
                            m_rewardMenu->SetVisible(false);
                            if (GetRegions() == 6) {
                                m_unlockedVehicle->SetVisible(true);
                                RewardState() = 1;
                            } else {
                                m_unlockedLocation->SetVisible(true);
                                RewardState() = 2;
                                lbl_80269DA4.m_unk140++;
                            }
                        } else {
                            m_phase = 4;
                            m_phaseTime = 0;
                        }
                    } else if (m_won) {
                        m_congratulations->SetVisible(true);
                        m_wonGame->SetVisible(true);
                        RewardState() = 3;
                        lbl_80269DA4.m_unk140 = 6;
                        for (int i = 0; i < 17; i++) {
                            lbl_80269DA4.SetUnlocked(i, true);
                        }
                        CGuiSequencer* seq = new CGuiSequencer(this);
                        step = new CGuiSequencerStep(m_wonGame, 1500, seq);
                        step->Scale(1.0f, 1.0f, 1.0f, 1.0f);
                        seq->AddStep(step);
                        AddSequencer(seq);
                        m_phase = 6;
                    } else {
                        m_phase = 5;
                        m_phaseTime = 0;
                    }
                }
                break;
            case 4:
                if (UpdateSequencers()) {
                    if (!m_menuShown) {
                        m_congratulations->SetVisible(false);
                        m_newReward->SetVisible(false);
                        m_wonGame->SetVisible(false);
                        m_rewardMenu->SetVisible(true);
                        m_menuShown = true;
                        fn_80032CAC(1);
                    }
                    switch (message) {
                    case 11: {
                        m_rewardMenu->SetVisible(false);
                        fn_80032CAC(0);
                        if (GetSelection(m_menu) == 0) {
                            m_unlockedVehicle->SetVisible(true);
                            m_phase = 5;
                            m_phaseTime = 0;
                            RewardState() = 1;
                        } else {
                            m_unlockedLocation->SetVisible(true);
                            m_phase = 5;
                            m_phaseTime = 0;
                            lbl_80269DA4.m_unk140++;
                            RewardState() = 2;
                        }
                        CGuiSequencer* seq = new CGuiSequencer(this);
                        step = new CGuiSequencerStep(m_unlockedVehicle, 500, seq);
                        step->Scale(1.0f, 1.0f, 1.0f, 1.0f);
                        seq->AddStep(step);
                        AddSequencer(seq);
                        fn_8006F3C8(0);
                        break;
                    }
                    case 2:
                    case 4:
                        fn_8006F3C8(1);
                        break;
                    }
                    m_menu->HandleMessage(message, param1, param2);
                }
                break;
            case 5:
                if (UpdateSequencers()) {
                    char buf[268];
                    int total = lbl_80269DA4.fn_80017968();
                    fn_80018AF0(lbl_80269DA4.fn_80017A38(total) - total, buf, true, ',');
                    m_needNumber->SetString(0, buf);
                    m_needLabel->SetVisible(true);
                    CGuiSequencer* seq = new CGuiSequencer(this);
                    for (int i = 0; i < 6; i++) {
                        step = new CGuiSequencerStep(m_needNumber, 400, seq);
                        step->SetVisible(true);
                        seq->AddStep(step);
                        step = new CGuiSequencerStep(m_needNumber, 200, seq);
                        step->SetVisible(false);
                        seq->AddStep(step);
                    }
                    step = new CGuiSequencerStep(m_needNumber, 400, seq);
                    step->SetVisible(true);
                    seq->AddStep(step);
                    AddSequencer(seq);

                    int cars = lbl_80269DA4.fn_800181DC();
                    if (RewardState() == 1) {
                        cars++;
                    }
                    sprintf(buf, lbl_8027ADAC.GetString(0x12), cars, 17);
                    m_carsNumber->SetString(0, buf);
                    sprintf(buf, lbl_8027ADAC.GetString(0x12), GetRegions(), 6);
                    m_regionsNumber->SetString(0, buf);
                    sprintf(buf, lbl_8027ADAC.GetString(0x12), lbl_80269DA4.fn_800183E0(), 10);
                    m_missionsNumber->SetString(0, buf);

                    m_carsLabel->SetVisible(true);
                    m_carsNumber->SetVisible(true);
                    m_regionsLabel->SetVisible(true);
                    m_regionsNumber->SetVisible(true);
                    m_missionsLabel->SetVisible(true);
                    m_missionsNumber->SetVisible(true);
                    m_carsLabel->Scale(0.0f);
                    m_carsNumber->Scale(0.0f);
                    m_regionsLabel->Scale(0.0f);
                    m_regionsNumber->Scale(0.0f);
                    m_missionsLabel->Scale(0.0f);
                    m_missionsNumber->Scale(0.0f);

                    seq = new CGuiSequencer(this);
                    step = new CGuiSequencerStep(m_carsLabel, 15, seq);
                    step->Scale(0.0f, 1.0f, 0.0f, 1.0f);
                    seq->AddStep(step);
                    step = new CGuiSequencerStep(m_carsNumber, 100, seq);
                    step->Scale(0.0f, 1.25f, 0.0f, 1.25f);
                    fn_80048948(step, 0x13);
                    seq->AddStep(step);
                    step = new CGuiSequencerStep(m_carsNumber, 50, seq);
                    step->Scale(1.25f, 1.0f, 1.25f, 1.0f);
                    seq->AddStep(step);
                    step = new CGuiSequencerStep(m_regionsLabel, 300, seq);
                    step->Scale(0.0f, 0.0f, 0.0f, 0.0f);
                    seq->AddStep(step);
                    step = new CGuiSequencerStep(m_regionsNumber, 300, seq);
                    step->Scale(0.0f, 0.0f, 0.0f, 0.0f);
                    seq->AddStep(step);
                    step = new CGuiSequencerStep(m_regionsLabel, 15, seq);
                    step->Scale(0.0f, 1.0f, 0.0f, 1.0f);
                    seq->AddStep(step);
                    step = new CGuiSequencerStep(m_regionsNumber, 100, seq);
                    step->Scale(0.0f, 1.25f, 0.0f, 1.25f);
                    fn_80048948(step, 0x13);
                    seq->AddStep(step);
                    step = new CGuiSequencerStep(m_regionsNumber, 50, seq);
                    step->Scale(1.25f, 1.0f, 1.25f, 1.0f);
                    seq->AddStep(step);
                    step = new CGuiSequencerStep(m_missionsLabel, 600, seq);
                    step->Scale(0.0f, 0.0f, 0.0f, 0.0f);
                    seq->AddStep(step);
                    step = new CGuiSequencerStep(m_missionsNumber, 600, seq);
                    step->Scale(0.0f, 0.0f, 0.0f, 0.0f);
                    seq->AddStep(step);
                    step = new CGuiSequencerStep(m_missionsLabel, 15, seq);
                    step->Scale(0.0f, 1.0f, 0.0f, 1.0f);
                    seq->AddStep(step);
                    step = new CGuiSequencerStep(m_missionsNumber, 100, seq);
                    step->Scale(0.0f, 1.25f, 0.0f, 1.25f);
                    fn_80048948(step, 0x13);
                    seq->AddStep(step);
                    step = new CGuiSequencerStep(m_missionsNumber, 50, seq);
                    step->Scale(1.25f, 1.0f, 1.25f, 1.0f);
                    seq->AddStep(step);
                    step = new CGuiSequencerStep(m_needNumber, 1500, seq);
                    step->Scale(1.0f, 1.0f, 1.0f, 1.0f);
                    seq->AddStep(step);
                    step = new CGuiSequencerStep(m_needNumber, 2250, seq);
                    step->Scale(1.0f, 1.0f, 1.0f, 1.0f);
                    seq->AddStep(step);
                    AddSequencer(seq);
                    m_phase = 6;
                    m_phaseTime = 0;
                }
                break;
            case 6:
                if (UpdateSequencers()) {
                    m_phase = 7;
                }
                break;
            case 7:
                m_parent->HandleMessage(0x1E, 0xC, 0);
                break;
            }
            break;
        }
    }
    CGuiScreenBackground::HandleMessage(message, param1, param2);
}

// 0x800447B0
void CGuiScreenProgress::Reset() {
    char buf[256];
    *(int*)lbl_80269DA4.m_pad2EC = 0;
    fn_80032CAC(0);
    m_phase = 0;
    m_phaseTime = 0;
    m_gainDigits->Reset();
    m_totalDigits->SetValue(lbl_80269DA4.fn_80017968());
    m_frontPage->SetVisible(true);
    m_page->SetVisible(true);
    m_nextCarLabel->SetVisible(true);
    m_nextCarNumber->SetVisible(true);
    m_needLabel->SetVisible(false);
    m_needNumber->SetVisible(false);
    m_carsLabel->SetVisible(false);
    m_carsNumber->SetVisible(false);
    m_regionsLabel->SetVisible(false);
    m_regionsNumber->SetVisible(false);
    m_missionsLabel->SetVisible(false);
    m_missionsNumber->SetVisible(false);
    m_chooseVehicle->SetVisible(true);
    m_chooseLocation->SetVisible(true);
    m_congratulations->SetVisible(false);
    m_newReward->SetVisible(false);
    m_wonGame->SetVisible(false);
    m_unlockedVehicle->SetVisible(false);
    m_unlockedLocation->SetVisible(false);
    m_rewardMenu->SetVisible(false);
    CGuiScreenBackground::Reset();
    m_newCar = false;
    m_won = false;
    m_total = lbl_80269DA4.fn_80017968();
    if (lbl_80269DA4.fn_80017A8C(0x20000000) && m_total < 999999) {
        m_total = 999999;
    }
    m_gain = GetLastGain();
    int total = m_total + m_gain;
    m_newCar = lbl_80269DA4.fn_80017970(total);
    m_won = total >= 1000000;
    fn_80018AF0(lbl_80269DA4.fn_80017A38(m_total), buf, true, ',');
    m_nextCarNumber->SetString(0, buf);
    if (m_won) {
        m_nextCarLabel->SetVisible(false);
        m_nextCarNumber->SetVisible(false);
    }
}

// 0x80044BB0
void CGuiScreenProgress::Show() {
    m_phase = 0;
    m_phaseTime = 0;
    CGuiScreenBackground::Show();
}

// 0x80044BDC
void CGuiScreenProgress::Hide() {
    CGuiScreenBackground::Hide();
}

// @rename 0x80044BFC __sinit_CGuiScreenProgress_cpp

// (merged from game/CGuiSpinningDigits.cpp)
// @rename 0x80044C38 SetDuration__18CGuiSpinningDigitsFi
