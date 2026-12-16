#ifndef GAME_CGUIMENUSCROLL_H
#define GAME_CGUIMENUSCROLL_H

#include "game/CGuiMenu.h"

// A scrolling list: a window of Scrooby texts (m_texts) showing part of a list of strings
// (m_strings), with optional "more above"/"more below" arrows.
// size 0x58
class CGuiMenuScroll : public CGuiEntity {
public:
    CGuiMenuScroll(CGuiEntity* parent);
    virtual ~CGuiMenuScroll();
    virtual void HandleMessage(int message, unsigned int param1, unsigned int param2);
    virtual void SetColour(tColour colour);
    virtual void Clear() {
        ClearTexts();
        ClearStrings();
    }
    virtual void AddText(Scrooby::Text* text);
    virtual void ClearTexts();
    virtual void AddString(const char* str, bool enabled);
    virtual bool IsEnabled(int index) { return m_enabled.m_data[index]; }
    virtual void ClearStrings();
    virtual void SetArrows(Scrooby::Sprite* up, Scrooby::Sprite* down);
    void SetSelection(int index);
    void SetTop(int index);
    void Refresh();

    sr::CArray<char*> m_strings;        // 0x8
    sr::CArray<bool> m_enabled;         // 0x18
    sr::CArray<Scrooby::Text*> m_texts; // 0x28
    Scrooby::Sprite* m_upArrow;         // 0x38
    Scrooby::Sprite* m_downArrow;       // 0x3C
    int m_top;                          // 0x40
    int m_selection;                    // 0x44
    tColour m_colour;                   // 0x48
    unsigned int m_timer;               // 0x4C
    unsigned int m_lastSelection;       // 0x50
    int m_centred;                      // 0x54
};

#endif
