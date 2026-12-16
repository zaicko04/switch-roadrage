#ifndef GAME_CGUIOVERLAYDESTINATION_H
#define GAME_CGUIOVERLAYDESTINATION_H

// (shared TODO(header) stand-ins for the overlays)
#include "game/CGuiOverlayCtfDestination.h"

// TODO(header): TripManager::fn_8009A188 (returns the current trip's destination id)
extern "C" int fn_8009A188(TripManager* manager);
// end TODO(header)

// Trip destination overlay (page "OvDest"): slides in a frame showing the destination's name
// and a picture loaded on demand ("<id>.1.png", inventory section "Dest").
// size 0x70
class CGuiOverlayDestination : public CGuiOverlay,
                               public EventListener,
                               public tLoadManager::AsyncDone,
                               public IGuiSequencerCallback {
public:
    CGuiOverlayDestination(Scrooby::Screen* screen, CGuiEntity* parent);
    virtual ~CGuiOverlayDestination();
    virtual void HandleMessage(int message, unsigned int param1, unsigned int param2);
    virtual void Reset();
    virtual void Show();
    virtual void Hide();
    virtual void HandleEvent(int id, void* data, unsigned int userData);
    virtual void Done(int status, unsigned int id, void* user);
    virtual void OnComplete();
#ifdef PORT
    virtual void OnUpdate(unsigned int, unsigned int, float t) { OnUpdate(t); } // see CGuiOverlayCtfDestination.h
    void OnUpdate(float t);
#else
    virtual void OnUpdate(float t);
#endif
    void LoadPicture();

    Scrooby::Text* m_name;       // 0x38
    Scrooby::Text* m_nameShadow; // 0x3C
    float m_startX;              // 0x40
    float m_endX;                // 0x44
    float m_startY;              // 0x48
    float m_endY;                // 0x4C
    CGuiSprite m_picture;        // 0x50 (its m_visible, 0x58, is toggled directly)
    float m_x;                   // 0x5C
    float m_y;                   // 0x60
    int m_renderHandle;          // 0x64
    int m_loadState;             // 0x68 (0 idle, 1 loading, 2 loaded)
    bool m_resetPending;         // 0x6C (picture arrived while the window was shown)
};

#endif
