#ifndef GAME_PHLRGDBODY_H
#define GAME_PHLRGDBODY_H

// PhLRgdBody: a rigid body linked to up to two other bodies (m_link0/m_link1): its collision
// response (impulses, inverse inertia, point velocity) is forwarded to them, and it does not
// collide with the skeleton joints near them. vtable 0x8024C65C, size 0x1D0.
// TU: game/PhLRgdBody.cpp, .text 0x80131B9C-0x8013263C, .data 0x8024C560-0x8024C710.
// m_class 0x70.
// The physics library (0x80122020-0x80140F64) is built with GC/1.2.5n.
// Include radmath with RMT_VECTOR_ASSIGN defined (see game/PhBasicObj.h).

#include "game/PhRgdBody.h"
#include "game/PhSymMat.h"
#include "game/PhSubSTreeObj.h"

// vtable 0x8024C65C, size 0x1D0
class PhLRgdBody : public PhRgdBody {
public:
    PhLRgdBody() : PhRgdBody(1.0f, 1.0f), m_link0(0), m_link1(0) { m_class = 0x70; }
    PhLRgdBody(const rmt::Vector& centre, const PhSymMat& inertia, float mass, float radius);
    virtual ~PhLRgdBody();
    virtual PhBasicObj* Clone();
    virtual void SetType(short type);
    virtual void fn_8012C004(rmt::Vector* point, PhSymMat* invInertia, PhBasicObj* other);
    virtual bool fn_8012C028(rmt::Vector* point, rmt::Vector* impulse, PhSymMat* invInertia,
                             PhBasicObj* other);
    virtual void fn_8012C8EC(rmt::Vector* point, rmt::Vector* velocity);
    virtual void fn_8012C0C4(rmt::Vector* point, rmt::Vector* normal, PhBasicObj* other);
    virtual void fn_8012C104(unsigned char flag);
    virtual bool CanCollide(PhBasicObj* other);
    virtual void Integrate(float dt);

    bool CanCollide(PhBasicObj* link, PhBasicObj* other);
    bool IsNear(PhSubSTreeObj* ancestor, PhSubSTreeObj* joint);

    PhBasicObj* m_link0;    // 0x188
    PhBasicObj* m_link1;    // 0x18C
    PhSymMat m_inertia0;    // 0x190 (scratch: a link's inverse inertia)
    PhSymMat m_inertia1;    // 0x1AC
    bool m_collideSkeleton; // 0x1C8 (collide with the other joints of its link's skeleton)
    int m_maxDepth;         // 0x1CC (joints up the skeleton that do not collide with it)
};

#endif
