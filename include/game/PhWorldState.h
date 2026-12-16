#ifndef GAME_PHWORLDSTATE_H
#define GAME_PHWORLDSTATE_H

// PhWorldState: a saved snapshot of a PhWorld (one PhBasicObjState per object). Its own TU
// (src/game/PhWorldState.cpp): .text 0x80139624-0x80139708, .data 0x8024CFF4-0x8024D010
// (name string + vtable). Created by PhWorld (0x8013DAD4, game/PhWorld.cpp).

class PhBasicObjState;

// size 0x10
class PhWorldState {
public:
    PhWorldState();
    virtual ~PhWorldState();

    float m_time;                 // 0x4
    int m_count;                  // 0x8
    PhBasicObjState** m_states;   // 0xC (m_count entries, owned)
};

#endif
