// UNIT-NOTE: the cGridLoader TU is .text 0x8005479C-0x8005879C (__sinit 0x8005788C), .data
// 0x8020C7D8-0x8020D110. Its head, 0x8005479C-0x80054B5C (cGridCell and the weak CellObject
// dtor), is the provisional unit game/cGridCell.cpp. This file covers 0x80054B5C-0x8005879C:
// cGridCellLoader, cGrid, cGridLoader, the __sinit, then the weak functions (inline virtuals,
// tSafeEntityCaster<T>::Cast, and the std::string / std::map<u64, std::string> instantiations
// 0x800576F8-0x8005879C from msl/string and msl/map; the pair<const u64, string> copy ctor
// 0x800576FC still differs: the target calls the rep ctors / rep::data / allocator<__rep>::allocate
// out of line there (inline depth), so those four weak functions are not emitted here).
// 0x8005879C-0x80059F20 is a second TU, not decompiled yet (tIntersectMesh dtor, the triangle
// intersection callbacks, tIntersectCache, tIntersectMeshLoader; .data from 0x8020D110, its own
// __sinit at 0x80059A2C, then its std::map / std::string weak tail 0x80059A68-0x80059F20). It
// needs its own unit (e.g. game/tIntersectMesh.cpp, 0x8005879C-0x80059F20).
#include "game/cGridLoader.h"
#include "msl/math.h" // MSL float math (fn_801034A4 sinf & co.)
#include "pure3d/tChunkFile.h"
#include "game/GameLoopInfo.h"
#include "msl/map"
#include "msl/string"

// TODO(header): MSL C library
extern "C" unsigned long strlen(const char* str);
extern "C" int strcmp(const char* a, const char* b);
extern "C" int sprintf(char* buf, const char* fmt, ...);
// end TODO(header)

// The section names of the dynamic data (game/DynamicDataObj.h)
extern std::map<unsigned long long, std::string> lbl_8027CDD0;

#include "radmath/radmath.hpp"

// TODO(header): pure3d entity store, inventory, context, chunk file
extern "C" unsigned long long fn_80146F38(const char* name); // tName::MakeUID
extern "C" void fn_80146EEC(tEntity* entity, const char* name); // tEntity::SetName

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

class tEntityStore {
public:
    virtual void vf08();
#ifdef PORT
    virtual void port_dtor_slot_vf08(); // GCC's second destructor slot
#endif
    virtual tEntity* Find(tSafeEntityCasterBase* caster, unsigned long long uid); // 0xC
    virtual void Store(tEntity* entity);                                           // 0x10
    virtual void Add(tEntity* entity);                                             // 0x14

    template <class T>
    T* Find(const char* name) {
        T* found = FindUID<T>(fn_80146F38(name));
        return found;
    }
    template <class T>
    T* FindUID(unsigned long long uid) {
        tSafeEntityCaster<T> caster;
        T* found = (T*)Find(&caster, uid);
        return found;
    }
};

class tInventory : public tEntityStore {};
extern "C" void fn_80150674(tInventory* inventory, const char* section); // PushSection
extern "C" void fn_80150754(tInventory* inventory);                      // PopSection

struct tContext {
    tInventory* m_inventory; // 0x0
};
extern "C" tContext** fn_801402F0(); // p3d::context
inline tContext* p3dContext() {
    tContext* context = *fn_801402F0();
    return context;
}

// p3d::inventory. Section pushes go through one more context accessor level than the other
// uses (that is what the frame sizes of cGridLoader::Load show).
inline tInventory* p3dInventory() {
    tInventory* inventory = p3dContext()->m_inventory;
    return inventory;
}
inline tContext* p3dCurrentContext() {
    tContext* context = p3dContext();
    return context;
}
inline tInventory* p3dSectionInventory() {
    tInventory* inventory = p3dCurrentContext()->m_inventory;
    return inventory;
}
// end TODO(header)

// TODO(header): the camera of the current view (only the slots used here)
class tCamera {
public:
    virtual void vf08();
#ifdef PORT
    virtual void port_dtor_slot_vf08(); // GCC's second destructor slot
#endif
    virtual void vf0C();
    virtual void GetFOV(float* fov, float* aspect);                          // 0x10
    virtual void vf14();
    virtual float GetNearPlane();                                            // 0x18
    virtual void vf1C();
    virtual void vf20();
    virtual void vf24();
    virtual void vf28();
    virtual void ViewToWorld(const rmt::Vector* view, rmt::Vector* world); // 0x2C
};
struct tView {
    tCamera* GetCamera() { return m_camera; }
    unsigned char m_pad0[0x18];
    tCamera* m_camera; // 0x18
};
extern "C" tView* fn_8014315C(tContext* context); // tContext::GetView
inline tView* p3dView() {
    tView* view = fn_8014315C(p3dContext());
    return view;
}
// end TODO(header)

// TODO(header): pure3d drawables and the game's loadable world objects
class tDrawable : public tEntity {};
class tEffect : public tDrawable {};
class tParticleSystemInstance : public tEffect {};
class tGeometry : public tDrawable {};
#ifdef PORT
// the real tPosable (pure3d/tDrawablePose.h) has no base: a vptr-only interface
class tPose;
class tPosable {
public:
    virtual tPose* GetPose() = 0;
};
#else
class tPosable : public tRefCounted {};
#endif
class tDrawablePose : public tDrawable, public tPosable {};
class tCompositeDrawable : public tDrawablePose {};
class tFrameController : public tEntity {};
struct tFrameControllerState {
    unsigned char m_pad0[0x18];
    bool m_cycle; // 0x18
};
class tAnimationFrameController : public tFrameController {
public:
    virtual void vf0C();
    virtual void vf10();
    virtual void vf14();
    virtual void vf18();
    virtual void vf1C();
    virtual void vf20();
    virtual void vf24();
    virtual void vf28();
    virtual void vf2C();
    virtual tFrameControllerState* GetState(); // 0x30
};
class Locator : public tEntity {
public:
    virtual unsigned int GetFlags(); // 0xC
};
class TriggerVolume : public tEntity {};
class tIntersectMesh : public tEntity {};

// size 0x38 (game/ParticleEffects.h). The padding gives `new GridParticle` its real size: the
// constructor (ParticleEffects.cpp) fills the members up to 0x34.
class GridParticle : public tEntity {
public:
    GridParticle();
    virtual ~GridParticle();
    void SetSystem(tParticleSystemInstance* system);
    unsigned char m_pad10[0x28];
};

// AnimatingTex (size 0x20) / AnimatingObject (size 0x38): animated world objects
class AnimatingTex : public tEntity {
public:
    AnimatingTex();
    unsigned char m_pad10[0x10];
};
extern "C" void fn_800BE974(AnimatingTex* tex, tAnimationFrameController* controller);
class AnimatingObject : public tEntity {
public:
    AnimatingObject();
    unsigned char m_pad10[0x28];
};
extern "C" void fn_800BEAD0(AnimatingObject* object, tAnimationFrameController* controller);
extern "C" void fn_800BEB28(AnimatingObject* object, tCompositeDrawable* drawable);

// The DynamicDataObj family: objects that are created when their cell is loaded.
class DynamicDataObj : public tEntity {
public:
    unsigned long long m_dataUID; // 0x10
    unsigned char m_pad18[0x4];
    rmt::Vector m_pos;            // 0x1C
};
// size 0x38
class LoadableIntersectMesh : public DynamicDataObj {
public:
    LoadableIntersectMesh();
    unsigned char m_pad28[0x10];
};
// size 0x38
class LoadableStaticMesh : public DynamicDataObj {
public:
    LoadableStaticMesh();
    unsigned char m_pad28[0x10];
};
// size 0x78
class LoadableStaticPhObj : public DynamicDataObj {
public:
    LoadableStaticPhObj();
    unsigned char m_pad28[0x10];
    rmt::Matrix m_matrix; // 0x38
};
// size 0x98
class LoadableMoveableObject : public DynamicDataObj {
public:
    LoadableMoveableObject();
    unsigned char m_pad28[0x10];
    rmt::Matrix m_matrix;      // 0x38
    unsigned long long m_uid2; // 0x78
    unsigned char m_pad80[0x10];
    CellObject* m_cellObject;  // 0x90
    unsigned char m_pad94[0x4];
};

class tWorldObject;
struct PhState {
    unsigned char m_pad0[0x14];
    unsigned char m_unk14[0x4]; // 0x14
};

// Physics objects (found in the inventory by type 7)
class PhObj : public tEntity {
public:
    virtual PhObj* GetObject();                       // 0xC
    virtual void vf10();
    virtual void vf14();
    virtual void vf18();
    virtual void vf1C();
    virtual void vf20();
    virtual void vf24();
    virtual void GetTransform(rmt::Matrix* out);      // 0x28
    virtual void SetMode(int mode);                   // 0x2C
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
    virtual void SetTransform(const rmt::Vector* pos, const rmt::Matrix* rot); // 0x84

    tWorldObject* m_owner;  // 0x10
    unsigned char m_pad14[0x24];
    short m_type;           // 0x38
    short m_unk3A;          // 0x3A
    void* m_unk3C;          // 0x3C
};
extern "C" PhObj* fn_80131530(int type, tInventory* inventory, unsigned long long uid);
extern "C" void fn_801285C4(void* obj, int mode);

template <class T>
T* PhFind(int type, tInventory* inventory, unsigned long long uid) {
    return (T*)fn_80131530(type, inventory, uid);
}

// size 0x78
class tWorldObject : public tEntity {
public:
    tWorldObject();
    virtual void vf0C();
    virtual void vf10();
#ifdef PORT
    // tWorldObject::SetFullTransform(const rmt::Matrix*): PowerPC passes a struct "by value" as
    // a pointer to a copy; x86 copies it onto the stack.
    virtual void SetTransform(const rmt::Matrix* matrix); // 0x14
#else
    virtual void SetTransform(rmt::Matrix matrix);  // 0x14
#endif
    virtual void vf18();
    virtual void vf1C();
    virtual void vf20();
    virtual void vf24();
    virtual void SetPhysics(PhObj* physics);        // 0x28
    virtual void vf2C();
    virtual void vf30();
    virtual void vf34();
    virtual void vf38();
    virtual void vf3C();
    virtual void vf40();
    virtual void vf44();
    virtual void SetCellObject(CellObject* object); // 0x48

    unsigned char m_pad10[0x8];
    PhState* m_physics; // 0x18
    unsigned char m_pad1C[0x5C];
};
extern "C" void fn_8008ACA4(tWorldObject* obj, void* state);
extern "C" void fn_8008B3D4(tWorldObject* obj, tGeometry* geometry);

// size 0x90
class tMoveableObject : public tWorldObject {
public:
    tMoveableObject();
    unsigned char m_pad78[0x18];
};
extern "C" void fn_800828D0(tWorldObject* obj, const rmt::Matrix* matrix);

extern "C" GameLoop lbl_80269D14;
// end TODO(header)

// TODO(header): cRenderEngine (only the frame counter used here)
struct cRenderEngineFrame {
    unsigned char m_pad0[0x108];
    int GetFrame() {
        int frame = m_frame;
        return frame;
    }
    int m_frame; // 0x108
};
extern "C" cRenderEngineFrame lbl_8026A700;
inline cRenderEngineFrame* GetRenderEngine() {
    return &lbl_8026A700;
}
// end TODO(header)

// @rename 0x80146E40 __ct__7tEntityFv
// @rename 0x80146E88 __dt__7tEntityFv
// @rename 0x8008AB38 __ct__12tWorldObjectFv
// @rename 0x800827B0 __ct__15tMoveableObjectFv
// @rename 0x800BE8B4 __ct__12AnimatingTexFv
// @rename 0x800BE9CC __ct__15AnimatingObjectFv
// @rename 0x800C2524 __ct__21LoadableIntersectMeshFv
// @rename 0x800C2818 __ct__18LoadableStaticMeshFv
// @rename 0x800C2BB4 __ct__19LoadableStaticPhObjFv
// @rename 0x800C30E0 __ct__22LoadableMoveableObjectFv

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
static int s_epsilonBase = 10;
static int s_epsilonExp = -3;
// 10^-3: tolerance of the grid cell lookup
static float s_epsilon = fn_80102C0C(s_epsilonBase, s_epsilonExp);

// 0x80054B5C
bool cGridCellLoader::CheckChunkID(unsigned int id) {
    return id == 0x1001;
}

// 0x80054B6C
// NONMATCHING: frame size now matches (0x9b8) with the inlined map operator[]; the stack slots of the operator[] temporaries (string/pair/insert result) sit 0x24 lower and every other spill slot 4 bytes higher than in the target, plus r27/r28 swapped for `this`
void cGridCellLoader::Load(tChunkFile* file, tEntityStore* store, cGridCell* cell, unsigned int* flags,
                           std::list<tEntity*>* physics, cGrid* grid) {
    int i = file->GetLong();
    int j = file->GetLong();
    int count = file->GetLong();
    for (int k = 0; k < count; k++) {
        m_time = 0;
        int start = fn_80018A7C();
        unsigned int id = file->GetLong();
        char name[256];
        file->GetPString(name);
        char dataName[256];
        file->GetPString(dataName);
        unsigned long long dataUID = fn_80146F38(dataName);
        lbl_8027CDD0[dataUID] = dataName;
        int n = file->GetLong();
        rmt::Matrix matrix;
        matrix.m[0][0] = file->GetFloat();
        matrix.m[0][1] = file->GetFloat();
        matrix.m[0][2] = file->GetFloat();
        matrix.m[0][3] = file->GetFloat();
        matrix.m[1][0] = file->GetFloat();
        matrix.m[1][1] = file->GetFloat();
        matrix.m[1][2] = file->GetFloat();
        matrix.m[1][3] = file->GetFloat();
        matrix.m[2][0] = file->GetFloat();
        matrix.m[2][1] = file->GetFloat();
        matrix.m[2][2] = file->GetFloat();
        matrix.m[2][3] = file->GetFloat();
        matrix.m[3][0] = file->GetFloat();
        matrix.m[3][1] = file->GetFloat();
        matrix.m[3][2] = file->GetFloat();
        matrix.m[3][3] = file->GetFloat();
        char instName[256];
        sprintf(instName, "%s_%d", name, n);
#ifdef PORT
        // PORT_WORLD: leave out the end caps and invisible walls that close the seams between
        // locations (the record has been read in full, so skipping it keeps the stream in step).
        if (port_world_skip(name)) {
            continue;
        }
#endif

        tWorldObject* object;
        if (id == 0x1012) {
            object = store->Find<tWorldObject>(name);
        } else {
            object = store->Find<tWorldObject>(instName);
        }
        PhObj* phys = PhFind<PhObj>(7, p3dContext()->m_inventory, fn_80146F38(name));
        PhObj* physCopy = phys;
        tGeometry* geometry = store->Find<tGeometry>(name);
        if ((id == 0x1021 || id == 0x1022 || id == 0x1012) && object == 0) {
            if (phys && geometry) {
                if (phys->m_type == 0x50) {
                    object = new tMoveableObject();
                } else if (phys->m_type == 4) {
                    object = new tWorldObject();
                }
                if (id == 0x1012) {
                    object->SetName(name);
                } else {
                    object->SetName(instName);
                }
#ifdef PORT
                object->SetTransform(&matrix);
#else
                object->SetTransform(matrix);
#endif
                store->Store(object);
            } else if (phys) {
                if (phys->m_type != 0x50) {
                    object = new tWorldObject();
                    phys->m_owner = object;
                    fn_801285C4(phys->m_unk3C, 4);
                }
                rmt::Matrix rot = matrix;
                rmt::Vector pos(matrix.m[3][0], matrix.m[3][1], matrix.m[3][2]);
                rot.IdentityTranslation();
                physCopy->SetTransform(&pos, &rot);
                object->SetPhysics(physCopy);
                object->SetName(instName);
#ifdef PORT
                object->SetTransform(&matrix);
#else
                object->SetTransform(matrix);
#endif
                store->Store(object);
                phys->m_owner = object;
                fn_8008ACA4(object, object->m_physics->m_unk14);
            }
        }

        unsigned int flag = 0;
        switch ((int)id) {
        case 0x1003: {
            fn_80150674(p3dContext()->m_inventory, "Locators");
            Locator* locator = store->Find<Locator>(name);
            fn_80150754(p3dContext()->m_inventory);
            if (locator) {
                flag = locator->GetFlags();
                if (flag == 0x2000) {
                    cell->fn_80054870(locator, 0x2000, false);
                } else if (flag & 0x100000) {
                    cell->fn_80054870(locator, flag, true);
                } else {
                    cell->fn_80054870(locator, flag, false);
                }
            }
            break;
        }
        case 0x3520: {
            AnimatingTex* tex = store->Find<AnimatingTex>(name);
            if (tex == 0) {
                tAnimationFrameController* controller = store->Find<tAnimationFrameController>(name);
                controller->GetState()->m_cycle = true;
                tex = new AnimatingTex();
                fn_800BE974(tex, controller);
                tex->SetName(name);
                store->Store(tex);
            }
            flag = 0x400000;
            cell->fn_80054870(tex, flag, false);
            break;
        }
        case 0x4700: {
            AnimatingObject* anim = store->Find<AnimatingObject>(name);
            if (anim == 0) {
                tAnimationFrameController* controller = store->Find<tAnimationFrameController>(name);
                controller->GetState()->m_cycle = true;
                tCompositeDrawable* drawable = store->Find<tCompositeDrawable>(name);
                anim = new AnimatingObject();
                fn_800BEAD0(anim, controller);
                fn_800BEB28(anim, drawable);
                anim->SetName(name);
                store->Store(anim);
            }
            flag = 0x800000;
            cell->fn_80054870(anim, flag, false);
            break;
        }
        case 0x1019: {
            LoadableMoveableObject* obj = store->Find<LoadableMoveableObject>(instName);
            float x, z;
            grid->GetCellCentre(i, j, &x, &z);
            if (obj == 0) {
                LoadableMoveableObject* created = new LoadableMoveableObject();
                obj = created;
                created->m_pos.x = x;
                created->m_pos.y = 0.0f;
                created->m_pos.z = z;
                created->m_dataUID = dataUID;
                created->m_uid2 = fn_80146F38(name);
                obj->SetName(instName);
                created->m_matrix = matrix;
                store->Store(obj);
            }
            flag = 0xC0000000;
            obj->m_cellObject = cell->fn_80054870(obj, flag, false);
            break;
        }
        case 0x1018: {
            LoadableStaticPhObj* obj = store->Find<LoadableStaticPhObj>(name);
            if (obj == 0) {
                LoadableStaticPhObj* created = new LoadableStaticPhObj();
                created->m_dataUID = dataUID;
                obj = created;
                obj->SetName(name);
                created->m_matrix = matrix;
                store->Store(obj);
            }
            flag = 0xA0000000;
            cell->fn_80054870(obj, flag, false);
            break;
        }
        case 0x1016: {
            LoadableIntersectMesh* obj = store->Find<LoadableIntersectMesh>(name);
            if (obj == 0) {
                obj = new LoadableIntersectMesh();
                obj->m_dataUID = dataUID;
                obj->SetName(name);
                store->Store(obj);
            }
            flag = 0x88000000;
            cell->fn_80054870(obj, flag, false);
            break;
        }
        case 0x1017: {
            LoadableStaticMesh* obj = store->Find<LoadableStaticMesh>(name);
            float x, z;
            grid->GetCellCentre(i, j, &x, &z);
            if (obj == 0) {
                obj = new LoadableStaticMesh();
                obj->m_dataUID = dataUID;
                obj->m_pos.x = x;
                obj->m_pos.y = 0.0f;
                obj->m_pos.z = z;
                obj->SetName(name);
                store->Store(obj);
            } else {
                obj->m_pos.x = (obj->m_pos.x + x) * 0.5f;
                obj->m_pos.y = 0.0f;
                obj->m_pos.z = (obj->m_pos.z + z) * 0.5f;
            }
            flag = 0x90000008;
            cell->fn_80054870(obj, flag, false);
            break;
        }
        case 0x1008: {
            tIntersectMesh* mesh = store->Find<tIntersectMesh>(name);
            flag = 0x40;
            cell->fn_80054870(mesh, 0x40, false);
            break;
        }
        case 0x1004: {
            TriggerVolume* volume = store->Find<TriggerVolume>(name);
            flag = 0x80;
            cell->fn_80054870(volume, 0x80, true);
            break;
        }
        case 0x15000: {
            GridParticle* particle = store->Find<GridParticle>(name);
            if (particle == 0) {
                particle = new GridParticle();
                tParticleSystemInstance* system = store->Find<tParticleSystemInstance>(name);
                particle->SetName(name);
                store->Store(particle);
                particle->SetSystem(system);
            }
            flag = 0x1000000;
            cell->fn_80054870(particle, flag, false);
            break;
        }
        case 0x1020: {
            tGeometry* geo = store->Find<tGeometry>(name);
            flag = 0x10008;
            cell->fn_80054870(geo, flag, false);
            break;
        }
        case 0x1024: {
            tGeometry* geo = store->Find<tGeometry>(name);
            flag = 0x40000;
            cell->fn_80054870(geo, flag, false);
            break;
        }
        case 0x1012:
        case 0x1022: {
            fn_8008B3D4(object, store->Find<tGeometry>(name));
            PhObj* body = PhFind<PhObj>(7, p3dContext()->m_inventory, fn_80146F38(name));
            if (object->m_physics) {
                break;
            }
            if (n == 0) {
                physics->push_back(body);
            }
            PhObj* real = body->GetObject();
            rmt::Matrix rot = matrix;
            rmt::Vector pos(matrix.m[3][0], matrix.m[3][1], matrix.m[3][2]);
            rot.IdentityTranslation();
            real->SetTransform(&pos, &rot);
            rmt::Matrix transform;
            real->GetTransform(&transform);
            fn_800828D0(object, &transform);
            object->SetPhysics(real);
            real->m_owner = object;
            if (id == 0x1012) {
                fn_801285C4(real->m_unk3C, 5);
            } else {
                fn_801285C4(real->m_unk3C, 6);
            }
            real->SetMode(2);
            fn_8008ACA4(object, object->m_physics->m_unk14);
            flag = 2;
            object->SetCellObject(cell->fn_80054870(object, 2, false));
            break;
        }
        case 0x1021: {
            PhObj* body = PhFind<PhObj>(7, p3dContext()->m_inventory, fn_80146F38(name));
            if (object->m_physics == 0) {
                PhObj* bodyCopy = body;
                rmt::Matrix rot = matrix;
                rmt::Vector pos(matrix.m[3][0], matrix.m[3][1], matrix.m[3][2]);
                rot.IdentityTranslation();
                bodyCopy->SetTransform(&pos, &rot);
                object->SetPhysics(bodyCopy);
                body->m_owner = object;
                fn_801285C4(body->m_unk3C, 4);
                fn_8008ACA4(object, object->m_physics->m_unk14);
            }
            flag = 1;
            object->SetCellObject(cell->fn_80054870(object, 1, false));
            break;
        }
        case 0x1023:
            break;
        }
        *flags |= flag;
        m_time += fn_80018A7C() - start;
        if (m_time >= 1500) {
            lbl_80269D14.fn_80014514(0x10);
            m_time = 0;
        }
    }
}

// 0x800562E8
cGrid::cGrid(int numX, int numZ, tGridBox box) {
    m_cells = new cGridCell[numX * numZ];
    m_numX = numX;
    m_numZ = numZ;
    m_box = box;
    m_sizeX = m_box.high.x - m_box.low.x;
    m_sizeZ = m_box.high.z - m_box.low.z;
    m_cellSizeX = m_sizeX / m_numX;
    m_cellSizeZ = m_sizeZ / m_numZ;
    m_frame = -1;
    m_frustumValid = false;
    m_flags = 0;
    m_farPlane = 0.0f;
}

// 0x80056464
void cGrid::GetCellCentre(int i, int j, float* x, float* z) {
    *x = m_cellSizeX / 2.0f + (m_box.low.x + i * m_cellSizeX);
    *z = m_cellSizeZ / 2.0f + (m_box.low.z + j * m_cellSizeZ);
}

// 0x800564DC
cGrid::~cGrid() {
    delete[] m_cells;
}

// 0x80056550
void cGrid::ForEach(float x, float z, unsigned int mask, cGridCellCallback callback, void* context) {
    int i, j;
    if (GetCell(x, z, &i, &j)) {
        m_cells[i * m_numZ + j].ForEach(mask, callback, context);
    }
}

// 0x800565E0
void cGrid::ForEach(float x, float z, float radius, unsigned int mask, cGridCellCallback callback,
                    void* context) {
    tGridBox box;
    box.low.x = x - radius;
    box.low.z = z - radius;
    if (box.low.x >= m_box.high.x || box.low.z >= m_box.high.z) {
        return;
    }
    box.high.x = x + radius;
    box.high.z = z + radius;
    if (box.high.x < m_box.low.x || box.high.z < m_box.low.z) {
        return;
    }
    if (box.low.x < m_box.low.x) {
        box.low.x = m_box.low.x;
    }
    if (box.low.z < m_box.low.z) {
        box.low.z = m_box.low.z;
    }
    if (box.high.x >= m_box.high.x) {
        box.high.x = m_box.high.x - 0.005f;
    }
    if (box.high.z >= m_box.high.z) {
        box.high.z = m_box.high.z - 0.005f;
    }
    int i0, i1, j0, j1;
    if (GetCell(box.low.x, box.low.z, &i0, &j0) && GetCell(box.high.x, box.high.z, &i1, &j1)) {
        for (int i = i0; i <= i1; i++) {
            for (int j = j0; j <= j1; j++) {
                m_cells[i * m_numZ + j].ForEach(mask, callback, context);
            }
        }
    }
}

#ifdef PORT
extern "C" float port_ws_cull_scale(void);
#endif

// 0x80056780
void cGrid::ComputeFrustum() {
    tCamera* camera = p3dView()->GetCamera();
    float fov, aspect;
    camera->GetFOV(&fov, &aspect);
    float vfov = fn_80102C34(fn_8010328C(fov / 2.0f) / aspect);
#ifdef PORT
    // Widescreen: the left / right planes of the widest (16:9) view (port/src/pddi/gx_state.cpp).
    float half = fn_80102C34(fn_8010328C(fov / 2.0f) * port_ws_cull_scale());
#else
    float half = fov / 2.0f;
#endif
    float sinH = fn_801034A4(half);
    float cosH = fn_80103310(half);
    float sinV = fn_801034A4(vfov);
    float cosV = fn_80103310(vfov);
    rmt::Vector right(cosH, 0.0f, sinH);
    rmt::Vector left(-cosH, 0.0f, sinH);
    rmt::Vector down(0.0f, -cosV, sinV);
    rmt::Vector up(0.0f, cosV, sinV);
    rmt::Vector n[4];
    n[0].CrossProduct(down, right);
    n[1].CrossProduct(up, left);
    n[2].CrossProduct(down, left);
    n[3].CrossProduct(up, right);
    float nearPlane = camera->GetNearPlane();
    n[0].Normalize();
    n[1].Normalize();
    n[2].Normalize();
    n[3].Normalize();
    float s;
    s = nearPlane / n[0].z;
    m_frustum[0].x = n[0].x * s;
    m_frustum[0].y = n[0].y * s;
    m_frustum[0].z = n[0].z * s;
    s = nearPlane / n[1].z;
    m_frustum[1].x = n[1].x * s;
    m_frustum[1].y = n[1].y * s;
    m_frustum[1].z = n[1].z * s;
    s = nearPlane / n[2].z;
    m_frustum[2].x = n[2].x * s;
    m_frustum[2].y = n[2].y * s;
    m_frustum[2].z = n[2].z * s;
    s = nearPlane / n[3].z;
    m_frustum[3].x = n[3].x * s;
    m_frustum[3].y = n[3].y * s;
    m_frustum[3].z = n[3].z * s;
    s = m_farPlane / n[0].z;
    m_frustum[4].x = n[0].x * s;
    m_frustum[4].y = n[0].y * s;
    m_frustum[4].z = n[0].z * s;
    s = m_farPlane / n[1].z;
    m_frustum[5].x = n[1].x * s;
    m_frustum[5].y = n[1].y * s;
    m_frustum[5].z = n[1].z * s;
    s = m_farPlane / n[2].z;
    m_frustum[6].x = n[2].x * s;
    m_frustum[6].y = n[2].y * s;
    m_frustum[6].z = n[2].z * s;
    s = m_farPlane / n[3].z;
    m_frustum[7].x = n[3].x * s;
    m_frustum[7].y = n[3].y * s;
    m_frustum[7].z = n[3].z * s;
}

// 0x80056A7C
// NONMATCHING: the GetBounds result temporary sits at 0x2c in the target, 0x28 here (one stack word); code otherwise identical
bool cGrid::GetVisibleRange(int* i0, int* i1, int* j0, int* j1) {
    tGridBox box;
    tView* view = p3dView();
    tCamera* camera = view->m_camera;
    ComputeFrustum();
    m_frustumValid = true;
    for (int k = 0; k < 8; k++) {
        camera->ViewToWorld(&m_frustum[k], &m_world8[k]);
    }
    box = GetBounds(m_world8, 8);
    if (box.low.x >= m_box.high.x || box.low.z >= m_box.high.z) {
        return false;
    }
    if (box.high.x < m_box.low.x || box.high.z < m_box.low.z) {
        return false;
    }
    if (box.low.x < m_box.low.x) {
        box.low.x = m_box.low.x;
    }
    if (box.low.z < m_box.low.z) {
        box.low.z = m_box.low.z;
    }
    if (box.high.x >= m_box.high.x) {
        box.high.x = m_box.high.x - 0.005f;
    }
    if (box.high.z >= m_box.high.z) {
        box.high.z = m_box.high.z - 0.005f;
    }
    if (!GetCell(box.low.x, box.low.z, i0, j0)) {
        return false;
    }
    if (!GetCell(box.high.x, box.high.z, i1, j1)) {
        return false;
    }
    return true;
}

// 0x80056C5C
void cGrid::ForEachVisible(int unused, unsigned int mask, cGridCellCallback callback, void* context) {
    if (m_flags & mask) {
        m_frame = GetRenderEngine()->GetFrame();
        m_visible = GetVisibleRange(&m_i0, &m_i1, &m_j0, &m_j1);
        if (m_visible) {
            for (int i = m_i0; i <= m_i1; i++) {
                for (int j = m_j0; j <= m_j1; j++) {
                    m_cells[i * m_numZ + j].ForEach(mask, callback, context);
                }
            }
        }
    }
}

// rmt::Vector's member-wise operator= (as float loads/stores, returning *this). Kept local:
// declaring it in the shared Vector stand-in changes the copies in other units.
inline rmt::Vector& AssignVector(rmt::Vector& to, const rmt::Vector& from) {
    to.x = from.x;
    to.y = from.y;
    to.z = from.z;
    return to;
}

// 0x80056D2C
tGridBox cGrid::GetBounds(const rmt::Vector* points, int count) {
    tGridBox box;
    AssignVector(box.low, AssignVector(box.high, points[0]));
    for (int k = 0; k < count; k++, points++) {
        if (points->x > box.high.x) {
            box.high.x = points->x;
        }
        if (points->y > box.high.y) {
            box.high.y = points->y;
        }
        if (points->z > box.high.z) {
            box.high.z = points->z;
        }
        if (points->x < box.low.x) {
            box.low.x = points->x;
        }
        if (points->y < box.low.y) {
            box.low.y = points->y;
        }
        if (points->z < box.low.z) {
            box.low.z = points->z;
        }
    }
    return box;
}

inline float Fabs(float f) {
    int i = *(int*)&f & 0x7FFFFFFF;
    return *(float*)&i;
}

// 0x80056E24
bool cGrid::GetCell(float x, float z, int* i, int* j) {
    if ((x - m_box.low.x > s_epsilon || (x - s_epsilon < m_box.low.x && m_box.low.x < x + s_epsilon)) &&
        m_box.high.x - x > s_epsilon &&
        (z - m_box.low.z > s_epsilon || (z - s_epsilon < m_box.low.z && m_box.low.z < z + s_epsilon)) &&
        m_box.high.z - z > s_epsilon) {
        *i = (int)Fabs((x - m_box.low.x) / m_cellSizeX);
        *j = (int)Fabs((z - m_box.low.z) / m_cellSizeZ);
        return true;
    }
    *i = -1;
    *j = -1;
    return false;
}

// 0x80056F1C
CellObject* cGrid::Add(void* object, unsigned int flags, const rmt::Vector* pos) {
    int i, j;
    if (GetCell(pos->x, pos->z, &i, &j)) {
        m_flags |= flags;
        return m_cells[i * m_numZ + j].fn_80054870(object, flags, false);
    }
    return 0;
}

// 0x80057060
bool cGrid::Add(CellObject* object, unsigned int flags, const rmt::Vector* pos) {
    int i, j;
    if (GetCell(pos->x, pos->z, &i, &j)) {
        m_flags |= flags;
        m_cells[i * m_numZ + j].AddObject(object);
        return true;
    }
    return false;
}

// 0x800571A4
cGridLoader::cGridLoader() {
}

// 0x80057200
bool cGridLoader::CheckChunkID(unsigned int id) {
    return id == 0x1000;
}

// 0x80057210
int cGridLoader::Load(tChunkFile* file, tEntityStore* store) {
    fn_80150674(p3dSectionInventory(), "Grids");
    cGrid* grid = LoadObject(file, store);
    if (grid == 0) {
        return 1;
    }
    store->Store(grid);
    fn_80150754(p3dInventory());
    return 0;
}

// 0x800572B8
// NONMATCHING: the target builds begin()/end() through the out-of-line list iterator(node*) at 0x800396EC (shared with CGuiScreenCredits), which msl/list inlines; frame 0x230 vs 0x1e0
cGrid* cGridLoader::LoadObject(tChunkFile* file, tEntityStore* store) {
    char name[256];
    file->GetPString(name);
    int numX = file->GetLong();
    int numZ = file->GetLong();
    tGridBox box;
    box.low.x = file->GetFloat();
    box.low.y = file->GetFloat();
    box.low.z = file->GetFloat();
    box.high.x = file->GetFloat();
    box.high.y = file->GetFloat();
    box.high.z = file->GetFloat();
    cGrid* grid = new cGrid(numX, numZ, box);
    grid->SetName(name);
    if (strcmp(name, "ever_world") == 0) {
        grid->m_world = 0;
    } else if (strcmp(name, "moes_world") == 0) {
        grid->m_world = 1;
    } else if (strcmp(name, "dam_world") == 0) {
        grid->m_world = 2;
    } else if (strcmp(name, "powerplant_world") == 0) {
        grid->m_world = 3;
    } else if (strcmp(name, "downtown_world") == 0) {
        grid->m_world = 4;
    } else if (strcmp(name, "mountain_world") == 0) {
        grid->m_world = 5;
    } else {
        grid->m_world = 0;
    }

    unsigned int flags = 0;
    int k = 0;
    while (file->ChunksRemaining()) {
        switch (file->BeginChunk()) {
        case 0x1001: {
            cGridCellLoader loader;
            loader.Load(file, store, &grid->m_cells[k], &flags, &m_physics, grid);
            k++;
            break;
        }
        }
        file->EndChunk();
    }

    fn_80150674(p3dContext()->m_inventory, "Level");
    for (std::list<tEntity*>::iterator it = m_physics.begin(); it != m_physics.end(); ++it) {
        p3dContext()->m_inventory->Add(*it);
    }
    fn_80150754(p3dContext()->m_inventory);
    m_physics.clear();
    grid->m_flags |= flags;
    return grid;
}

// 0x80057660
extern "C" void fn_80057660(void* object, void* value) {
    *(void**)((char*)object + 0x8) = value;
}

// 0x80057668
cGridLoader::~cGridLoader() {
}

// 0x8005788C
// NONMATCHING: target frame is 0x68 (pow conversion slots at 0x58..0x64), ours 0x18; code otherwise identical
// @rename 0x8005788C __sinit_cGridLoader_cpp

// @rename 0x8005794C PhFind<5PhObj>__FiP10tInventoryUx
// @rename 0x800579A8 __ct__Q23rmt6VectorFv
// @rename 0x800579AC __dt__13tChunkHandlerFv
// @rename 0x80057A10 Cast__44tSafeEntityCaster<23tParticleSystemInstance>FP7tEntity
// @rename 0x80057A44 Cast__33tSafeEntityCaster<12GridParticle>FP7tEntity
// @rename 0x80057A78 Cast__34tSafeEntityCaster<13TriggerVolume>FP7tEntity
// @rename 0x80057AAC Cast__35tSafeEntityCaster<14tIntersectMesh>FP7tEntity
// @rename 0x80057AE0 Cast__39tSafeEntityCaster<18LoadableStaticMesh>FP7tEntity
// @rename 0x80057B14 Cast__42tSafeEntityCaster<21LoadableIntersectMesh>FP7tEntity
// @rename 0x80057B48 Cast__40tSafeEntityCaster<19LoadableStaticPhObj>FP7tEntity
// @rename 0x80057B7C Cast__43tSafeEntityCaster<22LoadableMoveableObject>FP7tEntity
// @rename 0x80057BB0 Cast__39tSafeEntityCaster<18tCompositeDrawable>FP7tEntity
// @rename 0x80057BE4 Cast__36tSafeEntityCaster<15AnimatingObject>FP7tEntity
// @rename 0x80057C18 Cast__46tSafeEntityCaster<25tAnimationFrameController>FP7tEntity
// @rename 0x80057C4C Cast__33tSafeEntityCaster<12AnimatingTex>FP7tEntity
// @rename 0x80057C80 Cast__27tSafeEntityCaster<7Locator>FP7tEntity
// @rename 0x80057CB4 Cast__29tSafeEntityCaster<9tGeometry>FP7tEntity
// @rename 0x80057CE8 Cast__33tSafeEntityCaster<12tWorldObject>FP7tEntity

// Shared weak std::list<T*> implementation (__list_imp<const void*>, include/msl/list):
// @rename 0x800396F4 clear__Q23std38__list_imp<PCv,Q23std14allocator<PCv>>Fv
// @rename 0x8003976C insert__Q23std38__list_imp<PCv,Q23std14allocator<PCv>>FQ33std38__list_imp<PCv,Q23std14allocator<PCv>>8iteratorRCPCv
// @rename 0x80039838 __ct__Q23std38__list_imp<PCv,Q23std14allocator<PCv>>FRCQ23std14allocator<PCv>

// Weak std::string / std::map<u64, std::string> instances (msl/string, msl/map):
// @rename 0x80056290 __dt__Q23std77pair<CUx,Q23std59basic_string<c,Q23std14char_traits<c>,Q23std12allocator<c>>>Fv
// @rename 0x800576F8 __ct__Q23std12allocator<c>FRCQ23std12allocator<c>
// @rename 0x800576FC __ct__Q23std77pair<CUx,Q23std59basic_string<c,Q23std14char_traits<c>,Q23std12allocator<c>>>FRCQ23std77pair<CUx,Q23std59basic_string<c,Q23std14char_traits<c>,Q23std12allocator<c>>>
// @rename 0x80057D1C assign__Q23std59basic_string<c,Q23std14char_traits<c>,Q23std12allocator<c>>FPCcUl
// @rename 0x80057D80 __dt__Q23std59basic_string<c,Q23std14char_traits<c>,Q23std12allocator<c>>Fv
// @rename 0x80057E30 __ct__Q23std59basic_string<c,Q23std14char_traits<c>,Q23std12allocator<c>>FRCQ23std59basic_string<c,Q23std14char_traits<c>,Q23std12allocator<c>>UlUl
// @rename 0x80057FA4 __ct__Q23std59basic_string<c,Q23std14char_traits<c>,Q23std12allocator<c>>FRCQ23std12allocator<c>
// @rename 0x80058064 __init<PCc>__Q23std59basic_string<c,Q23std14char_traits<c>,Q23std12allocator<c>>FPCcPCcRCQ23std12allocator<c>Q23std20forward_iterator_tag
// @rename 0x8005814C __reserve_unique__Q23std59basic_string<c,Q23std14char_traits<c>,Q23std12allocator<c>>FUlb
// @rename 0x800583C4 data__Q33std59basic_string<c,Q23std14char_traits<c>,Q23std12allocator<c>>5__repFv
// @rename 0x800583CC __ct__Q33std59basic_string<c,Q23std14char_traits<c>,Q23std12allocator<c>>5__repFRCQ23std12allocator<c>Ul
// @rename 0x80058450 get_allocator__Q33std59basic_string<c,Q23std14char_traits<c>,Q23std12allocator<c>>5__repCFv
// @rename 0x80058458 __ct__Q33std59basic_string<c,Q23std14char_traits<c>,Q23std12allocator<c>>5__repFRCQ33std59basic_string<c,Q23std14char_traits<c>,Q23std12allocator<c>>5__rep
// @rename 0x80058508 allocate__Q23std12allocator<c>FUlPCv
// @rename 0x80058560 allocate__Q23std84allocator<Q33std59basic_string<c,Q23std14char_traits<c>,Q23std12allocator<c>>5__rep>FUlPCv
// @rename 0x800585B8 insert__Q23std208__tree<Q23std77pair<CUx,Q23std59basic_string<c,Q23std14char_traits<c>,Q23std12allocator<c>>>,Q33std91map<Ux,Q23std59basic_string<c,Q23std14char_traits<c>,Q23std12allocator<c>>,Q23std8less<Ux>>13value_compare>FRCQ23std77pair<CUx,Q23std59basic_string<c,Q23std14char_traits<c>,Q23std12allocator<c>>>
// @rename 0x8005869C create_node__Q23std208__tree<Q23std77pair<CUx,Q23std59basic_string<c,Q23std14char_traits<c>,Q23std12allocator<c>>>,Q33std91map<Ux,Q23std59basic_string<c,Q23std14char_traits<c>,Q23std12allocator<c>>,Q23std8less<Ux>>13value_compare>FPQ23std16__tree_node_basebbRCQ23std77pair<CUx,Q23std59basic_string<c,Q23std14char_traits<c>,Q23std12allocator<c>>>
