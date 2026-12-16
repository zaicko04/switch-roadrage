#ifndef GAME_PHPAIREL_H
#define GAME_PHPAIREL_H

// PhPairEl: a pair of collision elements whose bounding spheres overlap, kept by
// PhCollDetect between frames (with a countdown before the pair is tested again).
// PhPairElList: a VoidPList of them. TU: src/game/PhPairEl.cpp (.text 0x801224EC-0x80122EB0,
// .data 0x8024B9C8-0x8024BA18, .sdata 0x802A4E68-0x802A4E80, .sbss 0x802A9840-0x802A9848).
// vtables: PhPairElList 0x8024B9F0, PhPairEl 0x8024BA08.

#include "game/PhCollEl.h"

class PhPairEl;

// size 0x14
class PhPairElList : public VoidPList {
public:
    PhPairElList(int capacity) : VoidPList(capacity) {}
    int GetCount() { return m_count; }
    PhPairEl*& GetPair(int i) { return (PhPairEl*&)m_data[i]; }
};

// size 0x18
class PhPairEl {
public:
    PhPairEl(PhCollEl* a, PhCollEl* b);
    virtual ~PhPairEl() {}
    // stores the pair with the higher element type first
    void Set(PhCollEl* a, PhCollEl* b);
    // both owners static (type 2, or no owner); only when s_skipStatic is set
    bool BothStatic();

    static PhPairEl* Create(PhCollEl* a, PhCollEl* b); // from the free pool, or new
    static void Release(PhPairEl* pair);                // back to the free pool
    static void ClearPool();

    // lbl_802A9840: set by PhizSim
    static bool s_skipStatic;
    // lbl_802A9844: released pairs
    static PhPairElList* s_pool;

    PhCollEl* m_a;     // 0x4 (m_a->m_type >= m_b->m_type)
    PhCollEl* m_b;     // 0x8
    int m_unkC;        // 0xC (contacts found last time)
    int m_unk10;       // 0x10
    int m_countdown;   // 0x14 (frames before the pair is tested again)
};

#endif
