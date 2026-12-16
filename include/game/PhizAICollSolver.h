#ifndef GAME_PHIZAICOLLSOLVER_H
#define GAME_PHIZAICOLLSOLVER_H

// The PhizAICollSolver TU: .text 0x8008F350-0x80090D0C (plus the weak PhBody::vf5C at
// 0x80090D0C), .data 0x80213148-0x802131CF (RTTI names, base lists, vtable), .sdata
// 0x802A2D50-0x802A2D6F, .sdata2 0x802AA7D0-0x802AA80F.
// The game's collision solver: PhCollSolver (game/PhCollSolver.h) plus the game rules for cars
// against walls, static objects and breakables. Owned by PhizSim (m_solver), which it reports collisions to.

class PhizSim;

#include "game/PhCollSolver.h"

// vtable 0x8021319C, size 0x88
class PhizAICollSolver : public PhCollSolver {
public:
    PhizAICollSolver();
    virtual ~PhizAICollSolver();
    virtual void Solve(iPhEnv* env, PhCollisionList* list);
    virtual void SolveContact();

    static int s_maxPasses; // lbl_802A2D50 (3)

    unsigned char m_pad60[4];
    bool m_staticHit;         // 0x64 (a car already hit a static object this solve)
    unsigned char m_pad65[3];
    int m_unk68;              // 0x68
    int m_unk6C;              // 0x6C
    int m_unk70;              // 0x70
    int m_unk74;              // 0x74
    int m_unk78;              // 0x78
    int m_unk7C;              // 0x7C
    int m_unk80;              // 0x80
    PhizSim* m_sim;           // 0x84
};

#endif
