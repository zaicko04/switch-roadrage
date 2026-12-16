#ifndef GAME_PHCOLLDATA_H
#define GAME_PHCOLLDATA_H

// PhCollData: the contact lists filled by the collision detector (PhCollDetectSub::m_data).
// Implemented in the PhCollDetectSub TU (src/game/PhCollDetectSub.cpp, .text 0x80127F44-0x80128404).
// vtable 0x8024BA84, size 0x2C.

#include "radmath/radmath.hpp"

class PhCollEl;
struct PhContact;

#include "game/VoidPList.h"

// PhCollisionList: a VoidPList of PhContact* (vtable 0x8024BAB8; its dtor is emitted weak in
// this TU at 0x80127FC8). The guard only remains for game/PhSTreeObj.cpp, which still defines
// its own copy; drop it once that file includes this header instead.
#ifndef GAME_PHCOLLISIONLIST_TODO
#define GAME_PHCOLLISIONLIST_TODO
class PhCollisionList : public VoidPList {
public:
    PhCollisionList(int capacity) : VoidPList(capacity) {}
    virtual ~PhCollisionList() {}
    PhContact* Get(int i) { return (PhContact*)m_data[i]; }
    PhContact*& operator[](int i) { return (PhContact*&)m_data[i]; }
    int GetCount() { return m_count; }
};
#endif

class PhCollData {
public:
    PhCollData();
    virtual ~PhCollData();
    void fn_80128240();
    void fn_8012827C();
    void fn_801282C4();
    PhContact* fn_8012830C(PhCollEl* el0, rmt::Vector* point0, PhCollEl* el1,
                           rmt::Vector* point1, rmt::Vector* normal, float depth);

    // lbl_802A9854: contacts released by fn_8012827C/fn_801282C4, reused by fn_8012830C
    static PhCollisionList* s_freeContacts;

    PhCollisionList m_list4;  // 0x4 (new contacts)
    PhCollisionList m_list18; // 0x18
};

#endif
