// UNIT-NOTE: the CGuiScreenHighScores TU: .text 0x8003A020-0x8003B100. unk_8003B0C4.cpp
// (0x8003B0C4) is its __sinit and #includes this file.
#include "game/CGuiScreenHighScores.h"
#include "game/CGameSettings.h"
#ifdef PORT
extern "C" void port_LevelSound_Release(void* sound); // game/LevelSound.cpp
#endif

// TODO(header): MSL C library
extern "C" char* strcpy(char* dst, const char* src);
extern "C" int sprintf(char* buf, const char* fmt, ...);
// end TODO(header)

// TODO(header): front-end sound (shared by the screens)
extern "C" void fn_8006F3C8(int sound); // play a front-end sound
// end TODO(header)

// TODO(header): front-end animation/sound object (0x80065EF0, 0x80066C20); meaning unknown
class CUnkFrontEndObj {
public:
    virtual void vf08();
    virtual void vf0C();
    virtual void vf10();
    virtual void vf14();
    virtual void vf18();
    virtual void vf1C();
    virtual void vf20();
    virtual void vf24();
    virtual void vf28();
    virtual void vf2C();
    virtual void vf30();
    virtual void vf34();
    virtual void vf38();
    virtual void Play(); // +0x3C (meaning guessed)
};
extern "C" void fn_80066C20(CUnkFrontEndObj** out, int unk1, int unk2, int unk3);
extern "C" void fn_80065EF0(CUnkFrontEndObj* obj, const char* name);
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

static const int kHighScoresId = 0xA;

// 0x8003A020
CGuiScreenHighScores::CGuiScreenHighScores(Scrooby::Screen* screen, CGuiEntity* parent)
    : CGuiScreenBackground(screen, parent, kHighScoresId) {
    char buf[256];
    m_entry = 0;
    Scrooby::Page* page = m_screen->GetPage("HiScore");
    m_sign = page->GetSprite("mspt_Sign");
    m_sign->SetVisible(true);
    m_nameText = 0;
    m_score = page->GetText("txt_Score");
    m_lrgScore = page->GetText("txt_LrgScore");
    m_lrgScoreVal = page->GetText("txt_LrgScoreVal");
    m_congrats = page->GetText("txt_Congrats");
    m_placed = page->GetText("txt_Placed");
    m_letterFrame = page->GetSprite("LetterFrame");
    m_arrowFrame = page->GetSprite("ArrowFrame");
    m_endFrame = page->GetSprite("EndFrame");
    for (int i = 0; i < 10; i++) {
        sprintf(buf, "Name%d", i + 1);
        m_nameTexts[i] = page->GetText(buf);
        m_nameTexts[i]->SetVisible(true);
        sprintf(buf, "Score%d", i + 1);
        m_scoreTexts[i] = page->GetText(buf);
        m_scoreTexts[i]->SetVisible(true);
    }
}

// 0x8003A288
CGuiScreenHighScores::~CGuiScreenHighScores() {
    delete m_entry;
}

// 0x8003A2F8
// NONMATCHING: reloc names only (jump table label).
void CGuiScreenHighScores::HandleMessage(int message, unsigned int param1, unsigned int param2) {
    if (m_state == 1 || m_state == 2) {
        switch (message) {
        case 0:
            switch (m_hsState) {
            case 0:
                m_timer += param1;
                if (m_timer > 3000) {
                    if (m_newEntry) {
                        m_hsState = 1;
                        m_sign->SetIndex(0);
                        m_letterFrame->SetVisible(true);
                        m_arrowFrame->SetVisible(false);
                        m_endFrame->SetVisible(false);
                        m_congrats->SetVisible(false);
                        m_placed->SetVisible(false);
                        fn_80032CAC(1);
                    } else {
                        m_hsState = 3;
                    }
                    m_timer = 0;
                }
                break;
            case 1:
                if (m_dirty) {
                    if (m_entry->m_row == 3) {
                        if (m_entry->m_col == 0) {
                            m_letterFrame->SetVisible(false);
                            m_arrowFrame->SetVisible(true);
                            m_endFrame->SetVisible(false);
                        } else {
                            m_letterFrame->SetVisible(false);
                            m_arrowFrame->SetVisible(false);
                            m_endFrame->SetVisible(true);
                        }
                    } else {
                        m_letterFrame->SetVisible(true);
                        m_arrowFrame->SetVisible(false);
                        m_endFrame->SetVisible(false);
                    }
                    int pos = m_entry->GetCursorPos();
                    int filler[19]; // frame filler (0x4C of unidentified locals below the cursor position)
#ifdef PORT
                    m_letterFrame->SetTranslation(((CNameEntryPos*)&pos)->x, ((CNameEntryPos*)&pos)->y);
#else
                    m_letterFrame->SetPosition(((CNameEntryPos*)&pos)->x, ((CNameEntryPos*)&pos)->y);
#endif
                    m_dirty = false;
                }
                break;
            case 2:
                m_timer += param1;
                if (m_timer > 3000) {
                    m_hsState = 3;
                }
                break;
            case 3:
                if (lbl_80269DA4.fn_80017968() >= 1000000) {
                    m_parent->HandleMessage(0x1E, 0xC, 0);
                } else {
                    m_parent->HandleMessage(0x1E, 0xB, 0);
                }
                break;
            }
            break;
        case 11:
            if (m_hsState == 1) {
                if (m_entry->m_row == 3 && m_entry->m_col == 1) {
                    fn_8006F3C8(7);
                    lbl_80269DA4.fn_80017FFC(m_names, m_scores);
                    m_hsState = 2;
                    m_timer = 0;
                    m_sign->SetIndex(1);
                    m_letterFrame->SetVisible(false);
                    m_arrowFrame->SetVisible(false);
                    m_endFrame->SetVisible(false);
                    m_score->SetVisible(false);
                    m_lrgScore->SetVisible(true);
                    m_lrgScoreVal->SetVisible(true);
                    m_congrats->SetVisible(false);
                    m_placed->SetVisible(false);
                    fn_80032CAC(0);
                } else if (m_entry->m_row == 3 && m_entry->m_col == 0) {
                    fn_8006F3C8(0xA);
                    if (m_entry->Select()) {
                        m_nameText->SetString(0, m_entry->m_name);
                        char* name = m_entry->m_name;
                        strcpy(m_names[m_rank], name);
                    }
                } else {
                    fn_8006F3C8(9);
                    if (m_entry->Select()) {
                        m_nameText->SetString(0, m_entry->m_name);
                        char* name = m_entry->m_name;
                        strcpy(m_names[m_rank], name);
                        m_dirty = true;
                    }
                }
            }
            break;
        case 2:
            if (m_hsState == 1) {
                fn_8006F3C8(1);
                m_entry->MoveUp();
                m_dirty = true;
            }
            break;
        case 4:
            if (m_hsState == 1) {
                fn_8006F3C8(1);
                m_entry->MoveLeft();
                m_dirty = true;
            }
            break;
        case 5:
            if (m_hsState == 1) {
                fn_8006F3C8(1);
                m_entry->MoveRight();
                m_dirty = true;
            }
            break;
        case 3:
            if (m_hsState == 1) {
                fn_8006F3C8(1);
                m_entry->MoveDown();
                m_dirty = true;
            }
            break;
        }
    }
    CGuiScreenBackground::HandleMessage(message, param1, param2);
}

// 0x8003A9B8
void CGuiScreenHighScores::Reset() {
    char placed[256];
    char place[12];
    char number[256];
    char text[256];
    char scoreBuf[256];
    fn_80032CAC(0);
    m_entry = new CNameEntry();
    m_dirty = true;
    m_entry->m_maxLen = 3;
    int newScore = lbl_80269DA4.m_unk1C;
    int score = newScore;
    lbl_80269DA4.fn_80017F80(m_names, m_scores);
    for (m_rank = 10; newScore > m_scores[m_rank - 1] && m_rank > 0; m_rank--) {
    }
    if (m_rank < 10) {
        m_newEntry = true;
        m_nameText = m_nameTexts[m_rank];
        for (int i = 9; i > m_rank; i--) {
            strcpy(m_names[i], m_names[i - 1]);
            m_scores[i] = m_scores[i - 1];
        }
        strcpy(m_names[m_rank], lbl_80269DA4.m_name);
        m_scores[m_rank] = newScore;
        FormatPlace(m_rank + 1, place);
        sprintf(placed, lbl_8027ADAC.GetString(0x26), place);
        m_placed->SetString(0, placed);
    } else {
        m_newEntry = false;
        m_nameText = 0;
    }
    for (int i = 0; i < 10; i++) {
        m_nameTexts[i]->SetString(0, m_names[i]);
        fn_80018AF0(m_scores[i], number, true, ',');
        m_scoreTexts[i]->SetString(0, number);
    }
    m_hsState = 0;
    m_timer = 0;
    m_sign->SetIndex(1);
    fn_80018AF0(score, scoreBuf, true, ',');
    sprintf(text, lbl_8027ADAC.GetString(0x27), scoreBuf);
    m_score->SetString(0, text);
    m_score->SetVisible(m_newEntry);
    fn_80018AF0(score, text, true, ',');
    m_lrgScoreVal->SetString(0, text);
    m_lrgScoreVal->SetVisible(!m_newEntry);
    m_lrgScore->SetVisible(!m_newEntry);
    m_congrats->SetVisible(m_newEntry);
    m_placed->SetVisible(m_newEntry);
    m_letterFrame->SetVisible(false);
    m_arrowFrame->SetVisible(false);
    m_endFrame->SetVisible(false);
    m_dirty = true;
    CUnkFrontEndObj* obj = 0;
    int unused[1]; // stand-in: the target keeps 4 more bytes of stack below obj
    fn_80066C20(&obj, 0, 0, 0);
    if (m_rank == 0) {
        fn_80065EF0(obj, "High");
    } else if (m_rank < 10) {
        fn_80065EF0(obj, "Top10");
    }
#ifdef PORT
    // obj is the LevelSound singleton; CW slot 0x3C of its vtable is LevelSound::Release, which
    // GCC's layout (three bases, two destructor slots) puts elsewhere.
    port_LevelSound_Release(obj);
#else
    obj->Play();
#endif
    CGuiScreenBackground::Reset();
}

// 0x8003ADF0
void CGuiScreenHighScores::Show() {
    CGuiScreenBackground::Show();
}

// 0x8003AE10
void CGuiScreenHighScores::Hide() {
    delete m_entry;
    m_entry = 0;
    CGuiScreenBackground::Hide();
}

// 0x8003AE54
Scrooby::Drawable* CGuiScreenHighScores::GetTitle() {
    return m_screen->GetPage("HiScore")->GetSprite("HiTxt");
}

// 0x8003AEAC
void CGuiScreenHighScores::FormatPlace(int place, char* out) {
    if (lbl_80269DA4.GetLanguage() == 3) {
        char suffix[12];
        if (place % 100 >= 10 && place % 100 <= 20) {
            strcpy(suffix, "\xE8me");
        } else if (place % 10 == 1) {
            strcpy(suffix, "er");
        } else if (place % 10 == 2) {
            strcpy(suffix, "\xE8me");
        } else if (place % 10 == 3) {
            strcpy(suffix, "\xE8me");
        } else {
            strcpy(suffix, "\xE8me");
        }
        sprintf(out, "%d%s", place, suffix);
    } else if (lbl_80269DA4.GetLanguage() != 0) {
        sprintf(out, "%d.", place);
    } else {
        char suffix[12];
        if (place % 100 >= 10 && place % 100 <= 20) {
            strcpy(suffix, "th");
        } else if (place % 10 == 1) {
            strcpy(suffix, "st");
        } else if (place % 10 == 2) {
            strcpy(suffix, "nd");
        } else if (place % 10 == 3) {
            strcpy(suffix, "rd");
        } else {
            strcpy(suffix, "th");
        }
        sprintf(out, "%d%s", place, suffix);
    }
}

// CNameEntry (another unit; named here so the calls compare by name)
// @rename 0x8004B278 __ct__10CNameEntryFv
// @rename 0x8004B3C0 __dt__10CNameEntryFv
// @rename 0x8004B414 MoveLeft__10CNameEntryFv
// @rename 0x8004B4B8 MoveUp__10CNameEntryFv
// @rename 0x8004B548 MoveDown__10CNameEntryFv
// @rename 0x8004B5D8 MoveRight__10CNameEntryFv
// @rename 0x8004B668 GetCursorPos__10CNameEntryFv
// @rename 0x8004B6B8 Select__10CNameEntryFv

// (merged from game/unk_8003B0C4.cpp)
// @rename 0x8003B0C4 __sinit_CGuiScreenHighScores_cpp
