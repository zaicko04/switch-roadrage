#ifndef GAME_CGUIOVERLAYAVOIDCOUNTER_H
#define GAME_CGUIOVERLAYAVOIDCOUNTER_H

#include "game/CGuiOverlay.h"

// "Avoid" counter overlay (page "OvCollis", layer "AvoidCounter"): counts the avoided
// objects up to the trip's target and shows the "failed" group when the target is reached.
// size 0x54
class CGuiOverlayAvoidCounter : public CGuiOverlay {
public:
    CGuiOverlayAvoidCounter(Scrooby::Screen* screen, CGuiEntity* parent);
    virtual ~CGuiOverlayAvoidCounter();
    virtual void HandleMessage(int message, unsigned int param1, unsigned int param2);
    virtual void Reset();
    virtual void Show();
    virtual void Hide();

    Scrooby::Layer* m_layer;        // 0x28
    Scrooby::Group* m_group;        // 0x2C
    Scrooby::Text* m_count;         // 0x30
    Scrooby::Text* m_countShadow;   // 0x34
    Scrooby::Text* m_prompt;        // 0x38
    Scrooby::Text* m_promptShadow;  // 0x3C
    Scrooby::Group* m_failedGroup;  // 0x40
    Scrooby::Text* m_failed;        // 0x44
    Scrooby::Text* m_failedShadow;  // 0x48
    int m_lastCount;                // 0x4C
    bool m_done;                    // 0x50
};

#endif
