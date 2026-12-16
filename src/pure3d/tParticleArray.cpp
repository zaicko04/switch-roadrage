// UNIT-NOTE: the particle pool TU (tParticleArray, tPointParticleArray, tSpriteParticleArray and
// the particle dtors): .text 0x8017E85C-0x8017F178 (__sinit 0x8017F13C), .ctors 0x801FC560,
// .data 0x802565F8-0x80256750, .sdata2 0x802ABB08-0x802ABB10, .bss 0x8029BA38 (0x28),
// .sbss 0x802A9958-0x802A9968.
#include "pure3d/tParticleArray.h"

// Header statics every pure3d/game TU constructs (see game/VehicleDB.cpp). Here the handle is a
// single word: the pool counters follow it directly in .sbss.
struct UnkHandle {
    UnkHandle() : m_id(-1) {}
    int m_id;
};
static rmt::Vector s_unkVector0(0.0f, 1.0f, 0.0f);
static UnkHandle s_unkHandle;
static rmt::Vector s_unkVector1(0.0f, 0.0f, 0.0f), s_unkVector2(0.0f, 0.0f, 0.0f);

template <class T>
inline T Min(T a, T b) {
    return a < b ? a : b;
}

int tParticleArray::s_maxParticles;
int tParticleArray::s_numParticles;
#ifdef PORT
// SFXManager sets the budget and GameLoopInfo shows the count through their GameCube names
// (extern "C" lbl_802A995C / lbl_802A9960).
PORT_ALIAS("lbl_802A995C", "_ZN14tParticleArray14s_maxParticlesE");
PORT_ALIAS("lbl_802A9960", "_ZN14tParticleArray14s_numParticlesE");
#endif

// 0x8017E85C
tParticleArray::~tParticleArray() {
    delete[] m_alive;
    delete[] m_dead;
    s_numParticles -= m_maxCount;
}

// 0x8017E8E0
void tParticleArray::Update(float deltaTime) {
    for (int i = 0; i < m_numAlive; i++) {
        m_alive[i]->m_age += deltaTime;
    }
    Sort();
}

// 0x8017E934
void tParticleArray::Sort() {
    tParticle* p;
    int i;
    int numAlive = 0;
    for (i = 0; i < m_numAlive; i++) {
        p = m_alive[i];
        if (p->m_age <= p->m_life) {
            m_alive[numAlive] = p;
            numAlive++;
        } else {
            m_dead[m_numDead] = p;
            m_numDead++;
        }
    }
    m_numAlive = numAlive;
}

// 0x8017E9AC
tPointParticleArray::tPointParticleArray() : m_particles(0) {
    m_type = 0;
}

// 0x8017EA1C
tPointParticleArray::~tPointParticleArray() {
    delete[] m_particles;
}

// 0x8017EAC4
tPointParticle::~tPointParticle() {}

// 0x8017EB20
void tPointParticleArray::Allocate(int count) {
    Free();
    if (s_maxParticles > 0) {
        m_maxCount = Min(count, s_maxParticles - s_numParticles);
    } else {
        m_maxCount = count;
    }
    if (m_maxCount != 0) {
        s_numParticles += m_maxCount;
        m_numDead = m_maxCount;
        m_particles = new tPointParticle[m_maxCount];
        m_alive = new tParticle*[m_maxCount];
        m_dead = new tParticle*[m_maxCount];
        for (int i = 0; i < m_maxCount; i++) {
            m_dead[i] = &m_particles[m_maxCount - i - 1];
        }
    }
}

// 0x8017EC3C
void tPointParticleArray::Free() {
    s_numParticles -= m_maxCount;
    delete[] m_particles;
    delete[] m_alive;
    delete[] m_dead;
    m_particles = 0;
    m_alive = 0;
    m_dead = 0;
    m_numAlive = 0;
    m_numDead = 0;
    m_maxCount = 0;
}

// 0x8017ECB0
void tPointParticleArray::Reset() {
    int i;
    for (i = 0; i < m_numAlive; i++) {
        tParticle* p = m_alive[i];
        p->m_age = p->m_life;
    }
    m_numDead = m_maxCount;
    m_numAlive = 0;
    for (i = 0; i < m_numDead; i++) {
        m_dead[i] = &m_particles[m_numDead - i - 1];
    }
}

// 0x8017ED2C
tParticle* tPointParticleArray::GetParticle(int index) {
    return &m_particles[index];
}

// 0x8017ED3C
tSpriteParticleArray::tSpriteParticleArray() : m_particles(0) {
    m_type = 2;
}

// 0x8017EDB0
tSpriteParticleArray::~tSpriteParticleArray() {
    delete[] m_particles;
}

// 0x8017EE58
tSpriteParticle::~tSpriteParticle() {}

// 0x8017EEC4
void tSpriteParticleArray::Allocate(int count) {
    Free();
    if (s_maxParticles > 0) {
        m_maxCount = Min(count, s_maxParticles - s_numParticles);
    } else {
        m_maxCount = count;
    }
    if (m_maxCount != 0) {
        s_numParticles += m_maxCount;
        m_numDead = m_maxCount;
        m_particles = new tSpriteParticle[m_maxCount];
        m_alive = new tParticle*[m_maxCount];
        m_dead = new tParticle*[m_maxCount];
        for (int i = 0; i < m_maxCount; i++) {
            m_dead[i] = &m_particles[m_maxCount - i - 1];
        }
    }
}

// 0x8017EFE0
void tSpriteParticleArray::Free() {
    s_numParticles -= m_maxCount;
    delete[] m_particles;
    delete[] m_alive;
    delete[] m_dead;
    m_particles = 0;
    m_alive = 0;
    m_dead = 0;
    m_numAlive = 0;
    m_numDead = 0;
    m_maxCount = 0;
}

// 0x8017F054
void tSpriteParticleArray::Reset() {
    int i;
    for (i = 0; i < m_numAlive; i++) {
        tParticle* p = m_alive[i];
        p->m_age = p->m_life;
    }
    m_numDead = m_maxCount;
    m_numAlive = 0;
    for (i = 0; i < m_numDead; i++) {
        m_dead[i] = &m_particles[m_numDead - i - 1];
    }
}

// 0x8017F0D0
tParticle* tSpriteParticleArray::GetParticle(int index) {
    return &m_particles[index];
}

// @rename 0x8017F0E0 GetAge__9tParticleFv
// @rename 0x8017F0E8 SetAge__9tParticleFf
// @rename 0x8017F0F0 __dt__9tParticleFv
// @rename 0x8017F13C __sinit_tParticleArray_cpp
