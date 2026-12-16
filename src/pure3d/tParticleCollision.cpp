// UNIT-NOTE: the particle collision TU (tParticleCollision, tParticlePlaneCollision): .text
// 0x8018E1B0-0x8018FC1C (__sinit 0x8018FBE0, .ctors 0x801FC580), .data ~0x80257780-0x80257908,
// .sdata2 0x802ABBE8-.
#define RMT_VECTOR_ASSIGN
#include "pure3d/tParticlePlaneCollision.h"
#include "pure3d/tEntityStore.h"
#include "pure3d/tContext.h"
#include "radmath/radmath.hpp"

#pragma fp_contract off

// Header statics every pure3d/game TU constructs (see game/VehicleDB.cpp).
struct UnkHandle {
    UnkHandle() : m_id(-1) {}
    int m_id;
    int m_unk4;
};
static rmt::Vector s_unkVector0(0.0f, 1.0f, 0.0f);
static UnkHandle s_unkHandle;
static rmt::Vector s_unkVector1(0.0f, 0.0f, 0.0f), s_unkVector2(0.0f, 0.0f, 0.0f);

// 0x8018E1B0
tParticleCollision::tParticleCollision() : m_dirty(true), m_enabled(true), m_type(0) {
    m_transform.Identity();
    m_parent.Identity();
}

// 0x8018E230
tParticleCollision::~tParticleCollision() {}

// 0x8018E2B4
// NONMATCHING: stack frame 0x18 vs target 0x20 (8 bytes); code identical
void tParticleCollision::Update(rmt::Matrix* parent) {
    if (parent) {
        m_parent = *parent;
    } else {
        m_parent = *tPlatform::Get()->m_context->GetWorldViewMatrix();
    }
    m_dirty = false;
}

// 0x8018E3FC
void tParticleCollision::Collide(tParticleArray* particles, float dt) {}

// 0x8018E400
void tParticleCollision::Display() {
    if (m_dirty) {
        Update(0);
        m_dirty = true;
    }
}

// 0x8018E454
tParticlePlaneCollision::tParticlePlaneCollision()
    : m_infinite(true), m_width(0.5f), m_height(0.5f), m_unkA4(1.0f), m_unkA8(0.0f) {
    m_plane.normal.x = 0.0f;
    m_plane.normal.y = 1.0f;
    m_plane.normal.z = 0.0f;
    m_plane.d = 0.0f;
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

// 0x8018E594
tParticlePlaneCollision::~tParticlePlaneCollision() {}

// 0x8018E628
// NONMATCHING: stack layout only: target keeps named locals low (declaration order) and the by-value argument copies high; ours the reverse
void tParticlePlaneCollision::UpdateBounded(rmt::Matrix* parent) {
    tParticleCollision::Update(parent);
    {
        rmt::Matrix t;
        rmt::Matrix m = t.Mult(m_transform, m_parent);
        rmt::Vector a(-0.5f, 0.0f, -0.5f);
        rmt::Vector b(-0.5f, 0.0f, 0.5f);
        rmt::Vector c(0.5f, 0.0f, -0.5f);
        m_plane = fn_801888D4(m, a, b, c);
    }
    rmt::Matrix t;
    rmt::Matrix m = t.Mult(m_transform, m_parent);
    rmt::Vector a, b, c;

    a.Set(m_width, 0.0f, -m_height);
    b.Set(m_width, 0.0f, m_height);
    c.Set(m_width, 1.0f, -m_height);
    m_edges[0] = fn_801888D4(m, a, b, c);

    a.Set(m_width, 0.0f, m_height);
    b.Set(-m_width, 0.0f, m_height);
    c.Set(m_width, 1.0f, m_height);
    m_edges[1] = fn_801888D4(m, a, b, c);

    a.Set(-m_width, 0.0f, m_height);
    b.Set(-m_width, 0.0f, -m_height);
    c.Set(-m_width, 1.0f, m_height);
    m_edges[2] = fn_801888D4(m, a, b, c);

    a.Set(-m_width, 0.0f, -m_height);
    b.Set(m_width, 0.0f, -m_height);
    c.Set(-m_width, 1.0f, -m_height);
    m_edges[3] = fn_801888D4(m, a, b, c);
}

// 0x8018EEA8
// NONMATCHING: stack layout only (as UpdateBounded); target frame 0x188 vs 0x140
void tParticlePlaneCollision::Update(rmt::Matrix* parent) {
    if (m_infinite) {
        tParticleCollision::Update(parent);
        rmt::Matrix t;
        rmt::Matrix m = t.Mult(m_transform, m_parent);
        rmt::Vector a(-0.5f, 0.0f, -0.5f);
        rmt::Vector b(-0.5f, 0.0f, 0.5f);
        rmt::Vector c(0.5f, 0.0f, -0.5f);
        m_plane = fn_801888D4(m, a, b, c);
    } else {
        UpdateBounded(parent);
    }
}

// 0x8018F1C8
// NONMATCHING: regalloc (this in r24 vs r31) and fp register choice; target frame 0xC8 vs 0xA0
void tParticlePlaneCollision::CollideInfinite(tParticleArray* particles) {
    int count = particles->m_numAlive;
    tParticle** p = particles->m_alive;
    switch (m_type) {
    case 0:
        for (int i = 0; i < count; i++) {
            tParticle* q = *p;
            float d1 = m_plane.d + m_plane.normal.DotProduct(q->m_position);
            float d0 = m_plane.d + m_plane.normal.DotProduct(q->m_unk4C);
            if (d1 <= q->m_unk14 && d0 >= -q->m_unk14) {
                q->m_age = 1.0f + q->m_life;
            }
            p++;
        }
        particles->Sort();
        break;
    case 1: {
        rmt::Vector n(m_plane.normal.x, m_plane.normal.y, m_plane.normal.z);
        n.Normalize();
        for (int i = 0; i < count; i++) {
            tParticle* q = *p;
            rmt::Vector& pos = q->m_position;
            rmt::Vector& prev = q->m_unk4C;
            float& radius = q->m_unk14;
            rmt::Vector& vel = q->m_unk1C;
            float d1 = m_plane.d + m_plane.normal.DotProduct(pos);
            float d0 = m_plane.d + m_plane.normal.DotProduct(prev);
            if (d1 <= radius && d0 >= -radius) {
                float vx = -vel.x;
                float vy = -vel.y;
                float vz = -vel.z;
                float speed = rmt::Sqrt(vx * vx + vy * vy + vz * vz);
                float nx, ny, nz, tx, ty, tz;
                if (speed > 0.0f) {
                    float dx = vx / speed;
                    float dy = vy / speed;
                    float dz = vz / speed;
                    float dp = dx * n.x + dy * n.y + dz * n.z;
                    ny = n.y * dp;
                    nz = n.z * dp;
                    nx = n.x * dp;
                    ty = ny - dy;
                    tz = nz - dz;
                    tx = nx - dx;
                } else {
                    nx = 0.0f;
                    ny = 0.0f;
                    nz = 0.0f;
                    tx = 0.0f;
                    ty = 0.0f;
                    tz = 0.0f;
                }
                if (rmt::Abs(d0) <= radius) {
                    float push = radius - d1;
                    pos.x = pos.x + push * n.x;
                    pos.y = pos.y + push * n.y;
                    pos.z = pos.z + push * n.z;
                    vel.x = speed * (tx * m_unkA8);
                    vel.y = speed * (ty * m_unkA8);
                    vel.z = speed * (tz * m_unkA8);
                } else if (d0 > radius) {
                    float t = (d0 - radius) / (d0 - d1);
                    float s = 1.0f - t;
                    pos.x = s * prev.x + t * pos.x;
                    pos.y = s * prev.y + t * pos.y;
                    pos.z = s * prev.z + t * pos.z;
                    vel.x = speed * (nx * m_unkA4 + tx * m_unkA8);
                    vel.y = speed * (ny * m_unkA4 + ty * m_unkA8);
                    vel.z = speed * (nz * m_unkA4 + tz * m_unkA8);
                }
            }
            p++;
        }
        break;
    }
    }
}

// 0x8018F5A8
// NONMATCHING: fp register choice and frame 0xC8 vs 0xA8; target keeps the radius in a register for the edge tests
void tParticlePlaneCollision::CollideBounded(tParticleArray* particles) {
    int count = particles->m_numAlive;
    tParticle** p = particles->m_alive;
    switch (m_type) {
    case 0:
        for (int i = 0; i < count; i++) {
            tParticle* q = *p;
            float d1 = m_plane.d + m_plane.normal.DotProduct(q->m_position);
            float d0 = m_plane.d + m_plane.normal.DotProduct(q->m_unk4C);
            if (d1 <= q->m_unk14 && d0 >= -q->m_unk14) {
                bool inside = true;
                for (int j = 0; j < 4; j++) {
                    if (m_edges[j].d + m_edges[j].normal.DotProduct(q->m_position) < 0.0f) {
                        inside = false;
                        break;
                    }
                }
                if (inside) {
                    q->m_age = 1.0f + q->m_life;
                }
            }
            p++;
        }
        particles->Sort();
        break;
    case 1: {
        rmt::Vector n(m_plane.normal.x, m_plane.normal.y, m_plane.normal.z);
        n.Normalize();
        for (int i = 0; i < count; i++) {
            tParticle* q = *p;
            rmt::Vector& pos = q->m_position;
            rmt::Vector& prev = q->m_unk4C;
            float& radius = q->m_unk14;
            rmt::Vector& vel = q->m_unk1C;
            float d1 = m_plane.d + m_plane.normal.DotProduct(pos);
            float d0 = m_plane.d + m_plane.normal.DotProduct(prev);
            if (d1 <= radius && d0 >= -radius) {
                bool inside = true;
                for (int j = 0; j < 4; j++) {
                    if (m_edges[j].d + m_edges[j].normal.DotProduct(pos) <= radius) {
                        inside = false;
                        break;
                    }
                }
                if (inside) {
                    float vx = -vel.x;
                    float vy = -vel.y;
                    float vz = -vel.z;
                    float speed = rmt::Sqrt(vx * vx + vy * vy + vz * vz);
                    float nx, ny, nz, tx, ty, tz;
                    if (speed > 0.0f) {
                        float dx = vx / speed;
                        float dy = vy / speed;
                        float dz = vz / speed;
                        float dp = dx * n.x + dy * n.y + dz * n.z;
                        ny = n.y * dp;
                        nz = n.z * dp;
                        nx = n.x * dp;
                        ty = ny - dy;
                        tz = nz - dz;
                        tx = nx - dx;
                    } else {
                        nx = 0.0f;
                        ny = 0.0f;
                        nz = 0.0f;
                        tx = 0.0f;
                        ty = 0.0f;
                        tz = 0.0f;
                    }
                    if (rmt::Abs(d0) <= radius) {
                        float push = radius - d1;
                        pos.x = pos.x + push * n.x;
                        pos.y = pos.y + push * n.y;
                        pos.z = pos.z + push * n.z;
                        vel.x = speed * (tx * m_unkA8);
                        vel.y = speed * (ty * m_unkA8);
                        vel.z = speed * (tz * m_unkA8);
                    } else if (d0 > radius) {
                        float t = (d0 - radius) / (d0 - d1);
                        float s = 1.0f - t;
                        pos.x = s * prev.x + t * pos.x;
                        pos.y = s * prev.y + t * pos.y;
                        pos.z = s * prev.z + t * pos.z;
                        vel.x = speed * (nx * m_unkA4 + tx * m_unkA8);
                        vel.y = speed * (ny * m_unkA4 + ty * m_unkA8);
                        vel.z = speed * (nz * m_unkA4 + tz * m_unkA8);
                    }
                }
            }
            p++;
        }
        break;
    }
    }
}

// 0x8018FB7C
void tParticlePlaneCollision::Collide(tParticleArray* particles, float dt) {
    if (m_enabled) {
        if (m_infinite) {
            CollideInfinite(particles);
        } else {
            CollideBounded(particles);
        }
    }
}

// 0x8018FBBC
void tParticleCollision::SetVisible(bool enabled) { m_enabled = enabled; }

// 0x8018FBC4
void tParticleCollision::SetFrame(float frame) {}

// 0x8018FBC8
float tParticleCollision::GetFrame() { return 0.0f; }

// 0x8018FBD0
void tParticleCollision::Advance(float deltaTime) {}

// 0x8018FBD4
void tParticleCollision::Reset() {}

// 0x8018FBD8
bool tParticleCollision::LastFrameReached() { return true; }

// @rename 0x8018FBE0 __sinit_tParticleCollision_cpp
