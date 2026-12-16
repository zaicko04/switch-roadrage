#ifndef GAME_LOCATOR_H
#define GAME_LOCATOR_H

// The locator hierarchy: points placed in the level (car starts, pickups and dropoffs, camera
// positions, pedestrian spots, ambient sounds, intersections, waypoints, events). They are
// loaded by LocatorLoader (game/LocatorLoader.cpp, chunk 0x1003) into the "Locators" inventory
// section and allocated from per-type pools (game/Locator_2.cpp, fn_800A70F0).
// The Locator TU (Locator.cpp) holds TriggerLocator and TimedTriggerLocator; the other classes
// are implemented in the Locator_2 TU.
#include "msl/list"

// TODO(header): pure3d tRefCounted / tEntity (tEntity ctor 0x80146E40, dtor 0x80146E88)
#ifndef PURE3D_TREFCOUNTED_TODO
#define PURE3D_TREFCOUNTED_TODO
class tRefCounted {
public:
    tRefCounted();
    virtual ~tRefCounted();
    void AddRef() { m_refCount++; }
    int m_refCount; // 0x4
};
extern "C" void fn_8015A4C0(tRefCounted* obj); // tRefCounted::Release
#endif
#if !defined(PURE3D_TENTITY_PE_TODO) && !defined(PURE3D_TCHUNKHANDLER_SGEO_TODO)
#define PURE3D_TENTITY_PE_TODO
class tEntity : public tRefCounted {
public:
    tEntity();
    virtual ~tEntity();
    unsigned long long m_uid; // 0x8
};
#endif
// end TODO(header)

// TODO(header): rmt::Vector (radmath)
#include "radmath/radmath.hpp"
// end TODO(header)

namespace Scrooby {
class Drawable;
}
class TriggerVolume;
class Pedestrian;

// The pointer list instance: the target calls the same weak std::list<T*> functions as
// CGuiScreenCredits / cGridManager (ctor 0x80039838, insert 0x8003976C, clear 0x800396F4), so
// the element type must be the same pointer type. The elements are TriggerVolume*.
typedef std::list<Scrooby::Drawable*> LocatorPtrList;

// The locator types, in the order of the type-name table (LocatorLoader TU, "CARSTART"...).
namespace LocatorType {
enum Type {
    CARSTART,     // 0 CarStartLocator
    PICKUP,       // 1 PickupLocator
    DROPOFF,      // 2 DropoffLocator
    CAMERAPOS,    // 3 CameraLocator
    PEDESTRIAN,   // 4 PedestrianLocator
    AMBSOUND,     // 5 AmbSoundLocator
    CV,           // 6 (no pool: spline control points are SplineCVLocator)
    INTERSECTION, // 7 IntersectionLocator
    WAYPOINT,     // 8 WaypointLocator
    EVENT,        // 9 EventLocator
    CAMERAEVENT,  // 10 CutCamEventLocator
    MISSIONTHING, // 11 MissionThingLocator
    NUM_TYPES     // 12
};
}

// One entry of the type-name table (LocatorLoader TU .data 0x802150F8, 12 entries).
struct LocatorTypeName {
    const char* m_name; // 0x0
    int m_type;         // 0x4 LocatorType::Type
};
extern LocatorTypeName* gLocatorTypeNames; // lbl_802A3358

// vtable 0x80215098: { dtor, GetDataType (pure) }. size 0x28
class Locator : public tEntity {
public:
    Locator() {
        m_id = -1;
        m_flags = 0;
    }
    virtual ~Locator() {}
    // A single bit naming the concrete class (0x10 pickup, 0x20 dropoff, 0x400 camera, ...).
    virtual unsigned int GetDataType() = 0; // 0xC

    void GetPosition(rmt::Vector* out) {
        out->x = m_position.x;
        out->y = m_position.y;
        out->z = m_position.z;
    }
    void SetPosition(rmt::Vector pos) {
        m_position.x = pos.x;
        m_position.y = pos.y;
        m_position.z = pos.z;
    }

    int m_id;               // 0x10 (-1; trip locators: neighbourhood * 100 + number)
    rmt::Vector m_position; // 0x14
    unsigned int m_flags;   // 0x20 bit 0: active
    unsigned int m_unk24;   // 0x24
};

// A locator with trigger volumes. vtable 0x802150A8, size 0x38
class TriggerLocator : public Locator {
public:
    TriggerLocator() {}
    virtual ~TriggerLocator();                    // 0x800A4F90
    virtual unsigned int GetDataType() { return 0; } // 0x80054604 (weak, DrawTrigger TU)
    virtual void Update(unsigned int elapsed) {}  // 0x80054600 (weak, DrawTrigger TU)
    virtual unsigned int GetTime() { return 0; }  // 0x800545F8 (weak, DrawTrigger TU)

    void AddTriggerVolume(TriggerVolume* volume); // 0x800A5084
    TriggerVolume* GetTriggerVolume() {
        return (TriggerVolume*)((LocatorPtrList::node*)m_volumes.end_.next_)->value_;
    }

    LocatorPtrList m_volumes; // 0x28 TriggerVolume*
    unsigned int m_unk34;     // 0x34
};

// A trigger locator with a running timer (0..0x7FFF, started at a pseudo-random phase).
// vtable 0x80215080, size 0x40
class TimedTriggerLocator : public TriggerLocator {
public:
    TimedTriggerLocator();                        // 0x800A50DC
    virtual ~TimedTriggerLocator() {}             // 0x800A5238 (weak)
    virtual void Update(unsigned int elapsed);    // 0x800A5190
    virtual unsigned int GetTime();               // 0x800A51B4

    unsigned int m_time;  // 0x38
    unsigned int m_unk3C; // 0x3C
};

// vtable 0x80215B3C, size 0x40
class CarStartLocator : public TriggerLocator {
public:
    CarStartLocator();                       // 0x800A6544
    virtual ~CarStartLocator() {}            // 0x800A79A4
    virtual unsigned int GetDataType() { return 0x200; } // 0x800A7B10 (weak)

    float m_rotation;     // 0x38 ("facing=")
    unsigned int m_unk3C; // 0x3C
};

// vtable 0x80215AF0, size 0xA0
class PickupLocator : public TimedTriggerLocator {
public:
    PickupLocator();                                   // 0x800A65C4
    virtual ~PickupLocator() {}                        // 0x800A7930
    virtual unsigned int GetDataType() { return 0x10; } // 0x800A7B08 (weak)
    unsigned long long GetDropoff(unsigned int index); // 0x800A6A28
    void AddDropoff(unsigned long long uid);           // 0x800A6A3C
    void SetSpecial(int special) { m_special = special; }

    unsigned long long m_dropoffs[10]; // 0x40 dropoff locator names
    unsigned int m_numDropoffs;        // 0x90
    int m_dropoff;                     // 0x94 the chosen dropoff
    void* m_passenger;                 // 0x98 the passenger waiting here
    int m_special;                     // 0x9C ("special=")
};

// vtable 0x80215A9C, size 0x40
class DropoffLocator : public TimedTriggerLocator {
public:
    DropoffLocator();                       // 0x800A6614
    virtual ~DropoffLocator() {}            // 0x800A78BC
    virtual unsigned int GetDataType() { return 0x20; } // 0x800A7B00 (weak)
    void SetTransition(int transition);     // 0x800A6A60 (flags 0x80/0x100/0x200)
    int GetTransition();                    // 0x800A6AD8
};

// vtable 0x80215A50, size 0x38
class CameraLocator : public Locator {
public:
    CameraLocator();                   // 0x800A6650
    virtual ~CameraLocator() {}        // 0x800A7848
    virtual unsigned int GetDataType() { return 0x400; } // 0x800A7AF8 (weak)
    void SetTarget(rmt::Vector target) {
        m_target.x = target.x;
        m_target.y = target.y;
        m_target.z = target.z;
    }

    rmt::Vector m_target; // 0x28 ("target=")
    unsigned int m_unk34; // 0x34
};

// vtable 0x802158A0, size 0x38
class PedestrianLocator : public Locator {
public:
    PedestrianLocator();                // 0x800A66A8
    virtual ~PedestrianLocator();       // 0x800A6940
    virtual unsigned int GetDataType() { return 0x2000; } // 0x800A7AD8 (weak)

    Pedestrian* m_pedestrian; // 0x28
    unsigned int m_frame;     // 0x2C
    unsigned long long m_uid; // 0x30 model name ("name=")
};

// vtable 0x80215858, size 0x40
class AmbSoundLocator : public TriggerLocator {
public:
    AmbSoundLocator();                  // 0x800A6728
    virtual ~AmbSoundLocator();         // 0x800A69B4
    virtual unsigned int GetDataType() { return 0x4000; } // 0x800A7AD0 (weak)
    void SetSoundName(const char* name); // 0x800A6C4C

    char* m_soundName;      // 0x38
    unsigned int m_soundHash; // 0x3C
};

// vtable 0x802159EC, size 0x40
class IntersectionLocator : public TimedTriggerLocator {
public:
    IntersectionLocator();              // 0x800A67EC
    virtual ~IntersectionLocator() {}   // 0x800A77D4
    virtual unsigned int GetDataType() { return 0x1000; } // 0x800A7AF0 (weak)
};

// vtable 0x80215994, size 0x40
class WaypointLocator : public TimedTriggerLocator {
public:
    WaypointLocator();                  // 0x800A6828
    virtual ~WaypointLocator() {}       // 0x800A7760
    virtual unsigned int GetDataType() { return 0x20000; } // 0x800A7AE8 (weak)
};

// vtable 0x80215940, size 0x40
class EventLocator : public TriggerLocator {
public:
    EventLocator();                     // 0x800A6864
    virtual ~EventLocator() {}          // 0x800A76FC
    virtual unsigned int GetDataType() { return 0x100000; } // 0x800A2D54 (weak)

    void SetEvent(int event) { m_eventMask = 1 << event; }

    unsigned int m_eventMask; // 0x38
    unsigned int m_unk3C;     // 0x3C (2)
};

// vtable 0x8021580C, size 0x60
class CutCamEventLocator : public EventLocator {
public:
    CutCamEventLocator() { m_numCameras = 0; m_unk5C = 0; } // 0x800A7A08
    virtual ~CutCamEventLocator() {}            // 0x800A7688
    virtual unsigned int GetDataType() { return 0x2000000; } // 0x800A7AC8 (weak)
    void AddCamera(CameraLocator* camera);      // 0x800A6B0C
    CameraLocator* FindCamera(rmt::Vector* pos, float minDist); // 0x800A6B34

    CameraLocator* m_cameras[6]; // 0x40
    unsigned int m_numCameras;   // 0x58
    unsigned int m_unk5C;        // 0x5C
};

// vtable 0x80215928, size 0x48
class MissionThingLocator : public TimedTriggerLocator {
public:
    MissionThingLocator();              // 0x800A68F0
    virtual ~MissionThingLocator() {}   // 0x800A7614
    virtual unsigned int GetDataType() { return 0x4000000; } // 0x800A7AE0 (weak)

    int m_mission;        // 0x40 the mission number (1-based)
    unsigned int m_unk44; // 0x44
};

#endif
