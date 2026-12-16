#ifndef GAME_PHPARTICLE_H
#define GAME_PHPARTICLE_H

// PhParticle: a dynamic PhObj with mass (volume * density) and linear velocity, size 0xD8,
// vtable 0x8024CB74. Its TU: game/PhParticle.cpp, .text 0x80133F54-0x801348B8.
// Physics library: built with GC/1.2.5n.

#include "game/PhObj.h"

class iPhDynObjParam;

// size 0x70, vtable 0x8024CACC (dtor emitted weak at 0x8013480C)
class PhParticleState : public PhObjState {
public:
    PhParticleState(short cls) : PhObjState(cls) {}
    virtual ~PhParticleState() {}

    rmt::Vector m_velocity; // 0x5C
    short m_type;           // 0x68
    int m_unk6C;            // 0x6C
};

// size 0xD8
class PhParticle : public PhObj {
public:
    PhParticle(float volume, float density);                             // 0x80133F54
    virtual ~PhParticle();
    virtual PhBasicObj* Clone();
    virtual void Scale(float scale);
    virtual void SetTransform(const rmt::Vector* pos, const rmt::Matrix* rot);
    virtual void GetScaledTransform(rmt::Matrix* out);
    virtual float GetInvMass() { return m_invMass; }                     // weak 0x801325C8
    virtual float GetMass() { return m_mass; }                           // weak 0x800B0D1C
    virtual void fn_8012C004(rmt::Vector* point, PhSymMat* invInertia, PhBasicObj* other);
    virtual bool fn_8012C028(rmt::Vector* point, rmt::Vector* impulse, PhSymMat* invInertia,
                             PhBasicObj* other);
    virtual void fn_8012C8EC(rmt::Vector* point, rmt::Vector* velocity);
    virtual void fn_8012C104(unsigned char flag);
    virtual float fn_80132E8C() {                                        // weak 0x80134878
        if (m_marked) {
            return 0.0f;
        }
        return m_mass * (m_velocity.x * m_velocity.x + m_velocity.y * m_velocity.y +
                         m_velocity.z * m_velocity.z);
    }
    virtual void Stop();
    virtual PhBasicObjState* CreateState();
    virtual void RestoreState(PhBasicObjState* state);
    virtual void Update(float dt);
    virtual void SaveState(PhBasicObjState* state);
    virtual void UpdateMass();                                           // 0x8C
    virtual void SetDynParam(iPhDynObjParam* param);                     // 0x90
    virtual void AddForce(const rmt::Vector& force) {                    // 0x94 (weak 0x800B0D24)
        m_force.x += force.x;
        m_force.y += force.y;
        m_force.z += force.z;
    }
    virtual void ClearForce();                                           // 0x98
    virtual void Integrate(float dt);                                    // 0x9C

    void fn_80134274(PhParticle* clone);

    float m_invMass;              // 0xA0
    float m_mass;                 // 0xA4
    float m_baseVolume;           // 0xA8 (volume at scale 1)
    float m_volume;               // 0xAC
    rmt::Vector m_velocity;       // 0xB0
    iPhDynObjParam* m_dynParam;   // 0xBC (density at 0xC)
    rmt::Vector m_impulse;        // 0xC0 (velocity change of this step)
    rmt::Vector m_force;          // 0xCC
};

#endif
