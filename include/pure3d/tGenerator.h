#ifndef PURE3D_TGENERATOR_H
#define PURE3D_TGENERATOR_H

// pure3d particle generators: give a newly emitted particle its start position and direction.
// Generator TU (src/pure3d/tGenerator.cpp): .text 0x8017F178-0x80180530
// (__sinit 0x801804F4, .ctors 0x801FC564), .data 0x80256750-0x80256890, .sdata2
// 0x802ABB10-0x802ABB30, .bss 0x8029BA60 (0x28), .sbss 0x802A9968.
//
// Every generator parameter is animated by a tGeneratorCurve evaluated in SetFrame().
// The (spherical) direction is r/theta/phi with a random spread around theta and phi.
#include "pure3d/tEntity.h"
#include "pure3d/tParticleArray.h"
#include "radmath/random.hpp"

class tEmitterInstance;

// Keyed piecewise-linear curve (class name guessed; no RTTI). Keys are integer frames.
// size 0x10
class tGeneratorCurve {
public:
    tGeneratorCurve(bool tempHeap);                                // 0x8017F178
    tGeneratorCurve(int count, bool tempHeap);                     // 0x8017F190
    tGeneratorCurve(const tGeneratorCurve* src, bool tempHeap);    // 0x8017F210
    void SetKey(int index, int frame, float value);                // 0x8017F2F0
    void SetNumKeys(int count);                                    // 0x8017F31C
    void SetFrames(int* frames);                                   // 0x8017F324 (takes ownership)
    void SetValues(float* values);                                 // 0x8017F37C (takes ownership)
    float GetValue(float frame);                                   // 0x8017F3D4
    float GetMaxValue();                                           // 0x8017F504 (max(0, values))
    ~tGeneratorCurve();                                            // 0x8017F53C

    bool m_tempHeap; // 0x0 arrays come from the p3d temporary heap (fn_801634D8), else new[]
    int m_numKeys;   // 0x4
    int* m_frames;   // 0x8
    float* m_values; // 0xC
};

// vtable 0x80256870, size 0x18
class tGenerator : public tEntity {
public:
    tGenerator() : m_frame(0.0f), m_unk14(0) {}
    virtual ~tGenerator();                                                         // 0x08 0x8017F648
    virtual void Generate(tEmitterInstance* emitter, tParticle* particle) = 0;     // 0x0C
    virtual void GenerateWorld(tEmitterInstance* emitter, tParticle* particle) = 0; // 0x10 through the emitter's matrices
    virtual float GetFrame() { return m_frame; }                                   // 0x14 0x801804E4 (weak)
    virtual void SetFrame(float frame) { m_frame = frame; }                        // 0x18 0x801804EC (weak)
    virtual void GenerateDirection(tEmitterInstance* emitter, tParticle* particle) = 0; // 0x1C

    float m_frame; // 0x10
    int m_unk14;   // 0x14
};

// vtable 0x80256850, size 0x40. Particles start at the emitter, moved out by a random distance
// along their direction.
class tPointGenerator : public tGenerator {
public:
    tPointGenerator();                                                         // 0x8017F5B8
    virtual ~tPointGenerator();                                                // 0x8017F6AC
    virtual void Generate(tEmitterInstance* emitter, tParticle* particle);      // 0x8017F820
    virtual void GenerateWorld(tEmitterInstance* emitter, tParticle* particle); // 0x8017F8B4
    virtual void SetFrame(float frame);                                        // 0x8017F748
    virtual void GenerateDirection(tEmitterInstance* emitter, tParticle* particle); // 0x8017F7A4

    float m_radius;                   // 0x18
    float m_theta;                    // 0x1C
    float m_phi;                      // 0x20
    float m_thetaSpread;              // 0x24
    float m_phiSpread;                // 0x28
    float m_distance;                 // 0x2C
    tGeneratorCurve* m_thetaSpreadCurve; // 0x30
    tGeneratorCurve* m_phiSpreadCurve;   // 0x34
    tGeneratorCurve* m_distanceCurve;    // 0x38
    int m_unk3C;                         // 0x3C not set by the ctor (loader news 0x40)
};

// vtable 0x80256804, size 0x70. Particles start on a parallelogram spanned by two axes, centred
// on the emitter.
class tPlaneGenerator : public tGenerator {
public:
    tPlaneGenerator();                                                         // 0x8017FAD0
    virtual ~tPlaneGenerator();                                                // 0x8017FBB4
    virtual void Generate(tEmitterInstance* emitter, tParticle* particle);      // 0x8017FE5C
    virtual void GenerateWorld(tEmitterInstance* emitter, tParticle* particle); // 0x8017FF08
    virtual void SetFrame(float frame);                                        // 0x8017FC74
    virtual void GenerateDirection(tEmitterInstance* emitter, tParticle* particle); // 0x8017FD48

    float m_radius;            // 0x18
    float m_theta;             // 0x1C
    float m_phi;               // 0x20
    float m_thetaSpread;       // 0x24
    float m_phiSpread;         // 0x28
    float m_distance;          // 0x2C
    rmt::Vector m_axisU;       // 0x30 (width, 0, 0)
    rmt::Vector m_axisV;       // 0x3C (0, 0, height)
    rmt::Vector m_offset;      // 0x48 -(U + V) / 2
    tGeneratorCurve* m_widthCurve;       // 0x54
    tGeneratorCurve* m_heightCurve;      // 0x58
    tGeneratorCurve* m_thetaSpreadCurve; // 0x5C
    tGeneratorCurve* m_phiSpreadCurve;   // 0x60
    tGeneratorCurve* m_distanceCurve;    // 0x64
    rmt::Randomizer* m_random; // 0x68
    int m_unk6C;               // 0x6C not set by the ctor (loader news 0x70)
};

// vtable 0x802567B8, size 0x28. Particles start on a sphere around the emitter, pointing out.
class tSphereGenerator : public tGenerator {
public:
    tSphereGenerator();                                                        // 0x801800F8
    virtual ~tSphereGenerator();                                               // 0x80180164
    virtual void Generate(tEmitterInstance* emitter, tParticle* particle);      // 0x801802DC
    virtual void GenerateWorld(tEmitterInstance* emitter, tParticle* particle); // 0x80180380
    virtual void SetFrame(float frame);                                        // 0x801801F4
    virtual void GenerateDirection(tEmitterInstance* emitter, tParticle* particle); // 0x80180240

    float m_radius;                   // 0x18
    float m_distance;                 // 0x1C
    tGeneratorCurve* m_radiusCurve;   // 0x20
    tGeneratorCurve* m_distanceCurve; // 0x24
};

#endif
