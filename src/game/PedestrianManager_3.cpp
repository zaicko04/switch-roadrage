// UNIT-NOTE: the PedestrianManager TU: .text 0x80087A54-0x80088B54 (__sinit 0x80088ABC, .ctors
// 0x801FC468; weak tail 0x80088B10-0x80088B54 = game/PedestrianManager_4.cpp). The first 0x2C
// bytes of this provisional unit (0x80087A28-0x80087A54) are the weak tail of the Pedestrian TU
// (Pedestrian::vf6C, Pedestrian::vf84, rmt::Vector::MagnitudeSqr; see game/Pedestrian.cpp).
// .data 0x80211DA0-0x80211FEC (strings, tSafeEntityCaster type infos, __vt__17PedestrianManager
// 0x80211F34), .sdata 0x802A2AC0-0x802A2AFC, .sdata2 0x802AA6F0-0x802AA724, .bss
// 0x8027BF08-0x8027BF88, .sbss 0x802A91C8-0x802A91D0.
// game/PedestrianManager.cpp is NOT this TU: it is the CGameSettings TU tail that defines the
// global instance lbl_8026AD20 and the weak dtor.
#include "game/Pedestrian.h"
#include "game/PedestrianManager.h"
#include "game/CGameSettings.h"
#include "game/cGridManager.h"
#include "game/GameLoopInfo.h"
#include "game/cViewDisplay.h"

// TODO(header): MSL C library
extern "C" int sprintf(char* buf, const char* format, ...);
// end TODO(header)

// TODO(header): pure3d context, inventory lookup and matrix stack (see game/Pedestrian.cpp,
// game/cGridRenderable.cpp)
class tSafeEntityCasterBase {
public:
    tSafeEntityCasterBase();
    virtual tEntity* Cast(tEntity* entity);
};
template <class T>
class tSafeEntityCaster : public tSafeEntityCasterBase {
public:
    virtual tEntity* Cast(tEntity* entity) { return dynamic_cast<T*>(entity); }
};
class tInventory {
public:
    virtual void vf08();
#ifdef PORT
    virtual void port_dtor_slot_vf08(); // GCC's second destructor slot
#endif
    virtual tEntity* Find(tSafeEntityCasterBase* caster, unsigned long long uid); // 0xC
};
class pddiRenderContext {
public:
    virtual void vf08();
    virtual void vf0C();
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
    virtual void vfD0();
    virtual void vfD4();
    virtual void vfD8();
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
    virtual void SetZWrite(int enable); // 0x148
    virtual int GetZWrite();            // 0x14C
};
struct tContext {
    tInventory* m_inventory; // 0x0
    unsigned char m_pad4[0xE8];
    pddiRenderContext* m_pddi; // 0xEC
};
class tMatrixStack {
public:
    virtual void vf08();
#ifdef PORT
    virtual void port_dtor_slot_vf08(); // GCC's second destructor slot
#endif
    virtual void vf0C();
    virtual void vf10();
    virtual void Push();                          // 0x14
    virtual void Pop();                           // 0x18
    virtual void Multiply(rmt::Matrix* m);        // 0x1C
    virtual void vf20();
    virtual void vf24();
    virtual void vf28();
    virtual void vf2C();
    virtual void vf30();
    virtual void Translate(rmt::Vector* v);       // 0x34
};
extern "C" tContext** fn_801402F0();                            // p3d::context
extern "C" unsigned long long fn_80146F38(const char* name);    // tEntity::MakeUID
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
template <class T>
inline T* p3dFind(const char* name) {
    tInventory* inventory = (*fn_801402F0())->m_inventory;
    unsigned long long uid = fn_80146F38(name);
    T* result;
    {
        tSafeEntityCaster<T> caster;
        result = (T*)inventory->Find(&caster, uid);
    }
    return result;
}
class tCompDrawVisibilityAnimationController : public tEntity {};
class tDrawablePose : public tEntity {};
class tSkeleton : public tEntity {};
class tDrawable : public tEntity {
public:
    virtual void Display(); // 0xC
};
class tCamera : public tEntity {
public:
    virtual void vf0C();
    virtual void vf10();
    virtual void vf14();
    virtual void vf18();
    virtual void SetFarPlane(float farPlane);                            // 0x1C
    virtual float GetFarPlane();                                         // 0x20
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
struct tSphere {
    rmt::Vector centre; // 0x0
    float radius;       // 0xC
};
extern "C" void fn_801558CC(tCamera* camera, rmt::Vector* out); // tCamera::GetWorldPosition
struct tShadow;
extern "C" void fn_8013DBD4(tShadow* shadow);
// end TODO(header)

// TODO(header): physics lookup (template weak 0x80088B20; see game/cGridLoader.cpp)
extern "C" PhObj* fn_80131530(int type, tInventory* inventory, unsigned long long uid);
extern "C" void fn_801285C4(void* obj, int mode);
template <class T>
T* PhFind(int type, tInventory* inventory, unsigned long long uid) {
    return (T*)fn_80131530(type, inventory, uid);
}
template <class T>
inline T* p3dPhFind(int type, const char* name) {
    tInventory* inventory = (*fn_801402F0())->m_inventory;
    return PhFind<T>(type, inventory, fn_80146F38(name));
}
// end TODO(header)

// TODO(header): tWorldObject slots with other signatures than the tMoveableObject.h stand-in
class tWorldObjectSlots {
public:
    virtual ~tWorldObjectSlots();
    virtual void vf0C();
    virtual void vf10();
    virtual void vf14();
    virtual void vf18();
    virtual void vf1C();
    virtual void vf20();
    virtual void vf24();
    virtual void SetPhysics(PhObj* physics); // 0x28
    virtual void vf2C();
    virtual void vf30();
    virtual void vf34();
    virtual void vf38();
    virtual void vf3C();
    virtual void vf40();
    virtual void vf44();
    virtual void vf48();
    virtual bool IsRemovable();              // 0x4C
};
extern "C" rmt::Matrix* fn_8008B434(tWorldObject* object);               // GetTransform
extern "C" void fn_800811CC(tAIMoveableObject* object, tSkeleton* skeleton, tDrawablePose* pose); // SetDrawable(name, pose): the skeleton lands in the unused name slot
extern "C" void fn_80081448(tAIMoveableObject* object);
extern "C" void fn_800BE434(rmt::Matrix transform, tDrawable* shadow, rmt::Vector normal,
                            int unk, float height); // draws a blob shadow
// end TODO(header)

// TODO(header): voice manager (game/DialogManager.h)
class VoiceManager {
    unsigned char m_pad0[0x30];
};
extern "C" void fn_8008EF9C(VoiceManager* manager, const char* name, PedestrianVoice** out);
extern "C" VoiceManager lbl_8026AD9C;
// end TODO(header)

// TODO(header): players (see game/Pedestrian.cpp)
struct tPlayerView {
    unsigned char m_pad0[0x8];
    tCamera* m_camera;     // 0x8
    unsigned char m_padC[0xC];
    rmt::Vector m_position; // 0x18
};
struct tPlayerInfo {
    unsigned char m_pad0[0xC];
    void* m_car;           // 0xC
    tPlayerView* m_view;   // 0x10
    unsigned char m_pad14[0x1C];
};
extern "C" tPlayerInfo lbl_8026AA48[];
extern "C" void fn_800B29B4(void* vehicle, rmt::Vector* out); // vehicle position
// end TODO(header)

// TODO(header): pedestrian locators (game/LocatorLoader.cpp)
struct PedestrianLocator {
    unsigned char m_pad0[0x14];
    rmt::Vector m_position;   // 0x14
    unsigned int m_flags;     // 0x20 1 = enabled, 0x10 = in use
    unsigned char m_pad24[0x4];
    Pedestrian* m_pedestrian; // 0x28
    unsigned int m_frame;     // 0x2C
    unsigned long long m_uid; // 0x30 model name
};
// end TODO(header)

extern "C" cRenderEngine lbl_8026A700;
extern "C" cGridManager lbl_8026A92C;
extern "C" GameLoop lbl_80269D14;

// The models the pedestrians can be dressed in (registered by the locator loader).
struct PedestrianModel {
    PedestrianModel() : m_uid(0), m_skeleton(0), m_pose(0), m_voice(0), m_next(0) {}
    unsigned long long m_uid;                         // 0x0
    tSkeleton* m_skeleton;                            // 0x8
    tDrawablePose* m_pose;                            // 0xC
    PedestrianVoice* m_voice;                         // 0x10
    tCompDrawVisibilityAnimationController* m_vis;    // 0x14
    PedestrianModel* m_next;                          // 0x18
};

const char* lbl_802A2AC0 = "goofball";
extern "C" const char* __RTTI__18passenger_shadow01 = "passenger_shadow01"; // used by Pedestrian::Init
float lbl_802A2AC8 = 100.0f;

// Header-level statics seen in many game TUs (each TU has its own copy).
// TODO(header): unknown 8-byte type whose constructor sets its first word to -1
struct UnkHandle {
    UnkHandle() : m_id(-1) {}
    int m_id;   // 0x0
};
// end TODO(header)
static rmt::Vector s_unkVector0(0.0f, 1.0f, 0.0f);
static UnkHandle s_unkHandle;
static rmt::Vector s_unkVector1(0.0f, 0.0f, 0.0f);
static rmt::Vector s_unkVector2(0.0f, 0.0f, 0.0f);
static rmt::Vector s_unkVector3(4.3f, 1.4f, -9.08f);

static PedestrianLocator* s_locators[10];
static CellObject* s_cells[10];
static PedestrianModel* s_models;

inline void GridAdd(CellObject* cell, rmt::Vector pos) {
    lbl_8026A92C.Add(cell, &pos);
}
inline void MoveCell(CellObject* cell, rmt::Vector pos) {
    if (cell->m_cell) {
        lbl_8026A92C.Remove(cell);
        GridAdd(cell, pos);
    } else {
        GridAdd(cell, pos);
    }
}

inline Pedestrian* GetPedestrian(CellObject* cell) { return (Pedestrian*)cell->m_object; }

// 0x80087A54
void PedestrianManager::fn_80087A54() {}

// 0x80087A58
void PedestrianManager::OnUpdate(FlowServer* server, int id, unsigned int x, unsigned int y,
                                 unsigned int mask, int userData) {
    m_ms += x;
    if ((unsigned char)y) {
        Update(m_ms);
        m_ms = 0;
    }
}

// 0x80087AA8
void PedestrianManager::OnUpdate2(FlowServer* server, int id, unsigned int x, unsigned int y,
                                  unsigned int a, unsigned int b, int userData) {}

// 0x80087AAC
// NONMATCHING: frame 0x78 vs 0x48, and the player-view loop indexes the render engine with a separate offset register (add r3,r28,r26) instead of a strength-reduced pointer
void PedestrianManager::OnEnter(FlowServer* server, int id, unsigned int oldState,
                                unsigned int newState, int userData) {
    if ((oldState & 0x13F0) == 0 && (newState & 0x13F0) != 0) {
        for (unsigned int i = 0; i < 10; i++) {
            m_ms = 0;
            s_locators[i] = 0;
            s_cells[i] = new CellObject(0, 4);
            s_cells[i]->AddRef();
            Pedestrian* pedestrian = new Pedestrian;
            pedestrian->AddRef();
            s_cells[i]->m_object = pedestrian;
            pedestrian->SetCellObject(s_cells[i]);
            PhObj* physics = p3dPhFind<PhObj>(7, lbl_802A2AC0)->GetObject();
            ((tWorldObjectSlots*)pedestrian)->SetPhysics(physics);
            physics->m_owner = pedestrian;
            fn_801285C4(physics->m_unk3C, 6);
            physics->SetMode(2);
            fn_8008ACA4(pedestrian, "pedestrian,blood,ped");
            pedestrian->Init(lbl_802A2AC0);
        }
        Update(0);
        m_viewIds[0] = -1;
        m_viewIds[1] = -1;
        for (int i = 0; i < lbl_80269DA4.fn_8001825C(); i++) {
            lbl_8026A700.CreatePlayerView(i);
            cViewDisplay* view = lbl_8026A700.m_playerViews[i];
            m_viewIds[i] = view->Add(this, 6, 0x13F0);
        }
    }
}

// 0x80087CD8
// NONMATCHING: frame 0x48 vs 0x50, model-list loop registers one higher, and the -1 test / view loop use cmpwi + a folded pointer instead of addis/cmplwi 0xffff + base+offset
void PedestrianManager::OnLeave(FlowServer* server, int id, unsigned int oldState,
                                unsigned int newState, int userData) {
    if ((oldState & 0x13F0) != 0 && (newState & 0x13F0) == 0) {
        PedestrianModel* model = s_models;
        while (model) {
            PedestrianModel* next = model->m_next;
            if (model->m_voice) {
                model->m_voice->Release();
            }
            delete model;
            model = next;
        }
        s_models = 0;
        for (unsigned int i = 0; i < 10; i++) {
            lbl_8026A92C.Remove(s_cells[i]);
            GetPedestrian(s_cells[i])->m_voice = 0;
            fn_8015A4C0(GetPedestrian(s_cells[i]));
            fn_8015A4C0(s_cells[i]);
            s_cells[i] = 0;
        }
        for (int i = 0; i < 2; i++) {
            if (m_viewIds[i] != -1) {
                lbl_8026A700.m_playerViews[i]->Remove(m_viewIds[i]);
            }
            m_viewIds[i] = -1;
        }
    }
}

// 0x80087DFC
// NONMATCHING: frame 0xC8 vs 0x90 (inline-local slots) and the player loop pointer is copied from r0 / allocated r31 instead of r30 with the counter in r24
void PedestrianManager::Update(unsigned int ms) {
    int i;
    m_dt = ms / 1000.0f;
    for (i = 0; i < 10; i++) {
        if (s_locators[i]) {
            s_locators[i]->m_flags &= ~0x10;
        }
    }
    tPlayerInfo* player = lbl_8026AA48;
    for (i = 0; i < lbl_80269DA4.fn_8001825C(); i++) {
        rmt::Vector pos;
        fn_800B29B4(player->m_car, &pos);
        lbl_8026A92C.ForEach(0x2000, Spawn, (void*)i, false, 0, pos.x, pos.z, lbl_802A2AC8);
        player++;
    }
    for (i = 0; i < 10; i++) {
        if (s_locators[i] == 0) {
            continue;
        }
        if ((s_locators[i]->m_flags & 0x10) >= 1) {
            Pedestrian* pedestrian = s_locators[i]->m_pedestrian;
            if (pedestrian) {
                pedestrian->vf64(m_dt);
            }
            continue;
        }
        tPlayerInfo* info = lbl_8026AA48;
        bool seen = false;
        for (unsigned int j = 0; j < lbl_80269DA4.fn_8001825C(); info++, j++) {
            tCamera* camera = info->m_view->m_camera;
            rmt::Vector pos = *GetPedestrian(s_cells[i])->GetPosition();
            rmt::Vector d;
            d.x = info->m_view->m_position.x - pos.x;
            d.y = info->m_view->m_position.y - pos.y;
            d.z = info->m_view->m_position.z - pos.z;
            if (d.MagnitudeSqr() < 2500.0f ||
                camera->SphereVisible(&pos, 2.0f)) {
                seen = true;
                break;
            }
        }
        if (!seen) {
            lbl_8026A92C.Remove(s_cells[i]);
            GetPedestrian(s_cells[i])->m_physics->SetMode(2);
            if (lbl_80269DA4.m_unk4 == 5 &&
                ((tWorldObjectSlots*)GetPedestrian(s_cells[i]))->IsRemovable()) {
                s_locators[i]->m_flags &= ~1;
            }
            s_locators[i] = 0;
        }
    }
}

// 0x80088190
// NONMATCHING: frame 0xB0 vs 0x68 (inline-local slots); loop counter, camera, position and locator-pointer registers permuted (r25-r28)
void PedestrianManager::Spawn(void* context, CellObject* object) {
    PedestrianLocator* locator = (PedestrianLocator*)object->m_object;
    if (locator->m_frame == lbl_80269D14.m_frameCount) {
        return;
    }
    if ((locator->m_flags & 1) < 1) {
        return;
    }
    for (unsigned int i = 0; i < 10; i++) {
        if (s_locators[i] == locator) {
            locator->m_frame = lbl_80269D14.m_frameCount;
            locator->m_flags |= 0x10;
            return;
        }
    }
    rmt::Vector* position = &locator->m_position;
    tCamera* camera = lbl_8026AA48[(int)context].m_view->m_camera;
    for (unsigned int i = 0; i < 10; i++) {
        if (s_locators[i] == 0 && camera->SphereVisible(position, 2.0f)) {
            s_locators[i] = locator;
            locator->m_flags |= 0x10;
            Pedestrian* pedestrian = s_locators[i]->m_pedestrian = GetPedestrian(s_cells[i]);
            if (s_models) {
                unsigned long long uid = s_locators[i]->m_uid;
                PedestrianModel* model;
                for (model = s_models; model; model = model->m_next) {
                    if (model->m_uid == uid) {
                        break;
                    }
                }
                fn_800811CC(pedestrian, model->m_skeleton, model->m_pose);
                pedestrian->m_voice = model->m_voice;
                fn_80081944(pedestrian, model->m_vis);
            }
            pedestrian->m_unk134 = (int)locator;
            rmt::Vector pos = locator->m_position;
            pedestrian->SetPosition(&pos);
            pedestrian->fn_80082C78();
            MoveCell(s_cells[i], pos);
            break;
        }
    }
    locator->m_frame = lbl_80269D14.m_frameCount;
}

// 0x800883F8
// NONMATCHING: frame 0x1B8 vs 0x160 (the p3dFind inline-temporary gap, see Pedestrian::Init) and the first p3dFind's uid/inventory registers are permuted
void PedestrianManager::AddModel(const char* name) {
    if (name) {
        unsigned long long uid = fn_80146F38(name);
        if (s_models) {
            for (PedestrianModel* model = s_models; model; model = model->m_next) {
                if (model->m_uid == uid) {
                    return;
                }
            }
        }
        PedestrianModel* model;
        if (s_models) {
            PedestrianModel* last = s_models;
            while (last->m_next) {
                last = last->m_next;
            }
            last->m_next = new PedestrianModel;
            model = last->m_next;
        } else {
            model = s_models = new PedestrianModel;
        }
        model->m_uid = uid;
        model->m_skeleton = p3dFind<tSkeleton>(name);
        model->m_pose = p3dFind<tDrawablePose>(name);
        fn_8008EF9C(&lbl_8026AD9C, name, &model->m_voice);
        char visName[256];
        sprintf(visName, "%s_VisAnim", name);
        model->m_vis = p3dFind<tCompDrawVisibilityAnimationController>(visName);
    }
}

// 0x80088628
// NONMATCHING: frame 0x188 vs 0x168 (inline-local slots) and the camera / pedestrian / locator-pointer registers permuted (r31/r28/r30 vs r30/r31/r28)
void PedestrianManager::Display() {
    tCamera* camera = (tCamera*)fn_80018C18();
    float farPlane = camera->GetFarPlane();
    int zwrite = p3dPddi()->GetZWrite();
    p3dPddi()->SetZWrite(0);
    rmt::Vector cameraPos;
    fn_801558CC(camera, &cameraPos);
    for (unsigned int i = 0; i < 10; i++) {
        if (s_locators[i] == 0) {
            continue;
        }
        Pedestrian* pedestrian = s_locators[i]->m_pedestrian;
        if (pedestrian == 0) {
            continue;
        }
        camera->SetFarPlane(250.0f);
        tSphere sphere;
        sphere.radius = 2.0f;
        rmt::Vector* centre = pedestrian->GetPosition();
        sphere.centre.x = centre->x;
        sphere.centre.y = centre->y;
        sphere.centre.z = centre->z;
        if (!camera->SphereVisible(&sphere.centre, sphere.radius)) {
            continue;
        }
        camera->SetFarPlane(40.0f);
        if (camera->SphereVisible(&sphere.centre, sphere.radius)) {
            rmt::Matrix transform = *fn_8008B434(pedestrian);
            float height;
            rmt::Vector normal;
            lbl_8026A92C.GetHeight(this, &height, &normal, 0, transform.m[3][0], transform.m[3][2]);
            fn_800BE434(transform, pedestrian->m_shadow, normal, 0, height);
        }
        fn_80081154(pedestrian);
        fn_80081448(pedestrian);
        rmt::Vector* p = pedestrian->GetPosition();
        rmt::Vector d;
        d.x = cameraPos.x - p->x;
        d.y = cameraPos.y - p->y;
        d.z = cameraPos.z - p->z;
        pedestrian->vf78(d.Magnitude());
        p3dStack()->Push();
        p3dStack()->Multiply(fn_8008B434(pedestrian));
        rmt::Vector offset(0.0f, pedestrian->vf7C(), 0.0f);
        p3dStack()->Translate(&offset);
        ((tDrawable*)pedestrian->m_drawable)->Display();
        p3dStack()->Pop();
        if (lbl_80269DA4.fn_80017A8C(0x8000000)) {
            fn_8013DBD4((tShadow*)pedestrian->m_physics->m_unk3C);
        }
    }
    p3dPddi()->SetZWrite(zwrite);
    camera->SetFarPlane(farPlane);
}

// @rename 0x80088ABC __sinit_PedestrianManager_3_cpp

// (merged from game/PedestrianManager_4.cpp)
// @rename 0x80088B10 @4@Display__17PedestrianManagerFv
// @rename 0x80088B18 @4@__dt__17PedestrianManagerFv
// @rename 0x80088B20 PhFind<5PhObj>__FiP10tInventoryUx
// @rename 0x80088B40 OnInput__17PedestrianManagerFP10FlowServeriUiUii
// @rename 0x80088B48 GetName__17PedestrianManagerFv
