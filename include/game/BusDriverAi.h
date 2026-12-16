#ifndef GAME_BUSDRIVERAI_H
#define GAME_BUSDRIVERAI_H

// The bus: drives from stop to stop along the lane splines (the "bus" driver script) and
// stops at each SplineCVLocator it picks. The BusDriverAi TU is .text 0x800BA654-0x800BAF4C
// (__sinit 0x800BAF10), .data 0x80216C10-0x80216C80, .sdata 0x802A3878-0x802A3898.

#include "game/DriverAi.h"

class SplineCVLocator;
class Lane;
class EventLocator;
class CellObject;

// vtable __vt__11BusDriverAi 0x80216C58, size 0xA8
class BusDriverAi : public DriverAi {
public:
    BusDriverAi(AiVehicle* vehicle, AiPlayer* player);
    // the dtor is implicit (weak, emitted in the BurnsDriverAi TU at 0x800B9C24)
    virtual void HandleEvent(int id, void* data, unsigned int userData);
    virtual void Reset();
    virtual void Update(float dt);
    virtual void GetTarget(DriverTarget* target);
    virtual void Finish();

    void ReachStop(EventLocator* locator);    // 0x800BA820
    void FindStop();                          // 0x800BA9D8
    void SetStop(SplineCVLocator* stop);      // 0x800BAA90
    void PlaceAt(SplineCVLocator* stop);      // 0x800BAC2C
    static void CheckStop(void* context, CellObject* object); // 0x800BAD50

    SplineCVLocator* m_stop;      // 0x64
    SplineCVLocator* m_candidate; // 0x68 best stop found by FindStop
    Lane* m_lane;                 // 0x6C
    float m_splinePos;            // 0x70
    rmt::Vector m_stopPosition;   // 0x74
    bool m_atStop;                // 0x80
    int m_trigger;                // 0x84 DynamicEventTriggerMaker handle
    bool m_findStop;              // 0x88
    rmt::Vector m_heading;        // 0x8C
    float m_best;                 // 0x98
    rmt::Vector m_position;       // 0x9C
};

#endif
