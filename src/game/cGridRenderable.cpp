// UNIT-NOTE: the real TU is .text 0x8005D7D4-0x8005E048 (cGridRenderable, with the weak
// tWorldObject / tAIMoveableObject / Pedestrian Display inlines at 0x8005DDCC-0x8005DE48 and
// the __sinit at 0x8005DFF4), .data 0x8020D720-0x8020D768.
#include "game/cGridRenderable.h"
#include "game/cGridLoader.h"
#include "game/cRenderEngine.h"
#include "game/CGameSettings.h"
#include "game/GameLoopInfo.h"
#include "game/DrawTrigger.h"

// TODO(header): pure3d context, pddi render context, view, camera, matrix stack
class pddiRenderContext {
public:
    virtual void vf8();
    virtual void vfC();
    virtual void vf10();
    virtual void vf14();
#ifdef PORT
    virtual void port_dtor_slot_vf14(); // GCC's second destructor slot
#endif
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
    virtual void vf58();
    virtual void vf5C();
    virtual void vf60();
    virtual void vf64();
    virtual void vf68();
    virtual void vf6C();
    virtual void vf70();
    virtual void vf74();
    virtual void vf78();
    virtual void vf7C();
    virtual void vf80();
    virtual void vf84();
    virtual void vf88();
    virtual void vf8C();
    virtual void vf90();
    virtual void vf94();
    virtual void vf98();
    virtual void vf9C();
    virtual void vfA0();
    virtual void vfA4();
    virtual void vfA8();
    virtual void vfAC();
    virtual void vfB0();
    virtual void vfB4();
    virtual void vfB8();
    virtual void vfBC();
    virtual void vfC0();
    virtual void vfC4();
    virtual void vfC8();
    virtual void vfCC();
    virtual void vfD0(int unk); // +0xD0
    virtual int vfD4(); // +0xD4
    virtual void vfD8(int a, int b, int c, int d); // +0xD8
    virtual void vfDC();
    virtual void vfE0();
    virtual void vfE4();
    virtual void vfE8();
    virtual void vfEC();
    virtual void vfF0();
    virtual void vfF4();
    virtual void vfF8();
    virtual void vfFC();
    virtual void vf100();
    virtual void vf104();
    virtual void vf108();
    virtual void vf10C();
    virtual void vf110();
    virtual void vf114();
    virtual void vf118();
    virtual void vf11C();
    virtual void vf120();
    virtual void vf124();
    virtual void vf128();
    virtual void vf12C();
    virtual void vf130();
    virtual void vf134();
    virtual void vf138();
    virtual void vf13C();
    virtual void vf140();
    virtual void vf144();
    virtual void vf148();
    virtual void vf14C(); // +0x14C
    virtual void vf150();
    virtual void vf154();
    virtual void vf158();
    virtual void vf15C();
    virtual void vf160();
    virtual void vf164();
    virtual void vf168();
    virtual void vf16C();
    virtual void vf170();
    virtual void vf174();
    virtual void vf178();
    virtual void vf17C(); // +0x17C
};

struct tSphere {
    rmt::Vector centre; // 0x0
    float radius;       // 0xC
};

class tCamera : public tEntity {
public:
    virtual void vf0C();
    virtual void vf10();
    virtual void vf14();
    virtual void vf18();
    virtual void SetFarPlane(float farPlane);                        // 0x1C
    virtual float GetFarPlane();                                     // 0x20
    virtual void vf24();
    virtual void vf28();
    virtual void vf2C();
    virtual void vf30();
    virtual void vf34();
    virtual void vf38();
    virtual void vf3C();
    virtual void vf40();
    virtual void vf44();
    virtual bool SphereVisible(const rmt::Vector* centre, float radius); // 0x48
};

class tView : public tRefCounted {
public:
    unsigned char m_pad8[0x10];
    tCamera* m_camera; // 0x18
};

class tMatrixStack {
public:
    virtual void vf08();
#ifdef PORT
    virtual void port_dtor_slot_vf08(); // GCC's second destructor slot
#endif
    virtual void vf0C();
    virtual void LoadIdentity();                 // 0x10
    virtual void Push();                         // 0x14
    virtual void Pop();                          // 0x18
    virtual void Multiply(const void* matrix);   // 0x1C
};

struct tContext {
    unsigned char m_pad0[0xEC];
    pddiRenderContext* m_pddi;   // 0xEC
};
extern "C" tContext** fn_801402F0();                            // p3d::context
extern "C" tView* fn_8014315C(tContext* context);               // tContext::GetView
extern "C" tMatrixStack* fn_80143198(tContext* context, int i); // tContext::GetMatrixStack
inline tContext* p3dContext() {
    tContext* context = *fn_801402F0();
    return context;
}
inline pddiRenderContext* p3dPddi() { return p3dContext()->m_pddi; }
inline tMatrixStack* p3dStack() {
    tMatrixStack* stack = fn_80143198(p3dContext(), 0);
    return stack;
}
// end TODO(header)

// TODO(header): drawables registered in the world grid
class tDrawable : public tEntity {
public:
    virtual void Display();                           // 0xC
    virtual void vf10();
    virtual void vf14();
    virtual void vf18();
    virtual void GetBoundingSphere(tSphere* sphere);  // 0x1C
};

// world object (tWorldObject.cpp)
class tWorldObject : public tEntity {
public:
    virtual void Display() { m_drawable->Display(); } // 0xC
    virtual void vf10();
    virtual void vf14();
    virtual rmt::Vector* GetPosition();                // 0x18
    struct tShadow* GetShadow();

    void* m_unk10;            // 0x10
    tDrawable* m_drawable;    // 0x14
    struct tShadowState* m_state; // 0x18
    unsigned char m_pad1C[0x30];
    unsigned int m_frame;  // 0x4C
    tView* m_view;         // 0x50
    unsigned char m_pad54[0x14];
    unsigned int m_aiFrame; // 0x68
    tView* m_aiView;        // 0x6C
    unsigned char m_pad70[0x8];
};
extern "C" void* fn_8008B434(tWorldObject* obj); // transform matrix

class tMoveableObject : public tWorldObject {
public:
};

extern "C" void fn_80081154(void* obj);
extern "C" void fn_80081448(void* obj);
class tAIMoveableObject : public tMoveableObject {
public:
    virtual void Display() {
        fn_80081154(this);
        fn_80081448(this);
        m_drawable->Display();
    }
};

class Pedestrian : public tAIMoveableObject {
public:
    virtual void Display() {}
};

// objects drawn with z-writes on (flag 0x8)
struct GridDrawableA {
    unsigned char m_pad0[0x30];
    unsigned int m_frame; // 0x30
    tView* m_view;        // 0x34
};
extern "C" void fn_800C2B44(GridDrawableA* obj);

struct GridTrigger {
    unsigned char m_pad0[0x14];
    unsigned int m_frame; // 0x14
    tView* m_view;        // 0x18
};
extern "C" bool fn_800A7B34(GridTrigger* trigger);
extern "C" DrawTrigger lbl_80277874;

struct GridDrawableC {
    unsigned char m_pad0[0x28];
    unsigned int m_frame; // 0x28
    tView* m_view;        // 0x2C
};
extern "C" void fn_800BED44(GridDrawableC* obj);

// GridParticle (ParticleEffects.h declares an incompatible tWorldObject)
class GridParticle : public tEntity {
public:
    void Display();
    unsigned char m_pad10[0x8];
    unsigned int m_frame; // 0x18
    tView* m_view;        // 0x1C
};

class tAnimController {
public:
    virtual void vf08();
#ifdef PORT
    virtual void port_dtor_slot_vf08(); // GCC's second destructor slot
#endif
    virtual void Advance(int unk, float dt); // 0xC
};
struct GridAnimated {
    unsigned char m_pad0[0x10];
    tAnimController* m_controller; // 0x10
    unsigned int m_frame;          // 0x14
    tView* m_view;                 // 0x18
};

struct GridDrawableD {
    unsigned char m_pad0[0x30];
    unsigned int m_frame; // 0x30
    tView* m_view;        // 0x34
};
extern "C" bool fn_800C390C(GridDrawableD* obj, tSphere* sphere);
extern "C" void fn_800C3814(GridDrawableD* obj);

// shadow casters
struct ShadowSource {
    unsigned char m_pad0[0x18];
    tWorldObject* m_object; // 0x18
};
extern "C" int fn_800C247C(ShadowSource* source);
struct tShadow {
    virtual void vf08();
#ifdef PORT
    virtual void port_dtor_slot_vf08(); // GCC's second destructor slot
#endif
    virtual void vf0C();
    virtual void vf10();
    virtual void vf14();
    virtual void vf18();
    virtual void Setup();  // 0x1C
};
struct tShadowState {
    unsigned char m_pad0[0x3C];
    tShadow* m_shadow; // 0x3C
};
inline tShadow* tWorldObject::GetShadow() {
    tShadowState* state = m_state;
    tShadow* shadow = state->m_shadow;
    return shadow;
}
extern "C" bool fn_8008BE98(tWorldObject* obj);
extern "C" void fn_8013DBD4(tShadow* shadow);
// end TODO(header)

extern "C" cRenderEngine lbl_8026A700;
extern "C" GameLoop lbl_80269D14;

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

#ifdef PORT
extern "C" float port_drawdist(int kind);
extern "C" float port_dd_far(float gcFar, int kind, int scenery);
extern "C" void port_dd_mesh_far(float far, float gcFar);
#endif

// 0x8005D7D4
cGridRenderable::cGridRenderable(cGrid* grid, unsigned int flags) {
    m_flags = flags;
    m_grid = grid;
    m_farPlane = 0.0f;
}

// 0x8005D800
cGridRenderable::~cGridRenderable() {}

// 0x8005D85C
void cGridRenderable::SetFarPlane(float farPlane) {
    m_farPlane = farPlane;
}

#ifdef PORT
// Draw distance (port/src/pddi/gx_state.cpp): a static scenery drawable (world-space geometry:
// LoadableStaticMesh, tWorldObject) is culled against the camera frustum out to its layer's far
// plane. The GameCube draws every object of the cells under the frustum's bounding box, which
// grows with the square of the distance. Drawables without a bounding sphere of their own (the
// tDrawable default: unit sphere at the origin) are always drawn.
static bool PortSceneryVisible(tCamera* camera, float farPlane, void* context, tDrawable* drawable) {
    if (!drawable || port_drawdist(2) <= 0.0f) {
        return true;
    }
    tSphere sphere;
    drawable->GetBoundingSphere(&sphere);
    if (!(sphere.radius > 0.0f) || (sphere.radius == 1.0f && sphere.centre.x == 0.0f &&
                                     sphere.centre.y == 0.0f && sphere.centre.z == 0.0f)) {
        return true;
    }
    camera->SetFarPlane(((cGridRenderable*)context)->m_grid->m_farPlane);
    bool visible = camera->SphereVisible(&sphere.centre, sphere.radius);
    camera->SetFarPlane(farPlane);
    return visible;
}
#endif

// 0x8005D864
// NONMATCHING: frame is 0xB8 instead of 0x188 (the original has many more inline-local slots,
// probably one inline helper per object class) and the per-branch object / z-write registers
// are allocated one lower (r27/r28 instead of r26/r27); the instructions are otherwise identical
#ifdef PORT
#include "port/mark.h"
#endif
void cGridRenderable::DrawObject(void* context, CellObject* object) {
#ifdef PORT
    PortMark mk((object->m_flags & 0x8) ? 3 : (object->m_flags & 0x80) ? 4 : 5);
#endif
    tView* view = fn_8014315C(p3dContext());
    unsigned int frame = lbl_8026A700.m_frame;
    tCamera* camera = fn_8014315C(p3dContext())->m_camera;
    float farPlane = camera->GetFarPlane();

    if (object->m_flags & 0x8) {
        int zwrite = p3dPddi()->vfD4();
        p3dPddi()->vfD0(1);
        if (object->m_flags & 0x10000000) {
            GridDrawableA* obj = (GridDrawableA*)object->m_object;
#ifdef PORT
            if (frame != obj->m_frame || view != obj->m_view) {
                tDrawable* geometry = *(tDrawable**)((char*)obj + 0x18); // loaded tGeometry
                if (geometry && (*(unsigned int*)((char*)obj + 0x2C) & 0x6) == 0x4 &&
                    !PortSceneryVisible(camera, farPlane, context, geometry)) {
                    p3dPddi()->vfD0(zwrite);
                    return;
                }
            }
#endif
            if (frame != obj->m_frame || view != obj->m_view) {
                fn_800C2B44(obj);
                obj->m_view = view;
                obj->m_frame = frame;
            }
        } else if (object->m_flags & 0x10000) {
            tWorldObject* obj = (tWorldObject*)object->m_object;
#ifdef PORT
            if ((frame != obj->m_frame || view != obj->m_view) &&
                !PortSceneryVisible(camera, farPlane, context, (tDrawable*)obj)) { // a tGeometry (chunk 0x1020)
                p3dPddi()->vfD0(zwrite);
                return;
            }
#endif
            if (frame != obj->m_frame || view != obj->m_view) {
                obj->Display();
                obj->m_view = view;
                obj->m_frame = frame;
            }
        }
        p3dPddi()->vfD0(zwrite);
    } else if (object->m_flags & 0x80) {
        int zwrite = p3dPddi()->vfD4();
        p3dPddi()->vfD0(1);
        GridTrigger* trigger = (GridTrigger*)object->m_object;
        if (frame != trigger->m_frame || view != trigger->m_view) {
            if (fn_800A7B34(trigger)) {
                lbl_80277874.m_target = (DrawTriggerTarget*)trigger;
                lbl_80277874.Display();
                trigger->m_frame = frame;
                trigger->m_view = view;
            }
        }
        p3dPddi()->vfD0(zwrite);
    } else if (object->m_flags & 0x800000) {
        GridDrawableC* obj = (GridDrawableC*)object->m_object;
        if (frame != obj->m_frame || view != obj->m_view) {
            fn_800BED44(obj);
            obj->m_view = view;
            obj->m_frame = frame;
        }
    } else if (object->m_flags & 0x1000000) {
        GridParticle* particle = (GridParticle*)object->m_object;
        if (frame != particle->m_frame || view != particle->m_view) {
            particle->Display();
            particle->m_frame = frame;
            particle->m_view = view;
        }
    } else if (object->m_flags & 0x40000) {
        tAIMoveableObject* obj = (tAIMoveableObject*)object->m_object;
        if (frame != obj->m_frame || view != obj->m_view) {
            p3dPddi()->vf14C();
            obj->Display();
            obj->m_view = view;
            obj->m_frame = frame;
        }
    } else if (object->m_flags & 0x400000) {
        GridAnimated* obj = (GridAnimated*)object->m_object;
        if (frame != obj->m_frame || view != obj->m_view) {
            if (lbl_80269D14.GetState() & 0x3B0) {
                tAnimController* controller = obj->m_controller;
                controller->Advance(1, (float)lbl_80269D14.GetDelta());
            }
            obj->m_view = view;
            obj->m_frame = frame;
        }
    } else if (object->m_flags & 0x40000000) {
        GridDrawableD* obj = (GridDrawableD*)object->m_object;
        if (frame != obj->m_frame || view != obj->m_view) {
            tSphere sphere;
            bool visible = fn_800C390C(obj, &sphere);
#ifdef PORT
            camera->SetFarPlane(400.0f * port_drawdist(1));
#else
            camera->SetFarPlane(400.0f);
#endif
            if (visible && camera->SphereVisible(&sphere.centre, sphere.radius)) {
                fn_800C3814(obj);
                obj->m_view = view;
                obj->m_frame = frame;
            }
        }
    } else if (object->m_flags & 0x2) {
        Pedestrian* obj = (Pedestrian*)object->m_object;
        if (frame != obj->m_aiFrame || view != obj->m_aiView) {
            tSphere sphere;
            obj->m_drawable->GetBoundingSphere(&sphere);
            rmt::Vector* pos = obj->GetPosition();
            sphere.centre.x = pos->x;
            sphere.centre.y = pos->y;
            sphere.centre.z = pos->z;
#ifdef PORT
            camera->SetFarPlane(500.0f * port_drawdist(1));
#else
            camera->SetFarPlane(500.0f);
#endif
            if (camera->SphereVisible(&sphere.centre, sphere.radius)) {
                obj->m_aiFrame = frame;
                obj->m_aiView = view;
                fn_8014315C(p3dContext());
                p3dStack()->Push();
                p3dStack()->Multiply(fn_8008B434(obj));
                obj->Display();
                p3dStack()->Pop();
            }
        }
    }
    camera->SetFarPlane(farPlane);
}

// 0x8005DE48
void cGridRenderable::DrawShadow(void* context, CellObject* object) {
    tWorldObject* obj;
    if (object->m_flags & 0x20000001) {
        if (object->m_flags & 0x20000000) {
            ShadowSource* source = (ShadowSource*)object->m_object;
            if (fn_800C247C(source) == 0) {
                obj = source->m_object;
            } else {
                return;
            }
        } else {
            obj = (tWorldObject*)object->m_object;
        }
    } else if (object->m_flags & 0x40000000) {
        ShadowSource* source = (ShadowSource*)object->m_object;
        if (fn_800C247C(source) == 0) {
            obj = source->m_object;
        } else {
            return;
        }
    } else {
        obj = (tWorldObject*)object->m_object;
    }
    if (fn_8008BE98(obj)) {
        p3dStack()->Push();
        tShadow* shadow = obj->GetShadow();
        if (shadow) {
            shadow->Setup();
            fn_8013DBD4(shadow);
        }
        p3dStack()->Pop();
    }
}

// 0x8005DF5C
#ifdef PORT
#include "port/platform.h"
extern "C" char* getenv(const char*);
extern "C" unsigned long long port_phase_grid[8];
extern "C" unsigned port_phase_gridMask[8];
unsigned long long port_phase_grid[8];
unsigned port_phase_gridMask[8];
extern "C" int port_phases_on(void) {
    static int on = -1;
    if (on < 0) {
        on = getenv("PORT_PHASES") != 0;
    }
    return on;
}
#endif
#ifdef PORT
// The grid layers (scenery, particles, triggers, world, actors) each walk the linked lists of
// every visible cell and test every object's flags: about 7000 list nodes a frame for about 1000
// matches, each node a cache miss (1.4-2.0 ms of the Vita's frame; walking them once a frame
// costs as much, the misses are the cost). Here each cell's matches are kept, one layer after the
// other, until the cell's lists change: cGridCell::AddObject / AddEntry and cGridManager::Remove
// (the only code that links or unlinks) set cGridCell::m_portDirty, and both lists grow at the
// head, which is compared too. PORT_GRIDCACHE=2 checks every slice against the lists; 0 = off.
extern "C" void* malloc(unsigned int);
extern "C" void* realloc(void*, unsigned int);
extern "C" void free(void*);
extern "C" void* memset(void*, int, unsigned int);
struct PgItem {
    void* object;
    unsigned int flags;
};
enum { PG_MASKS = 6, PG_GRIDS = 8, PG_TMP = 512, PG_MAX_ITEMS = 1 << 18 };
struct PgCell {
    unsigned int gen;                 // s_pgGen when gathered
    unsigned int start;               // first item in s_pgItems
    void* headObjects;                // the lists' heads when gathered
    void* headEntries;
    unsigned short cap;               // items the cell may use from start
    unsigned short count[PG_MASKS];   // items per mask, one mask after the other
};
struct PgGrid {
    cGrid* grid;
    int numCells;
    PgCell* cells;
};
static PgGrid s_pgGrids[PG_GRIDS];
static unsigned int s_pgMasks[PG_MASKS];
static int s_pgNumMasks;
static unsigned int s_pgAllMasks;
static PgItem* s_pgItems;
static unsigned int s_pgCount, s_pgCap;
static unsigned int s_pgGen = 1;
static int s_pgMode = -1;
typedef char PgCellLayout[sizeof(cGridCell) == 0x14 ? 1 : -1]; // m_portDirty must sit in the padding

static bool PgGather(cGridCell* cell, PgCell* pc) {
    PgItem tmp[PG_TMP];
    int n = 0;
    cell->m_portDirty = 0;
    if (cell->m_flags & s_pgAllMasks) {
        for (CellObject* o = cell->m_objects; o; o = o->m_next) {
            if (o->m_flags & s_pgAllMasks) {
                if (n == PG_TMP) {
                    cell->m_portDirty = 1;
                    return false;
                }
                tmp[n].object = o->m_object;
                tmp[n].flags = o->m_flags;
                n++;
            }
        }
        for (cGridCellEntry* e = cell->m_entries; e; e = e->m_next) {
            if (e->m_flags & s_pgAllMasks) {
                if (n == PG_TMP) {
                    cell->m_portDirty = 1;
                    return false;
                }
                tmp[n].object = e->m_object;
                tmp[n].flags = e->m_flags;
                n++;
            }
        }
    }
    unsigned int total = 0;
    unsigned short count[PG_MASKS];
    for (int k = 0; k < PG_MASKS; k++) {
        unsigned int c = 0;
        if (k < s_pgNumMasks && (cell->m_flags & s_pgMasks[k])) {
            unsigned int mask = s_pgMasks[k];
            for (int i = 0; i < n; i++) {
                c += (tmp[i].flags & mask) != 0;
            }
        }
        count[k] = (unsigned short)c;
        total += c;
    }
    if (pc->gen != s_pgGen || total > pc->cap) {
        unsigned int cap = total + total / 2 + 4; // room for a few more before the cell moves
        if (s_pgCount + cap > s_pgCap) {
            if (s_pgCap >= PG_MAX_ITEMS) {
                s_pgGen++; // start over: every cell is gathered again when it is next drawn
                s_pgCount = 0;
            } else {
                unsigned int newCap = s_pgCap ? s_pgCap * 2 : 16384;
                PgItem* items = (PgItem*)realloc(s_pgItems, newCap * sizeof(PgItem));
                if (!items) {
                    cell->m_portDirty = 1;
                    return false;
                }
                s_pgItems = items;
                s_pgCap = newCap;
            }
        }
        pc->start = s_pgCount;
        pc->cap = (unsigned short)cap;
        s_pgCount += cap;
    }
    unsigned int at = pc->start;
    for (int k = 0; k < PG_MASKS; k++) {
        pc->count[k] = count[k];
        if (count[k]) {
            unsigned int mask = s_pgMasks[k];
            for (int i = 0; i < n; i++) {
                if (tmp[i].flags & mask) {
                    s_pgItems[at++] = tmp[i];
                }
            }
        }
    }
    pc->headObjects = cell->m_objects;
    pc->headEntries = cell->m_entries;
    pc->gen = s_pgGen;
    return true;
}

// PORT_GRIDCACHE=2: the slice must be what the lists hold now.
static void PgCheck(cGridCell* cell, unsigned int mask, const PgItem* items, int count) {
    int n = 0;
    bool same = true;
    if (cell->m_flags & mask) {
        for (CellObject* o = cell->m_objects; o; o = o->m_next) {
            if (o->m_flags & mask) {
                same = same && n < count && items[n].object == o->m_object && items[n].flags == o->m_flags;
                n++;
            }
        }
        for (cGridCellEntry* e = cell->m_entries; e; e = e->m_next) {
            if (e->m_flags & mask) {
                same = same && n < count && items[n].object == e->m_object && items[n].flags == e->m_flags;
                n++;
            }
        }
    }
    static int s_reports;
    static unsigned int s_checks;
    if ((!same || n != count) && s_reports < 50) {
        s_reports++;
        port_log("[gridcache] MISMATCH cell %p mask %08X: cached %d, lists %d", (void*)cell, mask, count, n);
    }
    if ((++s_checks & 0xFFFFF) == 0) {
        port_log("[gridcache] %u slices checked, %d mismatches", s_checks, s_reports);
    }
}

// cGrid::ForEachVisible(mask, DrawObject) through the cache; false if it cannot be used.
static bool PortGridDisplay(cGridRenderable* self, cGrid* grid, unsigned int mask) {
    if (s_pgMode < 0) {
        const char* e = getenv("PORT_GRIDCACHE");
        s_pgMode = e ? *e - '0' : 1;
    }
    if (s_pgMode <= 0) {
        return false;
    }
    int k = 0;
    while (k < s_pgNumMasks && s_pgMasks[k] != mask) {
        k++;
    }
    if (k == s_pgNumMasks) {
        if (k == PG_MASKS) {
            return false;
        }
        s_pgMasks[s_pgNumMasks++] = mask; // a new layer: every cell is gathered again
        s_pgAllMasks |= mask;
        s_pgGen++;
        s_pgCount = 0;
    }
    PgGrid* pg = 0;
    for (int i = 0; i < PG_GRIDS; i++) {
        if (s_pgGrids[i].grid == grid) {
            pg = &s_pgGrids[i];
            break;
        }
    }
    int numCells = grid->m_numX * grid->m_numZ;
    if (!pg || pg->numCells != numCells) {
        static int s_next;
        if (!pg) {
            pg = &s_pgGrids[s_next++ % PG_GRIDS];
        }
        free(pg->cells);
        pg->cells = (PgCell*)malloc(numCells * sizeof(PgCell));
        pg->grid = pg->cells ? grid : 0;
        pg->numCells = numCells;
        if (!pg->cells) {
            return false;
        }
        memset(pg->cells, 0, numCells * sizeof(PgCell));
    }
    if (!(grid->m_flags & mask)) {
        return true;
    }
    grid->m_frame = lbl_8026A700.m_frame;
    grid->m_visible = grid->GetVisibleRange(&grid->m_i0, &grid->m_i1, &grid->m_j0, &grid->m_j1);
    if (!grid->m_visible) {
        return true;
    }
    CellObject temp(0, 0);
    for (int i = grid->m_i0; i <= grid->m_i1; i++) {
        for (int j = grid->m_j0; j <= grid->m_j1; j++) {
            int index = i * grid->m_numZ + j;
            cGridCell* cell = &grid->m_cells[index];
            if (!(cell->m_flags & mask)) {
                continue;
            }
            PgCell* pc = &pg->cells[index];
            if ((pc->gen != s_pgGen || cell->m_portDirty || pc->headObjects != cell->m_objects ||
                 pc->headEntries != cell->m_entries) &&
                !PgGather(cell, pc)) {
                cell->ForEach(mask, cGridRenderable::DrawObject, self);
                continue;
            }
            unsigned int at = pc->start;
            for (int m = 0; m < k; m++) {
                at += pc->count[m];
            }
            int count = pc->count[k];
            if (s_pgMode == 2) {
                PgCheck(cell, mask, s_pgItems + at, count);
            }
            PortMark mk(2);
            for (int n = 0; n < count; n++) {
                // (s_pgItems may move while a callback draws: read by index)
                temp.m_object = s_pgItems[at + n].object;
                temp.m_flags = s_pgItems[at + n].flags;
                cGridRenderable::DrawObject(self, &temp);
            }
        }
    }
    return true;
}
#endif
void cGridRenderable::Display() {
    int frame = fn_80018C18();
#ifdef PORT
    unsigned long long phT0 = port_phases_on() ? port_time_us() : 0;
    struct PhaseEnd {
        unsigned long long t0;
        unsigned mask;
        ~PhaseEnd() {
            if (t0) {
                int i = 0;
                while (i < 7 && port_phase_gridMask[i] && port_phase_gridMask[i] != mask) {
                    i++;
                }
                port_phase_gridMask[i] = mask;
                port_phase_grid[i] += port_time_us() - t0;
            }
        }
    } phEnd = {phT0, m_flags};
    // Draw distance (port/src/pddi/gx_state.cpp): the actors layer (pedestrians, moveable
    // objects) scales with the actors, the rest with the scenery; static scenery reaches the fog.
    if (m_flags == 0x40001022) {
        m_grid->m_farPlane = port_dd_far(m_farPlane, 1, 0);
    } else {
        m_grid->m_farPlane = port_dd_far(m_farPlane, 0, (m_flags & 0x8) != 0);
    }
    // The static scenery's meshes are also culled one by one out to that distance (gcContext.cpp).
    port_dd_mesh_far((m_flags & 0x8) ? m_grid->m_farPlane : 0.0f, (m_flags & 0x8) ? m_farPlane : 0.0f);
    if (!PortGridDisplay(this, m_grid, m_flags)) {
        m_grid->ForEachVisible(frame, m_flags, DrawObject, this);
    }
    port_dd_mesh_far(0.0f, 0.0f);
#else
    m_grid->m_farPlane = m_farPlane;
    m_grid->ForEachVisible(frame, m_flags, DrawObject, this);
#endif
    if (lbl_80269DA4.fn_80017A8C(0x8000000)) {
        m_grid->ForEachVisible(frame, 0x60000003, DrawShadow, this);
    }
}

// @rename 0x8005DDCC Display__12tWorldObjectFv
// @rename 0x8005DDFC Display__17tAIMoveableObjectFv
// @rename 0x8005DE44 Display__10PedestrianFv
// @rename 0x8005DFF4 __sinit_cGridRenderable_cpp
