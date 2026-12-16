// The DynamicDataObj TU: .text 0x800C23E0-0x800C3D44 (__sinit 0x800C3A2C, weak tail
// 0x800C3AC4-0x800C3D44), .data 0x80217560-0x80217888.
// UNIT-NOTE: the first 0xBC bytes of this provisional unit (0x800C2324-0x800C23E0: the
// DataLoadManager AsyncDone thunk, the weak std::map<u64, std::string>::operator[], the inline
// DynamicDataObj::IsDisplayed and std::allocator<char>::allocator) are the weak tail of the
// DataLoadManager TU (src/game/DataLoadManager.cpp emits them). This TU's own weak tail
// (~map 0x800C3AC4, PhFind<PhObj> 0x800C3B2C, the map tree ctor 0x800C3B4C and destroy
// 0x800C3B74) runs into the provisional unit game/DynamicEventTriggerMaker.cpp, whose real TU
// starts at 0x800C3D44.
#define RMT_VECTOR_COPY_CTOR
#include "game/DynamicDataObj.h"

// TODO(header): MSL C library
extern "C" char* strcpy(char* dst, const char* src);
extern "C" char* strtok(char* str, const char* delims);
// end TODO(header)

// TODO(header): pure3d entity store, inventory, context, matrix stack
extern "C" unsigned long long fn_80146F38(const char* name); // tName::MakeUID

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

class tMatrixStack {
public:
    virtual void vf08();
#ifdef PORT
    virtual void port_dtor_slot_vf08(); // GCC's second destructor slot
#endif
    virtual void vf0C();
    virtual void LoadIdentity();                      // 0x10
    virtual void Push();                              // 0x14
    virtual void Pop();                               // 0x18
    virtual void Multiply(const rmt::Matrix* matrix); // 0x1C
};

struct tContext {
    tInventory* m_inventory; // 0x0
};
extern "C" tContext** fn_801402F0();                            // p3d::context
extern "C" tMatrixStack* fn_80143198(tContext* context, int i); // tContext::GetMatrixStack
inline tContext* p3dContext() {
    tContext* context = *fn_801402F0();
    return context;
}
inline tInventory* p3dInventory() {
    tInventory* inventory = p3dContext()->m_inventory;
    return inventory;
}
template <class T>
inline T* p3dFind(unsigned long long uid) {
    T* found = p3dInventory()->FindUID<T>(uid);
    return found;
}
inline tMatrixStack* p3dStack() {
    return fn_80143198(p3dContext(), 0);
}

class tIntersectMesh : public tEntity {};

class tDrawable : public tEntity {
public:
    virtual void Display();                       // 0xC
    virtual void vf10();
    virtual void vf14();
    virtual void vf18();
    virtual void GetBoundingCentre(rmt::Vector* centre); // 0x1C
};
class tGeometry : public tDrawable {};
// end TODO(header)

// TODO(header): physics (only what the loaders use)
class PhObj : public tEntity {
public:
    virtual PhObj* Clone(); // 0xC
    virtual void vf10();
    virtual void vf14();
    virtual void vf18();
    virtual void vf1C();
    virtual void vf20();
    virtual void vf24();
    virtual void vf28();
    virtual void SetState(int state); // 0x2C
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

    tWorldObject* m_owner; // 0x10
    char m_name[0x24];     // 0x14
    short m_type;          // 0x38
    short m_unk3A;         // 0x3A
    void* m_unk3C;         // 0x3C
};
extern "C" PhObj* fn_80131530(int type, tInventory* inventory, unsigned long long uid);
extern "C" void fn_801285C4(void* obj, int mode);

template <class T>
T* PhFind(int type, tInventory* inventory, unsigned long long uid) {
    return (T*)fn_80131530(type, inventory, uid);
}

extern "C" void fn_801A1FE4(rmt::Matrix* m); // clear the translation
// end TODO(header)

// TODO(header): tMoveableObject (game/tMoveableObject.h carries a conflicting tWorldObject)
class tMoveableObject : public tWorldObject {
public:
    tMoveableObject();
    unsigned char m_pad78[0x18];
};
// end TODO(header)

// TODO(header): tWorldObjectParticleSystemInstance (only its UID is set here)
class tWorldObjectParticleSystemInstance : public tRefCounted {
public:
    unsigned char m_pad8[0x10];
    unsigned long long m_uid; // 0x18
};
// end TODO(header)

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

std::map<unsigned long long, std::string> lbl_8027CDD0;

// lbl_80217560: the separators of a physics object's name ("<sound>;<particles>;<type>")
static char s_delims[] = " ;:,\n!@#$%^&*_.";

tWorldObjectCollisionSound* LoadableStaticPhObj::s_collisionSound;
int LoadableMoveableObject::s_count;

// 0x800C23E0
DynamicDataObj::~DynamicDataObj() {
    if (m_object) {
        fn_8015A4C0(m_object);
    }
}

// 0x800C2454
void DynamicDataObj::SetCandidate(bool set) {
    if (set) {
        m_flags |= 0x40;
    } else {
        m_flags &= ~0x40;
    }
}

// 0x800C247C
int DynamicDataObj::GetState() {
    if (m_flags & 2) {
        return UNLOADED;
    }
    if (m_flags & 4) {
        return LOADED;
    }
    if (m_flags & 8) {
        return LOADING;
    }
    return UNLOADED;
}

// 0x800C24B8
void DynamicDataObj::SetState(int state) {
    m_flags &= ~2;
    m_flags &= ~4;
    m_flags &= ~8;
    if (state == UNLOADED) {
        m_flags |= 2;
    } else if (state == LOADED) {
        m_flags |= 4;
    } else if (state == LOADING) {
        m_flags |= 8;
    }
}

// 0x800C2524
LoadableIntersectMesh::LoadableIntersectMesh() {}

// 0x800C25A8
LoadableIntersectMesh::~LoadableIntersectMesh() {}

// NONMATCHING: stack slot offsets of the GetDataName/map temporaries (frame 0xC8 vs 0xC0)
// 0x800C262C
void LoadableIntersectMesh::Load() {
    fn_80150674(p3dInventory(), GetDataName());
    tIntersectMesh* mesh = p3dFind<tIntersectMesh>(GetUID());
    if (m_object) {
        fn_8015A4C0(m_object);
        m_object = 0;
    }
    if (mesh) {
        mesh->AddRef();
        m_object = mesh;
    }
    SetState(LOADED);
    fn_80150754(p3dInventory());
}

// 0x800C27A8
void LoadableIntersectMesh::Unload() {
    if (m_object) {
        fn_8015A4C0(m_object);
        m_object = 0;
    }
    SetState(UNLOADED);
}

// 0x800C2818
LoadableStaticMesh::LoadableStaticMesh() {}

// 0x800C289C
LoadableStaticMesh::~LoadableStaticMesh() {}

// NONMATCHING: stack slot offsets of the GetDataName/map temporaries (frame 0xD8 vs 0xC0)
// 0x800C2920
void LoadableStaticMesh::Load() {
    fn_80150674(p3dInventory(), GetDataName());
    m_unk34 = 0;
    m_unk30 = 0;
    tGeometry* geometry = p3dFind<tGeometry>(GetUID());
    rmt::Vector centre;
    geometry->GetBoundingCentre(&centre);
    m_pos.x = centre.x;
    m_pos.y = centre.y;
    m_pos.z = centre.z;
    if (m_object) {
        fn_8015A4C0(m_object);
        m_object = 0;
    }
    if (geometry) {
        geometry->AddRef();
        m_object = geometry;
    }
    SetState(LOADED);
    fn_80150754(p3dInventory());
}

// 0x800C2AD4
void LoadableStaticMesh::Unload() {
    if (m_object) {
        fn_8015A4C0(m_object);
        m_object = 0;
    }
    SetState(UNLOADED);
}

// 0x800C2B44
void LoadableStaticMesh::Display() {
    if (GetState() == LOADED) {
        ((tDrawable*)m_object)->Display();
    }
}

// 0x800C2BB4
LoadableStaticPhObj::LoadableStaticPhObj() {
    if (!s_collisionSound) {
        s_collisionSound = tWorldObject::FindCollisionSound("big");
        ((tRefCounted*)s_collisionSound)->AddRef();
    }
}

// 0x800C2C68
LoadableStaticPhObj::~LoadableStaticPhObj() {
    if (s_collisionSound) {
        fn_8015A4C0((tRefCounted*)s_collisionSound);
        s_collisionSound = 0;
    }
}

// NONMATCHING: stack layout of the matrix/vector temporaries and the PhFind argument scheduling
// 0x800C2D08
void LoadableStaticPhObj::Load() {
    fn_80150674(p3dInventory(), GetDataName());
    unsigned long long uid = GetUID();
    PhObj* phys = PhFind<PhObj>(7, p3dInventory(), uid);
    tWorldObject* object = new tWorldObject;
    phys->m_owner = object;
    fn_801285C4(phys->m_unk3C, 4);
    rmt::Vector pos = m_matrix.Row(3);
    rmt::Matrix rot = m_matrix;
    fn_801A1FE4(&rot);
    phys->SetTransform(&pos, &rot);
    object->SetPhysics(phys);
    rmt::Matrix transform = m_matrix;
    object->SetFullTransform(&transform);
    object->SetCollisionSound(s_collisionSound);
    phys->m_owner = object;
    if (m_object) {
        fn_8015A4C0(m_object);
        m_object = 0;
    }
    if (object) {
        object->AddRef();
        m_object = object;
    }
    SetState(LOADED);
    fn_80150754(p3dInventory());
}

// NONMATCHING: frame 0x20 vs 0x18 (an extra slot the source does not show)
// 0x800C3000
void LoadableStaticPhObj::Unload() {
    if (m_object) {
        fn_8015A4C0(m_object);
        m_object = 0;
    }
    SetState(UNLOADED);
}

// 0x800C3070
int LoadableStaticPhObj::IsDisplayed() {
    if (GetState() == LOADED) {
        return ((tWorldObject*)m_object)->IsActive();
    }
    return false;
}

// 0x800C30E0
LoadableMoveableObject::LoadableMoveableObject() {
    m_particles = 0;
    m_collisionSound = 0;
    s_count++;
}

// 0x800C3178
LoadableMoveableObject::~LoadableMoveableObject() {
    if (m_particles) {
        fn_8015A4C0(m_particles);
        m_particles = 0;
    }
    if (m_collisionSound) {
        fn_8015A4C0((tRefCounted*)m_collisionSound);
        m_collisionSound = 0;
    }
}

// NONMATCHING: stack layout and r29/r30 swap between the PhObj and the new tMoveableObject
// 0x800C3230
void LoadableMoveableObject::Load() {
    fn_80150674(p3dInventory(), GetDataName());
    unsigned long long uid = m_uid2;
    PhObj* phys = PhFind<PhObj>(7, p3dInventory(), uid);
    tMoveableObject* object = new tMoveableObject;
    rmt::Matrix transform = m_matrix;
    object->SetFullTransform(&transform);
    if (m_flags & 0x100) {
        object->vf50();
    }
    object->SetDrawable((tWorldDrawable*)p3dFind<tDrawable>(m_uid2));
    PhObj* copy = phys->Clone();
    rmt::Vector pos = m_matrix.Row(3);
    rmt::Matrix rot = m_matrix;
    fn_801A1FE4(&rot);
    copy->SetTransform(&pos, &rot);
    copy->m_owner = object;
    fn_801285C4(copy->m_unk3C, 6);
    copy->SetState(2);
    object->SetPhysics(copy);
    if (!(m_flags & 0x200)) {
        char* delims = s_delims;
        char buf[272];
        strcpy(buf, phys->m_name);
        strtok(buf, delims);
        tWorldObjectCollisionSound* sound = tWorldObject::FindCollisionSound(buf);
        if (m_collisionSound) {
            fn_8015A4C0((tRefCounted*)m_collisionSound);
        }
        m_collisionSound = sound;
        ((tRefCounted*)m_collisionSound)->AddRef();
        char* token = strtok(0, delims);
        tWorldObjectParticleSystemInstance* particles = tWorldObject::FindParticleSystem(token);
        if (particles) {
            if (m_particles) {
                fn_8015A4C0(m_particles);
            }
            m_particles = particles;
            m_particles->m_uid = fn_80146F38(token);
            m_particles->AddRef();
        }
        token = strtok(0, delims);
        if (token) {
            m_typeUID = fn_80146F38(token);
        } else {
            m_typeUID = 0;
        }
        m_flags |= 0x200;
    }
    object->SetCollisionSound(m_collisionSound);
    object->SetParticleSystem(m_particles);
    object->SetTypeUID(m_typeUID);
    if (m_object) {
        fn_8015A4C0(m_object);
        m_object = 0;
    }
    if (object) {
        object->AddRef();
        m_object = object;
    }
    SetState(LOADED);
    object->SetCellObject(m_cellObject);
    fn_80150754(p3dInventory());
}

// 0x800C36E8
void LoadableMoveableObject::Unload() {
    tWorldObject* object = (tWorldObject*)m_object;
    m_matrix = *object->GetMatrix();
    if (object->vf4C()) {
        m_flags |= 0x100;
    }
    if (m_object) {
        fn_8015A4C0(m_object);
        m_object = 0;
    }
    SetState(UNLOADED);
}

// NONMATCHING: frame 0x28 vs 0x20 (an extra inline-temporary slot)
// 0x800C3814
void LoadableMoveableObject::Display() {
    if (GetState() == LOADED) {
        tWorldObject* object = (tWorldObject*)m_object;
        p3dStack()->Push();
        p3dStack()->Multiply(object->GetMatrix());
        object->m_drawable->Display();
        p3dStack()->Pop();
    }
}

// NONMATCHING: frame 0x20 vs 0x18 (an extra inline-temporary slot)
// 0x800C390C
bool LoadableMoveableObject::GetPosition(rmt::Vector* pos) {
    if (GetState() == LOADED) {
        const rmt::Vector* p = ((tWorldObject*)m_object)->GetPosition();
        pos->x = p->x;
        pos->y = p->y;
        pos->z = p->z;
        return true;
    }
    pos->x = 0.0f;
    pos->y = 0.0f;
    pos->z = 0.0f;
    return false;
}

// 0x800C39BC
int LoadableMoveableObject::IsDisplayed() {
    if (GetState() == LOADED) {
        return ((tWorldObject*)m_object)->IsActive();
    }
    return false;
}

// 0x800C3A2C
// (__sinit_DynamicDataObj_cpp: the header-level statics and lbl_8027CDD0)

// (merged from game/DynamicEventTriggerMaker.cpp)
// @rename 0x800C3AC4 __dt__Q23std91map<Ux,Q23std59basic_string<c,Q23std14char_traits<c>,Q23std12allocator<c>>,Q23std8less<Ux>>Fv
// @rename 0x800C3B2C PhFind<5PhObj>__FiP10tInventoryUx
// @rename 0x800C3B4C __ct__Q23std208__tree<Q23std77pair<CUx,Q23std59basic_string<c,Q23std14char_traits<c>,Q23std12allocator<c>>>,Q33std91map<Ux,Q23std59basic_string<c,Q23std14char_traits<c>,Q23std12allocator<c>>,Q23std8less<Ux>>13value_compare>FRCQ33std91map<Ux,Q23std59basic_string<c,Q23std14char_traits<c>,Q23std12allocator<c>>,Q23std8less<Ux>>13value_compareRCQ23std16__tree_allocator
// @rename 0x800C3B74 destroy__Q23std208__tree<Q23std77pair<CUx,Q23std59basic_string<c,Q23std14char_traits<c>,Q23std12allocator<c>>>,Q33std91map<Ux,Q23std59basic_string<c,Q23std14char_traits<c>,Q23std12allocator<c>>,Q23std8less<Ux>>13value_compare>FPQ33std208__tree<Q23std77pair<CUx,Q23std59basic_string<c,Q23std14char_traits<c>,Q23std12allocator<c>>>,Q33std91map<Ux,Q23std59basic_string<c,Q23std14char_traits<c>,Q23std12allocator<c>>,Q23std8less<Ux>>13value_compare>4node
