#ifndef GAME_BURNSDRIVERAI_H
#define GAME_BURNSDRIVERAI_H

// Mr. Burns' limousine: a bus driver that, when a player triggers a Burns event locator, respawns
// behind that player and chases them ("chaseplayer*" driver scripts), and at the start of a game
// runs the location's "startgame*" script. The BurnsDriverAi TU is .text 0x800B9A94-0x800BA654
// (__sinit 0x800BA600; it also emits BusDriverAi's implicit dtor at 0x800B9C24), .data
// 0x80216AA8-0x80216C10, .sdata 0x802A3858-0x802A3878.

#include "game/BusDriverAi.h"

class BurnsAi;

// TODO(header): the object hit in a collision event (only the slot used here)
class BurnsCollisionObject {
public:
    virtual void vf08();
#ifdef PORT
    virtual void port_dtor_slot_vf08(); // GCC's second destructor slot
#endif
    virtual void vf0C();
    virtual void vf10();
    virtual void vf14();
    virtual void vf18();
    virtual void vf1C();
    virtual void vf20();
    virtual void vf24();
    virtual void vf28();
    virtual void vf2C();
    virtual void vf30();
    virtual void vf34();
    virtual void vf38();
    virtual void Hit(float impulse); // 0x3C
};
// end TODO(header)

// vtable __vt__13BurnsDriverAi 0x80216BE8, size 0xB0
class BurnsDriverAi : public BusDriverAi {
public:
    BurnsDriverAi(AiVehicle* vehicle, AiPlayer* player);
    virtual ~BurnsDriverAi();
    virtual void HandleEvent(int id, void* data, unsigned int userData);
    virtual void Reset();
    virtual void Update(float dt);
    virtual void GetTarget(DriverTarget* target);
    virtual void UpdateTimer(float dt);

    void Spawn(rmt::Vector* position, int player);              // 0x800BA41C
    void Hit(BurnsCollisionObject* object, float impulse);      // 0x800BA5D0

    BurnsAi* m_burns; // 0xA8 the walking Mr. Burns model
    int m_chased;     // 0xAC index of the chased human player
};

#endif
