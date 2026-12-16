#ifndef GAME_AIPLAYER_H
#define GAME_AIPLAYER_H

// The AiPlayer TU (src/game/AiPlayer.cpp): .text 0x800B5E40-0x800B64CC (__sinit 0x800B6478),
// .data 0x80216628-0x802166A0 (RTTI names, vtable 0x80216664), .sdata2 0x802AAE38-0x802AAE58.
// (0x800B5E20, the head of the provisional unit, is the Wheel TU's weak PhFind<PhObj>.)
// A computer-controlled player: an AiVehicle driven by a DriverAi (the bus driver for player 3,
// Mr. Burns for player 2). The global instances are lbl_8026AE20[2].

#include "game/Player.h"

class AiVehicle;
class DriverAi;

// vtable 0x80216664, size 0x38
class AiPlayer : public Player {
public:
    AiPlayer();
    virtual ~AiPlayer();
    virtual void vf18();
    virtual void Init(int player, PhWorld* world);
    virtual void Shutdown();
    virtual void Update(int unused, unsigned int flags, float dt);
    virtual void vf24(unsigned int flags);
    virtual void vf28(unsigned int flags, float dt);
    virtual void Reset(); // 0x38
    virtual void vf08();  // a driver line finished: Mr. Burns says the next one

    DriverAi* GetDriverAi() { return m_driverAi; }
    void SetAiEnabled(bool enabled);
    void UpdateSound(); // game sound update while the AI drives
    bool IsBurns();

    AiVehicle* m_aiVehicle; // 0x30
    DriverAi* m_driverAi;   // 0x34
};

extern "C" AiPlayer lbl_8026AE20[2];

#endif
