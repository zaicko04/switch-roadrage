#ifndef GAME_BURNSAI_H
#define GAME_BURNSAI_H

// Mr. Burns sitting in his car (the BurnsAi TU is .text 0x8008C1AC-0x8008CEEC).

#include "game/Passenger.h"
#include "game/EventListener.h"

// vtable 0x802125E4 (EventListener part at +0x84), size 0x134
class BurnsAi : public tAIMoveableObject, public EventListener {
public:
    BurnsAi(int unk);                                                            // 0x8008C1AC
    virtual ~BurnsAi();                                                          // 0x8008CD88
    virtual void Display();                                                      // 0x0C
    virtual bool HandleMessage(unsigned int state, AIMessage* message, int unk); // 0x68
    virtual void vf6C(unsigned int state) {}                                     // 0x6C
    virtual void HandleEvent(int id, void* data, unsigned int userData);         // EventListener

    void Init(); // 0x8008C21C

    static unsigned int s_waitTime; // how long state 10 waits

    float m_unk120;           // 0x120 time in the current state
    int m_unk124;             // 0x124
    unsigned char m_pad128[0x4];
    float m_unk12C;           // 0x12C
    float m_unk130;           // 0x130 countdown of state 10
};

#endif
