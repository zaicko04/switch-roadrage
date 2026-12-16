#ifndef GAME_TRAFFIC_H
#define GAME_TRAFFIC_H

#include "game/Passenger.h"

// TODO(header): Lane (game/Lane.cpp). Lane : tEntity, ILaneInformation (0x10), ILaneControl
// (0x14); CW lays the secondary vtables out right behind the primary one, so the slots Traffic
// calls through a Lane* (0x68, 0x7C, 0x80, 0x90) land in the ILaneControl block. Slots 0x68, 0x7C
// and 0x80 are inline and emitted weak in the Traffic TU (0x80093328, 0x800932E8, 0x80093358).
#ifndef GAME_LANE_TRAFFIC_TODO
#define GAME_LANE_TRAFFIC_TODO
class Traffic;
class tPlayerDrawable;
// the lane's path (a spline of m_count points)
class LanePath {
public:
    virtual ~LanePath();
    virtual bool GetPoint(float t, rmt::Vector* out); // 0xC
    unsigned char m_pad4[0x14];
    unsigned int m_count; // 0x18
    unsigned int GetCount() { return m_count; }
};
class Lane {
public:
    virtual ~Lane();
#ifndef PORT // CodeWarrior's embedded secondary vtable groups (not in GCC's layout)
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
    virtual void vf3C();
    virtual void vf40();
    virtual void vf44();
    virtual void vf48();
    virtual void vf4C();
    virtual void vf50();
    virtual void vf54();
#endif
    virtual void vf58();
    virtual void vf5C();
    virtual void vf60();
    virtual void vf64();
    virtual bool GetPoint(float t, rmt::Vector* out) { return m_path->GetPoint(t, out); } // 0x68
    virtual void vf6C();
    virtual void vf70();
    virtual void vf74();
    virtual void vf78();
    virtual float GetLength() { // 0x7C
        if (m_path) {
            return m_path->GetCount() - 1;
        }
        return 0.0f;
    }
    virtual float GetOffset() { return m_offset; } // 0x80
    virtual void vf84();
    virtual void vf88();
    virtual void vf8C();
    virtual void RemoveTraffic(Traffic* traffic); // 0x90

    unsigned char m_pad4[0x1C];
    LanePath* m_path;     // 0x20
    unsigned char m_pad24[0xC];
    float m_offset;       // 0x30 lateral offset of the lane from the path
};
#endif
// end TODO(header)

// A traffic car driving along a Lane: it follows the lane's path at m_speed, slows down
// behind the car it follows and in front of the players, and wraps to the next segment of
// the path. vtable 0x80213368, size 0x18C
class Traffic : public tAIMoveableObject {
public:
    Traffic(int type);                                                         // 0x80091DB8
    virtual ~Traffic();                                                        // 0x80091EB8
    virtual void SetPosition(rmt::Vector* pos);                                // 0x20
    virtual void OnHit(void* unused, const rmt::Vector* pos, float impulse);   // 0x2C
    virtual void OnCollision(tCollision* collision, const rmt::Vector* pos, float impulse); // 0x30
    virtual bool IsTraffic();                                                  // 0x40
    virtual void vf44Traffic();                                                // 0x44
#ifdef PORT
    // Under the names and types of the base slots (game/tMoveableObject.h), so GCC puts these
    // overrides on slots 0x20 / 0x40 / 0x44 as CodeWarrior did (the names above, and SetPosition's
    // non-const parameter, made new slots; OnHit now matches the base declaration).
    virtual void SetPosition(const rmt::Vector* pos) { SetPosition((rmt::Vector*)pos); } // 0x20
    virtual bool vf40() { return IsTraffic(); }                                // 0x40
    virtual void vf44() { vf44Traffic(); }                                     // 0x44
#endif
    virtual int vf5C() { return 1; }                                          // 0x5C
    virtual bool HandleMessage(unsigned int state, AIMessage* message, int unk); // 0x68
    virtual void vf6C(unsigned int state);                                     // 0x6C

    void AddToGrid();
    void SetLane(Lane* lane, float t);
    void Drive(float dt);
    void AvoidPlayers();
    void Follow();
    void Accelerate(float dt);
    void SetTarget(rmt::Vector target, const rmt::Vector* from);
    void Move(rmt::Vector* pos);
    void SetFollow(tWorldObject* object);
    void SetUnk17C(void* p);
    void Advance(float dt);
    void SetLookAhead(float t);
    void Deactivate();
    void Activate();
    bool Place();

    Lane* m_lane;           // 0x118
    bool m_active;          // 0x11C
    bool m_registered;      // 0x11D counted by the TrafficManager
    float m_unk120;         // 0x120
    float m_t;              // 0x124 position along the lane path
    float m_length;         // 0x128 length of the lane path
    float m_lookAhead;      // 0x12C
    rmt::Vector m_target;   // 0x130
    rmt::Vector m_from;     // 0x13C
    float m_speed;          // 0x148
    float m_targetSpeed;    // 0x14C
    float m_maxSpeed;       // 0x150
    float m_accel;          // 0x154
    float m_segmentLength;  // 0x158
    float m_segmentPos;     // 0x15C
    float m_unk160;         // 0x160
    unsigned char m_pad164[0x10];
    int m_type;             // 0x174
    tWorldObject* m_follow; // 0x178
    void* m_unk17C;         // 0x17C
    void* m_unk180;         // 0x180
    int m_unk184;           // 0x184
    int m_unk188;           // 0x188
};

#endif
