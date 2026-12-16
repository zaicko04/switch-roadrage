#ifndef GAME_CGUIMENUSTATIC_H
#define GAME_CGUIMENUSTATIC_H

#include "game/CGuiMenu.h"

// A menu of Scrooby texts that are all visible at once; the selected text pulses and is drawn
// in the highlight colour.
// size 0x30
class CGuiMenuStatic : public CGuiEntity {
public:
    CGuiMenuStatic(CGuiEntity* parent);
    virtual ~CGuiMenuStatic();
    virtual void HandleMessage(int message, unsigned int param1, unsigned int param2);
    virtual void SetColour(tColour colour);
    virtual void SetSelectedColour(tColour colour);
    virtual void AddItem(Scrooby::Text* item);
    virtual void Clear();
    virtual int GetCount() { return m_items.m_count; }
    void SelectPrevious();
    void SelectNext();
    void SetSelection(int index);

    sr::CArray<Scrooby::Text*> m_items; // 0x8
    int m_selection;                    // 0x18
    bool m_vertical;                    // 0x1C
    tColour m_colour;                   // 0x20
    tColour m_selectedColour;           // 0x24
    unsigned int m_timer;               // 0x28
    int m_lastSelection;                // 0x2C
};

#endif
