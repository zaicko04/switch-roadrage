// UNIT-NOTE: the real TU is .text 0x8005C68C-0x8005D7D4 (cGridManager, the __sinit at 0x8005D5A8,
// then the weak std::list<int> functions and cGridManager::OnUpdate2), .data 0x8020D684-0x8020D720.
// The provisional unit game/cGridManager_2.cpp (0x8005D5FC-0x8005D7D4) is that weak tail; it
// #includes this file.
#include "game/cGridManager.h"
#include "game/PtrListIterator.h"
#include "game/cGridRenderable.h"
#include "game/cViewDisplay.h"
#include "game/CGameSettings.h"

// TODO(header): pure3d context, inventory sections and their iterator
struct tEntityTable;
struct tEntityTableIterator {
    unsigned char m_pad0[0x8];
};
extern "C" void fn_801471C8(tEntityTableIterator* self, tEntityTable* table); // ctor
extern "C" void fn_801471E8(tEntityTableIterator* self, short flags);         // dtor
extern "C" tEntity* fn_8014723C(tEntityTableIterator* self);                  // First
extern "C" tEntity* fn_80147264(tEntityTableIterator* self);                  // Next

class tInventory : public tRefCounted {
public:
    unsigned char m_pad8[0x4];
    int m_current;                  // 0xC
    unsigned char m_pad10[0x48];
    tEntityTable* m_sections[1];    // 0x58
};
extern "C" void fn_80150674(tInventory* inv, const char* name); // push current section
extern "C" void fn_80150754(tInventory* inv);                   // pop current section

struct tContext {
    tInventory* m_inventory; // 0x0
};
extern "C" tContext** fn_801402F0(); // p3d::context
inline tContext* p3dContext() { return *fn_801402F0(); }
// end TODO(header)

// The pointer-list loops build begin()/end() through the out-of-line iterator(node*) ctor.
inline PtrListIterator GridBegin(cGridPtrList& list) { return PtrListIterator(list.end_.next_); }
inline PtrListIterator GridEnd(cGridPtrList& list) { return PtrListIterator(&list.end_); }

// TODO(header): query callbacks (cGridLoader TU) and cell list head update
extern "C" void fn_8005885C(void* context, CellObject* object); // height query
extern "C" void fn_80058E7C(void* context, CellObject* object); // world query
extern "C" void fn_80057660(void* object, void* value);
#ifdef PORT
// cGrid::Add takes `const rmt::Vector*`: PowerPC passes a struct "by value" as a pointer to a
// copy, x86 copies it onto the stack.
extern "C" CellObject* fn_80056F1C(cGrid* grid, void* object, unsigned int flags, const rmt::Vector* pos);
extern "C" bool fn_80057060(cGrid* grid, CellObject* object, unsigned int flags, const rmt::Vector* pos);
#else
extern "C" CellObject* fn_80056F1C(cGrid* grid, void* object, unsigned int flags, rmt::Vector pos);
extern "C" bool fn_80057060(cGrid* grid, CellObject* object, unsigned int flags, rmt::Vector pos);
#endif
// end TODO(header)

extern "C" cRenderEngine lbl_8026A700;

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
static rmt::Vector s_unkVector3(4.3f, 1.4f, -9.08f);

// 0x8005C68C
// NONMATCHING: frame 0x20 vs 0x28 (one unused slot); otherwise only reloc names
cGridManager::cGridManager() : m_cache(500) {}

// 0x8005C73C
// NONMATCHING: code identical; only a relocation label name differs
cGridManager::~cGridManager() {}

// 0x8005C7FC
void cGridManager::fn_8005C7FC() {}

// 0x8005C800
void cGridManager::OnUpdate(FlowServer* server, int id, unsigned int x, unsigned int y,
                            unsigned int mask, int userData) {}

// 0x8005C804
void cGridManager::OnEnter(FlowServer* server, int id, unsigned int oldState,
                           unsigned int newState, int userData) {}

// 0x8005C808
// NONMATCHING: frame 0x50 vs 0x98 (target reserves more temp slots for the inventory iterator/dynamic_cast)
bool cGridManager::OnInput(FlowServer* server, int id, unsigned int oldState,
                           unsigned int newState, int userData) {
    if (!(oldState & 0x13F0) && (newState & 0x13F0)) {
        fn_80150674(p3dContext()->m_inventory, "Grids");
        tInventory* inventory = p3dContext()->m_inventory;
        tEntityTableIterator it;
        fn_801471C8(&it, inventory->m_sections[inventory->m_current]);
        for (tEntity* entity = fn_8014723C(&it); entity != 0; entity = fn_80147264(&it)) {
            cGrid* grid = dynamic_cast<cGrid*>(entity);
            if (grid) {
                m_grids.push_back((Scrooby::Drawable*&)grid);
            }
        }
        fn_80150754(p3dContext()->m_inventory);
        fn_801471E8(&it, -1);
    }
    return true;
}

// 0x8005C910
void cGridManager::OnLeave(FlowServer* server, int id, unsigned int oldState,
                           unsigned int newState, int userData) {
    if ((oldState & 0x13F0) && !(newState & 0x13F0)) {
        m_grids.clear();
        m_cache.Clear();
    }
}

// 0x8005C958
// NONMATCHING: frame 0x160 vs 0x1C8 and an r18-r23 register rotation; logic matches
void cGridManager::CreateRenderables() {
    int numPlayers = lbl_80269DA4.fn_8001825C();
    float base = 75.0f;
    if (lbl_80269DA4.m_unk4 == 4) {
        base = 125.0f;
    }
    for (int i = 0; i < numPlayers; i++) {
        lbl_8026A700.CreatePlayerView(i);
        m_views[i] = lbl_8026A700.m_playerViews[i];
    }
    for (PtrListIterator it = GridBegin(m_grids); it != GridEnd(m_grids); ++it) {
        if (((cGrid*)*it)->m_flags & 0x400008F) {
            cGridRenderable* objects = new cGridRenderable((cGrid*)*it, 0x8);
            m_renderables.push_back((Scrooby::Drawable*&)objects);
            if (lbl_80269DA4.m_unk4 == 4) {
                objects->SetFarPlane(base + 200.0f);
            } else {
                objects->SetFarPlane(base + 350.0f);
            }
            cGridRenderable* particles = new cGridRenderable((cGrid*)*it, 0x1000000);
            if (lbl_80269DA4.m_unk4 == 4) {
                particles->SetFarPlane(base + 150.0f);
            } else {
                particles->SetFarPlane(base + 150.0f);
            }
            m_renderables.push_back((Scrooby::Drawable*&)particles);
            cGridRenderable* triggers = new cGridRenderable((cGrid*)*it, 0x80);
            if (lbl_80269DA4.m_unk4 == 4) {
                triggers->SetFarPlane(base + 400.0f);
            } else {
                triggers->SetFarPlane(base + 500.0f);
            }
            m_renderables.push_back((Scrooby::Drawable*&)triggers);
            cGridRenderable* world = new cGridRenderable((cGrid*)*it, 0xC40000);
            if (lbl_80269DA4.m_unk4 == 4) {
                world->SetFarPlane(base + 200.0f);
            } else {
                world->SetFarPlane(base + 200.0f);
            }
            m_renderables.push_back((Scrooby::Drawable*&)world);
            cGridRenderable* actors = new cGridRenderable((cGrid*)*it, 0x40001022);
            if (lbl_80269DA4.m_unk4 == 4) {
                actors->SetFarPlane(base + 200.0f);
            } else {
                actors->SetFarPlane(base + 250.0f);
            }
            m_renderables.push_back((Scrooby::Drawable*&)actors);
            for (int j = 0; j < numPlayers; j++) {
                int id = m_views[j]->Add(objects, 0xF, 0x13F0);
                m_ids[j].push_back(id);
                id = m_views[j]->Add(particles, 0x9, 0x13F0);
                m_ids[j].push_back(id);
                id = m_views[j]->Add(triggers, 0x5, 0x13F0);
                m_ids[j].push_back(id);
                id = m_views[j]->Add(world, 0x8, 0x13F0);
                m_ids[j].push_back(id);
                id = m_views[j]->Add(actors, 0xB, 0x13F0);
                m_ids[j].push_back(id);
            }
        }
    }
}

// 0x8005CE3C
// NONMATCHING: the target spills the list<int> iterator to the stack (0x7C) and branches on r3 directly after the delete null-check; frame 0x58 vs 0x98
void cGridManager::DestroyRenderables() {
    int numPlayers = lbl_80269DA4.fn_8001825C();
    for (int i = 0; i < numPlayers; i++) {
        for (std::list<int>::iterator it = m_ids[i].begin(); it != m_ids[i].end(); ++it) {
            m_views[i]->Remove(*it);
        }
        m_ids[i].clear();
    }
    for (PtrListIterator it = GridBegin(m_renderables); it != GridEnd(m_renderables); ++it) {
        delete (cGridRenderable*)*it;
    }
    m_renderables.clear();
}

// 0x8005CF48
// NONMATCHING: frame 0x70 vs 0xA8; the grid pointer load is scheduled before the args in the target
bool cGridManager::GetHeight(void* owner, float* height, rmt::Vector* normal, int* surface,
                             float x, float z) {
#ifdef PORT
    // PORT_WORLD: the built Downtown -> Mountains road is ground before the terrain; its banks
    // only where they are above the terrain.
    static bool s_inRoad;
    if (!s_inRoad) {
        float y, n[3];
        int type;
        int hit = port_world_road_height(x, z, &y, n, &type);
        if (hit == 2) {
            s_inRoad = true;
            bool terrain = GetHeight(owner, height, normal, surface, x, z);
            s_inRoad = false;
            if (terrain && *height >= y) {
                return true;
            }
        }
        if (hit) {
            *height = y;
            normal->x = n[0];
            normal->y = n[1];
            normal->z = n[2];
            if (surface) {
                *surface = type;
            }
            return true;
        }
    }
#endif
    if (fn_8005935C(&m_cache, owner, height, normal, surface, x, z)) {
        return true;
    }
    m_found = false;
    m_x = x;
    m_z = z;
    *height = 0.0f;
    normal->x = 0.0f;
    normal->y = 1.0f;
    normal->z = 0.0f;
    if (surface) {
        *surface = 1;
    }
    for (PtrListIterator it = GridBegin(m_grids); it != GridEnd(m_grids); ++it) {
        if (((cGrid*)*it)->m_flags & 0x8000040) {
            ((cGrid*)*it)->ForEach(x, z, 0x8000040, (cGridCellCallback)fn_8005885C, this);
            if (m_found) {
                break;
            }
        }
    }
    if (m_found) {
        *height = m_height;
        normal->x = m_normal.x;
        normal->y = m_normal.y;
        normal->z = m_normal.z;
        if (surface) {
            *surface = m_surface;
        }
        fn_8005952C(&m_cache, owner, m_unk2C, m_unk30, m_unk34, m_unk38);
    }
    return m_found;
}

#ifdef PORT
// PORT_WORLD: the ground the cars drive on, for the terrain drawn around the built road.
extern "C" cGridManager lbl_8026A92C;
extern "C" int port_world_ground(float x, float z, float* y) {
    static int s_owner;
    rmt::Vector normal;
    return lbl_8026A92C.GetHeight(&s_owner, y, &normal, 0, x, z);
}
#endif

// 0x8005D0C4
// NONMATCHING: frame 0x78 vs 0xB0; ForEach argument scheduling differs
void cGridManager::ForEach(unsigned int mask, cGridCellCallback callback, void* context,
                           bool sameWorld, int world, float x, float z, float radius) {
    for (PtrListIterator it = GridBegin(m_grids); it != GridEnd(m_grids); ++it) {
        if (!sameWorld) {
            ((cGrid*)*it)->ForEach(x, z, radius, mask, callback, context);
        } else if (sameWorld) {
            if (world == ((cGrid*)*it)->m_world) {
                ((cGrid*)*it)->ForEach(x, z, radius, mask, callback, context);
            }
        }
    }
}

// 0x8005D1C4
// NONMATCHING: frame 0x48 vs 0x78 (the out-of-line iterator returns use larger temps); code otherwise identical
CellObject* cGridManager::Add(void* object, unsigned int flags, rmt::Vector* pos) {
    for (PtrListIterator it = GridBegin(m_grids); it != GridEnd(m_grids); ++it) {
#ifdef PORT
        CellObject* cell = fn_80056F1C((cGrid*)*it, object, flags, pos);
#else
        CellObject* cell = fn_80056F1C((cGrid*)*it, object, flags, *pos);
#endif
        if (cell) {
            return cell;
        }
    }
    return 0;
}

// 0x8005D26C
// NONMATCHING: frame 0x48 vs 0x70; code otherwise identical
void cGridManager::Add(CellObject* object, rmt::Vector* pos) {
    for (PtrListIterator it = GridBegin(m_grids); it != GridEnd(m_grids); ++it) {
#ifdef PORT
        if (fn_80057060((cGrid*)*it, object, object->m_flags, pos)) {
#else
        if (fn_80057060((cGrid*)*it, object, object->m_flags, *pos)) {
#endif
            break;
        }
    }
}

// 0x8005D308
void cGridManager::Remove(CellObject* object) {
#ifdef PORT
    if (object->m_cell) {
        ((cGridCell*)object->m_cell)->m_portDirty = 1; // cGridRenderable.cpp's cache
    }
#endif
    if (object->m_cell) {
        if (object->m_prev != 0 || object->m_next != 0) {
            if (object->m_prev == 0) {
                object->m_next->m_prev = 0;
                fn_80057660(object->m_cell, object->m_next);
            } else if (object->m_next == 0) {
                object->m_prev->m_next = 0;
            } else {
                object->m_prev->m_next = object->m_next;
                object->m_next->m_prev = object->m_prev;
            }
        } else {
            fn_80057660(object->m_cell, 0);
        }
        fn_8015A4C0(object);
    }
    object->m_next = 0;
    object->m_prev = 0;
    object->m_cell = 0;
}

// 0x8005D3C4
// NONMATCHING: frame 0x50 vs 0x90; ForEach argument scheduling differs
bool cGridManager::GetWorld(int* world, float x, float z) {
    m_found = false;
    m_x = x;
    m_z = z;
    for (PtrListIterator it = GridBegin(m_grids); it != GridEnd(m_grids); ++it) {
        if (((cGrid*)*it)->m_flags & 0x8000040) {
            m_grid = (cGrid*)*it;
            ((cGrid*)*it)->ForEach(x, z, 0x8000040, (cGridCellCallback)fn_80058E7C, this);
            if (m_found) {
                break;
            }
        }
    }
    if (m_found) {
        *world = m_grid->m_world;
    }
    return m_found;
}

// 0x8005D4B8
// NONMATCHING: frame 0x50 vs 0x90; ForEach argument scheduling differs
int cGridManager::GetWorld(float x, float z) {
    m_found = false;
    m_x = x;
    m_z = z;
    for (PtrListIterator it = GridBegin(m_grids); it != GridEnd(m_grids); ++it) {
        if (((cGrid*)*it)->m_flags & 0x8000040) {
            m_grid = (cGrid*)*it;
            ((cGrid*)*it)->ForEach(x, z, 0x8000040, (cGridCellCallback)fn_80058E7C, this);
            if (m_found) {
                break;
            }
        }
    }
    if (m_found) {
        return m_grid->m_world;
    }
    return 0;
}

// @rename 0x8005C718 __ct__Q23std28list<i,Q23std12allocator<i>>Fv
// @rename 0x8005D5A8 __sinit_cGridManager_cpp
// @rename 0x8005927C __ct__12cGroundCacheFi
// @rename 0x800592D8 __dt__12cGroundCacheFv

// (merged from game/cGridManager_2.cpp)
// @rename 0x8005D5FC __dt__Q23std28list<i,Q23std12allocator<i>>Fv
// @rename 0x8005D650 clear__Q23std28list<i,Q23std12allocator<i>>Fv
// @rename 0x8005D6C8 insert__Q23std28list<i,Q23std12allocator<i>>FQ33std28list<i,Q23std12allocator<i>>8iteratorRCi
// @rename 0x8005D7A0 __ct__Q23std28list<i,Q23std12allocator<i>>FRCQ23std12allocator<i>
// @rename 0x8005D7D0 OnUpdate2__12cGridManagerFP10FlowServeriUiUiUiUii

// Shared weak std::list<T*> implementation (__list_imp<const void*>, include/msl/list):
// @rename 0x800396F4 clear__Q23std38__list_imp<PCv,Q23std14allocator<PCv>>Fv
// @rename 0x8003976C insert__Q23std38__list_imp<PCv,Q23std14allocator<PCv>>FQ33std38__list_imp<PCv,Q23std14allocator<PCv>>8iteratorRCPCv
// @rename 0x80039838 __ct__Q23std38__list_imp<PCv,Q23std14allocator<PCv>>FRCQ23std14allocator<PCv>
