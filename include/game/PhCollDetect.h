#ifndef GAME_PHCOLLDETECT_H
#define GAME_PHCOLLDETECT_H

// PhCollDetect: the collision detector. Broad phase on the element pairs kept in m_pairs
// (PhPairEl, with per-pair sleep countdowns), then dispatch by element type to the narrow-phase
// tests of PhCollDetectSub; contacts go to m_data (PhCollData). size 0x4C.
// TU: src/game/PhCollDetect.cpp (.text 0x80122EB0-0x80124EB8, .data 0x8024BA18-0x8024BA78,
// .sdata 0x802A4E80-0x802A4E98, .sdata2 0x802AB598-0x802AB5C0). vtable 0x8024BA5C.

#include "game/PhCollDetectSub.h"
#include "game/PhCollEl.h"
#include "game/AccessCounter.h"

class PhPairEl;
class PhPairElList;
class PhWall;
class PhCyl;


class PhCollDetect : public PhCollDetectSub, public AccessCounter {
public:
    PhCollDetect();
    virtual ~PhCollDetect();

    // test every kept pair whose countdown has run out
    void fn_80122F90();
    // re-test the element pairs of the current contacts
    void fn_80123068();
    // fn_80123174 with the higher element type first
    void fn_8012312C(PhCollEl* a, PhCollEl* b);
    // broad phase, then dispatch by element type (a->m_type >= b->m_type)
    void fn_80123174(PhCollEl* a, PhCollEl* b);
    // bounding boxes (and every pair when m_unk40): wall tests or centre-to-centre contact
    void fn_801232F8(PhCollEl* a, PhCollEl* b);
    // wall against an element's axis-aligned extents
    void fn_8012348C(PhWall* wall, PhCollEl* el);
    // wall against sphere / cylinder / box
    void fn_8012362C(PhWall* wall, PhCollEl* el);
    void fn_80123EF4(PhCollEl* a, PhCollEl* b); // box-box
    void fn_80123FF8(PhCollEl* a, PhCollEl* b); // box-cylinder
    void fn_801241A0(PhCollEl* a, PhCollEl* b); // box-sphere
    void fn_80124284(PhCyl* a, PhCyl* b); // cylinder-cylinder
    void fn_801245F0(PhCollEl* a, PhCollEl* b); // cylinder-sphere
    void fn_80124724(PhCollEl* a, PhCollEl* b); // sphere-sphere
    // recurse into the children of a and/or b
    void fn_801248C8(PhCollEl* a, PhCollEl* b);
    // bounding sphere test; sets m_delta and m_dist (squared)
    bool fn_80124B00(PhCollEl* a, PhCollEl* b);
    // pair test; sets the tolerance and, when apart, the pair's countdown
    bool fn_80124BCC(PhPairEl* pair);
    bool fn_80124CF8(PhPairEl* pair, PhWall* wall, PhCollEl* el);
    void fn_80124DC8(PhPairEl* pair);

    // the element is tested as a whole (deep enough, or no children)
    bool IsLeaf(PhCollEl* el) { return el->m_depth >= m_unk10 || el->GetChildren() == 0; }

    bool m_unk40;   // 0x40 (treat every pair as fn_801232F8)
    int m_unk44;    // 0x44 (longest countdown)
    float m_unk48;  // 0x48 (5.0: countdown = gap / (tolerance * m_unk48))
};

#endif
