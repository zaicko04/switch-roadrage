#ifndef GAME_DYNAMICEVENTTRIGGERMAKER_H
#define GAME_DYNAMICEVENTTRIGGERMAKER_H

// The DynamicEventTriggerMaker TU (src/game/EventLocator_2.cpp): .text 0x800C3D44-0x800C4DC8
// (ctor 0x800C3D44, the slot ctors/dtors, the members, __sinit 0x800C4D70, then the weak Task
// slots 0x800C4DAC-0x800C4DC8), .data 0x80217888-0x80217AE0.

#include "game/Task.h"
#include "game/Locator.h"
#include "game/TriggerVolume.h"

class CellObject;

// One pool entry: a locator with its own trigger volume. The arrays are built with
// __construct_array, so every slot type gets its implicit ctor/dtor out of line.
struct DynamicRectSlot {
    bool m_active;               // 0x0
    EventLocator m_locator;      // 0x8
    RectTriggerVolume m_volume;  // 0x48
};                               // size 0x128

struct DynamicSphereSlot {
    bool m_active;                 // 0x0
    EventLocator m_locator;        // 0x8
    SphereTriggerVolume m_volume;  // 0x48
};                                 // size 0x78

struct DynamicSoundSlot {
    bool m_active;                 // 0x0
    AmbSoundLocator m_locator;     // 0x8
    SphereTriggerVolume m_volume;  // 0x48
};                                 // size 0x78

// Creates event and sound trigger volumes at run time from fixed pools ("DynamicSphereLocator%d",
// "DynamicRectLocator%d", "StaticSoundLocator%d", "DynamicSoundLocator%d") and puts them into
// the world grid. vtable 0x802179A0, size 0x88C
class DynamicEventTriggerMaker : public Task {
public:
    DynamicEventTriggerMaker();
    virtual ~DynamicEventTriggerMaker();
    virtual void OnUpdate(FlowServer* server, int id, unsigned int x, unsigned int y,
                          unsigned int mask, int userData) {}
    virtual void OnUpdate2(FlowServer* server, int id, unsigned int x, unsigned int y,
                           unsigned int a, unsigned int b, int userData) {}
    virtual void OnEnter(FlowServer* server, int id, unsigned int oldState, unsigned int newState,
                         int userData) {}
    virtual bool OnInput(FlowServer* server, int id, unsigned int oldState, unsigned int newState,
                         int userData);
    virtual void OnLeave(FlowServer* server, int id, unsigned int oldState, unsigned int newState,
                         int userData) {}
    virtual const char* GetName() { return "Dynamic Trigger Maker Task"; }

    void Init();
    int fn_800C478C(int type, unsigned int eventMask, rmt::Vector* position, float* radius);
    bool fn_800C49C0(int index);
    TriggerVolume* GetVolume(int index);
    int fn_800C4AF8(unsigned int soundHash, rmt::Vector* position, float* radius);
    void RemoveFromTrackers(TriggerVolume* volume);

    unsigned int m_unk4;                     // 0x4
    unsigned int m_nextSphere;               // 0x8
    DynamicRectSlot m_rects[1];              // 0x10
    DynamicSphereSlot m_spheres[5];          // 0x138
    CellObject* m_cells[6];                  // 0x390 the spheres', then the rect's
    unsigned int m_nextStaticSound;          // 0x3A8
    DynamicSoundSlot m_staticSounds[5];      // 0x3B0
    CellObject* m_staticSoundCells[5];       // 0x608
    unsigned int m_nextDynamicSound;         // 0x61C
    DynamicSoundSlot m_dynamicSounds[5];     // 0x620
    CellObject* m_dynamicSoundCells[5];      // 0x878
};

#endif
