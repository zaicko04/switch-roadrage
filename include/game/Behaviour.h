#ifndef GAME_BEHAVIOUR_H
#define GAME_BEHAVIOUR_H

// Steering behaviours for AI vehicles. Each returns the steering force to apply to the vehicle.
// All of them are implemented in one TU (game/AvoidObstacles.cpp, .text 0x8008CEEC-0x8008DB0C).

#include "game/tMoveableObject.h"
#include "msl/vector"

// TODO(header): the vehicle a behaviour steers (see tPlayerCar in game/Passenger_2.cpp)
class tBehaviourCarDrawable {
public:
    virtual void vf08();
#ifdef PORT
    virtual void port_dtor_slot_vf08(); // GCC's second destructor slot
#endif
    virtual void vf0C();
    virtual void vf10();
    virtual rmt::Vector* GetPosition();          // 0x14
    virtual void vf18();
    virtual rmt::Matrix* GetTransform();         // 0x1C
    virtual void vf20();
    virtual void vf24();
    virtual void GetTransform(rmt::Matrix* out); // 0x28
    unsigned char m_pad4[0xAC];
    rmt::Vector m_velocity; // 0xB0
};
struct tBehaviourCar {
    unsigned char m_pad0[0x128];
    tBehaviourCarDrawable* m_drawable; // 0x128
    unsigned char m_pad12C[0x2A8];
    float m_unk3D4;                    // 0x3D4 arrival-time threshold for event 0x41
    float m_unk3D8;                    // 0x3D8 pursuit force scale
};
// end TODO(header)

// What a behaviour steers towards
struct BehaviourTarget {
    int m_unk0;             // 0x0
    rmt::Vector m_position; // 0x4
    rmt::Vector m_velocity; // 0x10
};

// vtable 0x802127F0
class Behaviour {
public:
    virtual rmt::Vector Apply(BehaviourTarget* target, tBehaviourCar* car) = 0; // 0x8
    virtual int GetType() = 0;                                                   // 0xC
};

// vtable 0x8021280C, size 0x4
class Seek : public Behaviour {
public:
    virtual rmt::Vector Apply(BehaviourTarget* target, tBehaviourCar* car);
    virtual int GetType() { return 1; }
    virtual ~Seek() {}
};

// vtable 0x802127DC, size 0x10
class Pursuit : public Behaviour {
public:
    Pursuit();
    virtual rmt::Vector Apply(BehaviourTarget* target, tBehaviourCar* car);
    virtual int GetType() { return 4; }
    virtual ~Pursuit() {}

    float m_unk4;      // 0x4
    float m_unk8;      // 0x8
    float m_lookAhead; // 0xC prediction time
};

// vtable 0x802127BC, size 0xC
class Arrival : public Behaviour {
public:
    virtual rmt::Vector Apply(BehaviourTarget* target, tBehaviourCar* car);
    virtual int GetType() { return 8; }
    virtual ~Arrival() {}

    float m_speed;     // 0x4
    float m_threshold; // 0x8
};

class CellObject;

// vtable 0x8021279C, size 0x20
class AvoidObstacles : public Behaviour {
public:
    virtual rmt::Vector Apply(BehaviourTarget* target, tBehaviourCar* car);
    virtual int GetType() { return 0x10; }
    virtual ~AvoidObstacles() {}

    bool Intersect(void* volume, rmt::Matrix* toLocal, float* distance, float* side);
    static void Collect(void* context, CellObject* object);
    void AddObstacle(tWorldObject* obstacle) { m_obstacles.push_back(obstacle); }

    std::vector<tWorldObject*> m_obstacles; // 0x4
    float m_strength;                       // 0x10
    float m_length;                         // 0x14
    float m_width;                          // 0x18
    float m_radius;                         // 0x1C
};

#endif
