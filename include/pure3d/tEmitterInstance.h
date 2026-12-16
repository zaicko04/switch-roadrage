#ifndef PURE3D_TEMITTERINSTANCE_H
#define PURE3D_TEMITTERINSTANCE_H

// pure3d emitter instances: the live, per-system half of a tEmitter. An instance is itself a
// tParticle (it has an age and a position) and owns the particle pool its emitter fills.
// Part of the emitter TU (src/pure3d/tEmitter.cpp, .text 0x80188A28-0x8018E1B0, __sinit
// 0x8018E174, .ctors 0x801FC57C); tEmitterInstance code starts at 0x8018A5EC.
//
// World matrix of the emitter = m_local * m_transform * m_parent (see GetWorldMatrix()).
#include "pure3d/tParticleArray.h"
#include "radmath/matrix.hpp"

class tEmitter;
class tPointEmitter;
class tSpriteEmitter;
class tShader;
class tGenerator;

// in-place a = a * b (out of line in the generator TU, 0x8017FA14)
rmt::Matrix& MultMatrix(rmt::Matrix& a, const rmt::Matrix& b);

// vtable 0x802575AC, size 0x13C
class tEmitterInstance : public tParticle {
public:
    tEmitterInstance(tEmitter* emitter, int unk);          // 0x8018A5EC
    virtual ~tEmitterInstance();                           // 0x08 0x8018A6C8
    virtual void SetParameter(int param, float value);     // 0x14 0x8018AC08 (empty)
    virtual float GetParameter(int param);                 // 0x18 0x8018AC0C (0.0f)
    virtual void SetFrame(float frame);                    // 0x1C 0x8018AC14 picks the blend keys
    virtual void UpdateEmitter(float dt) = 0;              // 0x20
    virtual void UpdateParticles(float dt) = 0;            // 0x24
    virtual void ApplyForces(float dt);                    // 0x28 0x8018AD08
    virtual void ApplyCollisions(float dt);                // 0x2C 0x8018ADA8
    virtual void MoveParticles(float dt);                  // 0x30 0x8018AE48
    virtual void DisplayParticles() = 0;                   // 0x34
    virtual void EmitParticles() = 0;                      // 0x38
    virtual void UpdateParticle(tParticle* particle, int index, float dt) = 0; // 0x3C
    virtual void InitParticle(tParticle* particle) = 0;    // 0x40

    void ResetParticles();                        // 0x8018A764
    void Reset();                                 // 0x8018A794
    void Advance(float time);                     // 0x8018A7E0 steps in 1.0 frames up to time
    void Update(const rmt::Matrix* parent, float dt); // 0x8018A88C
    void Display();                               // 0x8018AAE4

    rmt::Matrix GetWorldMatrix() {
        rmt::Matrix m;
        m.Mult(m_local, m_transform);
        return MultMatrix(m, m_parent);
    }

    rmt::Matrix m_parent;      // 0x64 (world-view matrix, or the caller's)
    rmt::Matrix m_transform;   // 0xA4 rotation (euler channel) + translation (vector channel)
    rmt::Matrix m_local;       // 0xE4
    float m_blend;             // 0x124 fraction between blend keys m_blendIndex and +1
    int m_blendIndex;          // 0x128
    tParticleArray* m_particles; // 0x12C
    tEmitter* m_emitter;       // 0x130
    int m_unk134;              // 0x134
    int* m_unk138;             // 0x138 &emitter->m_unk30
};

// vtable 0x80257568, size 0x1A8
class tPointEmitterInstance : public tEmitterInstance {
public:
    tPointEmitterInstance(tPointEmitter* emitter, int unk); // 0x8018AED4
    virtual ~tPointEmitterInstance();                      // 0x08 0x8018B054
    virtual void SetParameter(int param, float value);     // 0x14 0x8018B100
    virtual float GetParameter(int param);                 // 0x18 0x8018B1A0
    virtual void UpdateEmitter(float dt);                  // 0x20 0x8018B20C
    virtual void UpdateParticles(float dt);                // 0x24 0x8018BB78
    virtual void ApplyForces(float dt);                    // 0x28 0x8018C11C
    virtual void MoveParticles(float dt);                  // 0x30 0x8018BC90
    virtual void DisplayParticles();                       // 0x34 0x8018C208
    virtual void EmitParticles();                          // 0x38 0x8018CC60
    virtual void UpdateParticle(tParticle* particle, int index, float dt); // 0x3C 0x8018BA30
    virtual void InitParticle(tParticle* particle);        // 0x40 0x8018B8CC

    // parameters 0..5 (SetParameter / GetParameter)
    float m_lifeScale;     // 0x13C
    float m_speedScale;    // 0x140
    float m_weightScale;   // 0x144
    float m_gravityScale;  // 0x148
    float m_dragScale;     // 0x14C
    float m_rateScale;     // 0x150
    float m_emitAccum;     // 0x154 particles owed (fractional)
    float m_emitRate;      // 0x158 particles per update
    int m_maxParticles;    // 0x15C
    float m_life;          // 0x160
    float m_lifeVar;       // 0x164
    float m_speed;         // 0x168
    float m_speedVar;      // 0x16C
    float m_weight;        // 0x170
    float m_weightVar;     // 0x174
    unsigned int m_colour; // 0x178
    float m_alpha;         // 0x17C
    int m_colourVar;       // 0x180
    float m_alphaVar;      // 0x184
    float m_gravity;       // 0x188
    float m_drag;          // 0x18C 1 - drag
    float* m_speedOverLife;          // 0x190 emitter tables over the particle's life (50 entries)
    float* m_weightOverLife;         // 0x194
    unsigned int* m_colourOverLife;  // 0x198
    float* m_alphaOverLife;          // 0x19C
    tShader** m_shader;              // 0x1A0 &emitter->m_shader
    tGenerator** m_generator;        // 0x1A4 &emitter->m_generator
};

// vtable 0x80257524, size 0x1DC
class tSpriteEmitterInstance : public tPointEmitterInstance {
public:
    tSpriteEmitterInstance(tSpriteEmitter* emitter, int unk); // 0x8018CEB0
    virtual ~tSpriteEmitterInstance();                     // 0x08 0x8018CFEC
    virtual void SetParameter(int param, float value);     // 0x14 0x8018D0A8
    virtual float GetParameter(int param);                 // 0x18 0x8018D108
    virtual void UpdateEmitter(float dt);                  // 0x20 0x8018D19C
    virtual void UpdateParticles(float dt);                // 0x24 0x8018D648
    virtual void DisplayParticles();                       // 0x34 0x8018D820
    virtual void UpdateParticle(tParticle* particle, int index, float dt); // 0x3C 0x8018D588
    virtual void InitParticle(tParticle* particle);        // 0x40 0x8018D360

    float m_sizeScale;     // 0x1A8 parameter 6 (stored * 0.01? see the .cpp)
    float m_spinScale;     // 0x1AC parameter 7
    float m_size;          // 0x1B0
    float m_sizeVar;       // 0x1B4
    float m_spin;          // 0x1B8
    float m_spinVar;       // 0x1BC
    float* m_sizeOverLife; // 0x1C0
    float* m_spinOverLife; // 0x1C4
    float* m_frameUVs;     // 0x1C8 texture frame uv table (u, v per frame)
    int* m_numFrames;      // 0x1CC
    int* m_frameRate;      // 0x1D0
    int* m_rotationMode;   // 0x1D4 0 fixed, 1 random, 2 along motion
    float* m_rotation;     // 0x1D8
};

#endif
