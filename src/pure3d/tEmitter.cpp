// UNIT-NOTE: the emitter TU (real file: emitter.cpp / tEmitter.cpp): .text 0x80188A28-0x8018E1B0
// (blend data, tEmitter, tPointEmitter, tSpriteEmitter, then the emitter instances from
// 0x8018A5EC; __sinit 0x8018E174, .ctors 0x801FC57C), .data 0x80257478-0x80257780 (the colour
// clamp table, then the vtables; C put the start at 0x80257498), .bss 0x8029BB68 (0x28),
// .sbss 0x802A99B0.
#include "pure3d/tChannel.h"
#include "pure3d/tEmitter.h"
#include "pure3d/tEmitterInstance.h"
#include "pure3d/tParticleForce.h"
#include "pure3d/tParticlePlaneCollision.h"
#include "pure3d/tShader.h"
#include "pure3d/tContext.h"
#include "pure3d/tPlatform.h"
#include "pure3d/tView.h"
#include "pure3d/tCamera.h"
#include "pure3d/tMatrixStack.h"
#include "radmath/matrix.hpp"

#pragma fp_contract off

extern "C" void* memcpy(void* dst, const void* src, unsigned long n);

#include "msl/math.h"

// TODO(header): radmath atan2-like angle of (x, y) (used by rmt::CartesianToPolar)
extern "C" float fn_801A3770(float x, float y);
// end TODO(header)

// TODO(header): particle system global (pools are allocated on demand when set)
extern "C" bool lbl_802A997C;
// end TODO(header)

// TODO(header): pddi render context / GameCube prim stream (only what is used here)
class gcPrimStream {
public:
    struct Position {
        float x, y, z;
    };
    struct TexUV {
        float u, v;
    };
    struct Vert {
        Position position; // 0x0
        float normal[3];   // 0xC
        TexUV uv[4];         // 0x18
        unsigned int colour; // 0x38, stored RGBA
    };

    void Next();
    void Vertex(const rmt::Vector& p, tColour c) {
        m_verts[m_current].position = *(const Position*)&p;
        unsigned int v = c.c;
        m_verts[m_current].colour = (((v >> 16) & 0xFF) << 24) | (((v >> 8) & 0xFF) << 16) |
                                    ((v & 0xFF) << 8) | (v >> 24);
        Next();
    }
    void Vertex(const rmt::Vector& p, tColour c, const TexUV& uv) {
        m_verts[m_current].position = *(const Position*)&p;
        unsigned int v = c.c;
        m_verts[m_current].colour = (((v >> 16) & 0xFF) << 24) | (((v >> 8) & 0xFF) << 16) |
                                    ((v & 0xFF) << 8) | (v >> 24);
        m_verts[m_current].uv[0] = uv;
        Next();
    }

    unsigned char m_pad0[0x14];
    int m_current;   // 0x14
    Vert m_verts[4]; // 0x18
};
class pddiRenderContextP {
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
    virtual gcPrimStream* BeginPrims(pddiShader* shader, int type, int vertexType, int count); // 0x74
    virtual void EndPrims(gcPrimStream* stream);                                             // 0x78
};
inline tContext* p3dCtx() {
    return tPlatform::Get()->GetContext();
}
inline pddiRenderContextP* p3dPddi() {
    return (pddiRenderContextP*)tPlatform::Get()->GetContext()->GetRenderContext();
}
// end TODO(header)

// Header statics every pure3d/game TU constructs (see game/VehicleDB.cpp). The handle word
// doubles as the default (white) particle colour.
struct UnkHandle {
    UnkHandle() : m_id(-1) {}
    int m_id;
    int m_unk4;
};
static rmt::Vector s_unkVector0(0.0f, 1.0f, 0.0f);
static UnkHandle s_unkHandle;
static rmt::Vector s_unkVector1(0.0f, 0.0f, 0.0f), s_unkVector2(0.0f, 0.0f, 0.0f);

// colour channel clamp to 0..255, indexed by (overflow bit 8) << 1 | sign
static unsigned int s_clampMask[4] = {0xFF, 0, 0xFF, 0};
static unsigned int s_clampOr[4] = {0, 0, 0xFF, 0};

// tPointParticle::m_colour is a tColour in the original (see the header request)
inline tColour& ParticleColour(tParticle* p) {
    return *(tColour*)&((tPointParticle*)p)->m_colour;
}

inline float Max(float a, float b) {
    return a >= b ? a : b;
}
inline bool InRange(float x, float lo, float hi) {
    bool inside = false;
    if (x >= lo && x <= hi) {
        inside = true;
    }
    return inside;
}
inline float Clamp(float x, float lo, float hi) {
    if (InRange(x, lo, hi)) {
        return x;
    }
    return (x > hi) ? hi : lo;
}
inline int ClampByte(int x) {
    int i = ((unsigned int)x >> 31) | ((x >> 7) & 2);
    return (x & s_clampMask[i]) | s_clampOr[i];
}
inline float Lerp(float a, float b, float t) {
    return a + t * (b - a);
}

inline int NumAlive(tParticleArray* particles) {
    int n = particles->m_numAlive;
    return n;
}

template <class T>
inline void tRefAssign(T*& dst, T* const& src) {
    if (src) {
        src->AddRef();
    }
    if (dst) {
        dst->Release();
    }
    dst = src;
}
// 0x80188A28
tPointEmitterBlendData::tPointEmitterBlendData()
    : m_unk4(0), m_unk8(0), m_unkC(0), m_unk10(0), m_unk14(0), m_unk18(0), m_unk1C(0), m_unk20(0),
      m_unk24(0), m_unk28(0) {}

// 0x80188A70
tEmitterBlendData::~tEmitterBlendData() {}

// 0x80188ABC
tPointEmitterBlendData::tPointEmitterBlendData(const tPointEmitterBlendData* src) {
    m_unk4 = new tGeneratorCurve(src->m_unk4, false);
    m_unk8 = new tGeneratorCurve(src->m_unk8, false);
    m_unkC = new tGeneratorCurve(src->m_unkC, false);
    m_unk10 = new tGeneratorCurve(src->m_unk10, false);
    m_unk14 = new tGeneratorCurve(src->m_unk14, false);
    m_unk18 = new tGeneratorCurve(src->m_unk18, false);
    m_unk1C = new tGeneratorCurve(src->m_unk1C, false);
    m_unk20 = new tGeneratorCurve(src->m_unk20, false);
    m_unk24 = new tGeneratorCurve(src->m_unk24, false);
    m_unk28 = new tGeneratorCurve(src->m_unk28, false);
}

// 0x80188C9C
tPointEmitterBlendData::~tPointEmitterBlendData() {
    delete m_unk4;
    delete m_unk8;
    delete m_unkC;
    delete m_unk10;
    delete m_unk14;
    delete m_unk18;
    delete m_unk1C;
    delete m_unk20;
    delete m_unk24;
    delete m_unk28;
}

// 0x80188D80
tSpriteEmitterBlendData::tSpriteEmitterBlendData() : m_unk2C(0), m_unk30(0), m_unk34(0), m_unk38(0) {}

// 0x80188DE4
tSpriteEmitterBlendData::~tSpriteEmitterBlendData() {
    delete m_unk2C;
    delete m_unk34;
    delete m_unk30;
    delete m_unk38;
}

// 0x80188E78
tEmitter::tEmitter(tParticleSystem* system, const char* name)
    : m_blendData(0), m_numBlendData(0), m_mode(0), m_particleType(4), m_maxParticles(0), m_forces(0),
      m_numForces(0), m_collisions(0), m_numCollisions(0), m_unk2C(0), m_unk30(0), m_system(system),
      m_uid(tName::MakeUID(name)) {}

// 0x80188F1C
tEmitter::tEmitter(tParticleSystem* system, const char* name, tEmitter* src)
    : m_blendData(0), m_numBlendData(0), m_mode(src->m_mode), m_particleType(src->m_particleType),
      m_maxParticles(src->m_maxParticles), m_forces(0), m_numForces(src->m_numForces), m_collisions(0),
      m_numCollisions(src->m_numCollisions), m_unk2C(0), m_unk30(src->m_unk30), m_system(system),
      m_uid(tName::MakeUID(name)) {
    int i;
    if (src->m_unk2C) {
        src->m_unk2C->AddRef();
    }
    if (m_unk2C) {
        m_unk2C->Release();
    }
    m_unk2C = src->m_unk2C;
    if (m_uid == 0) {
        m_uid = src->m_uid;
    }
    m_forces = new tParticleForce*[m_numForces];
    for (i = 0; i < m_numForces; i++) {
        m_forces[i] = src->m_forces[i];
        if (m_forces[i]) {
            m_forces[i]->AddRef();
        }
    }
    m_collisions = new tParticleCollision*[m_numCollisions];
    for (i = 0; i < m_numCollisions; i++) {
        m_collisions[i] = src->m_collisions[i];
        if (m_collisions[i]) {
            m_collisions[i]->AddRef();
        }
    }
    src->fn_80189258(this);
}

// 0x80189120
tEmitter::~tEmitter() {
    int i;
    for (i = 0; i < m_numForces; i++) {
        tRefCounted::Release(m_forces[i]);
    }
    for (i = 0; i < m_numCollisions; i++) {
        tRefCounted::Release(m_collisions[i]);
    }
    for (i = 0; i < m_numBlendData; i++) {
        delete m_blendData[i];
    }
    delete[] m_blendData;
    delete[] m_forces;
    delete[] m_collisions;
}

// ---- tEmitter (continued) -------------------------------------------------------------------

// 0x80189258
void tEmitter::fn_80189258(tEmitter* dest) {
    if (m_numBlendData > 0) {
        int i;
        for (i = 0; i < dest->m_numBlendData; i++) {
            delete dest->m_blendData[i];
        }
        delete[] dest->m_blendData;
        dest->m_numBlendData = m_numBlendData;
        dest->m_blendData = new tEmitterBlendData*[dest->m_numBlendData];
        switch (dest->m_particleType) {
        case 0:
        case 1:
            for (i = 0; i < m_numBlendData; i++) {
                dest->m_blendData[i] = new tPointEmitterBlendData((tPointEmitterBlendData*)m_blendData[i]);
            }
            break;
        case 2:
        case 3:
            for (i = 0; i < m_numBlendData; i++) {
                dest->m_blendData[i] = new tSpriteEmitterBlendData((tSpriteEmitterBlendData*)m_blendData[i]);
            }
            break;
        case 4:
            break;
        }
    }
}

// 0x80189464
void tEmitter::SetNumForces(int count) {
    if (count == m_numForces) {
        return;
    }
    if (count == 0) {
        for (int j = 0; j < m_numForces; j++) {
            tRefCounted::Release(m_forces[j]);
        }
        delete[] m_forces;
        m_forces = 0;
        m_numForces = 0;
        return;
    }
    int i;
    tParticleForce** forces = new tParticleForce*[count];
    if (count > m_numForces) {
        for (i = 0; i < m_numForces; i++) {
            forces[i] = m_forces[i];
        }
        for (; i < count; i++) {
            forces[i] = 0;
        }
    } else {
        for (i = 0; i < count; i++) {
            forces[i] = m_forces[i];
        }
        for (; i < m_numForces; i++) {
            tRefCounted::Release(m_forces[i]);
        }
    }
    delete[] m_forces;
    m_forces = forces;
    m_numForces = count;
}

// 0x801896FC
void tEmitter::SetForce(int index, tParticleForce* force) {
    if (index < m_numForces) {
        tRefAssign(m_forces[index], force);
    }
}

// 0x8018976C
void tEmitter::SetNumCollisions(int count) {
    if (count == m_numCollisions) {
        return;
    }
    if (count == 0) {
        for (int j = 0; j < m_numCollisions; j++) {
            tRefCounted::Release(m_collisions[j]);
        }
        delete[] m_collisions;
        m_collisions = 0;
        m_numCollisions = 0;
        return;
    }
    int i;
    tParticleCollision** collisions = new tParticleCollision*[count];
    if (count > m_numCollisions) {
        for (i = 0; i < m_numCollisions; i++) {
            collisions[i] = m_collisions[i];
        }
        for (; i < count; i++) {
            collisions[i] = 0;
        }
    } else {
        for (i = 0; i < count; i++) {
            collisions[i] = m_collisions[i];
        }
        for (; i < m_numCollisions; i++) {
            tRefCounted::Release(m_collisions[i]);
        }
    }
    delete[] m_collisions;
    m_collisions = collisions;
    m_numCollisions = count;
}

// 0x80189A04
void tEmitter::SetCollision(int index, tParticleCollision* collision) {
    if (index < m_numCollisions) {
        tRefAssign(m_collisions[index], collision);
    }
}

// ---- tPointEmitter --------------------------------------------------------------------------

// 0x80189A74
tPointEmitter::tPointEmitter(tParticleSystem* system, const char* name)
    : tEmitter(system, name), m_colourChannel(0), m_unk44(0), m_unk48(0), m_unk4C(0), m_unk50(0),
      m_unk54(0), m_shader(0), m_generator(0) {
    m_particleType = 0;
    for (int i = 0; i < 50; i++) {
        m_unk58[i] = 1.0f;
        m_unk120[i] = 1.0f;
        m_unk1E8[i].c = 0xFFFFFFFF;
        m_unk2B0[i] = 1.0f;
    }
}

// 0x80189C70
tPointEmitter::tPointEmitter(tParticleSystem* system, const char* name, tPointEmitter* src)
    : tEmitter(system, name, src), m_colourChannel(0), m_unk44(0), m_unk48(0), m_unk4C(0),
      m_unk50(0), m_unk54(0), m_shader(0), m_generator(0) {
    m_colourChannel = new tColourChannel(src->m_colourChannel, false);
    m_unk44 = new tGeneratorCurve(src->m_unk44, false);
    m_unk48 = new tGeneratorCurve(src->m_unk48, false);
    m_unk4C = new tGeneratorCurve(src->m_unk4C, false);
    m_unk50 = new tVectorChannel3DOF(src->m_unk50);
    m_unk54 = new tEulerChannel3DOF(src->m_unk54);
    tRefAssign(m_shader, src->m_shader);
    tRefAssign(m_generator, src->m_generator);
    memcpy(m_unk58, src->m_unk58, sizeof(m_unk58));
    memcpy(m_unk120, src->m_unk120, sizeof(m_unk120));
    memcpy(m_unk1E8, src->m_unk1E8, sizeof(m_unk1E8));
    memcpy(m_unk2B0, src->m_unk2B0, sizeof(m_unk2B0));
}

// 0x80189EA0
tPointEmitter::~tPointEmitter() {
    delete m_colourChannel;
    delete m_unk44;
    delete m_unk48;
    delete m_unk4C;
    delete m_unk50;
    delete m_unk54;
    tRefCounted::Release(m_shader);
    tRefCounted::Release(m_generator);
}

// 0x80189FB8
tEmitterInstance* tPointEmitter::CreateInstance(int unk) {
    return new tPointEmitterInstance(this, unk);
}

// 0x8018A018
tEmitter* tPointEmitter::Clone(tParticleSystem* system, const char* name) {
    return new tPointEmitter(system, name, this);
}

// 0x8018A088
void tPointEmitter::SetShader(tShader* shader) {
    if (shader) {
        tRefAssign(m_shader, shader);
    }
}

// 0x8018A0E4
void tPointEmitter::SetGenerator(tGenerator* generator) {
    if (generator) {
        tRefAssign(m_generator, generator);
    }
}

// ---- tSpriteEmitter -------------------------------------------------------------------------

// 0x8018A140
tSpriteEmitter::tSpriteEmitter(tParticleSystem* system, const char* name)
    : tPointEmitter(system, name), m_unk510(0), m_unk514(1), m_unk518(1), m_unk51C(0),
      m_unk520(0.0f) {
    m_particleType = 2;
    for (int i = 0; i < 50; i++) {
        m_unk380[i] = 1.0f;
        m_unk448[i] = 1.0f;
    }
}

// 0x8018A2B8
// NONMATCHING: this/flag registers swapped (r30/r31) around the inlined base dtor body
tSpriteEmitter::~tSpriteEmitter() {
    delete[] m_unk510;
}

// 0x8018A3EC
tEmitterInstance* tSpriteEmitter::CreateInstance(int unk) {
    return new tSpriteEmitterInstance(this, unk);
}

// 0x8018A44C
tEmitter* tSpriteEmitter::Clone(tParticleSystem* system, const char* name) {
    return new tSpriteEmitter(system, name, this);
}

// 0x8018A544
void tSpriteEmitter::SetNumFrames(int count) {
    if (count > 0) {
        m_unk514 = count;
        delete[] m_unk510;
        m_unk510 = new float[m_unk514 + 1];
        float step = 1.0f / m_unk514;
        float u = 0.0f;
        for (int i = 0; i <= m_unk514; i++) {
            m_unk510[i] = u;
            u += step;
        }
    }
}

// ---- tEmitterInstance -----------------------------------------------------------------------

// 0x8018A5EC
tEmitterInstance::tEmitterInstance(tEmitter* emitter, int unk)
    : m_blend(0.0f), m_blendIndex(0), m_particles(0), m_emitter(0), m_unk134(unk),
      m_unk138(&emitter->m_unk30) {
    tRefAssign(m_emitter, emitter);
    m_parent.Identity();
    m_transform.Identity();
    m_local.Identity();
    m_unk1C.x = 0.0f;
    m_unk1C.y = 0.0f;
    m_unk1C.z = 0.0f;
    m_unk28.x = 0.0f;
    m_unk28.y = 0.0f;
    m_unk28.z = 0.0f;
}

// 0x8018A6C8
tEmitterInstance::~tEmitterInstance() {
    tRefCounted::Release(m_emitter);
    tRefCounted::Release(m_particles);
}

// 0x8018A764
void tEmitterInstance::ResetParticles() {
    m_particles->Reset();
}

// 0x8018A794
void tEmitterInstance::Reset() {
    m_age = 0.0f;
    m_position.Set(m_parent.m[3][0], m_parent.m[3][1], m_parent.m[3][2]);
    UpdateEmitter(0.0f);
}

// 0x8018A7E0
void tEmitterInstance::Advance(float time) {
    while (m_age < time) {
        UpdateEmitter(1.0f);
        m_particles->Update(1.0f);
        EmitParticles();
        UpdateParticles(1.0f);
        MoveParticles(1.0f);
    }
}

// 0x8018A88C
void tEmitterInstance::Update(const rmt::Matrix* parent, float dt) {
    if (parent) {
        m_parent = *parent;
    } else {
        m_parent = *p3dCtx()->GetWorldViewMatrix();
    }
    if (dt > 0.0f) {
        UpdateEmitter(dt);
        m_particles->Update(dt);
        EmitParticles();
        if (NumAlive(m_particles) > 0) {
            UpdateParticles(dt);
            if (m_emitter->m_mode == 2) {
                ApplyForces(dt);
                MoveParticles(dt);
                ApplyCollisions(dt);
            } else {
                MoveParticles(dt);
            }
        } else if (m_particles->m_maxCount > 0 && lbl_802A997C) {
            m_particles->Free();
        }
    }
}

// 0x8018AAE4
void tEmitterInstance::Display() {
    tUnkEmitterObject* unk = m_emitter->m_unk2C;
    if (unk) {
        unk->vf0C();
    }
    if (m_particles->m_numAlive > 0) {
        m_parent = *p3dCtx()->GetWorldViewMatrix();
        DisplayParticles();
    }
    if (unk) {
        unk->vf10();
    }
}

// 0x8018AC08
void tEmitterInstance::SetParameter(int param, float value) {}

// 0x8018AC0C
float tEmitterInstance::GetParameter(int param) {
    return 0.0f;
}

// 0x8018AC14
// NONMATCHING: stack frame 0x60 vs 0x38; code otherwise identical
void tEmitterInstance::SetFrame(float frame) {
    frame = Clamp(frame, 0.0f, 1.0f);
    int n = m_emitter->m_numBlendData;
    if (n > 0) {
        float f = frame * (n - 1);
        m_blendIndex = fn_801031E4(f);
        m_blend = f - m_blendIndex;
    }
}

// 0x8018AD08
void tEmitterInstance::ApplyForces(float dt) {
    int& n = m_emitter->m_numForces;
    for (int i = 0; i < n; i++) {
        if (m_emitter->m_forces[i]) {
            m_emitter->m_forces[i]->Apply(m_particles, dt);
        }
    }
}

// 0x8018ADA8
void tEmitterInstance::ApplyCollisions(float dt) {
    int& n = m_emitter->m_numCollisions;
    for (int i = 0; i < n; i++) {
        if (m_emitter->m_collisions[i]) {
            m_emitter->m_collisions[i]->Collide(m_particles, dt);
        }
    }
}

inline void MoveParticle(tParticle* p, float dt) {
    p->m_unk4C.x = p->m_position.x;
    p->m_unk4C.y = p->m_position.y;
    p->m_unk4C.z = p->m_position.z;
    p->m_position.x = p->m_position.x + p->m_unk1C.x * dt;
    p->m_position.y = p->m_position.y + p->m_unk1C.y * dt;
    p->m_position.z = p->m_position.z + p->m_unk1C.z * dt;
}

// 0x8018AE48
void tEmitterInstance::MoveParticles(float dt) {
    int& n = m_particles->m_numAlive;
    for (int i = 0; i < n; i++) {
        MoveParticle(m_particles->m_alive[i], dt);
    }
}

// ---- tPointEmitterInstance ------------------------------------------------------------------

// 0x8018AED4
tPointEmitterInstance::tPointEmitterInstance(tPointEmitter* emitter, int unk)
    : tEmitterInstance(emitter, unk), m_lifeScale(1.0f), m_speedScale(1.0f), m_weightScale(1.0f),
      m_gravityScale(1.0f), m_dragScale(1.0f), m_rateScale(1.0f), m_emitAccum(0.0f),
      m_emitRate(10.0f), m_maxParticles(100), m_life(30.0f), m_lifeVar(0.0f), m_speed(1.0f),
      m_speedVar(0.0f), m_weight(1.0f), m_weightVar(0.0f), m_colour(s_unkHandle.m_id),
      m_alpha(1.0f), m_colourVar(0), m_alphaVar(0.0f), m_gravity(-0.0f), m_drag(0.0f),
      m_speedOverLife(emitter->m_unk58), m_weightOverLife(emitter->m_unk120),
      m_colourOverLife((unsigned int*)emitter->m_unk1E8), m_alphaOverLife(emitter->m_unk2B0),
      m_shader(&emitter->m_shader), m_generator(&emitter->m_generator) {
    if (emitter->m_particleType == 0 || emitter->m_particleType == 1) {
        m_particles = new tPointParticleArray;
        if (!lbl_802A997C) {
            m_particles->Allocate(emitter->m_maxParticles);
        }
        m_particles->m_type = emitter->m_particleType;
        m_particles->AddRef();
        UpdateEmitter(0.0f);
    }
}

// 0x8018B054
tPointEmitterInstance::~tPointEmitterInstance() {}

// 0x8018B100
void tPointEmitterInstance::SetParameter(int param, float value) {
    switch (param) {
    case 0:
        if (value >= 0.0f) {
            m_lifeScale = value;
        }
        break;
    case 1:
        m_speedScale = value;
        break;
    case 2:
        if (value >= 0.0f) {
            m_weightScale = value;
        }
        break;
    case 3:
        m_gravityScale = value;
        break;
    case 4:
        if (value >= 0.0f) {
            m_dragScale = value;
        }
    case 5:
        if (value >= 0.0f) {
            m_rateScale = value;
        }
        break;
    }
}

// 0x8018B1A0
float tPointEmitterInstance::GetParameter(int param) {
    switch (param) {
    case 0:
        return m_lifeScale;
    case 1:
        return m_speedScale;
    case 2:
        return m_weightScale;
    case 3:
        return m_gravityScale;
    case 4:
        return m_dragScale;
    case 5:
        return m_rateScale;
    }
    return 0.0f;
}

// 0x8018B20C
// NONMATCHING: stack frame 0x150 vs 0xF8 (inline temporaries of the blend lerps); code otherwise identical
void tPointEmitterInstance::UpdateEmitter(float dt) {
    tPointEmitter* emitter = (tPointEmitter*)m_emitter;
    m_age += dt;
    if (m_blend == 0.0f) {
        tPointEmitterBlendData* b = (tPointEmitterBlendData*)emitter->m_blendData[m_blendIndex];
        m_emitRate = dt * (m_rateScale * b->m_unk20->GetValue(m_age));
        m_maxParticles = b->m_unk1C->GetValue(m_age);
        m_life = m_lifeScale * b->m_unk4->GetValue(m_age);
        m_lifeVar = m_lifeScale * b->m_unk10->GetValue(m_age);
        m_speed = m_speedScale * b->m_unk8->GetValue(m_age);
        m_speedVar = m_speedScale * b->m_unk14->GetValue(m_age);
        m_weight = m_weightScale * b->m_unkC->GetValue(m_age);
        m_weightVar = m_weightScale * b->m_unk18->GetValue(m_age);
        if (m_emitter->m_mode != 1) {
            m_gravity = m_gravityScale * b->m_unk24->GetValue(m_age);
        } else {
            m_gravity = 0.0f;
        }
        m_drag = 1.0f - Clamp(m_dragScale * b->m_unk28->GetValue(m_age), 0.0f, 1.0f);
    } else {
        tPointEmitterBlendData* b0 = (tPointEmitterBlendData*)emitter->m_blendData[m_blendIndex];
        tPointEmitterBlendData* b1 = (tPointEmitterBlendData*)emitter->m_blendData[m_blendIndex + 1];
        float v, w;
        v = b0->m_unk20->GetValue(m_age);
        w = b1->m_unk20->GetValue(m_age);
        m_emitRate = dt * (m_rateScale * (v + m_blend * (w - v)));
        v = b0->m_unk1C->GetValue(m_age);
        w = b1->m_unk1C->GetValue(m_age);
        m_maxParticles = (v + m_blend * (w - v));
        v = b0->m_unk4->GetValue(m_age);
        w = b1->m_unk4->GetValue(m_age);
        m_life = m_lifeScale * (v + m_blend * (w - v));
        v = b0->m_unk10->GetValue(m_age);
        w = b1->m_unk10->GetValue(m_age);
        m_lifeVar = m_lifeScale * (v + m_blend * (w - v));
        v = b0->m_unk8->GetValue(m_age);
        w = b1->m_unk8->GetValue(m_age);
        m_speed = m_speedScale * (v + m_blend * (w - v));
        v = b0->m_unk14->GetValue(m_age);
        w = b1->m_unk14->GetValue(m_age);
        m_speedVar = m_speedScale * (v + m_blend * (w - v));
        v = b0->m_unkC->GetValue(m_age);
        w = b1->m_unkC->GetValue(m_age);
        m_weight = m_weightScale * (v + m_blend * (w - v));
        v = b0->m_unk18->GetValue(m_age);
        w = b1->m_unk18->GetValue(m_age);
        m_weightVar = m_weightScale * (v + m_blend * (w - v));
        if (m_emitter->m_mode != 1) {
            v = b0->m_unk24->GetValue(m_age);
            w = b1->m_unk24->GetValue(m_age);
            m_gravity = m_gravityScale * (v + m_blend * (w - v));
        } else {
            m_gravity = 0.0f;
        }
        v = b0->m_unk28->GetValue(m_age);
        w = b1->m_unk28->GetValue(m_age);
        m_drag = 1.0f - Clamp(m_dragScale * (v + m_blend * (w - v)), 0.0f, 1.0f);
    }
    emitter->m_colourChannel->GetValue(m_age, (tColour*)&m_colour);
    m_alpha = emitter->m_unk44->GetValue(m_age);
    m_colourVar = Clamp(emitter->m_unk48->GetValue(m_age), 0.0f, 255.0f);
    m_alphaVar = emitter->m_unk4C->GetValue(m_age);
    emitter->m_unk54->GetMatrix(m_age, &m_transform);
    emitter->m_unk50->GetValue(m_age, &m_transform.Row(3));
    rmt::Matrix world = GetWorldMatrix();
    m_unk4C.x = m_position.x;
    m_unk4C.y = m_position.y;
    m_unk4C.z = m_position.z;
    m_position.x = world.m[3][0];
    m_position.y = world.m[3][1];
    m_position.z = world.m[3][2];
    if (m_emitter->m_mode == 2 && dt > 0.0f && m_life < 1e38f) {
        m_unk1C.x = (m_position.x - m_unk4C.x) / dt;
        m_unk1C.y = (m_position.y - m_unk4C.y) / dt;
        m_unk1C.z = (m_position.z - m_unk4C.z) / dt;
    }
}

inline void PointInitParticle(tPointEmitterInstance* self, tParticle* particle) {
    tPointParticle* p = (tPointParticle*)particle;
    p->m_age = 0.0f;
    p->m_life = Max(fn_80188520(self->m_life, self->m_lifeVar), 0.0f);
    p->m_unk68 = self->m_colour;
    p->m_colour = self->m_colour;
    p->m_unk6C = fn_80188598(0, self->m_colourVar);
    p->m_unk70 = Clamp(fn_80188520(self->m_alpha, self->m_alphaVar), 0.0f, 1.0f);
    float weight = Max(fn_80188520(self->m_weight, self->m_weightVar), 0.0f);
    p->m_unk10 = weight;
    p->m_unkC = weight;
    float speed = fn_80188520(self->m_speed, self->m_speedVar);
    p->m_direction.x *= speed;
    p->m_direction.y *= speed;
    p->m_direction.z *= speed;
    p->m_unk1C.x = self->m_unk1C.x;
    p->m_unk1C.y = self->m_unk1C.y;
    p->m_unk1C.z = self->m_unk1C.z;
    p->m_unk28.x = 0.0f;
    p->m_unk28.y = 0.0f;
    p->m_unk28.z = 0.0f;
}

// 0x8018B8CC
void tPointEmitterInstance::InitParticle(tParticle* particle) {
    PointInitParticle(this, particle);
}

// 0x8018BA30
// NONMATCHING: register allocation / scheduling of the colour clamp (target computes g first)
void tPointEmitterInstance::UpdateParticle(tParticle* particle, int index, float dt) {
    tPointParticle* p = (tPointParticle*)particle;
    p->m_unkC = p->m_unk10 * m_weightOverLife[index];
    p->m_colour = p->m_unk68 & m_colourOverLife[index];
    unsigned int c = p->m_colour;
    int var = p->m_unk6C;
    int r = ClampByte(var + ((c >> 16) & 0xFF));
    int g = ClampByte(var + ((c >> 8) & 0xFF));
    int b = ClampByte(var + (c & 0xFF));
    int a = Clamp(255.0f * (p->m_unk70 * m_alphaOverLife[index]), 0.0f, 255.0f);
    p->m_colour = tColour(r, g, b, a).c;
}

inline int LifeIndex(tParticle* p) {
    return Clamp(50.0f * (p->m_age / p->m_life), 0.0f, 49.0f);
}

// 0x8018BB78
// NONMATCHING: stack frame 0x18 larger in target (inline temporaries); code otherwise identical
void tPointEmitterInstance::UpdateParticles(float dt) {
    int& n = m_particles->m_numAlive;
    for (int i = 0; i < n; i++) {
        tParticle* p = m_particles->m_alive[i];
        UpdateParticle(p, LifeIndex(p), dt);
    }
}

// 0x8018BC90
// NONMATCHING: stack frame 0x68 vs 0x30 and loop counter init order
void tPointEmitterInstance::MoveParticles(float dt) {
    int& n = m_particles->m_numAlive;
    switch (m_emitter->m_mode) {
    case 0:
        for (int i = 0; i < n; i++) {
            tPointParticle* p = (tPointParticle*)m_particles->m_alive[i];
            int index = LifeIndex(p);
            p->m_unk28.y = p->m_unk28.y + dt * (p->m_unkC * m_gravity);
            p->m_unk1C.x = m_drag * (p->m_unk28.x + p->m_direction.x * m_speedOverLife[index]);
            p->m_unk1C.y = m_drag * (p->m_unk28.y + p->m_direction.y * m_speedOverLife[index]);
            p->m_unk1C.z = m_drag * (p->m_unk28.z + p->m_direction.z * m_speedOverLife[index]);
            MoveParticle(p, dt);
        }
        break;
    case 1:
        for (int i = 0; i < n; i++) {
            tPointParticle* p = (tPointParticle*)m_particles->m_alive[i];
            int index = LifeIndex(p);
            p->m_unk1C.x = m_drag * (p->m_direction.x * m_speedOverLife[index]);
            p->m_unk1C.y = m_drag * (p->m_direction.y * m_speedOverLife[index]);
            p->m_unk1C.z = m_drag * (p->m_direction.z * m_speedOverLife[index]);
            MoveParticle(p, dt);
        }
        break;
    case 2:
        for (int i = 0; i < n; i++) {
            tPointParticle* p = (tPointParticle*)m_particles->m_alive[i];
            int index = LifeIndex(p);
            p->m_unk1C.x = p->m_unk1C.x + dt * (p->m_direction.x * m_speedOverLife[index]);
            p->m_unk1C.y = p->m_unk1C.y + (dt * (p->m_direction.y * m_speedOverLife[index]) +
                                           dt * (p->m_unkC * m_gravity));
            p->m_unk1C.z = p->m_unk1C.z + dt * (p->m_direction.z * m_speedOverLife[index]);
            p->m_unk1C.x = p->m_unk1C.x * m_drag;
            p->m_unk1C.y = p->m_unk1C.y * m_drag;
            p->m_unk1C.z = p->m_unk1C.z * m_drag;
            MoveParticle(p, dt);
        }
        break;
    }
}

// 0x8018C11C
void tPointEmitterInstance::ApplyForces(float dt) {
    int& n = m_particles->m_numAlive;
    for (int i = 0; i < n; i++) {
        tParticle* p = m_particles->m_alive[i];
        p->m_unk28.x = p->m_unk1C.x;
        p->m_unk28.y = p->m_unk1C.y;
        p->m_unk28.z = p->m_unk1C.z;
    }
    tEmitterInstance::ApplyForces(dt);
}

inline void TransformPoint(const rmt::Matrix& m, const rmt::Vector& v, rmt::Vector* out) {
    out->x = m.m[3][0] + (m.m[2][0] * v.z + (m.m[0][0] * v.x + m.m[1][0] * v.y));
    out->y = m.m[3][1] + (m.m[2][1] * v.z + (m.m[0][1] * v.x + m.m[1][1] * v.y));
    out->z = m.m[3][2] + (m.m[2][2] * v.z + (m.m[0][2] * v.x + m.m[1][2] * v.y));
}

// emitter space (mode 1) or world space to camera space
inline rmt::Matrix GetViewMatrix(tEmitterInstance* emitter) {
    rmt::Matrix m;
    if (emitter->m_emitter->m_mode == 1) {
        m = emitter->GetWorldMatrix();
        m.Mult(*p3dCtx()->GetView()->m_camera->GetWorldToCameraMatrix());
    } else {
        m = *tPlatform::Get()->GetContext()->GetView()->m_camera->GetWorldToCameraMatrix();
    }
    return m;
}

// 0x8018C208
// NONMATCHING: stack frame 0x3F8 vs 0x3C0 (stack offsets only)
void tPointEmitterInstance::DisplayParticles() {
    int& n = m_particles->m_numAlive;
    switch (m_particles->m_type) {
    case 1: {
        rmt::Matrix view = GetViewMatrix(this);
        p3dCtx()->GetMatrixStack(0)->Push();
        p3dCtx()->GetMatrixStack(0)->LoadIdentity();
        pddiShader* shader = ((tPointEmitter*)m_emitter)->m_shader->m_shader;
        gcPrimStream* stream = p3dPddi()->BeginPrims(shader, 2, 0x20, n * 2);
        for (int i = 0; i < n; i++) {
            tPointParticle* p = (tPointParticle*)m_particles->m_alive[i];
            rmt::Vector a, b;
            TransformPoint(view, p->m_position, &a);
            TransformPoint(view, p->m_unk4C, &b);
            stream->Vertex(b, *(tColour*)&p->m_colour);
            stream->Vertex(a, *(tColour*)&p->m_colour);
        }
        p3dPddi()->EndPrims(stream);
        p3dCtx()->GetMatrixStack(0)->Pop();
        break;
    }
    case 0:
    default: {
        rmt::Matrix view = GetViewMatrix(this);
        p3dCtx()->GetMatrixStack(0)->Push();
        p3dCtx()->GetMatrixStack(0)->LoadIdentity();
        pddiShader* shader = ((tPointEmitter*)m_emitter)->m_shader->m_shader;
        gcPrimStream* stream = p3dPddi()->BeginPrims(shader, 4, 0x20, n);
        for (int i = 0; i < n; i++) {
            tPointParticle* p = (tPointParticle*)m_particles->m_alive[i];
            rmt::Vector a;
            TransformPoint(view, p->m_position, &a);
            stream->Vertex(a, *(tColour*)&p->m_colour);
        }
        p3dPddi()->EndPrims(stream);
        p3dCtx()->GetMatrixStack(0)->Pop();
        break;
    }
    }
}

// 0x8018CC60
// NONMATCHING: stack frame 0x10 short plus register allocation
void tPointEmitterInstance::EmitParticles() {
    if (m_maxParticles > m_particles->m_numAlive) {
        if (m_emitRate > 0.0f && m_particles->m_maxCount == 0 && lbl_802A997C) {
            m_particles->Allocate(m_emitter->m_maxParticles);
        }
        if (m_particles->m_numDead != 0) {
            m_emitAccum += m_emitRate;
            if (m_emitAccum > 1.0f) {
                int n = m_emitAccum;
                int count = n;
                if (n + NumAlive(m_particles) > m_maxParticles) {
                    count = m_maxParticles - m_particles->m_numAlive;
                }
                m_emitAccum = 0.0f;
                (*m_generator)->SetFrame(m_age);
                int numDead = m_particles->m_numDead;
                if (m_emitter->m_mode == 1) {
                    for (int i = 0; i < count; i++) {
                        if (numDead == 0) {
                            break;
                        }
                        numDead--;
                        tParticle* p = m_particles->m_dead[numDead];
                        (*m_generator)->Generate(this, p);
                        InitParticle(p);
                        m_particles->m_alive[m_particles->m_numAlive] = m_particles->m_dead[numDead];
                        m_particles->m_numAlive++;
                    }
                } else {
                    for (int i = 0; i < count; i++) {
                        if (numDead == 0) {
                            break;
                        }
                        numDead--;
                        tParticle* p = m_particles->m_dead[numDead];
                        (*m_generator)->GenerateWorld(this, p);
                        InitParticle(p);
                        m_particles->m_alive[m_particles->m_numAlive] = m_particles->m_dead[numDead];
                        m_particles->m_numAlive++;
                    }
                }
                m_particles->m_numDead = numDead;
            }
        }
    }
}

// ---- tSpriteEmitterInstance -----------------------------------------------------------------

// 0x8018CEB0
tSpriteEmitterInstance::tSpriteEmitterInstance(tSpriteEmitter* emitter, int unk)
    : tPointEmitterInstance(emitter, unk), m_sizeScale(0.5f), m_spinScale(1.0f), m_size(0.005f),
      m_sizeVar(0.0f), m_spin(0.0f), m_spinVar(0.0f), m_sizeOverLife(emitter->m_unk380),
      m_spinOverLife(emitter->m_unk448), m_frameUVs(emitter->m_unk510),
      m_numFrames(&emitter->m_unk514), m_frameRate(&emitter->m_unk518),
      m_rotationMode(&emitter->m_unk51C), m_rotation(&emitter->m_unk520) {
    if (emitter->m_particleType == 2 || emitter->m_particleType == 3) {
        m_particles = new tSpriteParticleArray;
        if (!lbl_802A997C) {
            m_particles->Allocate(emitter->m_maxParticles);
        }
        m_particles->m_type = emitter->m_particleType;
        m_particles->AddRef();
        UpdateEmitter(0.0f);
    }
}

// 0x8018CFEC
tSpriteEmitterInstance::~tSpriteEmitterInstance() {}

// 0x8018D0A8
void tSpriteEmitterInstance::SetParameter(int param, float value) {
    switch (param) {
    case 6:
        if (value >= 0.0f) {
            m_sizeScale = 0.5f * value;
        }
        break;
    case 7:
        m_spinScale = value;
        break;
    default:
        tPointEmitterInstance::SetParameter(param, value);
        break;
    }
}

// 0x8018D108
float tSpriteEmitterInstance::GetParameter(int param) {
    switch (param) {
    case 6:
        return m_sizeScale;
    case 7:
        return m_spinScale;
    }
    return tPointEmitterInstance::GetParameter(param);
}

// 0x8018D19C
void tSpriteEmitterInstance::UpdateEmitter(float dt) {
    tPointEmitterInstance::UpdateEmitter(dt);
    tSpriteEmitter* emitter = (tSpriteEmitter*)m_emitter;
    if (m_blend == 0.0f) {
        tSpriteEmitterBlendData* b = (tSpriteEmitterBlendData*)emitter->m_blendData[m_blendIndex];
        m_size = m_sizeScale * b->m_unk2C->GetValue(m_age);
        m_sizeVar = m_sizeScale * b->m_unk34->GetValue(m_age);
        m_spin = m_spinScale * b->m_unk30->GetValue(m_age);
        m_spinVar = m_spinScale * b->m_unk38->GetValue(m_age);
    } else {
        tSpriteEmitterBlendData* b0 = (tSpriteEmitterBlendData*)emitter->m_blendData[m_blendIndex];
        tSpriteEmitterBlendData* b1 =
            (tSpriteEmitterBlendData*)emitter->m_blendData[m_blendIndex + 1];
        float v, w;
        v = b0->m_unk2C->GetValue(m_age);
        w = b1->m_unk2C->GetValue(m_age);
        m_size = m_sizeScale * (v + m_blend * (w - v));
        v = b0->m_unk34->GetValue(m_age);
        w = b1->m_unk34->GetValue(m_age);
        m_sizeVar = m_sizeScale * (v + m_blend * (w - v));
        v = b0->m_unk30->GetValue(m_age);
        w = b1->m_unk30->GetValue(m_age);
        m_spin = m_spinScale * (v + m_blend * (w - v));
        v = b0->m_unk38->GetValue(m_age);
        w = b1->m_unk38->GetValue(m_age);
        m_spinVar = m_spinScale * (v + m_blend * (w - v));
    }
}

// 0x8018D360
void tSpriteEmitterInstance::InitParticle(tParticle* particle) {
    PointInitParticle(this, particle);
    tSpriteParticle* p = (tSpriteParticle*)particle;
    float size = Max(fn_80188520(m_size, m_sizeVar), 0.0f);
    p->m_unk18 = size;
    p->m_unk14 = size;
    p->m_unk74 = 0;
    switch (*m_rotationMode) {
    case 0: {
        float spin = fn_80188520(m_spin, m_spinVar);
        p->m_unk7C = spin;
        p->m_unk78 = spin;
        p->m_unk58.z = *m_rotation;
        break;
    }
    case 1: {
        float spin = fn_80188520(m_spin, m_spinVar);
        p->m_unk7C = spin;
        p->m_unk78 = spin;
        p->m_unk58.z = fn_80188520(0.0f, 3.1415927f);
        break;
    }
    case 2:
        p->m_unk7C = 0.0f;
        p->m_unk78 = 0.0f;
        p->m_unk58.z = *m_rotation;
        break;
    }
}

#pragma dont_inline on
// 0x8018D588
// NONMATCHING: one register/scheduling difference
void tSpriteEmitterInstance::UpdateParticle(tParticle* particle, int index, float dt) {
    tPointEmitterInstance::UpdateParticle(particle, index, dt);
    tSpriteParticle* p = (tSpriteParticle*)particle;
    p->m_unk74 = (int)(p->m_age / *m_frameRate) % *m_numFrames;
    p->m_unk14 = p->m_unk18 * m_sizeOverLife[index];
    p->m_unk78 = p->m_unk7C * m_spinOverLife[index];
}
#pragma dont_inline reset

// 0x8018D648
// NONMATCHING: stack frame / loop counter init order
void tSpriteEmitterInstance::UpdateParticles(float dt) {
    int& n = m_particles->m_numAlive;
    if (*m_rotationMode == 2) {
        for (int i = 0; i < n; i++) {
            tParticle* p = m_particles->m_alive[i];
            UpdateParticle(p, LifeIndex(p), dt);
        }
    } else {
        for (int i = 0; i < n; i++) {
            tSpriteParticle* p = (tSpriteParticle*)m_particles->m_alive[i];
            UpdateParticle(p, LifeIndex(p), dt);
            p->m_unk58.z = p->m_unk58.z + p->m_unk78 * dt;
        }
    }
}

// 0x8018D820
// NONMATCHING: float register allocation in the sprite quad build + loop counter init order
void tSpriteEmitterInstance::DisplayParticles() {
    int& n = m_particles->m_numAlive;
    switch (m_particles->m_type) {
    case 2: {
        if (*m_rotationMode == 2) {
            for (int i = 0; i < n; i++) {
                tSpriteParticle* p = (tSpriteParticle*)m_particles->m_alive[i];
                rmt::Vector a, b;
                tPlatform::Get()->GetContext()->fn_80143544(p->m_position, &a);
                tPlatform::Get()->GetContext()->fn_80143544(p->m_unk4C, &b);
                float dx = a.x - b.x;
                float dy = a.y - b.y;
                float dz = a.z - b.z;
                float lenSq = dz * dz + (dx * dx + dy * dy);
                if (lenSq > 1e-7f) {
                    float inv = 1.0f / sqrtf(lenSq);
                    dx *= inv;
                    dy *= inv;
                } else {
                    dx = dy = 0.0f;
                }
                p->m_unk58.z = *m_rotation + fn_801A3770(dx, dy);
            }
        }
        rmt::Matrix view = GetViewMatrix(this);
        p3dCtx()->GetMatrixStack(0)->Push();
        p3dCtx()->GetMatrixStack(0)->LoadIdentity();
        pddiShader* shader = ((tPointEmitter*)m_emitter)->m_shader->m_shader;
        gcPrimStream* stream = p3dPddi()->BeginPrims(shader, 0, 0x21, n * 6);
        for (int i = 0; i < n; i++) {
            tSpriteParticle* p = (tSpriteParticle*)m_particles->m_alive[i];
            float angle = 0.7853982f + p->m_unk58.z;
            float s = fn_801034A4(angle);
            float c = fn_80103310(angle);
            rmt::Vector centre;
            TransformPoint(view, p->m_position, &centre);
            float cs = c * p->m_unk14;
            float ss = s * p->m_unk14;
            float* uvs = &m_frameUVs[p->m_unk74];
            float u0 = uvs[0];
            float u1 = uvs[1];
            rmt::Vector v0, v1, v2, v3;
            gcPrimStream::TexUV uv0, uv1, uv2, uv3;
            v0.x = centre.x + cs;
            v0.y = centre.y + ss;
            v0.z = centre.z;
            v1.x = centre.x - ss;
            v1.y = centre.y + cs;
            v1.z = centre.z;
            v2.x = centre.x - cs;
            v2.y = centre.y - ss;
            v2.z = centre.z;
            v3.x = centre.x + ss;
            v3.y = centre.y - cs;
            v3.z = centre.z;
            uv0.u = u1;
            uv0.v = 1.0f;
            uv1.u = u0;
            uv1.v = 1.0f;
            uv2.u = u0;
            uv2.v = 0.0f;
            uv3.u = u1;
            uv3.v = 0.0f;
            stream->Vertex(v0, *(tColour*)&p->m_colour, uv0);
            stream->Vertex(v2, *(tColour*)&p->m_colour, uv2);
            stream->Vertex(v1, *(tColour*)&p->m_colour, uv1);
            stream->Vertex(v0, *(tColour*)&p->m_colour, uv0);
            stream->Vertex(v3, *(tColour*)&p->m_colour, uv3);
            stream->Vertex(v2, *(tColour*)&p->m_colour, uv2);
        }
        p3dPddi()->EndPrims(stream);
        p3dCtx()->GetMatrixStack(0)->Pop();
        break;
    }
    case 3:
        break;
    default:
        tPointEmitterInstance::DisplayParticles();
        break;
    }
}

// @rename 0x8018CC58 GetContext__9tPlatformFv
// @rename 0x8018E174 __sinit_tEmitter_cpp
