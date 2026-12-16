#ifndef GAME_CGUISAVELOAD_H
#define GAME_CGUISAVELOAD_H

// CGuiScreen.h first: it carries the fullest Scrooby stand-ins (shared include guards).
#include "game/CGuiScreen.h"
#include "game/CGuiMenuScroll.h"
#include "game/CNameEntry.h"
#include "game/CGuiScreenHighScores.h"
#include "msl/list"

// TODO(header): memory card manager records (CMemoryCardManager TU, 0x800C4DC8-0x800C4F44)
#ifndef GAME_CMEMORYCARDINFO_TODO
#define GAME_CMEMORYCARDINFO_TODO
// A memory card / save game location. size 0x110
struct CMemoryCardInfo {
    CMemoryCardInfo() : m_id(-1), m_slot(-1), m_corrupt(false), m_unk9(false) {}
    CMemoryCardInfo(int id, int slot, const char* name); // 0x800C4DC8
    bool operator==(const CMemoryCardInfo& other) const; // 0x800C4E14 (id and slot)
    const char* GetName();                               // 0x800C4E44

    int m_id;            // 0x0
    int m_slot;          // 0x4 (1 = slot A, 2 = slot B)
    bool m_corrupt;      // 0x8 (meaning guessed: the entry can't be picked)
    bool m_unk9;         // 0x9
    bool m_unkA;         // 0xA
    int m_unkC;          // 0xC
    char m_name[0x100];  // 0x10
};

// A save file on a card. size 0x120
struct CMemoryCardEntry {
    CMemoryCardEntry();                                               // 0x800C4E74
    CMemoryCardEntry(const CMemoryCardInfo& info, const char* name); // 0x800C4EC4

    CMemoryCardInfo m_info; // 0x0
    char m_name[13];        // 0x110
};
#endif
// end TODO(header)

// Receives the save/load menu's results (implemented by CGuiScreenLoad / CGuiScreenSave).
class CGuiSaveLoadCallback {
public:
    virtual void OnSelect(CGuiMenuScroll* menu, int selection, int message) = 0; // +0x8
    virtual void OnNameEntered(const char* name) = 0;                          // +0xC
    virtual void OnConfirm() = 0;                                               // +0x10
    virtual void OnChoice(bool yes) = 0;                                        // +0x14
    virtual void OnBack() = 0;                                                  // +0x18
    virtual void OnTimer() = 0;                                                 // +0x1C
};

// The memory card save/load panel shared by the load and save screens: a page with a scrolling
// list of cards / save games, a name entry grid and message lines. Each Show*() puts it in a
// state (m_state) and lays out the page; HandleMessage() drives the list / name entry and
// reports through the callback. TU 0x8002CCF4-0x800320B4 (weak std::list members at the end),
// vtable 0x80208544. size 0x1E0
class CGuiSaveLoad {
public:
    CGuiSaveLoad(CGuiEntity* parent, Scrooby::Page* page, CGuiSaveLoadCallback* callback); // 0x8002CCF4
    virtual ~CGuiSaveLoad(); // 0x8002D134

    void ShowIdle(bool load, bool hideFrame);                                // 0x8002D1B8 (state 14)
    void ShowCards(const std::list<CMemoryCardInfo>& cards);                 // 0x8002D2B4 (state 1)
    void ShowLoadList(const std::list<CMemoryCardEntry>& files, bool force); // 0x8002D76C (state 2)
    void ShowSaveList(const std::list<CMemoryCardEntry>& files);             // 0x8002E130 (state 3)
    void ShowNameEntry(const char* name);                                    // 0x8002E524 (state 4)
    void ShowChoice(const char* line1, const char* line2, const char* line3, bool selectFirst,
                    bool load, bool option1, bool option2);                  // 0x8002E858 (state 5)
    void ShowOverwrite3(const char* line1, const char* line2, const char* line3, bool load); // 0x8002EDE0 (state 6)
    void ShowOverwrite2(const char* line1, const char* line2, const char* line3, bool load); // 0x8002F334 (state 6)
    void ShowNoCard(bool load);       // 0x8002F820 (state 7)
    void ShowFormatting();            // 0x8002FCC4 (state 8)
    void ShowSaving(bool load);       // 0x80030074 (state 9)
    void ShowFormatPrompt(bool load); // 0x80030440 (state 10)
    void ShowWait(bool load);         // 0x800306F0 (state 11)
    void ShowMessage(const char* line1, const char* line2, const char* line3, bool load); // 0x8003092C (state 12)
    void ShowError(const char* line1, const char* line2, const char* line3, bool load,
                   bool canSkip);     // 0x80030D84 (state 13)
    void SetHighlight(const char* text, int line); // 0x800311E0
    void ClearHighlight();                         // 0x80031220
    void HandleMessage(int message, unsigned int param1, unsigned int param2); // 0x80031260
    void HideBack();                               // 0x80031994
    void HideAll();                                // 0x800319FC

    CGuiEntity* m_parent;               // 0x4
    Scrooby::Page* m_page;              // 0x8
    int m_state;                        // 0xC
    CGuiSaveLoadCallback* m_callback;   // 0x10
    unsigned int m_timer;               // 0x14
    CGuiMenuScroll* m_menu;             // 0x18
    Scrooby::Sprite* m_title;           // 0x1C
    Scrooby::Sprite* m_backSign;        // 0x20
    Scrooby::Sprite* m_backFrame;       // 0x24
    Scrooby::Sprite* m_backBottom;      // 0x28
    Scrooby::Text* m_gameTexts[5];      // 0x2C
    Scrooby::Text* m_gameAuxTexts[5];   // 0x40
    Scrooby::Text* m_devTexts[5];       // 0x54
    Scrooby::Sprite* m_up;              // 0x68
    Scrooby::Sprite* m_down;            // 0x6C
    Scrooby::Sprite* m_upAux;           // 0x70
    Scrooby::Sprite* m_downAux;         // 0x74
    bool m_showDevices;                 // 0x78
    char** m_deviceNames;               // 0x7C
    int m_numDeviceNames;               // 0x80
    Scrooby::Text* m_saveName;          // 0x84
    Scrooby::Sprite* m_letterFrame;     // 0x88
    Scrooby::Sprite* m_arrowFrame;      // 0x8C
    Scrooby::Sprite* m_endFrame;        // 0x90
    Scrooby::Sprite* m_letters;         // 0x94
    CNameEntry* m_nameEntry;            // 0x98
    bool m_cursorDirty;                 // 0x9C
    bool m_clearName;                   // 0x9D
    Scrooby::Text* m_messages[3];       // 0xA0
    Scrooby::Group* m_retry;            // 0xAC
    Scrooby::Group* m_retryAux;         // 0xB0
    Scrooby::Group* m_skip;             // 0xB4
    Scrooby::Group* m_accept;           // 0xB8
    Scrooby::Group* m_dontSave;         // 0xBC
    Scrooby::Group* m_delete;           // 0xC0
    Scrooby::Group* m_back;             // 0xC4
    Scrooby::Group* m_backAux;          // 0xC8
    Scrooby::Text* m_warnings[2];       // 0xCC
    char m_highlightText[0x100];        // 0xD4
    int m_highlightNum;                 // 0x1D4 (-1: use m_highlightText)
    int m_highlightLine;                // 0x1D8 (1-3; the line formatted with the highlight)
    bool m_full;                        // 0x1DC (the card holds the maximum number of files)
};

#endif
