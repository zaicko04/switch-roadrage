// UNIT-NOTE: the tParticleForce TU: .text 0x801863E0-0x80188520 (__sinit 0x801884E4, .ctors
// 0x801FC574), .data 0x80257118-0x80257478 (falloff tables 0x80257118-0x80257258, RTTI, vtables
// tParticlePlaneForce 0x80257368, tParticlePointForce 0x802573B0, tParticleForce 0x802573F8),
// .sdata 0x802A6BC0-0x802A6BD8 (constant falloff table + table sizes), .sdata2 0x802ABB68-0x802ABB90,
// .bss 0x8029BB00 (0x24), .sbss 0x802A9988.
#define RMT_VECTOR_ASSIGN
#include "pure3d/tParticleForce.h"
#include "pure3d/tEntityStore.h"
#include "pure3d/tContext.h"
#include "radmath/radmath.hpp"

#pragma fp_contract off

// The real p3d context accessor keeps the context in a local (one extra frame slot).
inline tContext* p3dCtx() {
    tContext* context = p3dContext();
    return context;
}

// Header statics every pure3d/game TU constructs (see game/VehicleDB.cpp).
struct UnkHandle {
    UnkHandle() : m_id(-1) {}
    int m_id;
};
static rmt::Vector s_unkVector0(0.0f, 1.0f, 0.0f);
static UnkHandle s_unkHandle;
static rmt::Vector s_unkVector1(0.0f, 0.0f, 0.0f), s_unkVector2(0.0f, 0.0f, 0.0f);

// Falloff tables, indexed by distance / radius: linear (32 entries), then quadratic, cubic and
// quartic (16 entries each).
static float s_falloffTables[80] = {
    1.0f, 0.96875f, 0.9375f, 0.90625f, 0.875f, 0.84375f, 0.8125f, 0.78125f,
    0.75f, 0.71875f, 0.6875f, 0.65625f, 0.625f, 0.59375f, 0.5625f, 0.53125f,
    0.5f, 0.46875f, 0.4375f, 0.40625f, 0.375f, 0.34375f, 0.3125f, 0.28125f,
    0.25f, 0.21875f, 0.1875f, 0.15625f, 0.125f, 0.09375f, 0.0625f, 0.03125f,
    1.0f, 0.878906f, 0.765625f, 0.660156f, 0.5625f, 0.472656f, 0.390625f, 0.316406f,
    0.25f, 0.191406f, 0.140625f, 0.097656f, 0.0625f, 0.035156f, 0.015625f, 0.003906f,
    1.0f, 0.823975f, 0.669922f, 0.536377f, 0.421875f, 0.324951f, 0.244141f, 0.177979f,
    0.125f, 0.08374f, 0.052734f, 0.030518f, 0.015625f, 0.006592f, 0.001953f, 0.000244f,
    1.0f, 0.772476f, 0.586182f, 0.435806f, 0.316406f, 0.223404f, 0.152588f, 0.100113f,
    0.0625f, 0.036636f, 0.019775f, 0.009537f, 0.003906f, 0.001236f, 0.000244f, 1.5e-05f,
};
static float s_constantFalloff[1] = {1.0f};
static int s_constantFalloffSize = 1;
static int s_linearFalloffSize = 32;
static int s_quadraticFalloffSize = 16;
static int s_cubicFalloffSize = 16;
static int s_quarticFalloffSize = 16;

// 0x801863E0
tParticleForce::tParticleForce()
    : m_dirty(true), m_frame(0.0f), m_frameTime(33.3f), m_numFrames(0.0f), m_cycle(false),
      m_enabled(true) {
    m_transform.Identity();
    m_parent.Identity();
}

// 0x80186474
tParticleForce::~tParticleForce() {}

// 0x801864F8
void tParticleForce::SetParameter(int index, float value) {}

// 0x801864FC
float tParticleForce::GetParameter(int index) { return 0.0f; }

// 0x80186504
void tParticleForce::SetFrame(float frame) { m_frame = frame; }

// 0x8018650C
float tParticleForce::GetFrame() { return m_frame; }

// 0x80186514
void tParticleForce::Reset() {
    m_frame = 0.0f;
    Update(0);
}

// 0x8018654C
void tParticleForce::Advance(float deltaTime) { m_frame += deltaTime / m_frameTime; }

// 0x80186564
void tParticleForce::Update(rmt::Matrix* parent) {
    if (m_cycle && m_frame >= m_numFrames) {
        while (m_frame >= m_numFrames) {
            m_frame -= m_numFrames;
        }
    }
    if (parent) {
        m_parent = *parent;
    } else {
        m_parent = *p3dCtx()->GetWorldViewMatrix();
    }
    m_dirty = false;
}

// 0x801866F0
void tParticleForce::Apply(tParticleArray* particles, float deltaTime) {}

// 0x801866F4
void tParticleForce::Display() {
    if (m_dirty) {
        Update(0);
    }
    m_dirty = true;
}

// 0x80186748
bool tParticleForce::LastFrameReached() {
    if (!m_cycle && m_frame > m_numFrames) {
        return true;
    }
    return false;
}

// 0x80186774
tParticlePointForce::tParticlePointForce()
    : m_magnitude(1.0f), m_radius(1.0f), m_falloff(0), m_falloffTable(s_constantFalloff),
      m_falloffTableSize(s_constantFalloffSize), m_currentRadius(0.0f), m_currentMagnitude(1.0f),
      m_radiusCurve(0), m_magnitudeCurve(0) {}

// 0x80186858
tParticlePointForce::~tParticlePointForce() {
    delete m_radiusCurve;
    delete m_magnitudeCurve;
}

// 0x80186908
void tParticlePointForce::SetParameter(int index, float value) {
    switch (index) {
    case 0:
        m_magnitude = value;
        break;
    case 1:
        if (value >= 0.0f) {
            m_radius = value;
        }
        break;
    }
}

// 0x8018693C
float tParticlePointForce::GetParameter(int index) {
    switch (index) {
    case 0:
        return m_magnitude;
    case 1:
        return m_radius;
    }
    return tParticlePointForce::GetParameter(index);
}

// 0x801869FC
void tParticlePointForce::SetFalloff(int type) {
    m_falloff = type;
    switch (m_falloff) {
    case 0:
        m_falloffTable = s_constantFalloff;
        m_falloffTableSize = s_constantFalloffSize;
        break;
    case 1:
        m_falloffTable = s_falloffTables;
        m_falloffTableSize = s_linearFalloffSize;
        break;
    case 2:
        m_falloffTable = s_falloffTables + 32;
        m_falloffTableSize = s_quadraticFalloffSize;
        break;
    case 3:
        m_falloffTable = s_falloffTables + 48;
        m_falloffTableSize = s_cubicFalloffSize;
        break;
    case 4:
        m_falloffTable = s_falloffTables + 64;
        m_falloffTableSize = s_quarticFalloffSize;
        break;
    }
}

// 0x80186A98
void tParticlePointForce::Update(rmt::Matrix* parent) {
    tParticleForce::Update(parent);
    m_currentRadius = m_radius * m_radiusCurve->GetValue(m_frame);
    m_currentMagnitude = m_magnitude * m_magnitudeCurve->GetValue(m_frame);
}

// 0x80186C54
// NONMATCHING: the target calls rmt::Matrix(), the Matrix copy ctor (weak 0x80186FCC) and Vector::Set out of line (no inlining in this one function; no pragma reproduces it) and copies Mult's returned reference
void tParticlePointForce::Apply(tParticleArray* particles, float deltaTime) {
    if (!m_enabled) {
        return;
    }
    int count = particles->m_numAlive;
    tParticle** p = particles->m_alive;
    rmt::Matrix t;
    t.Mult(m_transform, m_parent);
    rmt::Matrix world = rmt::Matrix(t);
    rmt::Vector centre;
    centre.Set(world.m[3][0], world.m[3][1], world.m[3][2]);
    if (m_currentRadius == 0.0f) {
        return;
    }
    if (m_currentRadius < 0.0f) {
        for (int i = 0; i < count; i++) {
            float s = deltaTime * (m_currentMagnitude * (*p)->m_unkC);
            float dx = (centre.x - (*p)->m_position.x) * s;
            float dy = (centre.y - (*p)->m_position.y) * s;
            float dz = (centre.z - (*p)->m_position.z) * s;
            (*p)->m_unk1C.x += dx;
            (*p)->m_unk1C.y += dy;
            (*p)->m_unk1C.z += dz;
            p++;
        }
    } else {
        float radius2 = m_currentRadius * m_currentRadius;
        float scale = (float)m_falloffTableSize - 1.0f;
        for (int i = 0; i < count; i++) {
            tParticle* q = *p;
            float dx = centre.x - q->m_position.x;
            float dy = centre.y - q->m_position.y;
            float dz = centre.z - q->m_position.z;
            float d2 = dx * dx + dy * dy + dz * dz;
            if (d2 < radius2) {
                int index = (int)(scale * (d2 / radius2));
                float s = deltaTime * (q->m_unkC * (m_currentMagnitude * m_falloffTable[index]));
                q->m_unk1C.x += dx * s;
                (*p)->m_unk1C.y += dy * s;
                (*p)->m_unk1C.z += dz * s;
            }
            p++;
        }
    }
}

// weak rmt::Matrix copy ctor, emitted for Apply
// @rename 0x80186FCC __ct__Q23rmt6MatrixFRCQ23rmt6Matrix

// 0x80187050
tParticlePlaneForce::tParticlePlaneForce()
    : m_unkD0(true), m_width(0.5f), m_height(0.5f) {
    m_plane.normal.x = 0.0f;
    m_plane.normal.y = 1.0f;
    m_plane.normal.z = 0.0f;
    m_plane.d = 0.0f;
    m_widthCurve = 0;
    m_heightCurve = 0;
    m_edges[0].normal.x = -1.0f;
    m_edges[0].normal.y = 0.0f;
    m_edges[0].normal.z = 0.0f;
    m_edges[0].d = 0.5f;
    m_edges[1].normal.x = 0.0f;
    m_edges[1].normal.y = 0.0f;
    m_edges[1].normal.z = -1.0f;
    m_edges[1].d = 0.5f;
    m_edges[2].normal.x = 1.0f;
    m_edges[2].normal.y = 0.0f;
    m_edges[2].normal.z = 0.0f;
    m_edges[2].d = 0.5f;
    m_edges[3].normal.x = 0.0f;
    m_edges[3].normal.y = 0.0f;
    m_edges[3].normal.z = 1.0f;
    m_edges[3].d = 0.5f;
}

// @rename 0x80187178 __ct__6tPlaneFv

// 0x8018717C
tParticlePlaneForce::~tParticlePlaneForce() {
    delete m_widthCurve;
    delete m_heightCurve;
}

inline void tParticlePlaneForce::UpdateInfinite(rmt::Matrix* parent) {
    tParticlePointForce::Update(parent);
    rmt::Matrix t;
    rmt::Matrix m = t.Mult(m_transform, m_parent);
    rmt::Vector a(-0.5f, 0.0f, -0.5f);
    rmt::Vector b(-0.5f, 0.0f, 0.5f);
    rmt::Vector c(0.5f, 0.0f, -0.5f);
    m_plane = fn_801888D4(m, a, b, c);
}

// 0x80187248
// NONMATCHING: stack layout only (frame 0x4a8 vs 0x428; the plane temporaries sit 0x80 higher)
void tParticlePlaneForce::UpdateBounded(rmt::Matrix* parent) {
    UpdateInfinite(parent);
    m_width = m_widthCurve->GetValue(m_frame);
    m_height = m_heightCurve->GetValue(m_frame);
    rmt::Matrix t;
    rmt::Matrix m = t.Mult(m_transform, m_parent);
    rmt::Vector a, b, c;

    a.Set(m_width, 0.0f, -m_height);
    b.Set(m_width, 0.0f, m_height);
    c.Set(m_width, m_currentRadius, -m_height);
    m_edges[0] = fn_801888D4(m, a, b, c);

    a.Set(m_width, 0.0f, m_height);
    b.Set(-m_width, 0.0f, m_height);
    c.Set(m_width, m_currentRadius, m_height);
    m_edges[1] = fn_801888D4(m, a, b, c);

    a.Set(-m_width, 0.0f, m_height);
    b.Set(-m_width, 0.0f, -m_height);
    c.Set(-m_width, m_currentRadius, m_height);
    m_edges[2] = fn_801888D4(m, a, b, c);

    a.Set(-m_width, 0.0f, -m_height);
    b.Set(m_width, 0.0f, -m_height);
    c.Set(-m_width, m_currentRadius, -m_height);
    m_edges[3] = fn_801888D4(m, a, b, c);
}

// 0x801879FC
// NONMATCHING: stack layout only (a 0x40 frame gap after the vectors)
void tParticlePlaneForce::Update(rmt::Matrix* parent) {
    if (m_unkD0) {
        UpdateInfinite(parent);
    } else {
        UpdateBounded(parent);
    }
}

// 0x80187C34
// NONMATCHING: frame 0x40 vs 0x28 only (int conversion slot offset)
void tParticlePlaneForce::ApplyInfinite(tParticleArray* particles, float deltaTime) {
    int count = particles->m_numAlive;
    tParticle** p = particles->m_alive;
    if (m_currentRadius == 0.0f) {
        return;
    }
    if (m_currentRadius < 0.0f) {
        for (int i = 0; i < count; i++) {
            float s = -(deltaTime * (m_currentMagnitude * p[i]->m_unkC));
            p[i]->m_unk1C.x += s * m_plane.normal.x;
            p[i]->m_unk1C.y += s * m_plane.normal.y;
            p[i]->m_unk1C.z += s * m_plane.normal.z;
        }
    } else {
        float scale = (float)m_falloffTableSize - 1.0f;
        for (int i = 0; i < count; i++) {
            tParticle* q = *p;
            float dist = m_plane.d + m_plane.normal.DotProduct(q->m_position);
            if (dist <= m_currentRadius && dist > 0.0f) {
                int index = (int)(scale * (dist / m_currentRadius));
                float s =
                    -(deltaTime * (q->m_unkC * (m_currentMagnitude * m_falloffTable[index])));
                q->m_unk1C.x += s * m_plane.normal.x;
                (*p)->m_unk1C.y += s * m_plane.normal.y;
                (*p)->m_unk1C.z += s * m_plane.normal.z;
            }
            p++;
        }
    }
}

// 0x8018810C
// NONMATCHING: frame 0x40 vs 0x30 only (int conversion slot offset)
void tParticlePlaneForce::ApplyBounded(tParticleArray* particles, float deltaTime) {
    int count = particles->m_numAlive;
    tParticle** p = particles->m_alive;
    if (m_currentRadius == 0.0f) {
        return;
    }
    if (m_currentRadius < 0.0f) {
        for (int i = 0; i < count; i++) {
            tParticle* q = *p;
            bool inside = true;
            for (int j = 0; j < 4; j++) {
                if (m_edges[j].d + m_edges[j].normal.DotProduct(q->m_position) < 0.0f) {
                    inside = false;
                    break;
                }
            }
            if (inside) {
                float s = -(deltaTime * (m_currentMagnitude * q->m_unkC));
                q->m_unk1C.x += s * m_plane.normal.x;
                (*p)->m_unk1C.y += s * m_plane.normal.y;
                (*p)->m_unk1C.z += s * m_plane.normal.z;
            }
            p++;
        }
    } else {
        float scale = (float)m_falloffTableSize - 1.0f;
        for (int i = 0; i < count; i++) {
            tParticle* q = *p;
            float dist = m_plane.d + m_plane.normal.DotProduct(q->m_position);
            if (dist <= m_currentRadius && dist > 0.0f) {
                bool inside = true;
                for (int j = 0; j < 4; j++) {
                    if (m_edges[j].d + m_edges[j].normal.DotProduct(q->m_position) < 0.0f) {
                        inside = false;
                        break;
                    }
                }
                if (inside) {
                    int index = (int)(scale * (dist / m_currentRadius));
                    float s = -(deltaTime *
                                (q->m_unkC * (m_currentMagnitude * m_falloffTable[index])));
                    q->m_unk1C.x += s * m_plane.normal.x;
                    (*p)->m_unk1C.y += s * m_plane.normal.y;
                    (*p)->m_unk1C.z += s * m_plane.normal.z;
                }
            }
            p++;
        }
    }
}

// 0x8018849C
void tParticlePlaneForce::Apply(tParticleArray* particles, float deltaTime) {
    if (m_enabled) {
        if (m_unkD0) {
            ApplyInfinite(particles, deltaTime);
        } else {
            ApplyBounded(particles, deltaTime);
        }
    }
}

// 0x801884DC
void tParticleForce::SetVisible(bool enabled) { m_enabled = enabled; }

// @rename 0x801884E4 __sinit_tParticleForce_cpp
