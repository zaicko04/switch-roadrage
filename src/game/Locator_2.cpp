// The locator pool TU: the out-of-line constructors and methods of the concrete locator classes
// and the pools that preallocate them per locator type (LocatorCountLoader sizes the pools,
// LocatorLoader takes locators from them, SimpleLoad creates/destroys the pool object).
// UNIT-NOTE: one TU, .text 0x800A6544-0x800A7B34. The provisional units MissionThingLocator,
// CutCamEventLocator, EventLocator, WaypointLocator, IntersectionLocator, CameraLocator,
// DropoffLocator, PickupLocator, CarStartLocator, Locator_3, CutCamEventLocator_2,
// AmbSoundLocator, PedestrianLocator, MissionThingLocator_2, WaypointLocator_2,
// IntersectionLocator_2, CameraLocator_2, DropoffLocator_2 and PickupLocator_2
// (0x800A7614-0x800A7B10) are its weak tail (implicit destructors, the inline
// CutCamEventLocator ctor, the inline GetDataType() overrides); the first 0x24 bytes of the
// TriggerVolume unit (0x800A7B10-0x800A7B34: CarStartLocator::GetDataType, the pool entry ctor and
// two std::allocator ctors) belong here too. .data: the jump tables at 0x80215650-0x8021573C and
// the RTTI/vtables 0x80215740-0x80215B54.
#include "game/tMoveableObject.h"
#include "game/Locator.h"

// TODO(header): MSL C library
extern "C" unsigned long strlen(const char* s);
extern "C" char* strcpy(char* dst, const char* src);
extern "C" int fn_800FF94C(); // rand
// end TODO(header)

#include "pure3d/tEntityStore.h"

// TODO(header): SplineCVLocator (its vtable and inline virtuals are emitted in the Lane TU,
// vtable 0x80213A64; see include/game/DirectionalSpline.h)
class DirectionalSpline;
class SplineCVLocator {
public:
    SplineCVLocator();
#ifdef PORT
    // As in game/DirectionalSpline.h, so this TU's constructor emits the vtable (an optimising
    // GCC no longer emits it in the Lane TU).
    virtual ~SplineCVLocator() {}
    virtual unsigned int GetType() { return 0x8000; }
#else
    virtual ~SplineCVLocator();
    virtual unsigned int GetType();
#endif

    void SetSpline(DirectionalSpline* spline);
    DirectionalSpline* GetSpline();

    rmt::Vector m_position;      // 0x4
    unsigned int m_index;        // 0x10
    DirectionalSpline* m_spline; // 0x14
};
// end TODO(header)

// One preallocated array of locators of one type.
struct LocatorPoolEntry {
    LocatorPoolEntry() {
        m_count = 0;
        m_used = 0;
        m_data = 0;
    }
    unsigned int m_count; // 0x0
    unsigned int m_used;  // 0x4
    void* m_data;         // 0x8
    unsigned int m_type;  // 0xC
};

// The pools of preallocated locators, one per locator type (type 6 has none). size 1
class LocatorPool {
public:
    LocatorPool();
    ~LocatorPool();
    static Locator* GetLocator(LocatorPoolEntry pool, unsigned int i);
    Locator* GetNext(int type);
    static void Allocate(int type, unsigned int count);
};

// Header-level statics seen in many game TUs (each TU has its own copy).
// TODO(header): unknown 8-byte type whose constructor sets its first word to -1
struct UnkHandle {
    UnkHandle() : m_id(-1) {}
    int m_id;   // 0x0
    int m_unk4; // 0x4
};
// end TODO(header)
static rmt::Vector s_unkVector0(0.0f, 1.0f, 0.0f);
static UnkHandle s_unkHandle;
static rmt::Vector s_unkVector1(0.0f, 0.0f, 0.0f);
static rmt::Vector s_unkVector2(0.0f, 0.0f, 0.0f);

static LocatorPoolEntry s_pools[11];

// TODO(header): string hash (h = h * 31 + c) used for sound names
inline unsigned int MakeKey(const char* s) {
    if (s != 0) {
        unsigned int key = 0;
        while (*s != 0) {
            key = (key << 5) - key + *s;
            s++;
        }
        return key;
    }
    return 0;
}
// end TODO(header)

// 0x800A6544
// NONMATCHING: code identical; only the float literal's label name differs (lbl_ vs @n)
CarStartLocator::CarStartLocator() {
    m_rotation = 0.0f;
}

// 0x800A65C4
PickupLocator::PickupLocator() {
    m_numDropoffs = 0;
    m_dropoff = 0;
    m_passenger = 0;
    m_special = 0;
}

// 0x800A6614
DropoffLocator::DropoffLocator() {}

// 0x800A6650
CameraLocator::CameraLocator() {}

// 0x800A66A8
PedestrianLocator::PedestrianLocator() {
    m_pedestrian = 0;
    m_frame = 0;
    m_uid = 0;
    m_flags &= ~0x10;
    m_flags &= ~0x20;
}

// 0x800A6728
AmbSoundLocator::AmbSoundLocator() {
    m_soundName = 0;
    m_flags &= ~0x2;
    m_flags &= ~0x4;
    m_flags &= ~0x8;
}

// 0x800A67D0
SplineCVLocator::SplineCVLocator() {
    m_index = 0;
    m_spline = 0;
}

// 0x800A67EC
IntersectionLocator::IntersectionLocator() {}

// 0x800A6828
WaypointLocator::WaypointLocator() {}

// 0x800A6864
EventLocator::EventLocator() {
    m_eventMask = 0;
    m_unk3C = 2;
}

// 0x800A68F0
MissionThingLocator::MissionThingLocator() {
    m_mission = 0;
    m_flags &= ~0x40;
}

// 0x800A6940
PedestrianLocator::~PedestrianLocator() {}

// 0x800A69B4
AmbSoundLocator::~AmbSoundLocator() {
    if (m_soundName != 0) {
        delete[] m_soundName;
    }
}

// 0x800A6A28
unsigned long long PickupLocator::GetDropoff(unsigned int index) {
    return m_dropoffs[index];
}

// 0x800A6A3C
void PickupLocator::AddDropoff(unsigned long long uid) {
    m_dropoffs[m_numDropoffs] = uid;
    m_numDropoffs++;
}

// 0x800A6A60
void DropoffLocator::SetTransition(int transition) {
    m_flags &= ~0x80;
    m_flags &= ~0x100;
    m_flags &= ~0x200;
    switch (transition) {
    case 0:
        m_flags |= 0x80;
        break;
    case 1:
        m_flags |= 0x100;
        break;
    case 2:
        m_flags |= 0x200;
        break;
    }
}

// 0x800A6AD8
int DropoffLocator::GetTransition() {
    if ((m_flags & 0x80) >= 1) {
        return 0;
    }
    if ((m_flags & 0x100) >= 1) {
        return 1;
    }
    return 2;
}

// 0x800A6B0C
void CutCamEventLocator::AddCamera(CameraLocator* camera) {
    if (camera == 0) {
        return;
    }
    m_cameras[m_numCameras] = camera;
    m_numCameras++;
}

// 0x800A6B34
CameraLocator* CutCamEventLocator::FindCamera(rmt::Vector* pos, float minDist) {
    if (m_numCameras != 0) {
        float zero = 0.0f;
        if (minDist == zero) {
            return m_cameras[fn_800FF94C() % m_numCameras];
        }
        unsigned int i;
        unsigned int index = fn_800FF94C() % m_numCameras;
        for (i = 0; i < m_numCameras; i++) {
            rmt::Vector d;
            d.Sub(*pos, m_cameras[index]->m_position);
            float dist = d.Magnitude();
            if (dist >= minDist) {
                return m_cameras[index];
            }
            index++;
            index %= m_numCameras;
        }
    }
    return 0;
}

// 0x800A6C4C
void AmbSoundLocator::SetSoundName(const char* name) {
    if (m_soundName != 0) {
        delete[] m_soundName;
    }
    m_soundName = new char[strlen(name) + 1];
    strcpy(m_soundName, name);
    m_soundHash = MakeKey(name);
}

// 0x800A6CF4
void SplineCVLocator::SetSpline(DirectionalSpline* spline) {
    m_spline = spline;
}

// 0x800A6CFC
DirectionalSpline* SplineCVLocator::GetSpline() {
    return m_spline;
}

// 0x800A6D04
Locator* LocatorPool::GetLocator(LocatorPoolEntry pool, unsigned int i) {
    if (i < pool.m_count) {
        switch (pool.m_type) {
        case 0:
            return &((CarStartLocator*)pool.m_data)[i];
        case 1:
            return &((PickupLocator*)pool.m_data)[i];
        case 2:
            return &((DropoffLocator*)pool.m_data)[i];
        case 3:
            return &((CameraLocator*)pool.m_data)[i];
        case 4:
            return &((PedestrianLocator*)pool.m_data)[i];
        case 5:
            return &((AmbSoundLocator*)pool.m_data)[i];
        case 7:
            return &((IntersectionLocator*)pool.m_data)[i];
        case 8:
            return &((WaypointLocator*)pool.m_data)[i];
        case 9:
            return &((EventLocator*)pool.m_data)[i];
        case 10:
            return &((CutCamEventLocator*)pool.m_data)[i];
        case 11:
            return &((MissionThingLocator*)pool.m_data)[i];
        default:
            return 0;
        }
    }
    return 0;
}

// 0x800A6DF4
LocatorPool::LocatorPool() {}

// 0x800A6DF8
// NONMATCHING: frame 0x88 vs 0x98. Routing the Remove through two named-result inlines
// (context, inventory: the p3d::inventory chain) gives the right frame but the inlined
// GetLocator's by-value copy still sits 4 bytes low (an inline-level 4-byte slot below it is
// missing), and the target keeps &pool->m_data in r24 (addi r24,r29,8 before the m_data test;
// a `void*&` local schedules the addi after it)
LocatorPool::~LocatorPool() {
    for (unsigned int type = 0; type < 12; type++) {
        if (type == 6) {
            continue;
        }
        LocatorPoolEntry* pool = &s_pools[type > 6 ? type - 1 : type];
        for (unsigned int i = 0; i < pool->m_count; i++) {
            tPlatform::Get()->GetContext()->GetInventory()->Remove(GetLocator(*pool, i));
        }
        if (pool->m_data != 0) {
            switch (pool->m_type) {
            case 0:
                delete[] (CarStartLocator*)pool->m_data;
                break;
            case 1:
                delete[] (PickupLocator*)pool->m_data;
                break;
            case 2:
                delete[] (DropoffLocator*)pool->m_data;
                break;
            case 3:
                delete[] (CameraLocator*)pool->m_data;
                break;
            case 4:
                delete[] (PedestrianLocator*)pool->m_data;
                break;
            case 5:
                delete[] (AmbSoundLocator*)pool->m_data;
                break;
            case 7:
                delete[] (IntersectionLocator*)pool->m_data;
                break;
            case 8:
                delete[] (WaypointLocator*)pool->m_data;
                break;
            case 9:
                delete[] (EventLocator*)pool->m_data;
                break;
            case 10:
                delete[] (CutCamEventLocator*)pool->m_data;
                break;
            case 11:
                delete[] (MissionThingLocator*)pool->m_data;
                break;
            }
        }
        pool->m_count = 0;
        pool->m_data = 0;
        pool->m_used = 0;
    }
}

// 0x800A70F0
Locator* LocatorPool::GetNext(int type) {
    Locator* locator = 0;
    if (type != 6) {
        if (type > 6) {
            type--;
        }
        if (s_pools[type].m_used < s_pools[type].m_count) {
            locator = GetLocator(s_pools[type], s_pools[type].m_used);
            s_pools[type].m_used++;
        }
    }
    return locator;
}

// 0x800A724C
void LocatorPool::Allocate(int type, unsigned int count) {
    if (s_pools[type].m_count != 0 || type >= 12) {
        return;
    }
    int index = type;
    if (type > 6) {
        index--;
    }
    switch (type) {
    case 0:
        s_pools[index].m_data = new CarStartLocator[count];
        break;
    case 1:
        s_pools[index].m_data = new PickupLocator[count];
        break;
    case 2:
        s_pools[index].m_data = new DropoffLocator[count];
        break;
    case 3:
        s_pools[index].m_data = new CameraLocator[count];
        break;
    case 4:
        s_pools[index].m_data = new PedestrianLocator[count];
        break;
    case 5:
        s_pools[index].m_data = new AmbSoundLocator[count];
        break;
    case 7:
        s_pools[index].m_data = new IntersectionLocator[count];
        break;
    case 8:
        s_pools[index].m_data = new WaypointLocator[count];
        break;
    case 9:
        s_pools[index].m_data = new EventLocator[count];
        break;
    case 10:
        s_pools[index].m_data = new CutCamEventLocator[count];
        break;
    case 11:
        s_pools[index].m_data = new MissionThingLocator[count];
        break;
    }
    if (type != 6) {
        s_pools[index].m_count = count;
        s_pools[index].m_type = type;
        for (unsigned int i = 0; i < count; i++) {
            GetLocator(s_pools[index], i)->AddRef();
        }
    }
}

// list<T*>'s allocator conversion (a local template ctor), out of line in the CutCamEventLocator ctor
// 0x800A7B2C
// 0x800A75A0

// @rename 0x800A4F90 __dt__14TriggerLocatorFv
// @rename 0x800A50DC __ct__19TimedTriggerLocatorFv
// @rename 0x800A7614 __dt__19MissionThingLocatorFv
// @rename 0x800A7688 __dt__18CutCamEventLocatorFv
// @rename 0x800A76FC __dt__12EventLocatorFv
// @rename 0x800A7760 __dt__15WaypointLocatorFv
// @rename 0x800A77D4 __dt__19IntersectionLocatorFv
// @rename 0x800A7848 __dt__13CameraLocatorFv
// @rename 0x800A78BC __dt__14DropoffLocatorFv
// @rename 0x800A7930 __dt__13PickupLocatorFv
// @rename 0x800A79A4 __dt__15CarStartLocatorFv
// @rename 0x800A7A08 __ct__18CutCamEventLocatorFv
// @rename 0x800A7AC8 GetDataType__18CutCamEventLocatorFv
// @rename 0x800A7AD0 GetDataType__15AmbSoundLocatorFv
// @rename 0x800A7AD8 GetDataType__17PedestrianLocatorFv
// @rename 0x800A7AE0 GetDataType__19MissionThingLocatorFv
// @rename 0x800A7AE8 GetDataType__15WaypointLocatorFv
// @rename 0x800A7AF0 GetDataType__19IntersectionLocatorFv
// @rename 0x800A7AF8 GetDataType__13CameraLocatorFv
// @rename 0x800A7B00 GetDataType__14DropoffLocatorFv
// @rename 0x800A7B08 GetDataType__13PickupLocatorFv

// (merged from game/MissionThingLocator.cpp)
// @rename 0x800A7614 __dt__19MissionThingLocatorFv
// (merged from game/CutCamEventLocator.cpp)
// @rename 0x800A7688 __dt__18CutCamEventLocatorFv
// (merged from game/EventLocator.cpp)
// @rename 0x800A76FC __dt__12EventLocatorFv
// (merged from game/WaypointLocator.cpp)
// @rename 0x800A7760 __dt__15WaypointLocatorFv
// (merged from game/IntersectionLocator.cpp)
// @rename 0x800A77D4 __dt__19IntersectionLocatorFv
// (merged from game/CameraLocator.cpp)
// @rename 0x800A7848 __dt__13CameraLocatorFv
// (merged from game/DropoffLocator.cpp)
// @rename 0x800A78BC __dt__14DropoffLocatorFv
// (merged from game/PickupLocator.cpp)
// @rename 0x800A7930 __dt__13PickupLocatorFv
// (merged from game/CarStartLocator.cpp)
// @rename 0x800A79A4 __dt__15CarStartLocatorFv
// (merged from game/Locator_3.cpp)
// @rename 0x800A7A08 __ct__18CutCamEventLocatorFv
// (merged from game/CutCamEventLocator_2.cpp)
// @rename 0x800A7AC8 GetDataType__18CutCamEventLocatorFv
// (merged from game/AmbSoundLocator.cpp)
// @rename 0x800A7AD0 GetDataType__15AmbSoundLocatorFv
// (merged from game/PedestrianLocator.cpp)
// @rename 0x800A7AD8 GetDataType__17PedestrianLocatorFv
// (merged from game/MissionThingLocator_2.cpp)
// @rename 0x800A7AE0 GetDataType__19MissionThingLocatorFv
// (merged from game/WaypointLocator_2.cpp)
// @rename 0x800A7AE8 GetDataType__15WaypointLocatorFv
// (merged from game/IntersectionLocator_2.cpp)
// @rename 0x800A7AF0 GetDataType__19IntersectionLocatorFv
// (merged from game/CameraLocator_2.cpp)
// @rename 0x800A7AF8 GetDataType__13CameraLocatorFv
// (merged from game/DropoffLocator_2.cpp)
// @rename 0x800A7B00 GetDataType__14DropoffLocatorFv
// (merged from game/PickupLocator_2.cpp)
// @rename 0x800A7B08 GetDataType__13PickupLocatorFv
// @rename 0x800A7B10 GetDataType__15CarStartLocatorFv
// @rename 0x800A7B18 __ct__16LocatorPoolEntryFv

// Shared weak std::list<T*> implementation (__list_imp<const void*>, include/msl/list):
// @rename 0x800396F4 clear__Q23std38__list_imp<PCv,Q23std14allocator<PCv>>Fv
// @rename 0x8003976C insert__Q23std38__list_imp<PCv,Q23std14allocator<PCv>>FQ33std38__list_imp<PCv,Q23std14allocator<PCv>>8iteratorRCPCv
// @rename 0x80039838 __ct__Q23std38__list_imp<PCv,Q23std14allocator<PCv>>FRCQ23std14allocator<PCv>
// @rename 0x800A7B30 __ct__Q23std31allocator<PQ27Scrooby8Drawable>Fv
