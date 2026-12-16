// The ParticleEffects TU: .text 0x80062244-0x80062D34, .data 0x8020DCE0-0x8020DD98,
// sdata2 0x802AA2A0-0x802AA2B8. Its __sinit (0x80062CF8) is in this unit.
#include "game/ParticleEffects.h"
#include "game/GameLoopInfo.h"

#include "pure3d/tParticleSystem.h"

// TODO(header): Pure3D stand-ins (context, matrix stack, pddi render context)
extern "C" unsigned long long fn_80146F38(const char* name); // tName::MakeUID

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
    virtual void SetZWrite(bool enable); // 0x148
    virtual bool GetZWrite();            // 0x14C
};

class tMatrixStack {
public:
    virtual void vf08();
#ifdef PORT
    virtual void port_dtor_slot_vf08(); // GCC's second destructor slot
#endif
    virtual void vf0C();
    virtual void LoadIdentity();                       // 0x10
    virtual void Push();                               // 0x14
    virtual void Pop();                                // 0x18
    virtual void vf1C();
    virtual void vf20();
    virtual void vf24();
    virtual void vf28();
    virtual void vf2C();
    virtual void vf30();
    virtual void vf34();
    virtual void Translate(float x, float y, float z); // 0x38
};

struct tContextData {
    void* m_inventory;                  // 0x0
    unsigned char m_pad4[0xE8];
    pddiRenderContext* m_renderContext; // 0xEC
};

struct tContext {
    tContextData* m_data; // 0x0
};

extern "C" tContext* fn_801402F0();                             // p3d context accessor
extern "C" tMatrixStack* fn_80143198(tContextData* ctx, int i); // matrix stack accessor

inline tContextData* p3dData() {
    tContextData* data = fn_801402F0()->m_data;
    return data;
}
inline pddiRenderContext* p3dPddi() {
    pddiRenderContext* pddi = p3dData()->m_renderContext;
    return pddi;
}
inline tMatrixStack* p3dStack() {
    tMatrixStack* stack = fn_80143198(p3dData(), 0);
    return stack;
}
// end TODO(header)

// TODO(header): world grid (lbl_8026A92C), dynamic event trigger maker (lbl_80276FD8), game loop
struct cGridManager;
extern "C" cGridManager lbl_8026A92C;
extern "C" void fn_8005D308(cGridManager* grid, CellObject* object); // remove from the grid
struct DynamicEventTriggerMaker;
extern "C" DynamicEventTriggerMaker lbl_80276FD8;
#ifdef PORT
// DynamicEventTriggerMaker::fn_800C4AF8(unsigned int soundHash, Vector* position, float* radius).
// PowerPC passes a struct "by value" as a pointer to a copy, so the GameCube call hands it &pos
// and &scale (read as the radius: scale.x); x86 needs the pointers. The callee only reads them.
extern "C" void fn_800C4AF8(DynamicEventTriggerMaker* maker, void* trigger, const rmt::Vector* pos,
                            float* radius);
#else
extern "C" void fn_800C4AF8(DynamicEventTriggerMaker* maker, void* trigger, rmt::Vector pos,
                            rmt::Vector scale);
#endif
extern "C" GameLoop lbl_80269D14;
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

// 0x80062244
ParticleEffects::ParticleEffects() {
    m_unk2C0 = 0;
    m_sprayUID = fn_80146F38("spray");
    for (int i = 0; i < 15; i++) {
        m_splashes[i].m_active = false;
        m_splashes[i].m_time = 0;
        m_splashes[i].m_system = 0;
        m_splashes[i].m_pos.x = 0.0f;
        m_splashes[i].m_pos.y = 0.0f;
        m_splashes[i].m_pos.z = 0.0f;
        m_splashes[i].m_emission = 0.0f;
    }
}

// 0x80062434
ParticleEffects::Splash::Splash() {}

// 0x80062438
ParticleEffects::~ParticleEffects() {
    Unload();
}

// 0x800624C4
void ParticleEffects::Update(unsigned int elapsed) {
    for (int i = 0; i < 15; i++) {
        if (m_splashes[i].m_active) {
            if (m_splashes[i].m_system->GetNumParticles() == 0 && m_splashes[i].m_emission == 0.0f) {
                m_splashes[i].m_active = false;
            }
            m_splashes[i].m_system->Advance((float)elapsed);
            if (m_splashes[i].m_time > 200) {
                m_splashes[i].m_system->SetParameter(5, 0.0f);
                m_splashes[i].m_emission = 0.0f;
            } else {
                m_splashes[i].m_time += elapsed;
            }
        }
    }
}

// 0x800625B8
void ParticleEffects::Display() {
    bool zwrite = p3dPddi()->GetZWrite();
    p3dPddi()->SetZWrite(false);
    for (int i = 0; i < 15; i++) {
        if (m_splashes[i].m_active) {
            p3dStack()->Push();
            p3dStack()->Translate(m_splashes[i].m_pos.x, m_splashes[i].m_pos.y, m_splashes[i].m_pos.z);
            m_splashes[i].m_system->Display();
            p3dStack()->Pop();
        }
    }
    p3dPddi()->SetZWrite(zwrite);
}

// 0x800626F0
// NONMATCHING: regalloc only; the second loop keeps the splash offset in r28 instead of r0
void ParticleEffects::Spawn(tWorldObject* object, const rmt::Vector& pos) {
    bool found = false;
    int i;
    for (i = 0; i < 15; i++) {
        if (m_splashes[i].m_active && m_splashes[i].m_system == object->m_info->m_system) {
            found = true;
            if (m_splashes[i].m_pos.x - 1.0f < pos.x && pos.x < m_splashes[i].m_pos.x + 1.0f &&
                m_splashes[i].m_pos.z - 1.0f < pos.z && pos.z < m_splashes[i].m_pos.z + 1.0f) {
                m_splashes[i].m_system->SetParameter(5, 0.0f);
                m_splashes[i].m_emission = 0.0f;
            } else {
                m_splashes[i].m_pos.x = pos.x;
                m_splashes[i].m_pos.y = pos.y;
                m_splashes[i].m_pos.z = pos.z;
                m_splashes[i].m_time = 0;
                m_splashes[i].m_system->SetParameter(5, 1.0f);
                m_splashes[i].m_emission = 1.0f;
            }
            break;
        }
    }
    if (!found) {
        for (i = 0; i < 15; i++) {
            if (!m_splashes[i].m_active) {
                m_splashes[i].m_active = true;
                m_splashes[i].m_time = 0;
                m_splashes[i].m_system = object->m_info->m_system;
                m_splashes[i].m_system->SetParameter(5, 1.0f);
                m_splashes[i].m_emission = 1.0f;
                m_splashes[i].m_pos.x = pos.x;
                m_splashes[i].m_pos.y = pos.y;
                m_splashes[i].m_pos.z = pos.z;
                break;
            }
        }
    }
}

// 0x80062894
void ParticleEffects::OnHit(tWorldObject* object, const rmt::Vector& pos) {
    if (object->m_info == 0 || !object->m_info->HasSystem()) {
        return;
    }
    if (object->m_info->m_uid != m_sprayUID) {
        Spawn(object, pos);
#ifdef PORT
        float radius = 20.0f;
        fn_800C4AF8(&lbl_80276FD8, object->m_info->m_trigger, &pos, &radius);
#else
        fn_800C4AF8(&lbl_80276FD8, object->m_info->m_trigger, pos, rmt::Vector(20.0f, 20.0f, 20.0f));
#endif
    }
}

// 0x8006296C
void ParticleEffects::Load() {}

// 0x80062970
void ParticleEffects::Unload() {
    for (int i = 0; i < 5; i++) {
        if (m_gridParticles[i].m_inGrid) {
            CellObject* object = m_gridParticles[i].m_cellObject;
            fn_8005D308(&lbl_8026A92C, object);
        }
    }
}

// 0x800629DC
GridParticle::GridParticle() {
    m_system = 0;
    m_unk24 = 0;
    m_inGrid = false;
    m_pos.x = 0.0f;
    m_pos.y = 0.0f;
    m_pos.z = 0.0f;
    m_cellObject = new CellObject(this, 0x1000000);
    m_cellObject->AddRef();
}

// 0x80062AA0
GridParticle::~GridParticle() {
    if (m_system) {
        fn_8015A4C0(m_system);
    }
    if (m_unk24) {
        fn_8015A4C0(m_unk24);
    }
    fn_8015A4C0(m_cellObject);
}

// 0x80062B2C
void GridParticle::SetSystem(tParticleSystemInstance* system) {
    if (m_system) {
        fn_8015A4C0(m_system);
    }
    if (m_unk24) {
        fn_8015A4C0(m_unk24);
    }
    m_system = system;
    m_system->AddRef();
}

// 0x80062B94
void GridParticle::Display() {
    bool zwrite = p3dPddi()->GetZWrite();
    p3dPddi()->SetZWrite(false);
    if (lbl_80269D14.GetState() & 0x3B0) {
        m_system->Advance((float)lbl_80269D14.GetDelta());
    }
    p3dStack()->Push();
    p3dStack()->Translate(m_pos.x, m_pos.y, m_pos.z);
    m_system->Display();
    p3dStack()->Pop();
    p3dPddi()->SetZWrite(zwrite);
}

// @rename 0x80062CF8 __sinit_ParticleEffects_cpp
