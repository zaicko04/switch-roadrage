// UNIT-NOTE: the particle generator TU (tGeneratorCurve, tGenerator, tPointGenerator,
// tPlaneGenerator, tSphereGenerator): .text 0x8017F178-0x80180530 (__sinit 0x801804F4, .ctors
// 0x801FC564), .data 0x80256750-0x80256890, .sdata2 0x802ABB10-0x802ABB30, .bss 0x8029BA60
// (0x28), .sbss 0x802A9968.
#include "pure3d/tGenerator.h"
#include "pure3d/tEmitterInstance.h"
#include "radmath/matrix.hpp"
#include "radmath/random.hpp"

#pragma fp_contract off

extern "C" void* memcpy(void* dst, const void* src, unsigned long n);

// TODO(header): p3d temporary heap (see tChannel.h)
#include "pure3d/utility.h"
// end TODO(header)

// pure3d particle utility (pure3d/tParticleUtil.cpp): random value in [centre - spread, centre + spread]
extern "C" float fn_80188520(float centre, float spread);

// radmath library functions called here (src/radcore/radmath); names from behaviour
// @rename 0x801A35A8 __ct__Q23rmt10RandomizerFUi
// @rename 0x801A35D8 __dt__Q23rmt10RandomizerFv
// @rename 0x801A3688 Float__Q23rmt10RandomizerFv
// @rename 0x801A3A50 SphericalToCartesian__3rmtFfffPfPfPf


inline float Max(float a, float b) {
    return a >= b ? a : b;
}

// Header statics every pure3d/game TU constructs (see game/VehicleDB.cpp).
struct UnkHandle {
    UnkHandle() : m_id(-1) {}
    int m_id;
    int m_unk4;
};
static rmt::Vector s_unkVector0(0.0f, 1.0f, 0.0f);
static UnkHandle s_unkHandle;
static rmt::Vector s_unkVector1(0.0f, 0.0f, 0.0f), s_unkVector2(0.0f, 0.0f, 0.0f);

// 0x8017F178
tGeneratorCurve::tGeneratorCurve(bool tempHeap)
    : m_tempHeap(tempHeap), m_numKeys(0), m_frames(0), m_values(0) {}

// 0x8017F190
tGeneratorCurve::tGeneratorCurve(int count, bool tempHeap) : m_tempHeap(tempHeap), m_numKeys(count) {
    if (tempHeap) {
        m_frames = (int*)fn_801634D8(m_numKeys * 4);
        m_values = (float*)fn_801634D8(m_numKeys * 4);
    } else {
        m_frames = new int[m_numKeys];
        m_values = new float[m_numKeys];
    }
}

// 0x8017F210
tGeneratorCurve::tGeneratorCurve(const tGeneratorCurve* src, bool tempHeap) {
    if (src) {
        m_numKeys = src->m_numKeys;
        m_tempHeap = tempHeap;
        if (tempHeap) {
            m_frames = (int*)fn_801634D8(m_numKeys * 4);
            m_values = (float*)fn_801634D8(m_numKeys * 4);
        } else {
            m_frames = new int[m_numKeys];
            m_values = new float[m_numKeys];
        }
        memcpy(m_frames, src->m_frames, m_numKeys * 4);
        memcpy(m_values, src->m_values, m_numKeys * 4);
    } else {
        // (a temporary, not a delegated constructor: *this stays uninitialised)
        tGeneratorCurve(false);
    }
}

#pragma dont_inline on
// 0x8017F2F0
void tGeneratorCurve::SetKey(int index, int frame, float value) {
    if (index < m_numKeys && index >= 0) {
        m_frames[index] = frame;
        m_values[index] = value;
    }
}

// 0x8017F31C
void tGeneratorCurve::SetNumKeys(int count) {
    m_numKeys = count;
}

// 0x8017F324
void tGeneratorCurve::SetFrames(int* frames) {
    if (m_tempHeap) {
        fn_80163500(m_frames);
    } else {
        delete[] m_frames;
    }
    m_frames = frames;
}

// 0x8017F37C
void tGeneratorCurve::SetValues(float* values) {
    if (m_tempHeap) {
        fn_80163500(m_values);
    } else {
        delete[] m_values;
    }
    m_values = values;
}

// 0x8017F3D4
// NONMATCHING: the two int->float conversion slots are swapped (frames[prev] at 0x30 vs 0x28,
// the range at 0x28 vs 0x30) and the final lerp's float registers rotate; frame size matches
float tGeneratorCurve::GetValue(float frame) {
    if (m_numKeys <= 1 || frame <= m_frames[0]) {
        return m_values[0];
    }
    int last = m_numKeys - 1;
    if (frame >= m_frames[last]) {
        return m_values[last];
    }
    int i;
    for (i = 0; i < m_numKeys && m_frames[i] < frame; i++) {
    }
    int prev = i - 1;
    int f0 = m_frames[prev];
    int irange = m_frames[i] - f0;
    float range = irange;
    float v0 = m_values[prev];
    float v1 = m_values[i];
    float ff0 = f0;
    return (v1 - v0) * ((frame - ff0) / range) + v0;
}

// 0x8017F504
float tGeneratorCurve::GetMaxValue() {
    float max = 0.0f;
    for (int i = 0; i < m_numKeys; i++) {
        if (m_values[i] > max) {
            max = m_values[i];
        }
    }
    return max;
}

// 0x8017F53C
tGeneratorCurve::~tGeneratorCurve() {
    if (m_tempHeap) {
        fn_80163500(m_frames);
        fn_80163500(m_values);
    } else {
        delete[] m_frames;
        delete[] m_values;
    }
}

#pragma dont_inline reset

// 0x8017F5B8
tPointGenerator::tPointGenerator()
    : m_thetaSpread(0.0f), m_phiSpread(0.0f), m_distance(0.0f), m_thetaSpreadCurve(0),
      m_phiSpreadCurve(0), m_distanceCurve(0) {
    rmt::CartesianToSpherical(0.0f, 1.0f, 0.0f, &m_radius, &m_theta, &m_phi);
}

// 0x8017F648
tGenerator::~tGenerator() {}

// 0x8017F6AC
tPointGenerator::~tPointGenerator() {
    delete m_thetaSpreadCurve;
    delete m_phiSpreadCurve;
    delete m_distanceCurve;
}

// 0x8017F748
void tPointGenerator::SetFrame(float frame) {
    m_frame = frame;
    m_thetaSpread = m_thetaSpreadCurve->GetValue(m_frame);
    m_phiSpread = m_phiSpreadCurve->GetValue(m_frame);
    m_distance = m_distanceCurve->GetValue(m_frame);
}

// 0x8017F7A4
void tPointGenerator::GenerateDirection(tEmitterInstance* emitter, tParticle* particle) {
    float theta = fn_80188520(m_theta, m_thetaSpread);
    float phi = fn_80188520(m_phi, m_phiSpread);
    rmt::SphericalToCartesian(m_radius, theta, phi, &particle->m_direction.x, &particle->m_direction.y,
                &particle->m_direction.z);
}

// 0x8017F820
void tPointGenerator::Generate(tEmitterInstance* emitter, tParticle* particle) {
    GenerateDirection(emitter, particle);
    particle->m_direction.Normalize();
    float distance = Max(fn_80188520(0.0f, m_distance), 0.0f);
    particle->m_position.Scale(particle->m_direction, distance);
}



// 0x8017F8B4
void tPointGenerator::GenerateWorld(tEmitterInstance* emitter, tParticle* particle) {
    GenerateDirection(emitter, particle);
    rmt::Matrix world = emitter->GetWorldMatrix();
    particle->m_direction.Rotate(world);
    particle->m_direction.Normalize();
    float distance = Max(fn_80188520(0.0f, m_distance), 0.0f);
    particle->m_position.x = world.m[3][0] + particle->m_direction.x * distance;
    particle->m_position.y = world.m[3][1] + particle->m_direction.y * distance;
    particle->m_position.z = world.m[3][2] + particle->m_direction.z * distance;
}

// 0x8017FA14
rmt::Matrix& MultMatrix(rmt::Matrix& a, const rmt::Matrix& b) {
    rmt::Matrix t;
    t.Mult(a, b);
    a = t;
    return a;
}

// 0x8017FAD0
tPlaneGenerator::tPlaneGenerator()
    : m_thetaSpread(0.0f), m_phiSpread(0.0f), m_distance(0.0f), m_axisU(1.0f, 0.0f, 0.0f),
      m_axisV(0.0f, 0.0f, 1.0f), m_offset(-0.5f, 0.0f, -0.5f), m_widthCurve(0), m_heightCurve(0),
      m_thetaSpreadCurve(0), m_phiSpreadCurve(0), m_distanceCurve(0) {
    float x = 0.0f, z = 0.0f;
    rmt::CartesianToSpherical(x, 1.0f, z, &m_radius, &m_theta, &m_phi);
    m_random = new rmt::Randomizer;
}

// 0x8017FBB4
tPlaneGenerator::~tPlaneGenerator() {
    delete m_widthCurve;
    delete m_heightCurve;
    delete m_thetaSpreadCurve;
    delete m_phiSpreadCurve;
    delete m_distanceCurve;
    delete m_random;
}

// 0x8017FC74
void tPlaneGenerator::SetFrame(float frame) {
    m_frame = frame;
    m_axisU.x = m_widthCurve->GetValue(m_frame);
    m_axisV.z = m_heightCurve->GetValue(m_frame);
    m_offset.Add(m_axisU, m_axisV);
    m_offset.Scale(-0.5f);
    m_thetaSpread = m_thetaSpreadCurve->GetValue(m_frame);
    m_phiSpread = m_phiSpreadCurve->GetValue(m_frame);
    m_distance = m_distanceCurve->GetValue(m_frame);
}

// 0x8017FD48
void tPlaneGenerator::GenerateDirection(tEmitterInstance* emitter, tParticle* particle) {
    rmt::Vector a;
    a.Scale(m_axisU, m_random->Float());
    rmt::Vector b;
    b.Scale(m_axisV, m_random->Float());
    particle->m_position.Add(a, b);
    rmt::Vector unused; // never touched; the target frame has room for one more Vector (0x60 vs 0x50)
    particle->m_position.Add(m_offset);
    float theta = fn_80188520(m_theta, m_thetaSpread);
    float phi = fn_80188520(m_phi, m_phiSpread);
    rmt::SphericalToCartesian(m_radius, theta, phi, &particle->m_direction.x, &particle->m_direction.y,
                &particle->m_direction.z);
}

// 0x8017FE5C
void tPlaneGenerator::Generate(tEmitterInstance* emitter, tParticle* particle) {
    GenerateDirection(emitter, particle);
    particle->m_direction.Normalize();
    float distance = Max(fn_80188520(0.0f, m_distance), 0.0f);
    particle->m_position.ScaleAdd(particle->m_position, distance, particle->m_direction);
}

// 0x8017FF08
void tPlaneGenerator::GenerateWorld(tEmitterInstance* emitter, tParticle* particle) {
    GenerateDirection(emitter, particle);
    rmt::Matrix world = emitter->GetWorldMatrix();
    particle->m_direction.Rotate(world);
    particle->m_direction.Normalize();
    rmt::Vector pos;
    pos.x = world.m[3][0] + (world.m[2][0] * particle->m_position.z + (world.m[0][0] * particle->m_position.x + world.m[1][0] * particle->m_position.y));
    pos.y = world.m[3][1] + (world.m[2][1] * particle->m_position.z + (world.m[0][1] * particle->m_position.x + world.m[1][1] * particle->m_position.y));
    pos.z = world.m[3][2] + (world.m[2][2] * particle->m_position.z + (world.m[0][2] * particle->m_position.x + world.m[1][2] * particle->m_position.y));
    float distance = Max(fn_80188520(0.0f, m_distance), 0.0f);
    particle->m_position.x = pos.x + particle->m_direction.x * distance;
    particle->m_position.y = pos.y + particle->m_direction.y * distance;
    particle->m_position.z = pos.z + particle->m_direction.z * distance;

}

// 0x801800F8
tSphereGenerator::tSphereGenerator() : m_radius(1.0f), m_distance(0.0f), m_radiusCurve(0), m_distanceCurve(0) {}

// 0x80180164
tSphereGenerator::~tSphereGenerator() {
    delete m_radiusCurve;
    delete m_distanceCurve;
}

// 0x801801F4
void tSphereGenerator::SetFrame(float frame) {
    m_frame = frame;
    m_radius = m_radiusCurve->GetValue(m_frame);
    m_distance = m_distanceCurve->GetValue(m_frame);
}

// 0x80180240
void tSphereGenerator::GenerateDirection(tEmitterInstance* emitter, tParticle* particle) {
    float theta = fn_80188520(0.0f, 3.1415927f);
    float phi = fn_80188520(0.0f, 3.1415927f);
    rmt::SphericalToCartesian(m_radius, theta, phi, &particle->m_position.x, &particle->m_position.y,
                &particle->m_position.z);
    particle->m_direction.x = particle->m_position.x;
    particle->m_direction.y = particle->m_position.y;
    particle->m_direction.z = particle->m_position.z;
    particle->m_direction.Normalize();
}

// 0x801802DC
void tSphereGenerator::Generate(tEmitterInstance* emitter, tParticle* particle) {
    GenerateDirection(emitter, particle);
    float distance = Max(fn_80188520(0.0f, m_distance), 0.0f);
    particle->m_position.ScaleAdd(particle->m_position, distance, particle->m_direction);
}

// 0x80180380
void tSphereGenerator::GenerateWorld(tEmitterInstance* emitter, tParticle* particle) {
    GenerateDirection(emitter, particle);
    rmt::Matrix world = emitter->GetWorldMatrix();
    float distance = Max(fn_80188520(0.0f, m_distance), 0.0f);
    particle->m_position.x += world.m[3][0] + particle->m_direction.x * distance;
    particle->m_position.y += world.m[3][1] + particle->m_direction.y * distance;
    particle->m_position.z += world.m[3][2] + particle->m_direction.z * distance;
}

// @rename 0x801804E4 GetFrame__10tGeneratorFv
// @rename 0x801804EC SetFrame__10tGeneratorFf
// @rename 0x801804F4 __sinit_tGenerator_cpp
