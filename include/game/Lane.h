#ifndef GAME_LANE_H
#define GAME_LANE_H

#include "game/DirectionalSpline.h"

// game/Traffic.h carries a TODO(header) stand-in for Lane guarded by this macro; this header
// replaces it (include game/Lane.h before game/Traffic.h).
#define GAME_LANE_TRAFFIC_TODO

class Traffic;
class tPlayerDrawable;
class CPrimGroupShadow;

// Read-only view of a lane. All slots pure (vtable 0x80213B40 in the LaneManager TU).
class ILaneInformation {
public:
    virtual float GetDistanceToEnd(float t) = 0;              // 0x8
    virtual bool GetStart(rmt::Vector* out) = 0;              // 0xC
    virtual bool GetEnd(rmt::Vector* out) = 0;                // 0x10
    virtual bool GetPoint(float t, rmt::Vector* out) = 0;     // 0x14
    virtual bool GetCV(unsigned int index, rmt::Vector* out) = 0; // 0x18
    virtual float GetDensity() = 0;                           // 0x1C
    virtual bool IsUnk24() = 0;                               // 0x20
    virtual bool IsUnk25() = 0;                               // 0x24
    virtual float GetLength() = 0;                            // 0x28
    virtual float GetOffset() = 0;                            // 0x2C
    virtual bool RemoveTraffic(Traffic* traffic) = 0;         // 0x30
};

// Lane setters. All slots pure (vtable 0x80213B14 in the LaneManager TU).
class ILaneControl {
public:
    virtual void SetSpeed(float speed) = 0; // 0x8
    virtual void SetIndex(int index) = 0;   // 0xC
    virtual void SetUnk24(bool value) = 0;  // 0x10
    virtual void SetUnk25(bool value) = 0;  // 0x14
};

// A traffic lane: a DirectionalSpline path (shared by the parent lane and its child lanes, which
// are offset sideways) and the circular, position-sorted list of the Traffic cars driving on it
// (linked through Traffic+0x178 / +0x17C). Created by the LaneManager.
// vtable 0x802139B0 (CW appends the overriders of the interface slots to the end of the whole
// vtable, so through a Lane* they are slots 0x58-0xA0). size 0x50
class Lane : public tEntity, public ILaneInformation, public ILaneControl {
public:
    Lane(int index);
    virtual ~Lane() { Clear(); }
    virtual void Clear();                                     // 0x58
    virtual float GetDistanceToEnd(float t);                  // 0x5C
    virtual bool GetStart(rmt::Vector* out);                  // 0x60
    virtual bool GetEnd(rmt::Vector* out);                    // 0x64
    virtual bool GetPoint(float t, rmt::Vector* out) {        // 0x68
        return m_path->GetPoint(t, out);
    }
    virtual bool GetCV(unsigned int index, rmt::Vector* out) { // 0x6C
        DirectionalSpline* path = m_path;
        index %= path->m_count;
        rmt::Vector* pos = &path->m_cvs[index].m_position;
        out->x = pos->x;
        out->y = pos->y;
        out->z = pos->z;
        if (index == path->m_count - 1) {
            return true;
        }
        return false;
    }
    virtual float GetDensity();                               // 0x70
    virtual bool IsUnk24() { return m_unk24; }                // 0x74
    virtual bool IsUnk25() { return m_unk25; }                // 0x78
    // NONMATCHING (weak 0x800932E8, Traffic TU): frame 0x20 vs 0x18
    virtual float GetLength() {                               // 0x7C
        if (m_path) {
            return m_path->m_count - 1;
        }
        return 0.0f;
    }
    virtual float GetOffset() { return m_offset; }            // 0x80
    virtual void SetSpeed(float speed) { m_speed = speed; }   // 0x84
    virtual void SetIndex(int index) { m_index = index; }     // 0x88
    virtual void SetUnk24(bool value);                        // 0x8C
    virtual bool RemoveTraffic(Traffic* traffic);             // 0x90
    virtual void SetUnk25(bool value) { m_unk25 = value; }    // 0x94
    virtual bool AddTraffic(Traffic* traffic, float t);       // 0x98
    virtual void Update(float dt);                            // 0x9C
    virtual void UpdateTraffic();                             // 0xA0

    void SetSpline(DirectionalSpline* spline);
    void SetChildSpline(DirectionalSpline* spline);
    void SetMaxTraffic(float count);
    void InsertTraffic(Traffic* traffic);
    void AddChild(Lane* child);
    bool IsClear(const rmt::Vector* pos);
    void DeleteAllTraffic();
    bool CheckCrash(const rmt::Vector* pos);
    // implemented in the DrawTraffic TU
    void fn_800531D0(CPrimGroupShadow* shadow);
    void fn_80053540();

    float m_speed;                // 0x18
    int m_index;                  // 0x1C
    DirectionalSpline* m_path;    // 0x20
    bool m_unk24;                 // 0x24
    bool m_unk25;                 // 0x25
    float m_numTraffic;           // 0x28
    float m_maxTraffic;           // 0x2C
    float m_offset;               // 0x30 lateral offset from the path
    unsigned int m_numChildren;   // 0x34
    Lane* m_children[3];          // 0x38
    bool m_isChild;               // 0x44
    Traffic* m_traffic;           // 0x48 first car (lowest position)
};

// The lane that takes the cars knocked out of their lanes: they stay on it until they no longer
// overlap another lane's car. vtable 0x80213840. size 0x50
class CrashLane : public Lane {
public:
    CrashLane(int index) : Lane(index) {}
    virtual void Update(float dt);
    virtual void UpdateTraffic();
    virtual bool AddTraffic(Traffic* traffic, float t);

    void CheckCollisions();
};

// Defined after CrashLane: the CrashLane ctor calls it out of line (weak 0x80097758 in the
// LaneManager TU), the LaneManager inlines it.
inline Lane::Lane(int index)
    : m_index(index), m_path(0), m_unk24(false), m_unk25(false), m_numTraffic(0.0f),
      m_maxTraffic(5.0f), m_offset(0.0f), m_numChildren(0), m_isChild(false), m_traffic(0) {}

#endif
