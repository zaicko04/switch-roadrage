// UNIT-NOTE: the TriggerVolumeTracker TU is .text 0x800A8CB4-0x800AA0A4, .data
// 0x80215D00-0x80215D64. Its weak tail (Vehicle's inline slot at 0x800AA090, then GetName at
// 0x800AA098) is the provisional units game/Vehicle.cpp and game/TriggerVolumeTracker_2.cpp,
// which #include this file.
#define RMT_VECTOR_ASSIGN // float-wise Vector copies (see radmath/vector.hpp)
#include "game/TriggerVolumeTracker.h"
#include "game/Locator.h"
#include "game/cGridManager.h"
#include "game/GameLoopInfo.h"
#include "game/VehicleDB.h"
#include "game/EventListener.h"

// TODO(header): the vehicle physics object (only the transform slot)
class VehiclePhysics {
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
    virtual void GetTransform(rmt::Matrix* out); // 0x28
};

// TODO(header): Vehicle (vtable __vt__7Vehicle 0x80216410, size 0x3CC)
class Vehicle {
public:
    virtual ~Vehicle();
    virtual void vf0C();
    virtual bool IsDriveable() { return true; } // 0x10 (0x800AA090, weak)
    VehiclePhysics* GetPhysics() { return m_physics; }
    const rmt::Vector& GetPosition() { return m_position; }

    unsigned char m_pad4[0x124];
    VehiclePhysics* m_physics; // 0x128
    unsigned char m_pad12C[0x58];
    rmt::Vector m_position;    // 0x184
};
extern "C" void fn_800B29B4(Vehicle* self, rmt::Vector* position); // GetPosition

// TODO(header): the camera of a human player (SuperCam; only the mode)
struct TrackerCamera {
    unsigned char m_pad0[0x9C];
    int m_mode; // 0x9C
};
// TODO(header): the human (Player, lbl_8026AA48[2]) and AI (AiPlayer, lbl_8026AE20[2]) players
struct TrackerPlayer {
    unsigned char m_pad0[0xC];
    Vehicle* m_vehicle;      // 0xC
    TrackerCamera* m_camera; // 0x10
    unsigned char m_pad14[0x1C];
};
struct TrackerAiPlayer {
    unsigned char m_pad0[0xC];
    Vehicle* m_vehicle; // 0xC
    unsigned char m_pad10[0x28];
};
extern "C" TrackerPlayer lbl_8026AA48[2];
extern "C" TrackerAiPlayer lbl_8026AE20[2];
inline TrackerPlayer* GetPlayer(int index) { return &lbl_8026AA48[index]; }
inline TrackerAiPlayer* GetAiPlayer(int index) { return &lbl_8026AE20[index]; }

// TODO(header): DBLoader (game/DBLoader.h declares a different Task block)
class DBLoader {
public:
    VehicleDB* GetVehiclePtr(int pos);
    unsigned char m_pad0[0x128];
};
extern "C" DBLoader lbl_8026A5A4;
// end TODO(header)

extern "C" GameLoop lbl_80269D14;
extern "C" EventManager lbl_80269D84;
extern "C" cGridManager lbl_8026A92C;

// @rename 0x801A3BC4 Transform__Q23rmt6VectorFRCQ23rmt6Matrix

// CSoundWrapper_2 helpers (radSoundVector is three floats)
extern "C" void fn_8006F370(const char* name);                       // PlayPlayer
extern "C" void fn_8006F39C(const char* name);                       // PlayObject
extern "C" void fn_8006F41C(const char* name);                       // StopPlayer
extern "C" void fn_8006F448(const char* name);                       // StopObject
extern "C" void fn_8006F4C8(const char* name, const rmt::Vector* p); // SetPlayerPosition
extern "C" void fn_8006F4F8(const char* name, const rmt::Vector* p); // SetObjectPosition
extern "C" void fn_8006F528(const char* name, const rmt::Vector* v); // SetPlayerVelocity
extern "C" void fn_8006F558(const char* name, const rmt::Vector* v); // SetObjectVelocity

// The ambient-sound locator's sound names (AmbSoundLocator, game/Locator.h).
struct TrackerSoundLocator {
    void Stop() {
        if (m_player) {
            fn_8006F41C(m_player);
        } else {
            fn_8006F448(m_object);
        }
        m_flags &= ~4;
    }

    unsigned char m_pad0[0x14];
    rmt::Vector m_position;  // 0x14
    unsigned int m_flags;    // 0x20 bit 2: playing, bit 3: started, bit 1: once
    unsigned char m_pad24[0x14];
    const char* m_player;    // 0x38 player sound (or 0)
    const char* m_object;    // 0x3C positional sound
};
// The event locator fields written on entry/exit (EventLocator, game/Locator.h).
struct TrackerEventLocator {
    unsigned char m_pad0[0x38];
    int m_eventMask; // 0x38
    int m_player;    // 0x3C
};

// Header-level statics seen in many game TUs (each TU has its own copy).
struct UnkHandle {
    UnkHandle() : m_id(-1) {}
    int m_id;
};
static rmt::Vector s_unkVector0(0.0f, 1.0f, 0.0f);
static UnkHandle s_unkHandle;
static rmt::Vector s_unkVector1(0.0f, 0.0f, 0.0f);
static rmt::Vector s_unkVector2(0.0f, 0.0f, 0.0f);
static rmt::Vector s_unkVector3(4.3f, 1.4f, -9.08f);

static Locator* s_nearest;

inline float Length(const rmt::Vector& v) { return rmt::Sqrt(v.x * v.x + v.y * v.y + v.z * v.z); }

inline void TriggerVolumeTracker::CheckVolume(TriggerVolume* volume) {
    if (volume->m_frame == lbl_80269D14.m_frameCount && (int)this == volume->m_visitor) {
        return;
    }
    Locator* locator = (Locator*)volume->GetLocator();
    if (locator == 0) {
        return;
    }
    if (locator->GetDataType() == 0x4000000) {
        if ((locator->m_flags & 0x40) < 1) {
            return;
        }
    } else {
        if (m_player >= 2 && locator->GetDataType() == 0x2000000) {
            return;
        }
        if (m_player < 2) {
            if (((locator->GetDataType() & 0x100000) &&
                 ((TrackerEventLocator*)locator)->m_eventMask == 1) ||
                (locator->GetDataType() & 0x2000000)) {
                int mode = GetPlayer(m_player)->m_camera->m_mode;
                if (mode == 0 || mode == 1) {
                } else {
                    return;
                }
            }
        }
    }
    volume->m_frame = lbl_80269D14.m_frameCount;
    volume->m_visitor = (int)this;
    UpdateWorldBox();
    if (TestVolume(volume)) {
        EnterVolume(volume);
    }
}

// 0x800A8CB4
// NONMATCHING: frame 0x30 vs 0x70 (the target has more inline locals), tracker/volume registers swapped (r29/r30) and the camera-mode test branches as beq/beq/b instead of beq/bne
void TriggerVolumeTracker::GridCallback(void* data, CellObject* object) {
    TriggerVolumeTracker* tracker = (TriggerVolumeTracker*)data;
    TriggerVolume* volume = (TriggerVolume*)object->m_object;
    tracker->CheckVolume(volume);
}

// 0x800A8E44
TriggerVolumeTracker::TriggerVolumeTracker()
    : m_count(0), m_player(-1), m_vehicle(0), m_radius(0.0f), m_enabled(false), m_flags(0) {}

// 0x800A8F08
TriggerVolumeTracker::~TriggerVolumeTracker() {}

// 0x800A8F64
void TriggerVolumeTracker::Init(int player) {
    m_enabled = true;
    m_player = player;
    m_position.x = 0.0f;
    m_position.y = 0.0f;
    m_position.z = 1.0f;
    Setup();
}

// 0x800A8FA4
void TriggerVolumeTracker::Setup() {
    if (m_player >= 2) {
        m_vehicle = GetAiPlayer(m_player - 2)->m_vehicle;
    } else {
        m_vehicle = GetPlayer(m_player)->m_vehicle;
    }
    VehicleDB* db = lbl_8026A5A4.GetVehiclePtr(m_player);
    m_localBox0 = db->GetTriggerBoxTopX();
    m_localBox1 = db->GetTriggerBoxP2();
    m_localBox2 = db->GetTriggerBoxP3();
    m_localBox3 = db->GetTriggerBoxBottomZ();
    if (Length(m_localBox0) > m_radius) {
        m_radius = Length(m_localBox0);
    }
    if (Length(m_localBox1) > m_radius) {
        m_radius = Length(m_localBox1);
    }
    if (Length(m_localBox2) > m_radius) {
        m_radius = Length(m_localBox2);
    }
    if (Length(m_localBox3) > m_radius) {
        m_radius = Length(m_localBox3);
    }
}

// 0x800A9208
void TriggerVolumeTracker::UpdateWorldBox() {
    rmt::Matrix m;
    m_vehicle->GetPhysics()->GetTransform(&m);
    m_worldBox0 = m_localBox0;
    m_worldBox1 = m_localBox1;
    m_worldBox2 = m_localBox2;
    m_worldBox3 = m_localBox3;
    m_worldBox0.Transform(m);
    m_worldBox1.Transform(m);
    m_worldBox2.Transform(m);
    m_worldBox3.Transform(m);
}

// 0x800A92DC
// NONMATCHING: the four by-value Vector argument temporaries for IntersectsBox are laid out in the reverse stack order
bool TriggerVolumeTracker::TestVolume(TriggerVolume* volume) {
    rmt::Matrix m;
    m_vehicle->GetPhysics()->GetTransform(&m);
    bool result = true;
    if (!volume->Contains(m.Row(3), 0.0f)) {
        if (!volume->IntersectsBox(m_worldBox0, m_worldBox1, m_worldBox2, m_worldBox3)) {
            result = false;
        }
    }
    return result;
}

// 0x800A9408
// NONMATCHING: the (unsigned char)y test compiles to beq-exit; the target has bne-continue then b-exit
void TriggerVolumeTracker::OnUpdate(FlowServer* server, int id, unsigned int x, unsigned int y,
                                    unsigned int mask, int userData) {
    if (!m_enabled) {
        return;
    }
    if (!m_vehicle->IsDriveable()) {
        return;
    }
    if ((unsigned char)y) {
    } else {
        return;
    }
    rmt::Vector position;
    fn_800B29B4(m_vehicle, &position);
    float px = position.x;
    float pz = position.z;
    m_count = 0;
    m_flags = 0;
    unsigned int i;
    for (i = 0; i < 10; i++) {
        m_eventSlots[i].m_seen = false;
        m_soundSlots[i].m_seen = false;
    }
    lbl_8026A92C.ForEach(0x80, GridCallback, this, false, 0, px, pz, m_radius);
    for (i = 0; i < 10; i++) {
        if (m_eventSlots[i].m_volume && !m_eventSlots[i].m_seen) {
            ExitEvent(m_eventSlots[i].m_volume);
            m_eventSlots[i].m_volume = 0;
        }
        if (m_soundSlots[i].m_volume && !m_soundSlots[i].m_seen) {
            ExitSound(m_soundSlots[i].m_volume);
            m_soundSlots[i].m_volume = 0;
        }
    }
}

// 0x800A95A0
void TriggerVolumeTracker::OnUpdate2(FlowServer* server, int id, unsigned int x, unsigned int y,
                                     unsigned int a, unsigned int b, int userData) {}

// 0x800A95A4
void TriggerVolumeTracker::OnEnter(FlowServer* server, int id, unsigned int oldState,
                                   unsigned int newState, int userData) {
    if (!(oldState & 0x13F0) && (newState & 0x13F0)) {
        m_count = 0;
        m_current = 0;
        for (int i = 0; i < 10; i++) {
            m_eventSlots[i].m_volume = 0;
            if (m_soundSlots[i].m_volume && !m_soundSlots[i].m_seen) {
                TrackerSoundLocator* locator =
                    (TrackerSoundLocator*)m_soundSlots[i].m_volume->GetLocator();
                if (locator == 0) {
                    continue;
                }
                locator->Stop();
            }
            m_soundSlots[i].m_volume = 0;
        }
    }
}

// 0x800A9668
bool TriggerVolumeTracker::OnInput(FlowServer* server, int id, unsigned int oldState,
                                   unsigned int newState, int userData) {
    return true;
}

// 0x800A9670
void TriggerVolumeTracker::OnLeave(FlowServer* server, int id, unsigned int oldState,
                                   unsigned int newState, int userData) {
    if (!(newState & 0x13F0) && (oldState & 0x13F0)) {
        m_count = 0;
        m_current = 0;
        m_enabled = false;
        for (int i = 0; i < 10; i++) {
            m_eventSlots[i].m_volume = 0;
            if (m_soundSlots[i].m_volume && !m_soundSlots[i].m_seen) {
                TrackerSoundLocator* locator =
                    (TrackerSoundLocator*)m_soundSlots[i].m_volume->GetLocator();
                if (locator == 0) {
                    continue;
                }
                locator->Stop();
            }
            m_soundSlots[i].m_volume = 0;
        }
    }
}

// 0x800A9738
bool TriggerVolumeTracker::IsVolumeActive(TriggerVolume* volume) {
    for (unsigned int i = 0; i < m_count; i++) {
        if (m_volumes[i] == volume) {
            return true;
        }
    }
    return false;
}

// 0x800A976C
TriggerVolume* TriggerVolumeTracker::GetActiveVolume(unsigned int mask) {
    if (!(m_flags & mask)) {
        return 0;
    }
    for (unsigned int i = 0; i < m_count; i++) {
        unsigned int type = ((Locator*)m_volumes[i]->GetLocator())->GetDataType();
        if (type & mask) {
            return m_volumes[i];
        }
    }
    return 0;
}

// 0x800A9818
bool TriggerVolumeTracker::AddToSlots(TriggerVolume* volume, TriggerSlot* slots) {
    int i;
    int index = 0;
    bool found = false;
    for (i = 0; i < 10; i++) {
        if (slots[i].m_volume == volume) {
            index = i;
            found = true;
            break;
        }
    }
    if (!found) {
        for (i = 0; i < 10; i++) {
            if (slots[i].m_volume == 0) {
                slots[i].m_volume = volume;
                slots[i].m_seen = true;
                break;
            }
        }
        return true;
    }
    slots[index].m_seen = true;
    return false;
}

// 0x800A98BC
// NONMATCHING: the two zero velocity vectors sit 4 bytes lower in the frame and two instructions are scheduled differently (locator copy to r3, TriggerEvent arg order)
void TriggerVolumeTracker::EnterVolume(TriggerVolume* volume) {
    Locator* locator = volume->GetLocator();
    if (locator == 0) {
        return;
    }
    unsigned int type = locator->GetDataType();
    if (type & 0x21200) {
        m_current = locator;
        m_position = m_vehicle->GetPosition();
    }
    if ((type & 0x100000) || (type & 0x2000000)) {
        if (AddToSlots(volume, m_eventSlots)) {
            ((TrackerEventLocator*)locator)->m_player = m_player;
            lbl_80269D84.TriggerEvent(0x42, locator);
        }
    } else if (type & 0x4000) {
        if (AddToSlots(volume, m_soundSlots)) {
            TrackerSoundLocator* sound = (TrackerSoundLocator*)locator;
            if (sound && (sound->m_flags & 4) < 1 &&
                (((sound->m_flags & 2) >= 1 && (sound->m_flags & 8) < 1) ||
                 (sound->m_flags & 2) < 1)) {
                if (sound->m_player) {
                    fn_8006F370(sound->m_player);
                    fn_8006F4C8(sound->m_player, &sound->m_position);
                    rmt::Vector velocity(0.0f, 0.0f, 0.0f);
                    fn_8006F528(sound->m_player, &velocity);
                } else {
                    fn_8006F39C(sound->m_object);
                    fn_8006F4F8(sound->m_object, &sound->m_position);
                    rmt::Vector velocity(0.0f, 0.0f, 0.0f);
                    fn_8006F558(sound->m_object, &velocity);
                }
                sound->m_flags |= 4;
                sound->m_flags |= 8;
            }
        }
    } else if (m_count < 10) {
        m_flags |= type;
        m_volumes[m_count] = volume;
        m_count++;
    }
}

// 0x800A9AA4
void TriggerVolumeTracker::RemoveVolume(TriggerVolume* volume) {
    if (volume == 0) {
        return;
    }
    Locator* locator = (Locator*)volume->m_locator;
    if (locator == 0) {
        return;
    }
    unsigned int type = locator->GetDataType();
    if ((type & 0x100000) || (type & 0x2000000)) {
        for (int i = 0; i < 10; i++) {
            if (m_eventSlots[i].m_volume == volume) {
                ExitEvent(m_eventSlots[i].m_volume);
                m_eventSlots[i].m_volume = 0;
                m_eventSlots[i].m_seen = false;
                return;
            }
        }
    } else if (type & 0x4000) {
        for (int i = 0; i < 10; i++) {
            if (m_soundSlots[i].m_volume == volume) {
                ExitSound(m_soundSlots[i].m_volume);
                m_soundSlots[i].m_volume = 0;
                m_soundSlots[i].m_seen = false;
                return;
            }
        }
    } else {
        for (unsigned int i = 0; i < m_count; i++) {
            if (m_volumes[i] == volume) {
                RemoveIndex(i);
                return;
            }
        }
    }
}

// 0x800A9C00
TriggerVolume* TriggerVolumeTracker::RemoveVolumeAt(rmt::Vector* position, unsigned int type) {
    TriggerVolume* result = 0;
    unsigned int i;
    if ((type & 0x100000) || (type & 0x2000000)) {
        for (i = 0; i < 10; i++) {
            if (m_eventSlots[i].m_volume && m_eventSlots[i].m_volume->Contains(*position, 0.0f)) {
                ExitEvent(m_eventSlots[i].m_volume);
                result = m_eventSlots[i].m_volume;
                m_eventSlots[i].m_volume = 0;
                m_eventSlots[i].m_seen = false;
                break;
            }
        }
    } else if (type & 0x4000) {
        for (i = 0; i < 10; i++) {
            if (m_soundSlots[i].m_volume && m_soundSlots[i].m_volume->Contains(*position, 0.0f)) {
                ExitSound(m_soundSlots[i].m_volume);
                result = m_soundSlots[i].m_volume;
                m_soundSlots[i].m_volume = 0;
                m_soundSlots[i].m_seen = false;
                break;
            }
        }
    } else {
        for (i = 0; i < m_count; i++) {
            if (m_volumes[i]->Contains(*position, 0.0f)) {
                result = m_volumes[i];
                RemoveIndex(i);
                break;
            }
        }
    }
    return result;
}

// 0x800A9DF4
// NONMATCHING: the code is identical, but the target's symbol table splits the unreachable tail (`b` + `blr`) of this function off as fn_800A9E80 and fn_800A9E84, so the target symbol is 8 bytes shorter
void TriggerVolumeTracker::RemoveIndex(unsigned int index) {
    unsigned int i;
    for (i = index + 1; i < m_count; i++)
        ; // sic: the shift loop has an empty body
    m_volumes[i - 1] = m_volumes[i];
    m_volumes[m_count] = 0;
    m_count--;
}

// 0x800A9E88
void TriggerVolumeTracker::ExitEvent(TriggerVolume* volume) {
    Locator* locator = (Locator*)volume->GetLocator();
    if (locator) {
        ((TrackerEventLocator*)locator)->m_player = m_player;
        lbl_80269D84.TriggerEvent(0x43, locator);
    }
}

// 0x800A9ECC
void TriggerVolumeTracker::ExitSound(TriggerVolume* volume) {
    TrackerSoundLocator* locator = (TrackerSoundLocator*)volume->GetLocator();
    if (locator) {
        locator->Stop();
    }
}

// 0x800A9F24
Locator* TriggerVolumeTracker::GetCurrentLocator() {
    return m_current;
}

// 0x800A9F2C
// NONMATCHING: the position local sits at 0x28 instead of 0x2C (frame size matches)
Locator* TriggerVolumeTracker::GetNearestLocator() {
    if (m_current == 0) {
        return 0;
    }
    rmt::Vector delta;
    rmt::Vector position;
    fn_800B29B4(m_vehicle, &position);
    delta.Sub(position, m_current->m_position);
    float dist = delta.Magnitude();
    if (dist > 500.0f) {
        s_nearest = 0;
        lbl_8026A92C.ForEach(0x21200, NearestCallback, this, false, 0, position.x, position.z,
                             100.0f);
        m_current = s_nearest;
    }
    return m_current;
}

// 0x800AA008
void TriggerVolumeTracker::GetPosition(rmt::Vector* out) {
    out->x = m_position.x;
    out->y = m_position.y;
    out->z = m_position.z;
}

// 0x800AA024
void TriggerVolumeTracker::NearestCallback(void* data, CellObject* object) {
    if (s_nearest == 0) {
        s_nearest = (Locator*)object->m_object;
    }
}

// @rename 0x800AA03C __sinit_TriggerVolumeTracker_cpp
// @rename 0x800A8EE8 __ct__16SoundTriggerSlotFv
// @rename 0x800A8EF8 __ct__11TriggerSlotFv

// (merged from game/Vehicle.cpp)
// @rename 0x800AA090 IsDriveable__7VehicleFv
// (merged from game/TriggerVolumeTracker_2.cpp)
// @rename 0x800AA098 GetName__20TriggerVolumeTrackerFv
