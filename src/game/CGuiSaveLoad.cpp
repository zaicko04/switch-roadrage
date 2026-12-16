// The CGuiSaveLoad TU: .text 0x8002CCF4-0x800320B4, .data 0x80208368-0x80208588, .sdata
// 0x802A0E10-0x802A0E40, .sdata2 0x802A9DF0-0x802A9DF8, .bss 0x8027B388.
// UNIT-NOTE: game/unk_80031E50.cpp (0x80031E50, the __sinit) and the first two functions of the
// provisional game/CGuiScreen.cpp unit (0x80031E8C std::list<CMemoryCardEntry>::insert, 0x80031F78 the
// std::list copy constructor; weak, emitted after the __sinit) belong to this TU.
#include "game/CGuiSaveLoad.h"

extern "C" int sprintf(char* buf, const char* fmt, ...);
extern "C" char* strcpy(char* dst, const char* src);
extern "C" unsigned int strlen(const char* s);
extern "C" char* fn_80100E48(char* dst, const char* src);                // strcat
extern "C" int fn_80100C98(const char* a, const char* b, unsigned int n); // strncmp

extern "C" void fn_8006F3C8(int sound); // play a front-end sound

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

// Formats message line `line`: the highlighted line gets the highlight number or text.
#define FORMAT_LINE(buf, fmt, line)                           \
    if (m_highlightLine == line) {                            \
        if (m_highlightNum != -1) {                           \
            sprintf(buf, fmt, m_highlightNum);                \
        } else {                                              \
            sprintf(buf, fmt, m_highlightText);               \
        }                                                     \
    } else {                                                  \
        strcpy(buf, fmt);                                     \
    }
#define FORMAT_LINE_N(buf, fmt, line)                         \
    if (m_highlightLine == line) {                            \
        int num;                                              \
        if ((num = m_highlightNum) != -1) {                                      \
            sprintf(buf, fmt, num);                           \
        } else {                                              \
            sprintf(buf, fmt, m_highlightText);               \
        }                                                     \
    } else {                                                  \
        strcpy(buf, fmt);                                     \
    }

// 0x8002CCF4
CGuiSaveLoad::CGuiSaveLoad(CGuiEntity* parent, Scrooby::Page* page, CGuiSaveLoadCallback* callback)
    : m_parent(parent), m_page(page), m_callback(callback) {
    char name[264];
    ClearHighlight();
    m_state = 0;
    m_timer = 0;
    m_deviceNames = 0;
    m_title = m_page->GetSprite("mspt_Title");
    m_backSign = m_page->GetSprite("spt_BackSign");
    m_backFrame = m_page->GetSprite("spt_BackFrame");
    m_backBottom = m_page->GetSprite("spt_BackBottom");
    for (int i = 0; i < 5; i++) {
        sprintf(name, "txt_Game%d", i);
        m_gameTexts[i] = m_page->GetText(name);
        sprintf(name, "txt_Game%d_Aux", i);
        m_gameAuxTexts[i] = m_page->GetText(name);
        sprintf(name, "txt_Dev%d", i);
        m_devTexts[i] = m_page->GetText(name);
    }
    m_up = m_page->GetSprite("spt_Up");
    m_down = m_page->GetSprite("spt_Down");
    m_upAux = m_page->GetSprite("spt_Up_Aux");
    m_downAux = m_page->GetSprite("spt_Down_Aux");
    m_saveName = m_page->GetText("txt_SaveName");
    m_letterFrame = m_page->GetSprite("LettersF");
    m_arrowFrame = m_page->GetSprite("ArwF");
    m_endFrame = m_page->GetSprite("EndF");
    m_letters = m_page->GetSprite("A_Z");
    m_messages[0] = m_page->GetText("txt_Message1");
    m_messages[1] = m_page->GetText("txt_Message2");
    m_messages[2] = m_page->GetText("txt_Message3");
    m_retry = m_page->GetGroup("grp_Retry");
    m_retryAux = m_page->GetGroup("grp_RetryAux");
    m_skip = m_page->GetGroup("grp_Skip");
    m_accept = m_page->GetGroup("grp_Accept");
    m_dontSave = m_page->GetGroup("grp_DontSave");
    m_delete = m_page->GetGroup("grp_Delete");
    m_back = m_page->GetGroup("grp_Back");
    m_backAux = m_page->GetGroup("grp_BackAux");
    m_warnings[0] = m_page->GetText("txt_Warning1");
    m_warnings[1] = m_page->GetText("txt_Warning2");
    HideAll();
    m_menu = new CGuiMenuScroll(parent);
    m_nameEntry = new CNameEntry;
    m_cursorDirty = false;
    m_nameEntry->m_maxLen = 12;
}

// 0x8002D134
CGuiSaveLoad::~CGuiSaveLoad() {
    delete m_menu;
    delete m_nameEntry;
}

// 0x8002D1B8
void CGuiSaveLoad::ShowIdle(bool load, bool hideFrame) {
    m_state = 14;
    HideAll();
    if (!hideFrame) {
        m_backSign->SetVisible(true);
        m_backFrame->SetVisible(true);
        m_backBottom->SetVisible(true);
        m_title->SetVisible(true);
    }
    m_title->SetIndex(load ? 0 : 1);
}

// 0x8002D2B4
// NONMATCHING: frame 0x28 smaller and this/cards registers swapped; the code is otherwise
// identical (probably std::list inlines with locals that include/msl/list does not reproduce).
void CGuiSaveLoad::ShowCards(const std::list<CMemoryCardInfo>& cards) {
    m_state = 1;
    HideAll();
    if (cards.size() == 0) {
        m_menu->Clear();
        m_gameTexts[0]->SetString(0, lbl_8027ADAC.GetString(0x34));
        m_gameTexts[1]->SetString(0, lbl_8027ADAC.GetString(0x35));
        m_gameTexts[2]->SetString(0, lbl_8027ADAC.GetString(0x36));
        for (int i = 3; i < 5; i++) {
            m_gameTexts[i]->SetString(0, "");
        }
    } else {
        m_gameTexts[0]->SetString(0, lbl_8027ADAC.GetString(0x28));
        int selection = m_menu->m_selection;
        int count = m_menu->m_strings.m_count;
        m_menu->Clear();
        for (int i = 1; i < 5; i++) {
            m_menu->AddText(m_gameTexts[i]);
        }
        std::list<CMemoryCardInfo>& list = (std::list<CMemoryCardInfo>&)cards;
        for (std::list<CMemoryCardInfo>::iterator it = list.begin(); it != list.end(); ++it) {
            m_menu->AddString(it->GetName(), !it->m_corrupt);
        }
        m_menu->SetArrows(m_up, m_down);
        m_menu->m_centred = 1;
        if (count != m_menu->m_strings.m_count) {
            m_menu->SetSelection(0);
        } else {
            m_menu->SetSelection(selection);
        }
    }
    m_backSign->SetVisible(true);
    m_backFrame->SetVisible(true);
    m_backBottom->SetVisible(true);
    m_messages[0]->SetVisible(false);
    m_messages[1]->SetVisible(false);
    m_messages[2]->SetVisible(false);
    m_accept->SetVisible(!cards.empty());
    m_dontSave->SetVisible(true);
    m_delete->SetVisible(false);
    m_back->SetVisible(false);
    m_backAux->SetVisible(false);
    m_retry->SetVisible(cards.empty());
    m_retryAux->SetVisible(false);
    m_skip->SetVisible(false);
    m_warnings[0]->SetVisible(false);
    m_warnings[1]->SetVisible(false);
    m_title->SetVisible(true);
    m_title->SetIndex(0);
    for (int i = 0; i < 5; i++) {
        m_gameTexts[i]->SetVisible(true);
    }
}

// 0x8002D76C
void CGuiSaveLoad::ShowLoadList(const std::list<CMemoryCardEntry>& files, bool force) {
    std::list<CMemoryCardEntry> list(files);
    m_state = 2;
    HideAll();
    m_showDevices = false;
    int first = 0;
    CMemoryCardInfo last;
    if (list.size() == 0 && !force) {
        m_gameTexts[0]->SetString(0, lbl_8027ADAC.GetString(0x34));
        m_gameTexts[1]->SetString(0, lbl_8027ADAC.GetString(0x35));
        m_gameTexts[2]->SetString(0, lbl_8027ADAC.GetString(0x36));
        first = 3;
    } else {
        m_showDevices = true;
        int numA = 0;
        int numB = 0;
        for (std::list<CMemoryCardEntry>::iterator it = list.begin(); it != list.end(); ++it) {
            if (it->m_info.m_slot == 1) {
                numA++;
            } else if (it->m_info.m_slot == 2) {
                numB++;
            }
        }
        if (numA == 0) {
            char buf[256];
            sprintf(buf, lbl_8027ADAC.GetString(0x80));
            CMemoryCardInfo info(-1, 1, buf);
            sprintf(buf, lbl_8027ADAC.GetString(0x7F));
            CMemoryCardEntry entry(info, buf);
            list.push_front(entry);
        }
        if (numB == 0) {
            char buf[256];
            sprintf(buf, lbl_8027ADAC.GetString(0x81));
            CMemoryCardInfo info(-1, 2, buf);
            sprintf(buf, lbl_8027ADAC.GetString(0x7F));
            CMemoryCardEntry entry(info, buf);
            list.push_back(entry);
        }
        if (m_showDevices) {
            m_numDeviceNames = list.size();
            m_deviceNames = new char*[list.size()];
            last = CMemoryCardInfo();
            int i = 0;
            for (std::list<CMemoryCardEntry>::iterator it = list.begin(); it != list.end(); ++it, i++) {
                CMemoryCardEntry& entry = *it;
                if (!(last == entry.m_info)) {
                    if (entry.m_info.m_slot == 1) {
                        m_deviceNames[i] = new char[strlen(lbl_8027ADAC.GetString(0x80)) + 2];
                    } else {
                        m_deviceNames[i] = new char[strlen(lbl_8027ADAC.GetString(0x80)) + 2];
                    }
                    strcpy(m_deviceNames[i], entry.m_info.m_slot == 1 ? lbl_8027ADAC.GetString(0x80)
                                                                      : lbl_8027ADAC.GetString(0x81));
                    fn_80100E48(m_deviceNames[i], ":");
                    last = entry.m_info;
                } else {
                    m_deviceNames[i] = 0;
                }
            }
        }
    }
    int selection = m_menu->m_selection;
    int count = m_menu->m_strings.m_count;
    m_menu->Clear();
    if (m_showDevices) {
        m_menu->SetArrows(m_upAux, m_downAux);
        m_menu->m_centred = 0;
    } else {
        m_menu->SetArrows(m_up, m_down);
        m_menu->m_centred = 1;
    }
    for (int i = first; i < 5; i++) {
        m_menu->AddText(m_showDevices ? m_gameAuxTexts[i] : m_gameTexts[i]);
    }
    m_menu->AddString(lbl_8027ADAC.GetString(0x51), true);
    if (list.size() != 0 || force) {
        for (std::list<CMemoryCardEntry>::iterator it = list.begin(); it != list.end(); ++it) {
            CMemoryCardEntry& entry = *it;
            if (fn_80100C98(entry.m_name, lbl_8027ADAC.GetString(0x7F), 12) == 0) {
                m_menu->AddString(lbl_8027ADAC.GetString(0x7F), false);
            } else {
                m_menu->AddString(entry.m_name, true);
            }
        }
    }
    if (count != m_menu->m_strings.m_count) {
        m_menu->SetSelection(0);
    } else {
        m_menu->SetSelection(selection);
    }
    m_backSign->SetVisible(true);
    m_backFrame->SetVisible(true);
    m_backBottom->SetVisible(true);
    m_messages[0]->SetVisible(false);
    m_messages[1]->SetVisible(false);
    m_messages[2]->SetVisible(false);
    m_accept->SetVisible(true);
    m_dontSave->SetVisible(false);
    m_delete->SetVisible(true);
    m_back->SetVisible(false);
    m_backAux->SetVisible(true);
    m_retry->SetVisible(false);
    m_retryAux->SetVisible(files.size() == 0 && !force);
    m_skip->SetVisible(false);
    m_warnings[0]->SetVisible(false);
    m_warnings[1]->SetVisible(false);
    m_title->SetVisible(true);
    m_title->SetIndex(1);
    for (int i = 0; i < 5; i++) {
        if (m_showDevices) {
            m_gameTexts[i]->SetVisible(false);
            m_gameAuxTexts[i]->SetVisible(true);
            m_devTexts[i]->SetVisible(true);
        } else {
            m_gameTexts[i]->SetVisible(true);
            m_gameAuxTexts[i]->SetVisible(false);
            m_devTexts[i]->SetVisible(false);
        }
    }
    if (m_showDevices) {
        m_up->SetVisible(false);
        m_down->SetVisible(false);
    } else {
        m_upAux->SetVisible(false);
        m_downAux->SetVisible(false);
    }
}

// 0x8002E130
void CGuiSaveLoad::ShowSaveList(const std::list<CMemoryCardEntry>& files) {
    int unused[4]; // frame filler (16 bytes of unidentified inline temps)
    m_state = 3;
    HideAll();
    m_menu->Clear();
    m_menu->SetArrows(m_up, m_down);
    m_menu->m_centred = 1;
    for (int i = 0; i < 5; i++) {
        m_menu->AddText(m_gameTexts[i]);
    }
    if (files.size() < 0x7F) {
        m_menu->AddString(lbl_8027ADAC.GetString(0x37), true);
    }
    std::list<CMemoryCardEntry>& list = (std::list<CMemoryCardEntry>&)files;
    for (std::list<CMemoryCardEntry>::iterator it = list.begin(); it != list.end(); ++it) {
        m_menu->AddString(it->m_name, true);
    }
    m_full = files.size() == 0x7F;
    m_backSign->SetVisible(true);
    m_backFrame->SetVisible(true);
    m_backBottom->SetVisible(true);
    m_messages[0]->SetVisible(false);
    m_messages[1]->SetVisible(false);
    m_messages[2]->SetVisible(false);
    m_accept->SetVisible(true);
    m_dontSave->SetVisible(false);
    m_delete->SetVisible(true);
    m_back->SetVisible(false);
    m_backAux->SetVisible(true);
    m_retry->SetVisible(false);
    m_retryAux->SetVisible(false);
    m_skip->SetVisible(false);
    m_warnings[0]->SetVisible(false);
    m_warnings[1]->SetVisible(false);
    m_title->SetVisible(true);
    m_title->SetIndex(0);
    for (int i = 0; i < 5; i++) {
        m_gameTexts[i]->SetVisible(true);
        m_gameAuxTexts[i]->SetVisible(false);
        m_devTexts[i]->SetVisible(false);
    }
}

// 0x8002E524
void CGuiSaveLoad::ShowNameEntry(const char* name) {
    m_state = 4;
    HideAll();
    m_backSign->SetVisible(true);
    m_backFrame->SetVisible(true);
    m_backBottom->SetVisible(true);
    m_saveName->SetVisible(true);
    m_saveName->SetString(0, name);
    m_saveName->SetColour(tColour(0xFF000000));
    m_endFrame->SetVisible(true);
    m_letters->SetVisible(true);
    m_messages[0]->SetVisible(false);
    m_messages[1]->SetVisible(false);
    m_messages[2]->SetVisible(false);
    m_accept->SetVisible(true);
    m_dontSave->SetVisible(false);
    m_delete->SetVisible(false);
    m_back->SetVisible(true);
    m_backAux->SetVisible(false);
    m_retry->SetVisible(false);
    m_retryAux->SetVisible(false);
    m_skip->SetVisible(false);
    m_warnings[0]->SetVisible(false);
    m_warnings[1]->SetVisible(false);
    m_title->SetVisible(true);
    m_title->SetIndex(0);
    m_nameEntry->SetName(name);
    m_cursorDirty = true;
    m_clearName = true;
}

// 0x8002E858
// NONMATCHING: the selectFirst/option2 parameters get each other's saved registers.
void CGuiSaveLoad::ShowChoice(const char* line1, const char* line2, const char* line3,
                              bool selectFirst, bool load, bool option1, bool option2) {
    char buf[256];
    int unused; // never used; keeps the original stack layout
    m_state = 5;
    HideAll();
    m_menu->Clear();
    for (int i = 0; i < 5; i++) {
        m_gameTexts[i]->SetVisible(true);
    }
    FORMAT_LINE(buf, line1, 1)
    m_gameTexts[0]->SetString(0, buf);
    FORMAT_LINE(buf, line2, 2)
    m_gameTexts[1]->SetString(0, buf);
    FORMAT_LINE(buf, line3, 3)
    m_gameTexts[2]->SetString(0, buf);
    m_menu->AddText(m_gameTexts[3]);
    m_menu->AddText(m_gameTexts[4]);
    if (option1) {
        sprintf(buf, lbl_8027ADAC.GetString(0x7C), m_highlightText);
        m_menu->AddString(buf, true);
    } else {
        m_menu->AddString(lbl_8027ADAC.GetString(0x78), true);
    }
    if (option2) {
        sprintf(buf, lbl_8027ADAC.GetString(0x7C), m_highlightText);
        m_menu->AddString(buf, true);
    } else {
        m_menu->AddString(lbl_8027ADAC.GetString(0x79), true);
    }
    m_menu->SetArrows(m_up, m_down);
    m_menu->m_centred = 1;
    m_menu->SetSelection(selectFirst ? 0 : 1);
    m_backSign->SetVisible(true);
    m_backFrame->SetVisible(true);
    m_backBottom->SetVisible(true);
    m_messages[0]->SetVisible(false);
    m_messages[1]->SetVisible(false);
    m_messages[2]->SetVisible(false);
    m_accept->SetVisible(true);
    m_dontSave->SetVisible(false);
    m_delete->SetVisible(false);
    m_back->SetVisible(false);
    m_backAux->SetVisible(false);
    m_retry->SetVisible(false);
    m_retryAux->SetVisible(false);
    m_skip->SetVisible(false);
    m_warnings[0]->SetVisible(false);
    m_warnings[1]->SetVisible(false);
    m_title->SetVisible(true);
    m_title->SetIndex(load ? 0 : 1);
}

// 0x8002EDE0
void CGuiSaveLoad::ShowOverwrite3(const char* line1, const char* line2, const char* line3, bool load) {
    char buf[256];
    int unused; // never used; keeps the original stack layout
    m_state = 6;
    HideAll();
    m_menu->Clear();
    for (int i = 0; i < 5; i++) {
        m_gameTexts[i]->SetVisible(true);
    }
    FORMAT_LINE(buf, line1, 1)
    m_gameTexts[0]->SetString(0, buf);
    FORMAT_LINE(buf, line2, 2)
    m_gameTexts[1]->SetString(0, buf);
    FORMAT_LINE(buf, line3, 3)
    m_gameTexts[2]->SetString(0, buf);
    m_menu->AddText(m_gameTexts[3]);
    m_menu->AddText(m_gameTexts[4]);
    m_menu->AddString(lbl_8027ADAC.GetString(0x7B), true);
    sprintf(buf, lbl_8027ADAC.GetString(0x7C), m_highlightText);
    m_menu->AddString(buf, true);
    m_menu->AddString(lbl_8027ADAC.GetString(0x7E), true);
    m_menu->SetArrows(m_up, m_down);
    m_menu->m_centred = 1;
    m_menu->SetSelection(0);
    m_backSign->SetVisible(true);
    m_backFrame->SetVisible(true);
    m_backBottom->SetVisible(true);
    m_messages[0]->SetVisible(false);
    m_messages[1]->SetVisible(false);
    m_messages[2]->SetVisible(false);
    m_accept->SetVisible(true);
    m_dontSave->SetVisible(false);
    m_delete->SetVisible(false);
    m_back->SetVisible(false);
    m_backAux->SetVisible(false);
    m_retry->SetVisible(false);
    m_retryAux->SetVisible(false);
    m_skip->SetVisible(false);
    m_warnings[0]->SetVisible(false);
    m_warnings[1]->SetVisible(false);
    m_upAux->SetVisible(false);
    m_downAux->SetVisible(false);
    m_title->SetVisible(true);
    m_title->SetIndex(load ? 0 : 1);
}

// 0x8002F334
void CGuiSaveLoad::ShowOverwrite2(const char* line1, const char* line2, const char* line3, bool load) {
    char buf[256];
    int unused; // never used; keeps the original stack layout
    m_state = 6;
    HideAll();
    m_menu->Clear();
    for (int i = 0; i < 5; i++) {
        m_gameTexts[i]->SetVisible(true);
    }
    FORMAT_LINE(buf, line1, 1)
    m_gameTexts[0]->SetString(0, buf);
    FORMAT_LINE(buf, line2, 2)
    m_gameTexts[1]->SetString(0, buf);
    FORMAT_LINE(buf, line3, 3)
    m_gameTexts[2]->SetString(0, buf);
    m_menu->AddText(m_gameTexts[3]);
    m_menu->AddText(m_gameTexts[4]);
    m_menu->AddString(lbl_8027ADAC.GetString(0x7B), true);
    sprintf(buf, lbl_8027ADAC.GetString(0x7C), m_highlightText);
    m_menu->AddString(buf, true);
    m_menu->SetArrows(m_up, m_down);
    m_menu->m_centred = 1;
    m_menu->SetSelection(0);
    m_backSign->SetVisible(true);
    m_backFrame->SetVisible(true);
    m_backBottom->SetVisible(true);
    m_messages[0]->SetVisible(false);
    m_messages[1]->SetVisible(false);
    m_messages[2]->SetVisible(false);
    m_accept->SetVisible(true);
    m_dontSave->SetVisible(false);
    m_delete->SetVisible(false);
    m_back->SetVisible(false);
    m_backAux->SetVisible(false);
    m_retry->SetVisible(false);
    m_retryAux->SetVisible(false);
    m_skip->SetVisible(false);
    m_warnings[0]->SetVisible(false);
    m_warnings[1]->SetVisible(false);
    m_title->SetVisible(true);
    m_title->SetIndex(load ? 0 : 1);
}

// 0x8002F820
void CGuiSaveLoad::ShowNoCard(bool load) {
    char buf[256];
    m_state = 7;
    HideAll();
    m_backSign->SetVisible(true);
    m_backFrame->SetVisible(true);
    m_backBottom->SetVisible(true);
    m_saveName->SetVisible(false);
    m_saveName->SetColour(tColour(0xFF000000));
    m_endFrame->SetVisible(false);
    m_letters->SetVisible(false);
    m_messages[0]->SetVisible(true);
    m_messages[1]->SetVisible(true);
    m_messages[2]->SetVisible(true);
    m_warnings[0]->SetVisible(true);
    m_warnings[1]->SetVisible(true);
    FORMAT_LINE(buf, load ? lbl_8027ADAC.GetString(0x3D) : lbl_8027ADAC.GetString(0x3B), 1)
    m_messages[0]->SetString(0, buf);
    FORMAT_LINE(buf, load ? lbl_8027ADAC.GetString(0x3E) : lbl_8027ADAC.GetString(0x3C), 2)
    m_messages[1]->SetString(0, buf);
    m_messages[2]->SetString(0, "");
    m_warnings[0]->SetString(0, load ? lbl_8027ADAC.GetString(0x41) : lbl_8027ADAC.GetString(0x3F));
    m_warnings[1]->SetString(0, load ? lbl_8027ADAC.GetString(0x42) : lbl_8027ADAC.GetString(0x40));
    m_title->SetVisible(true);
    m_title->SetIndex(0);
}

// 0x8002FCC4
void CGuiSaveLoad::ShowFormatting() {
    char buf[256];
    m_state = 8;
    HideAll();
    m_backSign->SetVisible(true);
    m_backFrame->SetVisible(true);
    m_backBottom->SetVisible(true);
    m_saveName->SetVisible(false);
    m_saveName->SetColour(tColour(0xFF000000));
    m_endFrame->SetVisible(false);
    m_letters->SetVisible(false);
    m_messages[0]->SetVisible(true);
    m_messages[1]->SetVisible(true);
    m_messages[2]->SetVisible(true);
    m_warnings[0]->SetVisible(true);
    m_warnings[1]->SetVisible(true);
    FORMAT_LINE_N(buf, lbl_8027ADAC.GetString(0x57), 1)
    m_messages[0]->SetString(0, buf);
    FORMAT_LINE_N(buf, lbl_8027ADAC.GetString(0x58), 2)
    m_messages[1]->SetString(0, buf);
    m_messages[2]->SetString(0, "");
    m_warnings[0]->SetString(0, lbl_8027ADAC.GetString(0x59));
    m_warnings[1]->SetString(0, lbl_8027ADAC.GetString(0x5A));
    m_title->SetVisible(true);
    m_title->SetIndex(1);
}

// 0x80030074
void CGuiSaveLoad::ShowSaving(bool load) {
    char buf[256];
    m_state = 9;
    HideAll();
    m_backSign->SetVisible(true);
    m_backFrame->SetVisible(true);
    m_backBottom->SetVisible(true);
    m_saveName->SetVisible(false);
    m_saveName->SetColour(tColour(0xFF000000));
    m_endFrame->SetVisible(false);
    m_letters->SetVisible(false);
    m_messages[0]->SetVisible(true);
    m_messages[1]->SetVisible(true);
    m_messages[2]->SetVisible(true);
    m_warnings[0]->SetVisible(true);
    m_warnings[1]->SetVisible(true);
    FORMAT_LINE_N(buf, lbl_8027ADAC.GetString(0x2C), 1)
    m_messages[0]->SetString(0, buf);
    FORMAT_LINE_N(buf, lbl_8027ADAC.GetString(0x2D), 2)
    m_messages[1]->SetString(0, buf);
    m_messages[2]->SetString(0, "");
    m_warnings[0]->SetString(0, lbl_8027ADAC.GetString(0x3F));
    m_warnings[1]->SetString(0, lbl_8027ADAC.GetString(0x40));
    m_title->SetVisible(true);
    m_title->SetIndex(load ? 0 : 1);
}

// 0x80030440
void CGuiSaveLoad::ShowFormatPrompt(bool load) {
    m_state = 10;
    HideAll();
    m_backSign->SetVisible(true);
    m_backFrame->SetVisible(true);
    m_backBottom->SetVisible(true);
    m_saveName->SetVisible(false);
    m_saveName->SetColour(tColour(0xFF000000));
    m_endFrame->SetVisible(false);
    m_letters->SetVisible(false);
    m_messages[0]->SetVisible(true);
    m_messages[1]->SetVisible(true);
    m_warnings[0]->SetVisible(true);
    m_warnings[1]->SetVisible(true);
    m_messages[0]->SetString(0, lbl_8027ADAC.GetString(0x5D));
    m_messages[1]->SetString(0, "");
    m_messages[2]->SetString(0, "");
    m_warnings[0]->SetString(0, lbl_8027ADAC.GetString(0x59));
    m_warnings[1]->SetString(0, lbl_8027ADAC.GetString(0x5A));
    m_title->SetVisible(true);
    m_title->SetIndex(load ? 0 : 1);
}

// 0x800306F0
void CGuiSaveLoad::ShowWait(bool load) {
    m_state = 11;
    HideAll();
    m_backSign->SetVisible(true);
    m_backFrame->SetVisible(true);
    m_backBottom->SetVisible(true);
    m_saveName->SetVisible(false);
    m_saveName->SetColour(tColour(0xFF000000));
    m_endFrame->SetVisible(false);
    m_letters->SetVisible(false);
    m_messages[0]->SetVisible(true);
    m_messages[1]->SetVisible(false);
    m_messages[2]->SetVisible(false);
    m_warnings[0]->SetVisible(false);
    m_warnings[1]->SetVisible(false);
    m_messages[0]->SetString(0, lbl_8027ADAC.GetString(0x7A));
    m_title->SetVisible(true);
    m_title->SetIndex(load ? 0 : 1);
}

// 0x8003092C
void CGuiSaveLoad::ShowMessage(const char* line1, const char* line2, const char* line3, bool load) {
    char buf[256];
    m_state = 12;
    HideAll();
    m_backSign->SetVisible(true);
    m_backFrame->SetVisible(true);
    m_backBottom->SetVisible(true);
    m_saveName->SetVisible(false);
    m_saveName->SetColour(tColour(0xFF000000));
    m_endFrame->SetVisible(false);
    m_letters->SetVisible(false);
    m_warnings[0]->SetVisible(false);
    m_warnings[1]->SetVisible(false);
    m_messages[0]->SetVisible(true);
    m_messages[1]->SetVisible(true);
    m_messages[2]->SetVisible(true);
    FORMAT_LINE(buf, line1, 1)
    m_messages[0]->SetString(0, buf);
    FORMAT_LINE(buf, line2, 2)
    m_messages[1]->SetString(0, buf);
    FORMAT_LINE(buf, line3, 3)
    m_messages[2]->SetString(0, buf);
    m_accept->SetVisible(true);
    m_dontSave->SetVisible(false);
    m_delete->SetVisible(false);
    m_back->SetVisible(false);
    m_backAux->SetVisible(false);
    m_retry->SetVisible(false);
    m_retryAux->SetVisible(false);
    m_skip->SetVisible(false);
    m_title->SetVisible(true);
    m_title->SetIndex(load ? 0 : 1);
}

// 0x80030D84
void CGuiSaveLoad::ShowError(const char* line1, const char* line2, const char* line3, bool load,
                             bool canSkip) {
    char buf[256];
    m_state = 13;
    HideAll();
    m_backSign->SetVisible(true);
    m_backFrame->SetVisible(true);
    m_backBottom->SetVisible(true);
    m_saveName->SetVisible(false);
    m_saveName->SetColour(tColour(0xFF000000));
    m_endFrame->SetVisible(false);
    m_letters->SetVisible(false);
    m_warnings[0]->SetVisible(false);
    m_warnings[1]->SetVisible(false);
    m_messages[0]->SetVisible(true);
    m_messages[1]->SetVisible(true);
    m_messages[2]->SetVisible(true);
    FORMAT_LINE(buf, line1, 1)
    m_messages[0]->SetString(0, buf);
    FORMAT_LINE(buf, line2, 2)
    m_messages[1]->SetString(0, buf);
    FORMAT_LINE(buf, line3, 3)
    m_messages[2]->SetString(0, buf);
    m_accept->SetVisible(false);
    m_dontSave->SetVisible(false);
    m_delete->SetVisible(false);
    m_back->SetVisible(false);
    m_backAux->SetVisible(false);
    m_retry->SetVisible(true);
    m_retryAux->SetVisible(false);
    m_skip->SetVisible(canSkip);
    m_title->SetVisible(true);
    m_title->SetIndex(load ? 0 : 1);
}

// 0x800311E0
void CGuiSaveLoad::SetHighlight(const char* text, int line) {
    strcpy(m_highlightText, text);
    m_highlightLine = line;
}

// 0x80031220
void CGuiSaveLoad::ClearHighlight() {
    strcpy(m_highlightText, "");
    m_highlightNum = -1;
    m_highlightLine = -1;
}

// 0x80031260
// NONMATCHING: register allocation (this r28 vs r31, message r29 vs r28); same instructions.
void CGuiSaveLoad::HandleMessage(int message, unsigned int param1, unsigned int param2) {
    if (message == 0 && m_state != 2 && m_deviceNames != 0) {
        for (int i = 0; i < m_numDeviceNames; i++) {
            if (m_deviceNames[i] != 0) {
                delete[] m_deviceNames[i];
            }
        }
        delete[] m_deviceNames;
        m_deviceNames = 0;
    }
    switch (m_state) {
    case 1:
    case 2:
    case 3:
    case 5:
    case 6:
        switch (message) {
        case 0:
            if (m_state == 1 || m_state == 2) {
                m_timer += param1;
                if (m_timer > 200) {
                    m_timer = 0;
                    if (m_callback != 0) {
                        m_callback->OnTimer();
                    }
                }
            }
            break;
        case 11:
            if (m_callback != 0) {
                m_callback->OnSelect(m_menu, m_menu->m_selection, message);
            }
            break;
        case 8:
            if (m_callback != 0) {
                m_callback->OnBack();
            }
            break;
        case 9:
            if (m_callback != 0) {
                m_callback->OnSelect(m_menu, m_menu->m_selection, message);
            }
            break;
        }
        m_menu->HandleMessage(message, param1, param2);
        if (m_state == 2) {
            int selection = m_menu->m_selection;
            bool enabled = m_menu->IsEnabled(selection);
            m_delete->SetVisible(enabled && selection > 0);
            m_accept->SetVisible(enabled);
            if (m_showDevices) {
                int top = m_menu->m_top;
                for (int i = 0; i < 5; i++) {
                    int index = top + i - 1;
                    if (index >= 0 && index < m_numDeviceNames && m_deviceNames[index] != 0) {
                        m_devTexts[i]->SetString(0, m_deviceNames[index]);
                    } else {
                        m_devTexts[i]->SetString(0, "");
                    }
                }
            }
        }
        if (m_state == 3) {
            m_delete->SetVisible(m_menu->m_selection > 0 || m_full);
        }
        break;
    case 4:
        switch (message) {
        case 0:
            if (m_cursorDirty) {
                if (m_nameEntry->m_row == 3) {
                    if (m_nameEntry->m_col == 0) {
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
                int pos = m_nameEntry->GetCursorPos();
                char unused[128];
#ifdef PORT
                m_letterFrame->SetTranslation(((CNameEntryPos*)&pos)->x, ((CNameEntryPos*)&pos)->y);
#else
                m_letterFrame->SetPosition(((CNameEntryPos*)&pos)->x, ((CNameEntryPos*)&pos)->y);
#endif
                m_cursorDirty = false;
            }
            break;
        case 11:
            if (m_nameEntry->m_row == 3 && m_nameEntry->m_col == 1) {
                if (strlen(m_nameEntry->m_name) != 0) {
                    fn_8006F3C8(7);
                    if (m_callback != 0) {
                        m_callback->OnNameEntered(m_nameEntry->m_name);
                    }
                } else {
                    fn_8006F3C8(6);
                }
            } else if (m_nameEntry->m_row == 3 && m_nameEntry->m_col == 0) {
                fn_8006F3C8(10);
                if (m_clearName) {
                    m_nameEntry->SetName("");
                    m_clearName = false;
                }
                if (m_nameEntry->Select()) {
                    m_saveName->SetString(0, m_nameEntry->m_name);
                }
            } else if (strlen(m_nameEntry->m_name) >= 12) {
                fn_8006F3C8(6);
            } else {
                fn_8006F3C8(9);
                if (m_clearName) {
                    m_nameEntry->SetName("");
                    m_clearName = false;
                }
                if (m_nameEntry->Select()) {
                    m_saveName->SetString(0, m_nameEntry->m_name);
                    m_cursorDirty = true;
                }
            }
            break;
        case 8:
            if (m_callback != 0) {
                m_callback->OnBack();
            }
            break;
        case 2:
            fn_8006F3C8(1);
            m_nameEntry->MoveUp();
            m_cursorDirty = true;
            break;
        case 4:
            fn_8006F3C8(1);
            m_nameEntry->MoveLeft();
            m_cursorDirty = true;
            break;
        case 5:
            fn_8006F3C8(1);
            m_nameEntry->MoveRight();
            m_cursorDirty = true;
            break;
        case 3:
            fn_8006F3C8(1);
            m_nameEntry->MoveDown();
            m_cursorDirty = true;
            break;
        case 1:
        case 6:
        case 7:
        case 9:
        case 10:
            break;
        }
        break;
    case 12:
        switch (message) {
        case 11:
            if (m_callback != 0) {
                m_callback->OnConfirm();
            }
            break;
        }
        break;
    case 13:
        switch (message) {
        case 9:
        case 11:
            if (m_callback != 0) {
                m_callback->OnChoice(message == 11);
            }
            break;
        }
        break;
    case 0:
    case 7:
    case 8:
    case 9:
    case 10:
    case 11:
    case 14:
        break;
    }
}

// 0x80031994
void CGuiSaveLoad::HideBack() {
    m_back->SetVisible(false);
    m_backAux->SetVisible(false);
}

// 0x800319FC
void CGuiSaveLoad::HideAll() {
    m_title->SetVisible(false);
    m_backSign->SetVisible(false);
    m_backFrame->SetVisible(false);
    m_backBottom->SetVisible(false);
    m_messages[0]->SetVisible(false);
    m_messages[1]->SetVisible(false);
    m_messages[2]->SetVisible(false);
    m_accept->SetVisible(false);
    m_dontSave->SetVisible(false);
    m_delete->SetVisible(false);
    m_back->SetVisible(false);
    m_backAux->SetVisible(false);
    m_retry->SetVisible(false);
    m_retryAux->SetVisible(false);
    m_skip->SetVisible(false);
    m_warnings[0]->SetVisible(false);
    m_warnings[1]->SetVisible(false);
    for (int i = 0; i < 5; i++) {
        m_gameTexts[i]->SetVisible(false);
        m_gameAuxTexts[i]->SetVisible(false);
        m_devTexts[i]->SetVisible(false);
    }
    m_up->SetVisible(false);
    m_down->SetVisible(false);
    m_upAux->SetVisible(false);
    m_downAux->SetVisible(false);
    m_saveName->SetVisible(false);
    m_letterFrame->SetVisible(false);
    m_arrowFrame->SetVisible(false);
    m_endFrame->SetVisible(false);
    m_letters->SetVisible(false);
    m_cursorDirty = false;
}

// @rename 0x80031DF8 __ct__15CMemoryCardInfoFRC15CMemoryCardInfo

// (merged from game/unk_80031E50.cpp)
// @rename 0x80031E50 __sinit_CGuiSaveLoad_cpp
// weak list members emitted after the __sinit (0x80031E8C insert, 0x80031F78 copy ctor with insert inlined)
// @rename 0x80031E8C insert__Q23std62list<16CMemoryCardEntry,Q23std29allocator<16CMemoryCardEntry>>FQ33std62list<16CMemoryCardEntry,Q23std29allocator<16CMemoryCardEntry>>8iteratorRC16CMemoryCardEntry
// @rename 0x80031F78 __ct__Q23std62list<16CMemoryCardEntry,Q23std29allocator<16CMemoryCardEntry>>FRCQ23std62list<16CMemoryCardEntry,Q23std29allocator<16CMemoryCardEntry>>
