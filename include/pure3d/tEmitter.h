#ifndef PURE3D_TEMITTER_H
#define PURE3D_TEMITTER_H

// pure3d particle emitters (round 17, worker C; tPointEmitter/tSpriteEmitter layouts from worker D).
// Emitter TU (src/pure3d/tEmitter.cpp): .text 0x80188A28-0x8018E1B0 (__sinit 0x8018E174, .ctors 0x801FC57C), holding the
// emitter blend data, tEmitter / tPointEmitter / tSpriteEmitter and the emitter instances.
// .data 0x80257498-0x80257780 (vtables in reverse key-function order: instances, emitters, blend data).
//
// Particle utility TU (src/pure3d/tParticleUtil.cpp, .text 0x80188520-0x80188A28, __sinit 0x801889EC):
// random numbers, curve/channel sampling tables and the plane-through-three-points helper below.
#include "pure3d/tRefCounted.h"
#include "pure3d/tEntity.h"
#include "pure3d/tGenerator.h"
#include "pure3d/tChannel.h"
#include "radmath/radmath.hpp"

extern "C" void* memcpy(void* dst, const void* src, unsigned long n);

// tParticleForce.h / tParticlePlaneCollision.h include this header (tPlane); include them for the
// full types.
class tParticleForce;
class tParticleCollision;
class tShader;
class tEmitterInstance;
class tParticleSystem;

// ---- particle utility TU (0x80188520) ----
// Not yet named globally: keep the fn_ names so relocations match.
extern "C" {
// centre + spread * random in [-1, 1] (function-local static random generator)
float fn_80188520(float centre, float spread);
// base + random integer in [0, range) (0 when range <= 0); function-local static generator
int fn_80188598(int base, int range);
// samples curve over [0, frames) into count values; fills with def when curve is NULL
void fn_80188624(tGeneratorCurve* curve, float* out, int count, float frames, float def);
// samples channel over [0, frames) into count colours; fills with def when channel is NULL
void fn_80188760(tColourChannel* channel, tColour* out, int count, float frames, const tColour& def);
}

// Plane n.p + d = 0 (class name guessed; no RTTI). size 0x10
struct tPlane {
    tPlane() {}
    tPlane(const rmt::Vector& n, float dist) : normal(n), d(dist) {}
    rmt::Vector normal; // 0x0
    float d;            // 0xC
};

// plane through the three points transformed by m (normal = (b - a) x (c - a), normalised).
// Every argument is by value (callers copy the matrix too).
extern "C" tPlane fn_801888D4(rmt::Matrix m, rmt::Vector a, rmt::Vector b, rmt::Vector c);

// ---- blend data: per-emitter animated parameters ----

// vtable 0x80257774, size 0x4
class tEmitterBlendData {
public:
    tEmitterBlendData() {}
    virtual ~tEmitterBlendData(); // 0x80188A70
};

// vtable 0x80257768, size 0x2C
class tPointEmitterBlendData : public tEmitterBlendData {
public:
    tPointEmitterBlendData();                                  // 0x80188A28
    tPointEmitterBlendData(const tPointEmitterBlendData* src); // 0x80188ABC (deep copies the curves)
    virtual ~tPointEmitterBlendData();                         // 0x80188C9C

    tGeneratorCurve* m_unk4;  // 0x04
    tGeneratorCurve* m_unk8;  // 0x08
    tGeneratorCurve* m_unkC;  // 0x0C
    tGeneratorCurve* m_unk10; // 0x10
    tGeneratorCurve* m_unk14; // 0x14
    tGeneratorCurve* m_unk18; // 0x18
    tGeneratorCurve* m_unk1C; // 0x1C
    tGeneratorCurve* m_unk20; // 0x20
    tGeneratorCurve* m_unk24; // 0x24
    tGeneratorCurve* m_unk28; // 0x28
};

// vtable 0x8025775C, size 0x3C. The copy ctor is inline (inlined into 0x80189258).
class tSpriteEmitterBlendData : public tPointEmitterBlendData {
public:
    tSpriteEmitterBlendData(); // 0x80188D80
    tSpriteEmitterBlendData(const tSpriteEmitterBlendData* src) : tPointEmitterBlendData(src) {
        m_unk2C = new tGeneratorCurve(src->m_unk2C, false);
        m_unk30 = new tGeneratorCurve(src->m_unk30, false);
        m_unk34 = new tGeneratorCurve(src->m_unk34, false);
        m_unk38 = new tGeneratorCurve(src->m_unk38, false);
    }
    virtual ~tSpriteEmitterBlendData(); // 0x80188DE4

    tGeneratorCurve* m_unk2C; // 0x2C
    tGeneratorCurve* m_unk30; // 0x30
    tGeneratorCurve* m_unk34; // 0x34
    tGeneratorCurve* m_unk38; // 0x38
};

// ---- emitters ----

// TODO: the refcounted object at tEmitter 0x2C (vtable slots 0x0C/0x10, no args). Class unknown.
class tUnkEmitterObject : public tRefCounted {
public:
    virtual void vf0C() = 0; // 0x0C
    virtual void vf10() = 0; // 0x10
};

// vtable 0x802576E4 { dtor, CreateInstance (pure), Clone (pure) }, size 0x40
class tEmitter : public tRefCounted {
public:
    tEmitter(tParticleSystem* system, const char* name);                    // 0x80188E78
    tEmitter(tParticleSystem* system, const char* name, tEmitter* src);     // 0x80188F1C
    virtual ~tEmitter();                                        // 0x80189120
    virtual tEmitterInstance* CreateInstance(int unk) = 0;       // 0x0C
    virtual tEmitter* Clone(tParticleSystem* system, const char* name) = 0; // 0x10 new copy of this

    void fn_80189258(tEmitter* dest); // 0x80189258 copies this emitter's blend data into dest
    void SetNumForces(int count);                          // 0x80189464
    void SetForce(int index, tParticleForce* force);       // 0x801896FC
    void SetNumCollisions(int count);                      // 0x8018976C
    void SetCollision(int index, tParticleCollision* collision); // 0x80189A04

    tEmitterBlendData** m_blendData; // 0x08
    int m_numBlendData;              // 0x0C
    int m_mode;                      // 0x10 (1/2)
    int m_particleType;              // 0x14 0,1 point; 2,3 sprite; 4 none (default)
    int m_maxParticles;              // 0x18
    tParticleForce** m_forces;       // 0x1C
    int m_numForces;                 // 0x20
    tParticleCollision** m_collisions; // 0x24
    int m_numCollisions;             // 0x28
    tUnkEmitterObject* m_unk2C;      // 0x2C (refcounted) vf0C/vf10 called around the instance's display
    int m_unk30;                     // 0x30
    tParticleSystem* m_system;       // 0x34
    tUID m_uid;                      // 0x38
};

// vtable 0x80257684, size 0x380
class tPointEmitter : public tEmitter {
public:
    tPointEmitter(tParticleSystem* system, const char* name);                // 0x80189A74
    tPointEmitter(tParticleSystem* system, const char* name, tPointEmitter* src); // 0x80189C70
    virtual ~tPointEmitter();                                    // 0x80189EA0
    virtual tEmitterInstance* CreateInstance(int unk); // 0x80189FB8
    virtual tEmitter* Clone(tParticleSystem* system, const char* name);      // 0x8018A018

    void SetShader(tShader* shader);          // 0x8018A088
    void SetGenerator(tGenerator* generator); // 0x8018A0E4

    tColourChannel* m_colourChannel;       // 0x40
    tGeneratorCurve* m_unk44;              // 0x44
    tGeneratorCurve* m_unk48;              // 0x48
    tGeneratorCurve* m_unk4C;              // 0x4C
    tVectorChannel3DOF* m_unk50;           // 0x50
    tEulerChannel3DOF* m_unk54;            // 0x54
    float m_unk58[50];                     // 0x58
    float m_unk120[50];                    // 0x120
    tColour m_unk1E8[50];                  // 0x1E8
    float m_unk2B0[50];                    // 0x2B0
    tShader* m_shader;                     // 0x378 (refcounted)
    tGenerator* m_generator;               // 0x37C (refcounted)
};

// vtable 0x80257670, size 0x528
class tSpriteEmitter : public tPointEmitter {
public:
    tSpriteEmitter(tParticleSystem* system, const char* name);               // 0x8018A140
    // inline (inlined into Clone 0x8018A44C)
    tSpriteEmitter(tParticleSystem* system, const char* name, tSpriteEmitter* src)
        : tPointEmitter(system, name, src) {
        m_unk510 = 0;
        m_unk514 = src->m_unk514;
        m_unk518 = src->m_unk518;
        m_unk51C = src->m_unk51C;
        m_unk520 = src->m_unk520;
        m_unk510 = new float[m_unk514 + 1];
        memcpy(m_unk510, src->m_unk510, (m_unk514 + 1) * 4);
        memcpy(m_unk380, src->m_unk380, sizeof(m_unk380));
        memcpy(m_unk448, src->m_unk448, sizeof(m_unk448));
    }
    virtual ~tSpriteEmitter();                                   // 0x8018A2B8
    virtual tEmitterInstance* CreateInstance(int unk); // 0x8018A3EC
    virtual tEmitter* Clone(tParticleSystem* system, const char* name);      // 0x8018A44C

    void SetNumFrames(int count); // 0x8018A544

    float m_unk380[50]; // 0x380
    float m_unk448[50]; // 0x448
    float* m_unk510;    // 0x510
    int m_unk514;       // 0x514
    int m_unk518;       // 0x518
    int m_unk51C;       // 0x51C
    float m_unk520;     // 0x520
};

#endif
