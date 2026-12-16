// The DataLoadManager TU: .text 0x800C0868-0x800C2324 (__sinit 0x800C22D0), then its weak tail
// in the provisional unit game/DynamicDataObj.cpp (see the UNIT-NOTE there).
#define PURE3D_P3DCONTEXT_GAME_FORM
#include "game/DataLoadManager.h"
#include "pure3d/tEntityStore.h"
#include "pure3d/tFileFTT.h"
#include "pddi/pddiRenderContext.h"
#include "game/DynamicDataObj.h"
#include "game/cGridManager.h"
#include "game/CGameSettings.h"

// TODO(header): MSL C library
extern "C" int sprintf(char* buf, const char* fmt, ...);
extern "C" void fn_800FF7DC(void* base, unsigned long count, unsigned long size,
                            int (*compare)(const void*, const void*)); // qsort
inline void qsort(void* base, unsigned long count, unsigned long size,
                  int (*compare)(const void*, const void*)) {
    fn_800FF7DC(base, count, size, compare);
}
extern "C" double fn_80102C0C(double x, double y); // pow
extern "C" float sqrtf(float x);
extern "C" float __float_nan[];
extern "C" float __float_huge[];
// end TODO(header)

// TODO(header): MSL <cmath> helpers as the game sees them
inline double pow(double x, double y) {
    return fn_80102C0C(x, y);
}
inline double pow(double x, const int& y) {
    return pow(x, (double)y);
}
inline double sqrt(double x) {
    if (x > 0.0) {
        double guess = __frsqrte(x);
        guess = .5 * guess * (3.0 - guess * guess * x);
        guess = .5 * guess * (3.0 - guess * guess * x);
        guess = .5 * guess * (3.0 - guess * guess * x);
        guess = .5 * guess * (3.0 - guess * guess * x);
        double result = x * guess;
        return result;
    } else if (x == 0) {
        return 0;
    } else if (x) {
        return *__float_nan;
    }
    return *__float_huge;
}
// end TODO(header)

// pure3d context, inventory, load manager, file stream. The game TUs reach them through
// p3d::context-style inlines that keep a named local each (one stack slot per level).
// The tInventory section functions are called by address (pure3d/tEntityStore.h): its inline
// forwarding members add a stack slot per call when the argument is not a constant.
// TODO(header): tInventory 0x80150410 (frees up to <budget> bytes of a section; returns the
// amount freed), still defined under its address in src/pure3d/tInventory.cpp.
extern "C" int fn_80150410(tInventory* inventory, unsigned long long section, int budget);
// end TODO(header)
inline tContext* p3dCurrentContext() {
    tContext* context = p3dContext();
    return context;
}
inline tInventory* p3dInventory() {
    tInventory* inventory = p3dCurrentContext()->m_inventory;
    return inventory;
}
inline pddiRenderContext* p3dRenderContext() {
    pddiRenderContext* context = p3dContext()->m_renderContext;
    return context;
}
inline tLoadManager* p3dLoadManager() {
    tLoadManager* manager = p3dContext()->m_loadManager;
    return manager;
}

class SuperCam;
// TODO(header): Player / Vehicle (lbl_8026AA48[2]); only what UpdateCandidates reads
struct DLMVehicleUnk120 {
    unsigned char m_pad0[0x84];
    rmt::Matrix m_transform; // 0x84
};
struct DLMVehicle {
    unsigned char m_pad0[0x120];
    DLMVehicleUnk120* m_unk120; // 0x120
    unsigned char m_pad124[0x60];
    rmt::Vector m_forward;      // 0x184
};
struct DLMPlayer {
    unsigned char m_pad0[0xC];
    DLMVehicle* m_vehicle; // 0xC
    SuperCam* m_camera;    // 0x10
    unsigned char m_pad14[0x1C];
};
extern "C" DLMPlayer lbl_8026AA48[2];
// end TODO(header)

extern "C" cGridManager lbl_8026A92C;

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
// The fifth static (4.3, 1.4, -9.08) is SuperCam.h's s_superCamOffset.
#include "game/SuperCam.h"

// TODO(header): CGameSettings inline (game mode 2/3 streams dynamic data)
inline CGameSettings* GameSettings() {
    CGameSettings* settings = &lbl_80269DA4;
    return settings;
}
// end TODO(header)

// 0x800C0868
DataLoadManager::DataLoadManager() {
    m_loadedCount = 0;
    m_candidateCount = 0;
    m_sectionCount = 0;
    m_loading = 0;
    m_lastPos.x = 0.0f;
    m_lastPos.y = 0.0f;
    m_lastPos.z = 0.0f;
    m_world = 0;
    m_playerPos.x = 0.0f;
    m_playerPos.y = 0.0f;
    m_playerPos.z = 0.0f;
}

// 0x800C08D0
DataLoadManager::~DataLoadManager() {}

// 0x800C0934
void DataLoadManager::Init() {}

// 0x800C0938
void DataLoadManager::OnUpdate(FlowServer* server, int id, unsigned int x, unsigned int y,
                               unsigned int mask, int userData) {
    int mode = GameSettings()->m_unk4;
    if (mode == 2 || mode == 3) {
        if (m_loading == 0) {
            UpdateCandidates();
            UnloadSections(8000);
            LoadNext();
            ActivateLoaded(8000);
        }
    }
}

// 0x800C09B4
void DataLoadManager::OnUpdate2(FlowServer* server, int id, unsigned int x, unsigned int y,
                                unsigned int a, unsigned int b, int userData) {}

// 0x800C09B8
void DataLoadManager::OnEnter(FlowServer* server, int id, unsigned int oldState,
                              unsigned int newState, int userData) {
    if (!(oldState & 0x13F0) && (newState & 0x13F0)) {
        int mode = lbl_80269DA4.m_unk4;
        if (mode == 2 || mode == 3) {
            m_loading = 0;
            m_playerPos.x = 0.0f;
            m_playerPos.y = 0.0f;
            m_playerPos.z = 0.0f;
            m_candidateCount = 0;
            m_loadedCount = 0;
            m_sectionCount = 0;
            m_lastPos.x = 0.0f;
            m_lastPos.y = 0.0f;
            m_lastPos.z = 0.0f;
            m_world = 0;
            int track = lbl_80269DA4.m_unk18;
            switch (track) {
            case 0:
                m_start.x = -1116.0f;
                m_start.y = 0.0f;
                m_start.z = 533.0f;
                break;
            case 1:
                m_start.x = -1961.0f;
                m_start.y = 0.0f;
                m_start.z = 910.0f;
                break;
            case 2:
                m_start.x = -1813.0f;
                m_start.y = 0.0f;
                m_start.z = -1249.0f;
                break;
            case 3:
                m_start.x = -632.0f;
                m_start.y = 0.0f;
                m_start.z = -1378.0f;
                break;
            case 4:
                m_start.x = 1376.0f;
                m_start.y = 0.0f;
                m_start.z = -2753.0f;
                break;
            case 5:
                m_start.x = 884.0f;
                m_start.y = 0.0f;
                m_start.z = -1094.0f;
                break;
            default:
                m_start.x = 0.0f;
                m_start.y = 0.0f;
                m_start.z = 0.0f;
                break;
            }
            UpdateCandidates();
            LoadAll();
        }
    }
}

// 0x800C0B34
bool DataLoadManager::OnInput(FlowServer* server, int id, unsigned int oldState,
                              unsigned int newState, int userData) {
    return true;
}

// 0x800C0B3C
void DataLoadManager::OnLeave(FlowServer* server, int id, unsigned int oldState,
                              unsigned int newState, int userData) {
    if ((oldState & 0x13F0) && !(newState & 0x13F0)) {
        int mode = lbl_80269DA4.m_unk4;
        if (mode == 2 || mode == 3) {
            p3dLoadManager()->WaitAsync();
            p3dRenderContext()->vf17C();
            for (int i = 0; i < m_loadedCount; i++) {
                m_loaded[i]->Unload();
                fn_801503B8(p3dInventory(), m_loaded[i]->GetDataName());
                fn_80150154(p3dInventory(), m_loaded[i]->GetDataName());
            }
            m_candidateCount = 0;
            m_loadedCount = 0;
            m_sectionCount = 0;
        }
    }
}

// NONMATCHING: frame 0x48 smaller (target keeps ~0x4C of extra temporaries below dir, likely Vector arithmetic); target evaluates the ForEach arguments as x+dir.x, radius, z+dir.z, m_world and loads the position components in another order
// 0x800C0C64
void DataLoadManager::UpdateCandidates() {
    for (int i = 0; i < m_candidateCount; i++) {
        m_candidates[i]->SetCandidate(false);
    }
    m_candidateCount = 0;

    DLMPlayer* player = &lbl_8026AA48[0];
    rmt::Matrix transform = player->m_vehicle->m_unk120->m_transform;
    rmt::Vector pos(transform.m[3][0], 0.0f, transform.m[3][2]);
    float z;
    float x;
    x = pos.x;
    m_playerPos.x = x;
    z = pos.z;
    m_playerPos.z = z;
    rmt::Vector dir;
    player->m_camera->GetDirection(&dir);
    rmt::Vector forward = player->m_vehicle->m_forward;
#ifdef PORT
    // PORT_WORLD: measure from the start point of the location the player is in (OnEnter's table).
    if (port_world() && port_world_zone() >= 0) {
        static const float s_starts[6][2] = {{-1116.0f, 533.0f}, {-1961.0f, 910.0f},
                                             {-1813.0f, -1249.0f}, {-632.0f, -1378.0f},
                                             {1376.0f, -2753.0f}, {884.0f, -1094.0f}};
        m_start.x = s_starts[port_world_zone()][0];
        m_start.z = s_starts[port_world_zone()][1];
    }
#endif
    float dx = m_start.x - pos.x;
    float dy = m_start.y - pos.y;
    float dz = m_start.z - pos.z;
    lbl_8026A92C.GetWorld(&m_world, x, z);
    bool far;
    if (sqrtf(dx * dx + dy * dy + dz * dz) < 400.0f) {
        far = false;
    } else {
        far = true;
    }

    if (m_world == 3) {
        lbl_8026A92C.ForEach(0x10000000, AddCandidate, this, far, m_world, x, z, 200.0f);
        dir.Scale(600.0f);
        forward.Scale(600.0f);
        lbl_8026A92C.ForEach(0x10000000, AddCandidate, this, far, m_world, x + dir.x, z + dir.z, 400.0f);
        lbl_8026A92C.ForEach(0x10000000, AddCandidate, this, far, m_world, x + forward.x, z + forward.z, 400.0f);
    } else if (m_world == 2 && far) {
        lbl_8026A92C.ForEach(0x10000000, AddCandidate, this, far, m_world, x, z, 900.0f);
    } else if (m_world == 5 && far) {
        lbl_8026A92C.ForEach(0x10000000, AddCandidate, this, far, m_world, 150.0f + x, 150.0f + z, 450.0f);
    } else if (m_world == 4 && far) {
        lbl_8026A92C.ForEach(0x50000000, AddCandidate, this, far, m_world, x, z, 200.0f);
        dir.Scale(500.0f);
        forward.Scale(500.0f);
        lbl_8026A92C.ForEach(0x10000000, AddCandidate, this, far, m_world, x + dir.x, z + dir.z, 300.0f);
        lbl_8026A92C.ForEach(0x10000000, AddCandidate, this, far, m_world, x + forward.x, z + forward.z, 300.0f);
    } else {
        lbl_8026A92C.ForEach(0x10000000, AddCandidate, this, far, m_world, x, z, 200.0f);
        dir.Scale(500.0f);
        forward.Scale(500.0f);
        lbl_8026A92C.ForEach(0x10000000, AddCandidate, this, far, m_world, x + dir.x, z + dir.z, 400.0f);
        lbl_8026A92C.ForEach(0x10000000, AddCandidate, this, far, m_world, x + forward.x, z + forward.z, 400.0f);
    }
    SortCandidates(m_candidates, m_candidateCount, true);
}

// 0x800C1134
void DataLoadManager::SortCandidates(DynamicDataObj** objects, int count, bool ascending) {
    for (int i = 0; i < count; i++) {
        objects[i]->m_distance = GetDistance(objects[i]);
    }
    int (*compare)(const void*, const void*); // frame filler
    if (ascending) {
        qsort(objects, count, 4, CompareAscending);
    } else {
        qsort(objects, count, 4, CompareDescending);
    }
}

// NONMATCHING: frame now matches; each inlined map[] temporary group sits 4 bytes lower than in the target (allocator temps 12 apart vs 8) and the name buffer 4 higher
// 0x800C11D8
void DataLoadManager::LoadNext() {
    if (m_candidateCount > 0) {
        int index;
        bool found = false;
        for (int i = 0; i < m_candidateCount && !found; i++) {
            if (m_candidates[i]->GetState() == DynamicDataObj::UNLOADED) {
                if (!IsSectionLoaded(m_candidates[i]->GetDataName())) {
                    found = true;
                    index = i;
                }
            }
        }
        if (found) {
            DynamicDataObj* object = m_candidates[index];
            object->SetState(DynamicDataObj::LOADING);
            m_loading = 1;
            int section = FindSection(tName::MakeUID(object->GetDataName()));
            if (section >= 0) {
                m_sections[section].m_state = 2;
            }
            char name[256];
            sprintf(name, "%s.p3d", object->GetDataName());
            tFileFTT* file = new tFileFTT(name, false);
            fn_80150090(p3dInventory(), object->GetDataName());
            p3dLoadManager()->AsyncLoad(file, object->GetDataName(),
                        this, object, 0);
        }
    }
}

// NONMATCHING: stack slot offsets / frame size (inline-depth temporaries)
// 0x800C1518
void DataLoadManager::LoadAll() {
    for (int i = 0; i < m_candidateCount; i++) {
        if (m_candidates[i]->GetState() == DynamicDataObj::UNLOADED) {
            if (!IsSectionLoaded(m_candidates[i]->GetDataName())) {
                DynamicDataObj* object = m_candidates[i];
                char name[256];
                sprintf(name, "%s.p3d", lbl_8027CDD0[object->m_dataUID].c_str());
                tFileFTT* file = new tFileFTT(name, true);
                fn_80150090(p3dInventory(), lbl_8027CDD0[object->m_dataUID].c_str());
                fn_80150674(p3dInventory(), lbl_8027CDD0[object->m_dataUID].c_str());
                p3dLoadManager()->Load(file, 0);
                fn_80150754(p3dInventory());
                AddSection(lbl_8027CDD0[object->m_dataUID].c_str());
                ActivateLoaded(-1);
            }
        }
    }
}

// 0x800C180C
bool DataLoadManager::IsSectionLoaded(const char* name) {
    unsigned long long uid = tName::MakeUID(name);
    for (int i = 0; i < m_sectionCount; i++) {
        if (uid == m_sections[i].m_uid && m_sections[i].m_state == 0) {
            return true;
        }
    }
    return false;
}

// 0x800C1888
void DataLoadManager::ActivateLoaded(int max) {
    int count = 0;
    bool done = false;
    for (int i = 0; i < m_candidateCount && !done; i++) {
        if (m_candidates[i]->GetState() == DynamicDataObj::UNLOADED) {
            if (IsSectionLoaded(m_candidates[i]->GetDataName())) {
                if (m_loadedCount + 1 < MAX_OBJECTS) {
                    m_candidates[i]->Load();
                    AddLoaded(m_candidates[i]);
                    count++;
                }
            }
        }
        if (max != -1 && count >= max) {
            done = true;
        }
    }
}

// 0x800C19B8
void DataLoadManager::AddLoaded(DynamicDataObj* object) {
    m_loaded[m_loadedCount] = object;
    m_loadedCount++;
}

// 0x800C19D8
void DataLoadManager::AddSection(const char* name) {
    if (!IsSectionLoaded(name)) {
        m_sections[m_sectionCount].m_uid = tName::MakeUID(name);
        m_sections[m_sectionCount].m_state = 0;
        m_sectionCount++;
    }
}

// 0x800C1AA4
void DataLoadManager::ReleaseUnused(int max) {
    int count = 0;
    for (int i = 0; i < m_loadedCount && count < max; i++) {
        if (!(m_loaded[i]->m_flags & 0x40) && m_loaded[i]->IsDisplayed() == 0) {
            if (IsSectionLoaded(m_loaded[i]->GetDataName())) {
                int users = 0;
                unsigned long long uid = tName::MakeUID(m_loaded[i]->GetDataName());
                for (int j = 0; j < m_candidateCount; j++) {
                    if (tName::MakeUID(m_candidates[j]->GetDataName()) == uid) {
                        users++;
                    }
                }
                if (users == 0) {
                    int index = FindSection(uid);
                    m_sections[index].m_state = 1;
                }
            }
            RemoveLoaded(i);
            i--;
            count++;
        }
    }
}

// NONMATCHING: regalloc only (target i=r30 via addi r30,r29,0, used=r29, remaining=r31, section ptr=r28; ours ptr=r31, remaining=r28, i=li 0)
// 0x800C1C58
void DataLoadManager::UnloadSections(int budget) {
    ReleaseUnused(budget);
    int i;
    int used = 0;
    for (i = used; i < m_sectionCount && used < budget; i++) {
        if (m_sections[i].m_state == 1) {
            p3dContext()->m_renderContext->vf17C();
            int remaining = budget - used;
            if ((used += fn_80150410(p3dInventory(), m_sections[i].m_uid, remaining)) == 0) {
                fn_80150290(p3dInventory(), m_sections[i].m_uid);
                RemoveSection(m_sections[i].m_uid);
                i--;
            }
        }
    }
}

// 0x800C1D30
int DataLoadManager::FindSection(unsigned long long uid) {
    for (int i = 0; i < m_sectionCount; i++) {
        if (uid == m_sections[i].m_uid) {
            return i;
        }
    }
    return -1;
}

// 0x800C1D78
void DataLoadManager::RemoveSection(unsigned long long uid) {
    int index = FindSection(uid);
    if (index >= 0) {
        for (int i = index; i < m_sectionCount - 1; i++) {
            m_sections[i].m_uid = m_sections[i + 1].m_uid;
            m_sections[i].m_state = m_sections[i + 1].m_state;
        }
        m_sectionCount--;
    }
}

// 0x800C1E0C
void DataLoadManager::RemoveLoaded(int index) {
    m_loaded[index]->Unload();
    for (int i = index; i < m_loadedCount - 1; i++) {
        m_loaded[i] = m_loaded[i + 1];
    }
    m_loadedCount--;
}

// NONMATCHING: in the target the second (AddSection) GetDataName sits one inline level deeper: allocator ctor, ~pair and __rep::c_str are called out of line; frame 0x10 smaller. Extra inline wrappers push map[] itself out of line
// 0x800C1E90
void DataLoadManager::Done(int status, unsigned int id, void* userData) {
    DynamicDataObj* object = (DynamicDataObj*)userData;
    int section = FindSection(tName::MakeUID(lbl_8027CDD0[object->m_dataUID].c_str()));
    if (section >= 0) {
        m_sections[section].m_state = 0;
    } else {
        AddSection(object->GetDataName());
    }
    object->Load();
    AddLoaded(object);
    m_loading = 0;
}

// 0x800C20A8
void DataLoadManager::AddCandidate(void* context, CellObject* cell) {
    DynamicDataObj* object = (DynamicDataObj*)cell->m_object;
    if (!(object->m_flags & 0x40)) {
        DataLoadManager* self = (DataLoadManager*)context;
        if (self->m_candidateCount + 1 < MAX_OBJECTS) {
            self->m_candidates[self->m_candidateCount] = object;
            self->m_candidateCount++;
            object->SetCandidate(true);
        }
    }
}

// 0x800C210C
int DataLoadManager::CompareAscending(const void* a, const void* b) {
    DynamicDataObj* objA = *(DynamicDataObj**)a;
    DynamicDataObj* objB = *(DynamicDataObj**)b;
    if (objA->m_distance > objB->m_distance) {
        return 1;
    }
    if (objA->m_distance < objB->m_distance) {
        return -1;
    }
    return 0;
}

// 0x800C2140
int DataLoadManager::CompareDescending(const void* a, const void* b) {
    DynamicDataObj* objA = *(DynamicDataObj**)a;
    DynamicDataObj* objB = *(DynamicDataObj**)b;
    if (objA->m_distance < objB->m_distance) {
        return 1;
    }
    if (objA->m_distance > objB->m_distance) {
        return -1;
    }
    return 0;
}

// NONMATCHING: pos lives at sp+0x40 in the target vs sp+0x50 here (stack slot order; the pow/sqrt inline slots sit above it in the target)
// 0x800C2174
float DataLoadManager::GetDistance(DynamicDataObj* object) {
    rmt::Vector pos;
    rmt::Vector* p = &pos;
    p->x = object->m_pos.x;
    p->y = object->m_pos.y;
    p->z = object->m_pos.z;
    float d = sqrt(pow(m_playerPos.x - object->m_pos.x, 2) + pow(m_playerPos.z - pos.z, 2));
    return d;
}

// 0x800C22D0
// (__sinit_DataLoadManager_cpp: the header-level statics above)
