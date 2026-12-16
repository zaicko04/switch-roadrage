#ifndef GAME_CGUIOVERLAYCOLLISIONCOUNTER_H
#define GAME_CGUIOVERLAYCOLLISIONCOUNTER_H

#include "game/CGuiOverlay.h"

// Collision counter overlay (page "OvCollis", layer "CollisionCounter"): counts collisions up
// to the trip's target and shows the "complete" group when the target is reached.
// Same code as CGuiOverlayAvoidCounter apart from names, the window id and the sound.
// size 0x54
class CGuiOverlayCollisionCounter : public CGuiOverlay {
public:
    CGuiOverlayCollisionCounter(Scrooby::Screen* screen, CGuiEntity* parent);
    virtual ~CGuiOverlayCollisionCounter();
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
    Scrooby::Group* m_completeGroup; // 0x40
    Scrooby::Text* m_complete;     // 0x44
    Scrooby::Text* m_completeShadow; // 0x48
    int m_lastCount;                // 0x4C
    bool m_done;                    // 0x50
};

#endif
