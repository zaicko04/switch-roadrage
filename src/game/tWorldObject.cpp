// UNIT-NOTE: the tWorldObject TU: .text 0x8008AB38-0x8008C1AC (__sinit 0x8008C038, weak tail
// 0x8008C0E0-0x8008C1AC = pure3d/tWorldObject_2.cpp), .data 0x802121E0-0x8021250C, .sdata
// 0x802A2B68-0x802A2C0C, .sdata2 0x802AA750-0x802AA760, .bss 0x8027C140-0x8027C1A8. It is game
// code (SFXManager, EventManager, CGameSettings), not Pure3D.
#include "pure3d/tParticleSystem.h"
#include "game/tWorldObject.h"
#include "game/CGameSettings.h"
#include "game/EventListener.h"
#include "game/SFXManager.h"

// TODO(header): MSL C library
extern "C" char* strcpy(char* dst, const char* src);
extern "C" char* strtok(char* s, const char* delim);
extern "C" int strcmp(const char* a, const char* b);
extern "C" int sprintf(char* buf, const char* format, ...);
// end TODO(header)

// TODO(header): pure3d inventory lookup (see game/Passenger_2.cpp)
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
    virtual void Store(tEntity* entity);                                           // 0x10
};
struct tContext {
    tInventory* m_inventory; // 0x0
};
extern "C" tContext** fn_801402F0();                             // p3d::context
extern "C" unsigned long long fn_80146F38(const char* name);     // tEntity::MakeUID
extern "C" void fn_80146EEC(tEntity* entity, const char* name);  // tEntity::SetName
extern "C" void fn_80150674(tInventory* inventory, const char* section); // PushSection
extern "C" void fn_80150754(tInventory* inventory);              // PopSection
inline tContext* p3dContext() {
    tContext* context = *fn_801402F0();
    return context;
}
template <class T>
inline T* p3dFind(const char* name) {
    tInventory* inventory = p3dContext()->m_inventory;
    unsigned long long uid = fn_80146F38(name);
    T* result;
    {
        tSafeEntityCaster<T> caster;
        result = (T*)inventory->Find(&caster, uid);
    }
    return result;
}
// end TODO(header)

// TODO(header): radmath
extern "C" void fn_801A1FE4(rmt::Matrix* m); // clear the translation
extern "C" bool fn_801224B4(float x);        // IsFinite-style check, result unused
// end TODO(header)

// TODO(header): PhObj (only the slots tWorldObject uses; see game/tMoveableObject.h)
class PhObj : public tEntity {
public:
    virtual PhObj* GetObject();                                            // 0xC
    virtual void GetPosition(rmt::Vector* out);                            // 0x10
    virtual void vf14();
    virtual void vf18();
    virtual rmt::Matrix* GetMatrix();                                      // 0x1C
    virtual void vf20();
    virtual void SetTransform(const rmt::Vector* pos, const rmt::Matrix* m); // 0x24
    virtual void GetTransform(rmt::Matrix* out);                           // 0x28
    virtual void SetMode(int mode);                                        // 0x2C
    virtual short GetType();                                               // 0x30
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
    virtual void Translate(const rmt::Vector* delta);                     // 0x88
};
// end TODO(header)

#include "game/tWorldObjectCollisionSound.h"
// @rename 0x8006FE2C __ct__33tWorldObjectPrimaryCollisionSoundFPCc

// TODO(header): the sound system at lbl_8026A0A0
struct tSoundSystem {
    unsigned char m_pad0[0x3C];
    CollisionSoundPlayer* m_collisionSounds; // 0x3C (CSoundWrapper::m_collisionSounds)
};
extern "C" tSoundSystem lbl_8026A0A0;
// end TODO(header)

// TODO(header): physics collision record
struct tCollisionOwner {
    unsigned char m_pad0[0x114];
    int m_unk114; // 0x114
};
struct tCollision {
    unsigned char m_pad0[0x10];
    tCollisionOwner* m_owner; // 0x10
};
// end TODO(header)

extern "C" EventManager lbl_80269D84;
extern "C" SFXManager lbl_8026AD44;
extern "C" float lbl_802A9064; // minimum audible impulse

inline float AbsImpulse(float impulse) {
    return rmt::Abs(impulse);
}

inline unsigned int HashString(const char* s) {
    if (s != 0) {
        unsigned int hash = 0;
        while (*s != 0) {
            hash = (hash << 5) - hash + *s;
            s++;
        }
        return hash;
    }
    return 0;
}

// A particle system played at a world object. vtable 0x8021232C, size 0x20
class tWorldObjectParticleSystemInstance : public tEntity {
public:
    tWorldObjectParticleSystemInstance(const char* name, tParticleSystemInstance* system);
    virtual ~tWorldObjectParticleSystemInstance();

    tParticleSystemInstance* m_system; // 0x10
    unsigned int m_hash;               // 0x14
    unsigned long long m_typeUID;      // 0x18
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

#ifdef PORT
// tAIMoveableObject uses this scratch matrix through its GameCube name (lbl_8027C164).
rmt::Matrix s_matrix __asm__("_lbl_8027C164");
#else
static rmt::Matrix s_matrix;
#endif

// 0x8008AB38
tWorldObject::tWorldObject() {
    m_particles = 0;
    m_drawable = 0;
    m_physics = 0;
    m_unk68 = 0;
    m_unk6C = 0;
    m_collisionSound = 0;
    m_flags = 0;
    m_transform.Identity();
    s_matrix.Identity();
    m_position.x = 0.0f;
    m_position.y = 0.0f;
    m_position.z = 0.0f;
    for (int i = 0; i < 4; i++) {
        SetPlayerFlag(i, false);
        SetPlayerHit(i, false);
    }
}

// 0x8008ABF8
tWorldObject::~tWorldObject() {
    if (m_drawable) {
        fn_8015A4C0(m_drawable);
        m_drawable = 0;
    }
    if (m_physics) {
        fn_8015A4C0(m_physics);
        m_physics = 0;
    }
    if (m_particles) {
        fn_8015A4C0(m_particles);
    }
    ReleaseCollisionSound();
}

// 0x8008ACA4
// NONMATCHING: register allocation of the strtok delimiter differs (code order of the strtok arguments)
void tWorldObject::SetProperties(const char* properties) {
    const char* delim = " ;:,\n!@#$%^&*_.";
    char buf[256];
    strcpy(buf, properties);
    SetCollisionSound(strtok(buf, delim));
    SetParticleSystem(strtok(0, delim));
    char* type = strtok(0, delim);
    if (type) {
        SetTypeUID(fn_80146F38(type));
    }
}

// 0x8008AD4C
// NONMATCHING: stack frame 0x38 larger in the target (extra temporaries of the inlined caster), regalloc
tWorldObjectCollisionSound* tWorldObject::FindCollisionSound(const char* name) {
    fn_80150674(p3dContext()->m_inventory, "CollisionSounds");
    tWorldObjectCollisionSound* sound = p3dFind<tWorldObjectPrimaryCollisionSound>(name);
    if (sound == 0) {
        sound = new tWorldObjectPrimaryCollisionSound(name);
        p3dContext()->m_inventory->Store(sound);
    }
    fn_80150754(p3dContext()->m_inventory);
    return sound;
}

// pure3d's ref-counted pointer assignment (tRefCounted::Assign): the reference parameter puts
// the new pointer in a stack slot, which is the 8 bytes the setters' frames have.
template <class T> static inline void RefAssign(T*& dst, T* const& src) {
    if (src) {
        src->AddRef();
    }
    if (dst) {
        fn_8015A4C0(dst);
    }
    dst = src;
}

// 0x8008AE50
void tWorldObject::SetCollisionSound(tWorldObjectCollisionSound* sound) {
    RefAssign(m_collisionSound, sound);
}

// 0x8008AEA8
// NONMATCHING: the target calls the out-of-line caster ctor 0x8008AFB0 instead of inlining it and has a 0x40 larger frame
void tWorldObject::SetCollisionSound(const char* name) {
    tWorldObjectCollisionSound* sound = FindCollisionSound(name);
    if (m_collisionSound) {
        fn_8015A4C0(m_collisionSound);
    }
    m_collisionSound = sound;
    m_collisionSound->AddRef();
}

// @stripped
tWorldObjectParticleSystemInstance::tWorldObjectParticleSystemInstance(
    const char* name, tParticleSystemInstance* system) {
    m_system = system;
    m_system->AddRef();
    m_system->SetParameter(5, 0.0f);
    char buf[64];
    sprintf(buf, "%s%s", name, "ParticlePlayer");
    m_hash = HashString(buf);
    fn_80146EEC(this, name);
}

// 0x8008AFCC
tWorldObjectParticleSystemInstance::~tWorldObjectParticleSystemInstance() {
    if (m_system) {
        fn_8015A4C0(m_system);
        m_system = 0;
    }
}

// 0x8008B048
// NONMATCHING: stack frame 0x58 larger in the target, regalloc
tWorldObjectParticleSystemInstance* tWorldObject::FindParticleSystem(const char* name) {
    fn_80150674(p3dContext()->m_inventory, "Level");
    tWorldObjectParticleSystemInstance* particles =
        p3dFind<tWorldObjectParticleSystemInstance>(name);
    if (particles == 0) {
        tParticleSystemInstance* system;
        if (name == 0 || strcmp(name, "") == 0) {
            system = 0;
        } else {
            char buf[256];
            sprintf(buf, "%sShape", name);
            system = p3dFind<tParticleSystemInstance>(buf);
        }
        if (system) {
            particles = new tWorldObjectParticleSystemInstance(name, system);
            p3dContext()->m_inventory->Store(particles);
        }
    }
    fn_80150754(p3dContext()->m_inventory);
    return particles;
}

// 0x8008B22C
void tWorldObject::SetParticleSystem(tWorldObjectParticleSystemInstance* particles) {
    RefAssign(m_particles, particles);
}

// 0x8008B284
void tWorldObject::SetParticleSystem(const char* name) {
    tWorldObjectParticleSystemInstance* particles = FindParticleSystem(name);
    if (particles) {
        if (m_particles) {
            fn_8015A4C0(m_particles);
        }
        m_particles = particles;
        m_particles->m_typeUID = fn_80146F38(name);
        m_particles->AddRef();
    }
}

// 0x8008B308
void tWorldObject::ReleaseCollisionSound() {
    if (m_collisionSound) {
        fn_8015A4C0(m_collisionSound);
        m_collisionSound = 0;
    }
}

// 0x8008B348
void tWorldObject::Update(float dt) {}

// 0x8008B34C
void tWorldObject::SetPhysics(PhObj* physics) {
    if (m_physics) {
        fn_8015A4C0(m_physics);
    }
    m_physics = physics;
    m_physics->AddRef();
    m_physics->GetPosition(&m_position);
    m_physics->GetTransform(&m_transform);
}

// 0x8008B3D4
void tWorldObject::SetDrawable(tWorldDrawable* drawable) {
    if (m_drawable) {
        fn_8015A4C0(m_drawable);
    }
    m_drawable = drawable;
    if (m_drawable) {
        m_drawable->AddRef();
    }
}

// 0x8008B434
rmt::Matrix* tWorldObject::GetMatrix() {
    return &m_transform;
}

// The translation row as a vector (an inline accessor with a local: costs the target's 8-byte frame slot).
static inline const rmt::Vector* RowT(const rmt::Matrix* m) { const rmt::Vector* v = (const rmt::Vector*)m->m[3]; return v; }

// 0x8008B43C
void tWorldObject::SetFullTransform(const rmt::Matrix* matrix) {
    m_transform = *matrix;
    if (m_physics) {
        m_physics->SetTransform(RowT(matrix), matrix);
        m_physics->GetPosition(&m_position);
    } else {
        m_position.x = m_transform.m[3][0];
        m_position.y = m_transform.m[3][1];
        m_position.z = m_transform.m[3][2];
    }
}

// 0x8008B53C
const rmt::Vector* tWorldObject::GetPosition() {
    if (m_physics) {
        return &m_position;
    }
    return (const rmt::Vector*)m_transform.m[3];
}

// 0x8008B558
rmt::Matrix* tWorldObject::GetTransform() {
    if (m_physics) {
        return m_physics->GetMatrix();
    }
    s_matrix = m_transform;
    fn_801A1FE4(&s_matrix);
    return &s_matrix;
}

// 0x8008B634
void tWorldObject::SetPosition(const rmt::Vector* pos) {
    if (m_physics && !(m_physics->GetType() & 2)) {
        return;
    }
    if (m_physics) {
        rmt::Vector delta;
        delta.x = pos->x - m_position.x;
        delta.y = pos->y - m_position.y;
        delta.z = pos->z - m_position.z;
        m_physics->Translate(&delta);
        m_physics->GetPosition(&m_position);
        m_physics->GetTransform(&m_transform);
    } else {
        m_transform.m[3][0] = pos->x;
        m_transform.m[3][1] = pos->y;
        m_transform.m[3][2] = pos->z;
    }
}

// 0x8008B72C
// NONMATCHING: frame 0x48 vs 0x30 (pos sits at 0x28, ours 0x10; unused locals/arrays do not grow it)
// and the else-branch matrix copy loads matrix[0] before the three translation floats
void tWorldObject::SetTransform(const rmt::Matrix* matrix) {
    const float* row = matrix->m[1];
    fn_801224B4(row[0]);
    fn_801224B4(row[1]);
    fn_801224B4(row[2]);
    if (m_physics && !(m_physics->GetType() & 2)) {
        return;
    }
    if (m_physics) {
        m_physics->GetTransform(&m_transform);
        rmt::Vector pos;
        pos.x = m_transform.m[3][0];
        pos.y = m_transform.m[3][1];
        pos.z = m_transform.m[3][2];
        m_physics->SetTransform(&pos, matrix);
        m_physics->GetTransform(&m_transform);
    } else {
        float x = m_transform.m[3][0];
        float y = m_transform.m[3][1];
        float z = m_transform.m[3][2];
        m_transform = *matrix;
        m_transform.m[3][0] = x;
        m_transform.m[3][1] = y;
        m_transform.m[3][2] = z;
    }
}

// 0x8008B8B0
void tWorldObject::PlaySound(const rmt::Vector* pos, float impulse) {
    if (lbl_80269DA4.m_unk4 != 4) {
        if (AbsImpulse(impulse) > lbl_802A9064) {
            m_collisionSound->Play(0, pos, impulse);
        } else {
            lbl_8026A0A0.m_collisionSounds->PlaySecondary(pos, impulse);
        }
    }
}

// 0x8008B924
void tWorldObject::PlayCollisionSound(tCollision* collision, const rmt::Vector* pos, float impulse) {
    if (m_collisionSound) {
        if (impulse > 0.0f) {
            lbl_8026A0A0.m_collisionSounds->PlaySecondary(pos, impulse);
        } else {
            m_collisionSound->Play(collision->m_owner->m_unk114, pos, impulse);
        }
    }
}

// 0x8008B97C
void tWorldObject::TriggerHitEvent(int id, void* data) {
    if (vf3C() && !vf4C()) {
        bool hit = false;
        for (int i = 0; i < 2; i++) {
            if (TestPlayerHit(i)) {
                hit = true;
                break;
            }
        }
        if (hit) {
            lbl_80269D84.TriggerEvent(id, data);
        }
    }
    vf50();
}

// 0x8008BA40
void tWorldObject::OnHit(void* unused, const rmt::Vector* pos, float impulse) {
    PlaySound(pos, impulse);
    tWorldObjectEvent event;
    FillEvent(&event, 0, pos, impulse);
    TriggerHitEvent(11, &event);
}

// 0x8008BBAC
void tWorldObject::PlayHitEffect(const rmt::Vector* pos) {
    lbl_8026AD44.OnHit(this, *pos);
}

// 0x8008BBDC
void tWorldObject::FillEvent(tWorldObjectEvent* event, void* unk, const rmt::Vector* pos,
                             float impulse) {
    event->m_unk0 = unk;
    event->m_object = this;
    event->m_impulse = impulse;
    event->m_position.x = pos->x;
    event->m_position.y = pos->y;
    event->m_position.z = pos->z;
}

// 0x8008BC04
// NONMATCHING: a dead fmr f1,f31 before SFXManager::OnHit (wrappers passing impulse do not reproduce it)
// and the Abs/event slots sit 0xC higher in the target; frame size now matches
void tWorldObject::OnCollision(tCollision* collision, const rmt::Vector* pos, float impulse) {
    float a = AbsImpulse(impulse); if (a < 0.00001f) {
        return;
    }
    lbl_8026AD44.OnHit(this, *pos);
    PlayCollisionSound(collision, pos, impulse);
    tWorldObjectEvent event;
    FillEvent(&event, collision->m_owner, pos, impulse);
    lbl_80269D84.TriggerEvent(10, &event);
    TriggerHitEvent(11, &event);
}

// 0x8008BDBC
void tWorldObject::OnScrape(void* unused, const rmt::Vector* pos, float impulse) {
    if (lbl_80269DA4.m_unk4 != 4) {
        if (AbsImpulse(impulse) > lbl_802A9064) {
            m_collisionSound->Play(0, pos, impulse);
        } else {
            lbl_8026A0A0.m_collisionSounds->PlaySecondary(pos, impulse);
        }
    }
}

// 0x8008BE30
unsigned int tWorldObject::SetFlag(unsigned int flag, bool set) {
    unsigned int flags;
    if (set) {
        flags = flag | m_flags;
    } else {
        flag = ~flag;
        flags = flag & m_flags;
    }
    m_flags = flags;
    return m_flags;
}

// 0x8008BE5C
bool tWorldObject::TestFlag(unsigned int flag) {
    return (flag & m_flags) != 0;
}

// 0x8008BE74
void tWorldObject::SetActive(bool set) {
    m_flags = set ? (m_flags | 0x80000000) : (m_flags & ~0x80000000);
}

// 0x8008BE98
bool tWorldObject::IsActive() {
    return (m_flags & 0x80000000) != 0;
}

// 0x8008BEB0
void tWorldObject::SetFlag28(bool set) {
    m_flags = set ? (m_flags | 0x10000000) : (m_flags & ~0x10000000);
}

// 0x8008BED4
void tWorldObject::SetPlayerFlag(int player, bool set) {
    unsigned int flag = 1 << player;
    unsigned int flags;
    if (set) {
        flags = flag | m_flags;
    } else {
        flag = ~flag;
        flags = flag & m_flags;
    }
    m_flags = flags;
}

// 0x8008BF04
bool tWorldObject::TestPlayerFlag(int player) {
    return ((1 << player) & m_flags) != 0;
}

// 0x8008BF24
void tWorldObject::SetPlayerHit(int player, bool set) {
    unsigned int flag = 1 << (player + 4);
    unsigned int flags;
    if (set) {
        flags = flag | m_flags;
    } else {
        flag = ~flag;
        flags = flag & m_flags;
    }
    m_flags = flags;
}

// 0x8008BF58
bool tWorldObject::TestPlayerHit(int player) {
    return ((1 << (player + 4)) & m_flags) != 0;
}

static unsigned long long s_transitUIDs[4] = {
    fn_80146F38("trans"),
    fn_80146F38("transi"),
    fn_80146F38("transit"),
    fn_80146F38("tran"),
};

// 0x8008BF7C
bool tWorldObject::IsTransit() {
    unsigned long long uid = GetTypeUID();
    for (int i = 0; i < 4; i++) {
        if (uid == s_transitUIDs[i]) {
            return true;
        }
    }
    return false;
}

// @rename 0x8008C038 __sinit_tWorldObject_cpp

// @rename 0x8008AFB0 __ct__54tSafeEntityCaster<33tWorldObjectPrimaryCollisionSound>Fv
// @rename 0x8008C0E0 SetTypeUID__12tWorldObjectFUx
// @rename 0x8008C0E4 vf50__12tWorldObjectFv
// @rename 0x8008C0E8 vf4C__12tWorldObjectFv
// @rename 0x8008C0F0 vf3C__12tWorldObjectFv
// @rename 0x8008C0F8 GetTypeUID__12tWorldObjectFv
// @rename 0x8008C104 HashString__FPCc
// @rename 0x8008C144 Cast__55tSafeEntityCaster<34tWorldObjectParticleSystemInstance>FP7tEntity
// @rename 0x8008C178 Cast__54tSafeEntityCaster<33tWorldObjectPrimaryCollisionSound>FP7tEntity

// (merged from pure3d/tWorldObject_2.cpp)
// @rename 0x8008C0E0 SetTypeUID__12tWorldObjectFUx
// @rename 0x8008C0E4 vf50__12tWorldObjectFv
// @rename 0x8008C0E8 vf4C__12tWorldObjectFv
// @rename 0x8008C0F0 vf3C__12tWorldObjectFv
// @rename 0x8008C0F8 GetTypeUID__12tWorldObjectFv
// @rename 0x8008C104 HashString__FPCc
// @rename 0x8008C144 Cast__55tSafeEntityCaster<34tWorldObjectParticleSystemInstance>FP7tEntity
// @rename 0x8008C178 Cast__54tSafeEntityCaster<33tWorldObjectPrimaryCollisionSound>FP7tEntity
// @rename 0x801A1F58 Identity__Q23rmt6MatrixFv
