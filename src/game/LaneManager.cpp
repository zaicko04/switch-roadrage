// UNIT-NOTE: the LaneManager TU is .text 0x80096EF0-0x800978BC (__sinit 0x8009771C, .ctors
// 0x801FC494), .data 0x80213A78-0x80213BD0, .sdata 0x802A2F70-0x802A2FE0. The provisional unit
// game/LaneManager_2.cpp (0x80096F14-0x800978BC) is the rest of it; it #includes this file.
#include "game/LaneManager.h"
#include "game/Traffic.h"

// TODO(header): MSL stdio
extern "C" int sprintf(char* buf, const char* fmt, ...);
// end TODO(header)

// TODO(header): pure3d context, inventory sections and their iterator
struct tEntityTable;
struct tEntityTableIterator {
    unsigned char m_pad0[0x8];
};
extern "C" void fn_801471C8(tEntityTableIterator* self, tEntityTable* table); // ctor
extern "C" void fn_801471E8(tEntityTableIterator* self, short flags);         // dtor
extern "C" tEntity* fn_8014723C(tEntityTableIterator* self);                  // First
extern "C" tEntity* fn_80147264(tEntityTableIterator* self);                  // Next
extern "C" unsigned long long fn_80146F38(const char* name);                  // tName::MakeUID

class tSafeEntityCasterBase {
public:
    tSafeEntityCasterBase() {}
    virtual void* Cast(tEntity* entity) = 0;
};

template <class T>
class tSafeEntityCaster : public tSafeEntityCasterBase {
public:
    virtual void* Cast(tEntity* entity) { return dynamic_cast<T*>(entity); }
};

class tInventory : public tRefCounted {
public:
    virtual tEntity* Find(tSafeEntityCasterBase* caster, unsigned long long uid); // 0xC
    virtual void Store(tEntity* entity);                                           // 0x10

    template <class T>
    T* FindUID(unsigned long long uid) {
        tSafeEntityCaster<T> caster;
        T* found = (T*)Find(&caster, uid);
        return found;
    }

    unsigned char m_pad8[0x4];
    int m_current;               // 0xC
    unsigned char m_pad10[0x48];
    tEntityTable* m_sections[1]; // 0x58
};
extern "C" void fn_80150090(tInventory* inv, const char* name); // AddSection
extern "C" void fn_80150154(tInventory* inv, const char* name); // DeleteSection
extern "C" void fn_801503B8(tInventory* inv, const char* name); // RemoveSectionElements
extern "C" void fn_80150674(tInventory* inv, const char* name); // PushSection
extern "C" void fn_80150754(tInventory* inv);                   // PopSection

struct tContext {
    tInventory* m_inventory; // 0x0
};
#ifndef PURE3D_TPLATFORM_GET_TODO
#define PURE3D_TPLATFORM_GET_TODO
class tPlatform {
public:
    static tPlatform* Get(); // 0x801402F0
    tContext* m_context;     // 0x0
};
#endif
inline tInventory* p3dInventory() { return tPlatform::Get()->m_context->m_inventory; }

// Iterates the entities of type T in the inventory's current section.
template <class T>
class tInventoryIterator {
public:
    tInventoryIterator() {
        m_store = p3dInventory();
        m_store->AddRef();
        tEntityTableIterator* raw = (tEntityTableIterator*)operator new(sizeof(tEntityTableIterator));
        if (raw) {
            fn_801471C8(raw, m_store->m_sections[m_store->m_current]);
        }
        m_raw = raw;
    }
    ~tInventoryIterator() {
        fn_8015A4C0(m_store);
        fn_801471E8(m_raw, 1);
    }
    T* First() {
        tEntity* entity = fn_8014723C(m_raw);
        if (dynamic_cast<T*>(entity)) {
            return (T*)entity;
        }
        return Next();
    }
    T* Next();

    tInventory* m_store;          // 0x0
    tEntityTableIterator* m_raw;  // 0x4
};

template <class T>
inline T* tInventoryIterator<T>::Next() {
    tEntity* entity;
    for (entity = fn_80147264(m_raw); entity != 0 && !dynamic_cast<T*>(entity);
         entity = fn_80147264(m_raw)) {
    }
    return (T*)entity;
}
// end TODO(header)

extern "C" int lbl_802A2E4C; // maximum number of cars per lane at density 1 (25)

// Header-level statics seen in many game TUs (each TU has its own copy).
// TODO(header): unknown 8-byte type whose constructor sets its first word to -1
struct UnkHandle {
    UnkHandle() : m_id(-1) {}
    int m_id;     // 0x0
    int m_unk4;   // 0x4
};
// end TODO(header)
static rmt::Vector s_unkVector0(0.0f, 1.0f, 0.0f);
static UnkHandle s_unkHandle;
static rmt::Vector s_unkVector1(0.0f, 0.0f, 0.0f);
static rmt::Vector s_unkVector2(0.0f, 0.0f, 0.0f);

// 0x80096EF0
LaneManager::LaneManager() {
    m_lanes = 0;
}

// 0x80096F14
// NONMATCHING: frame 0x260 vs 0x188 (the original reserves ~0xD0 more stack below the name buffer) and the spline/index registers are shifted by one
void LaneManager::Load() {
    fn_80150090(p3dInventory(), "Lanes");
    fn_80150674(p3dInventory(), "Splines");
    tInventoryIterator<DirectionalSpline> it;
    DirectionalSpline* spline = it.First();
    unsigned int index = 0;
    m_lanes = new Lane*[GetNumLanes()];
    for (unsigned int i = 0; i < GetNumLanes(); i++) {
        m_lanes[i] = 0;
    }
    while (spline) {
        spline->AddToGrid();
        Lane* lane = new Lane(index);
        m_lanes[index] = lane;
        lane->AddRef();
        lane->SetSpline(spline);
        lane->SetMaxTraffic(lbl_802A2E4C * spline->m_density);
        lane->SetSpeed(spline->m_speed);
        char name[0x100];
        sprintf(name, "Lane%d", index);
        lane->SetUID(fn_80146F38(name));
        fn_80150674(p3dInventory(), "Lanes");
        p3dInventory()->Store(lane);
        unsigned int j;
        unsigned int numChildren = spline->m_numChildren;
        for (j = 0; j < numChildren; j++) {
            unsigned int childIndex = index + j + 1;
            Lane* child = new Lane(childIndex);
            m_lanes[childIndex] = child;
            child->AddRef();
            child->SetChildSpline(spline);
            child->m_isChild = true;
            child->SetMaxTraffic(lbl_802A2E4C * spline->m_children[j].m_density);
            child->SetSpeed(spline->m_children[j].m_speed);
            child->m_offset = spline->m_children[j].m_offset;
            sprintf(name, "Lane%dChild%d", index, j);
            // the original names the parent lane here, not the child
            lane->SetUID(fn_80146F38(name));
            p3dInventory()->Store(child);
            lane->AddChild(child);
        }
        fn_80150754(p3dInventory());
        spline = it.Next();
        index = j + index + 1;
    }
    m_lanes[DirectionalSpline::s_laneCount] = new CrashLane(DirectionalSpline::s_laneCount);
    fn_80150754(p3dInventory());
}

// 0x800973E8
void LaneManager::AddCrashTraffic(Traffic* traffic) {
    m_lanes[DirectionalSpline::s_laneCount]->AddTraffic(traffic, traffic->m_t);
}

// 0x80097428
// NONMATCHING: the loop counter and the cached count swap registers
void LaneManager::Update(unsigned int ms) {
    float dt = ms / 1000.0f;
    unsigned int count = GetNumLanes();
    for (unsigned int i = 0; i < count; i++) {
        m_lanes[i]->Update(dt);
    }
}

// 0x800974D0
// NONMATCHING: the loop counter and the cached count swap registers (reading s_laneCount + 1
// directly fixes the offset register but drops the GetNumLanes frame slot)
bool LaneManager::IsClear(const rmt::Vector* pos) {
    unsigned int count = GetNumLanes();
    for (unsigned int i = 0; i < count; i++) {
        if (!m_lanes[i]->IsClear(pos)) {
            return false;
        }
    }
    return true;
}

// 0x80097544
// NONMATCHING: frame 8 larger in the original; loop registers swapped
bool LaneManager::CheckCrash(const rmt::Vector* pos) {
    unsigned int count = DirectionalSpline::s_laneCount;
    bool crashed = false;
    for (unsigned int i = 0; i < count; i++) {
        if (m_lanes[i]->CheckCrash(pos)) {
            crashed = true;
        }
    }
    return crashed;
}

// 0x800975B4
void LaneManager::fn_800975B4() {}

// 0x800975B8
LaneManager::~LaneManager() {}

// 0x80097614
void LaneManager::OnUpdate(FlowServer* server, int id, unsigned int x, unsigned int y,
                           unsigned int mask, int userData) {}

// 0x80097618
bool LaneManager::OnInput(FlowServer* server, int id, unsigned int oldState, unsigned int newState,
                          int userData) {
    if (!(oldState & 0x13F0) && (newState & 0x13F0)) {
        Load();
    }
    return true;
}

// 0x8009764C
// NONMATCHING: frame 0x68 vs 0x38 (the original saves r27-r31 with stmw) and loop register allocation
void LaneManager::OnLeave(FlowServer* server, int id, unsigned int oldState, unsigned int newState,
                          int userData) {
    if ((oldState & 0x13F0) && !(newState & 0x13F0)) {
        unsigned int count = GetNumLanes();
        unsigned int i;
        for (i = 0; i < count; i++) {
            m_lanes[i]->DeleteAllTraffic();
        }
        for (i = 0; i < GetNumLanes(); i++) {
            if (m_lanes[i]) {
                fn_8015A4C0(m_lanes[i]);
            }
        }
        delete[] m_lanes;
        fn_801503B8(p3dInventory(), "Lanes");
        fn_80150154(p3dInventory(), "Lanes");
    }
}

// @stripped
DirectionalSpline* FindSpline(unsigned long long uid) {
    return p3dInventory()->FindUID<DirectionalSpline>(uid);
}

// @rename 0x8009771C __sinit_LaneManager_cpp

// (merged from game/LaneManager_2.cpp)
// @rename 0x80096F14 Load__11LaneManagerFv
// @rename 0x800973E8 AddCrashTraffic__11LaneManagerFP7Traffic
// @rename 0x80097428 Update__11LaneManagerFUi
// @rename 0x800974D0 IsClear__11LaneManagerFPCQ23rmt6Vector
// @rename 0x80097544 CheckCrash__11LaneManagerFPCQ23rmt6Vector
// @rename 0x800975B4 fn_800975B4__11LaneManagerFv
// @rename 0x800975B8 __dt__11LaneManagerFv
// @rename 0x80097614 OnUpdate__11LaneManagerFP10FlowServeriUiUiUii
// @rename 0x80097618 OnInput__11LaneManagerFP10FlowServeriUiUii
// @rename 0x8009764C OnLeave__11LaneManagerFP10FlowServeriUiUii
// @rename 0x8009771C __sinit_LaneManager_cpp
// @rename 0x80097758 __ct__4LaneFi
// @rename 0x800977FC Next__39tInventoryIterator<17DirectionalSpline>Fv
// @rename 0x80097874 OnUpdate2__11LaneManagerFP10FlowServeriUiUiUiUii
// @rename 0x80097878 OnEnter__11LaneManagerFP10FlowServeriUiUii
// @rename 0x8009787C GetName__11LaneManagerFv
// @rename 0x80097888 Cast__38tSafeEntityCaster<17DirectionalSpline>FP7tEntity
