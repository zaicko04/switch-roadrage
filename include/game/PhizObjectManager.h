#ifndef GAME_PHIZOBJECTMANAGER_H
#define GAME_PHIZOBJECTMANAGER_H

// The PhizObjectManager TU (src/game/PhBasicObjParam.cpp): .text 0x80088B54-0x8008AB38.
#include "game/tWorldObject.h"

class PhObj;
class PhWorld;
class tMoveableObject;
class PhBasicObj;
class PhPlaneVolume;
class PhBasicObjParam;

// TODO(header): the player car (only what the object manager reads)
struct PhizCarWheel {
    unsigned char m_pad0[0x10];
    PhObj* m_physics; // 0x10
};
struct PhizCar {
    unsigned char m_pad0[0x128];
    PhObj* m_physics;          // 0x128
    unsigned char m_pad12C[0x6C];
    PhizCarWheel* m_wheels[4]; // 0x198
};
// end TODO(header)

// The last ten speeds of a moveable object (see tMoveableObject::Update). size 0x2C
class PhizSpeedHistory {
public:
    PhizSpeedHistory();
    void Reset();
    void Add(float speed);
    float GetAverage();
    void fn_8008A700();

    float m_speeds[10]; // 0x0
    int m_index;        // 0x28
};

// A basic physics object with a ground plane volume, used to keep a moveable object on the
// ground. size 0xC
class PhizPose {
public:
    PhizPose();
    ~PhizPose();
    PhBasicObj* GetObject();
    void SnapToGround(tMoveableObject* object);

    PhBasicObj* m_object;     // 0x0
    PhPlaneVolume* m_volume;  // 0x4
    PhBasicObjParam* m_param; // 0x8
};

// One of the 100 controllers handed out to the active moveable objects (lbl_8027BFAC; they are
// created by PhizSim). size 0x3C
class tPoseController {
public:
    PhizSpeedHistory m_speeds; // 0x0
    PhizPose m_pose;           // 0x2C
    bool m_inUse;              // 0x38
    bool m_keep;               // 0x39 set when activated for the player car (not replaced)
};
extern "C" tPoseController* lbl_8027BFAC[100];

// A moveable object of the object manager's second list.
struct PhizMoveableEntry {
    int m_level;              // 0x0 propagation level (0 = not activated by a neighbour)
    tMoveableObject* m_object; // 0x4
};

// Per player: activates the physics of the world objects near the player car (found through the
// world grid) and of the objects touching them, and releases them again. vtable 0x802121D0,
// size 0x4EC
class PhizObjectManager {
public:
    PhizObjectManager(PhWorld* world, int player, PhizCar* car);
    virtual ~PhizObjectManager();
    void Reset();
    void ClearStatics();
    void ClearMoveables();
    static void Collect(void* context, CellObject* object);
    void Update();
    void QueryStatics(float x, float z, float radius);
    void QueryMoveables(float x, float z, float radius);
    bool AddMoveable(tMoveableObject* object, bool keep);
    void SetCarCollision(PhObj* physics, bool enable);
    void AddCarCollisions(PhObj* physics);
    bool InRange(tWorldObject* object, float radius, const rmt::Vector* center);
    bool AddStatic(tWorldObject* object);
    void ReleaseStatics();
    void ReleaseMoveables(int unused);
    void RemoveMoveable(tMoveableObject* object);
    void SyncMoveables();
    void UpdateMoveables(float dt);
    void UpdateBounds();
    void ActivateNear(float radius);
    void Propagate();
    void WakeMoveables();
    void LinkStatic(tWorldObject* object, tWorldObject* other);
    tWorldObject* GetNearStatic(int i) { return m_nearStatics[i]; }
    tMoveableObject* GetNearMoveable(int i) { return m_nearMoveables[i].m_object; }

    float m_staticRadius;             // 0x4
    float m_moveableRadius;           // 0x8
    rmt::Vector m_carPosition;        // 0xC
    PhWorld* m_world;                 // 0x18
    PhizCar* m_car;                   // 0x1C
    int m_player;                     // 0x20
    int m_numStatics;                 // 0x24
    tWorldObject** m_statics;         // 0x28 [30]
    int m_numMoveables;               // 0x2C
    tMoveableObject** m_moveables;    // 0x30 [25]
    int m_numNearStatics;             // 0x34
    int m_numNearMoveables;           // 0x38
    tWorldObject* m_nearStatics[100]; // 0x3C
    PhizMoveableEntry m_nearMoveables[100]; // 0x1CC
};

#endif
