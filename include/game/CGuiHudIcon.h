#ifndef GAME_CGUIHUDICON_H
#define GAME_CGUIHUDICON_H

// TODO(header): IRenderable (vtable 0x80205A94; weak dtor 0x800174E4 lives in GameLoopInfo)
#ifndef GAME_IRENDERABLE_DECLARED
#define GAME_IRENDERABLE_DECLARED
class IRenderable {
public:
    virtual ~IRenderable() {}
    virtual void Display() = 0;
};
#endif
// end TODO(header)

#include "pure3d/tDrawable.h"
#include "pure3d/tFrameController.h"

// A 3D HUD icon (drawable + animation controller), drawn by the HUD windows.
// size 0x28
class CGuiHudIcon : public IRenderable {
public:
    CGuiHudIcon(tDrawable* drawable, tFrameController* controller);
    virtual ~CGuiHudIcon();
    void Update(unsigned int elapsedMs);
    virtual void Display();

    tDrawable* m_drawable;            // 0x4
    tFrameController* m_controller;   // 0x8
    bool m_animate;                   // 0xC
    bool m_visible;                   // 0xD
    float m_time;                     // 0x10
    float m_x;                        // 0x14
    float m_y;                        // 0x18
    float m_z;                        // 0x1C
    float m_scale;                    // 0x20
    float m_speed;                    // 0x24
};

#endif
