// UNIT-NOTE: the tParticleSystem TU (tParticleSystem + tParticleSystemInstance): .text
// 0x80184EF0-0x801861A0 (__sinit 0x80186164, .ctors 0x801FC56C), .data ~0x80256FF0-0x80257118
// (RTTI records, vtables tParticleSystemInstance 0x80257068, tParticleSystem 0x80257104),
// .sdata2 0x802ABB48-0x802ABB58, .bss 0x8029BAB0 (0x24), .sbss 0x802A9978.
#pragma fp_contract off
#include "pure3d/tParticleSystem.h"
#include "pure3d/tEmitterInstance.h"
#include "pure3d/tEntityStore.h"
#include "pure3d/tContext.h"
#include "pure3d/tMatrixStack.h"
#include "pure3d/tView.h"
#include "pure3d/tCamera.h"

// TODO(header): tEmitter. This TU calls slot 0x0C with no argument (the emitter TU's
// CreateInstance takes one): the particle system was built against a different emitter header.
#ifndef PURE3D_TEMITTER_H
#define PURE3D_TEMITTER_H
class tEmitter : public tRefCounted {
public:
    virtual ~tEmitter();
    virtual tEmitterInstance* CreateInstance() = 0;                          // 0x0C
    virtual tEmitter* Clone(tParticleSystem* system, const char* name) = 0;  // 0x10
};
#endif
// end TODO(header)

// TODO(header): pddiRenderContext (render state slots used here; full stand-in in tOpticEffect.cpp)
#ifndef PURE3D_PDDI_OPTIC_TODO
#define PURE3D_PDDI_OPTIC_TODO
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
    virtual void SetUnkE0(bool value); // 0xE0
    virtual bool GetUnkE4();           // 0xE4
    virtual void vfE8();
    virtual void vfEC();
    virtual void SetUnkF0(bool value); // 0xF0
    virtual bool GetUnkF4();           // 0xF4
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
inline tContext* p3dCtx() {
    tContext* context = p3dContext();
    return context;
}
inline pddiRenderContext* p3dPddi() {
    tContext* context = p3dContext();
    return context->GetRenderContext();
}
#endif
// end TODO(header)

// Header statics every pure3d/game TU constructs (see game/VehicleDB.cpp).
struct UnkHandle {
    UnkHandle() : m_id(-1) {}
    int m_id;
};
static rmt::Vector s_unkVector0(0.0f, 1.0f, 0.0f);
static UnkHandle s_unkHandle;
static rmt::Vector s_unkVector1(0.0f, 0.0f, 0.0f), s_unkVector2(0.0f, 0.0f, 0.0f);

// 0x80184EF0
tParticleSystem::tParticleSystem()
    : m_numEmitters(0), m_emitters(0), m_frameTime(33.3f), m_numFrames(0.0f), m_unk20(0.0f),
      m_startFrame(0.0f), m_cycle(false), m_sortEmitters(false), m_displayHook(0), m_unk70(true),
      m_unk71(false), m_zWrite(true) {
    m_transform.Identity();
}

// 0x80184F7C
tParticleSystem::~tParticleSystem() {
    for (int i = 0; i < m_numEmitters; i++) {
        tRefCounted::Release(m_emitters[i]);
    }
    delete[] m_emitters;
    tRefCounted::Release(m_displayHook);
}

// 0x80185038
tEffectController* tParticleSystem::CreateController(const char* name) {
    tEffectController* controller = new tEffectController;
    tParticleSystemInstance* instance = new tParticleSystemInstance(this, name);
    if (name) {
        controller->SetName(name);
    } else {
        controller->SetNameObject(*(const tName*)instance);
    }
    controller->SetEffect(instance);
    return controller;
}

// 0x801850EC
tParticleSystem* tParticleSystem::Clone(const char* name) {
    tParticleSystem* system = new tParticleSystem;
    if (name) {
        system->SetName(name);
    } else {
        system->SetNameObject(*(const tName*)this);
    }
    system->m_numEmitters = m_numEmitters;
    system->m_frameTime = m_frameTime;
    system->m_numFrames = m_numFrames;
    system->m_unk20 = m_unk20;
    system->m_startFrame = m_startFrame;
    system->m_cycle = m_cycle;
    system->m_sortEmitters = m_sortEmitters;
    // The original tests the old hook, then reloads it for the out-of-line Release call; the
    // inline tRefCounted::Release() wrapper (tRefCounted.h) reuses the tested value instead.
    if (m_displayHook) {
        m_displayHook->AddRef();
    }
    if (system->m_displayHook != 0) {
        fn_8015A4C0((tRefCounted*)system->m_displayHook);
    }
    system->m_displayHook = m_displayHook;
    if (m_numEmitters > 0) {
        system->m_emitters = new tEmitter*[m_numEmitters];
        for (int i = 0; i < m_numEmitters; i++) {
            system->m_emitters[i] = m_emitters[i]->Clone(system, 0);
            system->m_emitters[i]->AddRef();
        }
    }
    return system;
}

// 0x80185250
// NONMATCHING: one register (r4 vs r3) reloading the name at the end of the emitter loop
tParticleSystemInstance::tParticleSystemInstance(tParticleSystem* system, const char* name)
    : m_dirty(true), m_visible(true), m_system(system), m_numEmitters(system->m_numEmitters),
      m_emitters(0), m_order(0), m_frameTime(system->m_frameTime), m_numFrames(system->m_numFrames),
      m_unk6C(system->m_unk20), m_startFrame(system->m_startFrame), m_cycle(system->m_cycle),
      m_sortEmitters(system->m_sortEmitters), m_deltaFrames(0.0f), m_frame(0.0f) {
    m_system->AddRef();
    if (name) {
        SetName(name);
    } else {
        SetNameObject(*(const tName*)system);
    }
    m_transform = system->m_transform;
    if (m_numEmitters > 0) {
        m_emitters = new tEmitterInstance*[m_numEmitters];
        m_order = new int[m_numEmitters];
        for (int i = 0; i < m_numEmitters; i++) {
            m_emitters[i] = system->m_emitters[i]->CreateInstance();
            m_order[i] = i;
        }
    }
}

// 0x80185454
tParticleSystemInstance::~tParticleSystemInstance() {
    tRefCounted::Release(m_system);
    for (int i = 0; i < m_numEmitters; i++) {
        delete m_emitters[i];
    }
    delete[] m_emitters;
    delete[] m_order;
}

// 0x80185558
void tParticleSystemInstance::SetParameter(int index, float value) {
    for (int i = 0; i < m_numEmitters; i++) {
        m_emitters[i]->SetParameter(index, value);
    }
}

// 0x801855E8
// NONMATCHING: register allocation in the compiler-unrolled (8x) count loop
#pragma auto_inline off
int tParticleSystemInstance::GetNumParticles() {
    int i;
    int count = 0;
    for (i = 0; i < m_numEmitters; i++) {
        count += m_emitters[i]->m_particles->m_numAlive;
    }
    return count;
}
#pragma auto_inline reset

// 0x801856F4
void tParticleSystemInstance::fn_801856F4() {}

// 0x801856F8
void tParticleSystemInstance::ResetParticles() {
    for (int i = 0; i < m_numEmitters; i++) {
        m_emitters[i]->ResetParticles();
    }
}

// 0x8018575C
void tParticleSystemInstance::SetFrame(float frame) {
    m_frame = frame;
    for (int i = 0; i < m_numEmitters; i++) {
        m_emitters[i]->SetAge(frame);
    }
}

// 0x801857E0
float tParticleSystemInstance::GetFrame() {
    return m_frame;
}

// 0x801857E8
void tParticleSystemInstance::Advance(float deltaTime) {
    if (m_visible) {
        float frames = deltaTime / m_frameTime;
        m_deltaFrames += frames;
        m_frame += frames;
    }
}

// 0x80185818
void tParticleSystemInstance::Update(rmt::Matrix* parent) {
    if (!m_visible) {
        return;
    }
    if (m_cycle && m_frame >= m_numFrames) {
        while (m_frame >= m_numFrames) {
            m_frame -= m_numFrames;
        }
        for (int i = 0; i < m_numEmitters; i++) {
            m_emitters[i]->SetAge(m_frame);
        }
    }
    if (m_sortEmitters) {
        SortEmitters();
    }
    p3dContext()->GetMatrixStack(0)->Push();
    if (parent) {
        p3dContext()->GetMatrixStack(0)->LoadIdentity();
        rmt::Matrix local = *parent;
        local.Mult(m_transform);
        for (int i = 0; i < m_numEmitters; i++) {
            m_emitters[m_order[i]]->Update(&local, m_deltaFrames);
        }
    } else {
        p3dCtx()->GetMatrixStack(0)->Multiply(m_transform);
        for (int i = 0; i < m_numEmitters; i++) {
            m_emitters[m_order[i]]->Update(0, m_deltaFrames);
        }
    }
    if (m_startFrame > 0.0f) {
        for (int i = 0; i < m_numEmitters; i++) {
            m_emitters[i]->Advance(m_startFrame);
        }
        m_frame = m_startFrame;
        m_startFrame = 0.0f;
    }
    p3dCtx()->GetMatrixStack(0)->Pop();
    m_deltaFrames = 0.0f;
    m_dirty = false;
}

// 0x80185B88
void tParticleSystemInstance::Display() {
    if (!m_visible) {
        return;
    }
    bool zWrite = p3dPddi()->GetZWrite();
    p3dPddi()->SetZWrite(zWrite & m_system->GetZWrite());
    bool unkF4 = p3dPddi()->GetUnkF4();
    p3dPddi()->SetUnkF0(m_system->GetUnk71());
    bool unkE4 = p3dPddi()->GetUnkE4();
    p3dPddi()->SetUnkE0(m_system->GetUnk70());
    tParticleSystemDisplayHook* hook = m_system->m_displayHook;
    if (hook) {
        hook->BeginDisplay();
    }
    if (m_dirty) {
        Update(0);
    }
    m_dirty = true;
    for (int i = 0; i < m_numEmitters; i++) {
        m_emitters[m_order[i]]->Display();
    }
    if (hook) {
        hook->EndDisplay();
    }
    p3dPddi()->SetUnkE0(unkE4);
    p3dPddi()->SetUnkF0(unkF4);
    p3dPddi()->SetZWrite(zWrite);
}

// 0x80185DB0
void tParticleSystemInstance::SortEmitters() {
    if (m_numEmitters <= 1) {
        return;
    }
    rmt::Matrix view = *p3dContext()->GetView()->m_camera->GetWorldToCameraMatrix();
    rmt::Vector* depth = new rmt::Vector[m_numEmitters];
    rmt::Vector* p = depth;
    int i;
    for (i = 0; i < m_numEmitters; i++) {
        rmt::Vector pos = m_emitters[m_order[i]]->m_position;
        float x = view.m[0][0] * pos.x + view.m[1][0] * pos.y + view.m[2][0] * pos.z + view.m[3][0];
        float y = view.m[0][1] * pos.x + view.m[1][1] * pos.y + view.m[2][1] * pos.z + view.m[3][1];
        float z = view.m[0][2] * pos.x + view.m[1][2] * pos.y + view.m[2][2] * pos.z + view.m[3][2];
        p->x = x;
        p->y = y;
        p->z = z;
        p++;
    }
    bool sorted = false;
    while (!sorted) {
        sorted = true;
        for (i = 0; i < m_numEmitters - 1; i++) {
            if (depth[i].z < depth[i + 1].z) {
                sorted = false;
                rmt::Vector t(depth[i]);
                depth[i].x = depth[i + 1].x;
                depth[i].y = depth[i + 1].y;
                depth[i].z = depth[i + 1].z;
                depth[i + 1].x = t.x;
                depth[i + 1].y = t.y;
                depth[i + 1].z = t.z;
                int o = m_order[i];
                m_order[i] = m_order[i + 1];
                m_order[i + 1] = o;
            }
        }
    }
    delete[] depth;
}

// 0x80186060
// NONMATCHING: target zeroes r31 then copies it (li r31,0; mr r30,r31); ours li r30,0
bool tParticleSystemInstance::LastFrameReached() {
    bool result = false;
    bool done = false;
    if (m_frame > m_numFrames && GetNumParticles() == 0) {
        done = true;
    }
    if (done && !m_cycle) {
        result = true;
    }
    return result;
}

// 0x801860E0
void tParticleSystemInstance::SetVisible(bool visible) {
    m_visible = visible;
}

// 0x801860E8
// NONMATCHING: loop counter / offset registers swapped (target i=r31, offset=r30)
void tParticleSystemInstance::Reset() {
    int i;
    for (i = 0; i < m_numEmitters; i++) {
        tEmitterInstance* emitter = m_emitters[i];
        emitter->Reset();
    }
    m_deltaFrames = 0.0f;
    m_frame = 0.0f;
    m_startFrame = m_system->m_startFrame;
}

// 0x80186164
// @rename 0x80186164 __sinit_tParticleSystem_cpp
