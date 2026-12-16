#ifndef GAME_PHRGDBODY_H
#define GAME_PHRGDBODY_H

// PhRgdBody: the pure3d physics rigid body (PhParticle plus orientation, centre of mass,
// angular momentum and inertia tensors), size 0x188, vtable 0x8024CD7C. One TU
// (game/PhRgdBody.cpp): .text 0x801348B8-0x80136414 (the weak ~PhRgdBodyState at the end),
// .data 0x8024CC18-0x8024CE70, .sdata 0x802A5228-0x802A52B3 (incl. a 5.0f static),
// .sbss 0x802A9890 (one float static). Physics library: built with GC/1.2.5n.
// Include radmath with RMT_VECTOR_ASSIGN defined (every Vector copy in the physics library is
// float-wise).

#include "radmath/vector.hpp"
#include "radmath/matrix.hpp"
#include "game/PhParticle.h"
#include "game/PhSymMat.h"
#include "game/PhUnits.h"
#include "game/iPhDynObjParam.h"

#include "radmath/quaternion.hpp"

// size 0x188, vtable 0x8024CD7C. m_class 0x50.
class PhRgdBody : public PhParticle {
public:
    PhRgdBody(const rmt::Vector& centre, const PhSymMat& inertia, float volume, float density); // 0x801348B8
    PhRgdBody(float volume, float density);                                      // 0x80134AB0
    virtual ~PhRgdBody();                                                         // 0x80134B40
    virtual PhBasicObj* Clone();
    virtual void GetPosition(rmt::Vector* out) { *out = m_centre; }  // weak 0x800786CC
    virtual rmt::Vector* GetCentre() { return &m_centre; }           // weak 0x80082394
    virtual void Scale(float scale);
    virtual void SetTransform(const rmt::Vector* pos, const rmt::Matrix* rot);
    virtual void fn_8012C004(rmt::Vector* point, PhSymMat* invInertia, PhBasicObj* other);
    virtual bool fn_8012C028(rmt::Vector* point, rmt::Vector* impulse, PhSymMat* invInertia,
                             PhBasicObj* other);
    virtual void fn_8012C8EC(rmt::Vector* point, rmt::Vector* velocity);
    virtual void fn_8012C104(unsigned char flag);
    virtual float fn_80132E8C();                                      // 0x50 (2 x kinetic energy)
    virtual void Stop();
    virtual void DebugDraw(int mode);
    virtual PhBasicObjState* CreateState();
    virtual void RestoreState(PhBasicObjState* state);
    virtual void SaveState(PhBasicObjState* state);
    virtual void Move(const rmt::Vector* delta, const rmt::Matrix* rot);
    virtual void Translate(const rmt::Vector* delta);
    virtual void UpdateMass();
    virtual void ClearForce() {                                       // weak 0x801325A8
        m_force.x = 0.0f;
        m_force.y = 0.0f;
        m_force.z = 0.0f;
        m_torque.x = m_torque.y = m_torque.z = 0.0f;
    }
    virtual void Integrate(float dt);
    virtual void GetCentreOffset(rmt::Vector* out);                    // 0xA0
    virtual bool fn_801358DC(rmt::Vector* impulse, rmt::Vector* angular); // 0xA4 (this step's velocity changes)
    virtual void AddForceAt(const rmt::Vector* force, const rmt::Vector* point); // 0xA8
    virtual void AddTorque(const rmt::Vector* torque);                 // 0xAC

    void fn_80134F0C(PhBasicObj* clone); // the rest of Clone
    void SetCentreOffset(const rmt::Vector* offset);
    void fn_80135674();
    void UpdateInertia();
    void fn_80135A44(rmt::Vector* point, PhSymMat* out); // inverse inertia seen at a point
    void SetAngularVelocity(float x, float y, float z);

    void UpdateCentre() {
        if (m_hasOffset) {
            rmt::Vector r;
            m_transform.Rotate(m_centreOffset, &r);
            m_centre.x = m_position.x + r.x;
            m_centre.y = m_position.y + r.y;
            m_centre.z = m_position.z + r.z;
        } else {
            m_centre.x = m_position.x;
            m_centre.y = m_position.y;
            m_centre.z = m_position.z;
        }
        m_unk40 = false;
    }

    rmt::Vector m_centre;          // 0xD8 (world centre of mass)
    rmt::Vector m_centreOffset;    // 0xE4 (centre of mass in body space)
    bool m_hasOffset;              // 0xF0
    rmt::Vector m_angMomentum;     // 0xF4
    rmt::Vector m_angVelocity;     // 0x100
    PhSymMat m_inertia;            // 0x10C (body space)
    PhSymMat m_worldInertia;       // 0x128
    PhSymMat m_invWorldInertia;    // 0x144
    rmt::Vector m_torque;          // 0x160
    rmt::Vector m_angImpulse;      // 0x16C (angular impulse of this step)
    rmt::Quaternion m_orientation; // 0x178
};

#endif
