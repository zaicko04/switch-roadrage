#ifndef GAME_CNAVMAP_H
#define GAME_CNAVMAP_H

#include "game/CNavArrow.h"

class tSprite;

// The overlay map of a player (the level map with the player, target and route markers).
// The CNavMap TU: .text 0x8007DE1C-0x8007F2EC, vtable 0x80210A04, size 0x10
class CNavMap : public IRenderable {
public:
    CNavMap(NavPlayer* player);
    virtual ~CNavMap();
    virtual void Display();
    void UpdateZoom();
    void DrawTargets();
    void DrawIcon(NavPlayer* player, tSprite* sprite, float width, float height);

    NavPlayer* m_player;  // 0x4
    bool m_visible;       // 0x8
    float m_zoom;         // 0xC map scale
};

#endif
