#ifndef GAME_PHCOLLSOLVER_H
#define GAME_PHCOLLSOLVER_H
#define GAME_PHCOLLSOLVER_TODO // the stand-ins in older files

// PhCollSolver: the pure3d physics collision solver. Solve() runs SolveContact() over the
// contacts PhCollDetect found (up to s_maxPasses passes), applying impulses to both bodies of
// each contact through the PhBasicObj collision hooks (slots 0x3C-0x4C).
// TU: game/PhCollSolver.cpp (.text 0x8012BA5C-0x8012C930), vtable 0x8024BCEC, size 0x60.
// Include radmath with RMT_VECTOR_COPY_CTOR and RMT_VECTOR_ASSIGN defined (the physics library
// copies vectors float-wise).

#include "radmath/vector.hpp"
#include "game/AccessCounter.h"

class PhBasicObj;
class PhSymMat;
class PhCollisionList;
class iPhEnv;
struct PhContact;

class PhCollSolver : public AccessCounter {
public:
    PhCollSolver();                                                              // 0x8012BA5C
    virtual ~PhCollSolver();                                                     // 0x8012BAA4
    virtual void Solve(iPhEnv* env, PhCollisionList* list);                     // 0x0C
    virtual void SolveContact();                                                 // 0x10
    // applies the impulse to a (false: a rejected it, try again)
    virtual bool fn_8012BF64(PhBasicObj* a, PhBasicObj* b, rmt::Vector* point, PhSymMat* mat,
                             rmt::Vector* impulse);                              // 0x14
    virtual void fn_8012C0D0(PhBasicObj* body, unsigned char flag);              // 0x18
    // restitution for the contact
    virtual float fn_8012C618(float depth, float normalVel);                    // 0x1C

    void fn_8012C030(PhBasicObj* a, PhBasicObj* b, rmt::Vector* point, PhSymMat* mat);
    void fn_8012C108(rmt::Vector* impulse, float* depth); // the impulse for m_contact
    float fn_8012C76C();                                  // friction
    float fn_8012C7AC();
    float fn_8012C850();                                  // sum of the bodies' collision margins
    rmt::Vector fn_8012C874(PhBasicObj* body, rmt::Vector* point); // velocity at point
    void fn_8012C900();                                   // m_mat0 = m_mat1 + m_mat2

    static int s_maxPasses;   // lbl_802A4F18 (3)
    static float s_unk4F1C;   // lbl_802A4F1C (2.0)
    static float s_unk4F20;   // lbl_802A4F20 (50.0)
    static float s_unk4F24;   // lbl_802A4F24 (1.0)
    static float s_unk4F28;   // lbl_802A4F28 (1.1)
    static float s_unk4F2C;   // lbl_802A4F2C (0.1)

    PhCollisionList* m_list;  // 0x8
    iPhEnv* m_env;            // 0xC
    PhContact* m_contact;     // 0x10
    rmt::Vector m_point0;     // 0x14
    rmt::Vector m_point1;     // 0x20
    rmt::Vector m_vel0;       // 0x2C
    rmt::Vector m_vel1;       // 0x38
    rmt::Vector m_relVel;     // 0x44
    float m_normalVel;        // 0x50
    float m_unk54;            // 0x54 (resting depth: sum of the collision margins)
    bool m_done;              // 0x58 (cleared by SolveContact when another pass is needed)
    bool m_firstPass;         // 0x59
    unsigned char m_unk5A;    // 0x5A
    bool m_sameGroup;         // 0x5B
    unsigned char m_unk5C;    // 0x5C
    unsigned char m_pad5D[3];
};

#endif
