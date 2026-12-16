#ifndef GAME_PHCOLLDETECTSUB_H
#define GAME_PHCOLLDETECTSUB_H

// PhCollDetectSub: the narrow-phase collision tests between pairs of collision elements
// (oriented boxes, cylinders, spheres); base of PhCollDetect. vtable 0x8024BAD4, size 0x38.
// TU: src/game/PhCollDetectSub.cpp (.text 0x80124EB8-0x80128404, also holds PhCollData).

#include "radmath/radmath.hpp"

class PhCollEl;
class PhOBBox;
class PhCyl;
class PhCollData;
class PhPairElList;
struct PhContact;

class PhCollDetectSub {
public:
    PhCollDetectSub();
    virtual ~PhCollDetectSub();

    // box-box: corners of b against the faces of a
    void fn_80124F30(PhOBBox* a, PhOBBox* b);
    // empty
    void fn_8012561C(PhOBBox* box, rmt::Vector* point, int axis, float e1, float e2);
    // box-box: edge against edge
    void fn_80125620(PhOBBox* a, PhOBBox* b);
    // box-box separating axis test (true: separated)
    bool fn_80125A58(PhOBBox* a, PhOBBox* b);
    // closest points of two edges; adds a contact
    bool fn_80125C8C(rmt::Vector* pointA, rmt::Vector* dirA, rmt::Vector* pointB,
                     rmt::Vector* dirB, rmt::Vector* axis, float extentA, float extentB,
                     float length, float separation, PhCollEl* elA, PhCollEl* elB);
    // point (sphere of the given radius) against a box
    bool fn_80126074(PhOBBox* box, rmt::Vector* point, float* depth, bool push, float radius);
    // order[0] = index of the largest of a, b, c, order[2] = smallest, order[1] = the other
    void fn_801264C0(float a, float b, float c, int* order);
    // box corners against a cylinder
    void fn_80126614(PhOBBox* box, PhCyl* cyl);
    // box edges against a cylinder axis
    void fn_80126C14(PhOBBox* box, PhCyl* cyl);
    // box-cylinder separating axis test (true: separated)
    bool fn_80126F84(PhOBBox* box, PhCyl* cyl);
    // sphere against a box
    void fn_801272D0(PhOBBox* box, PhCollEl* sphere, rmt::Vector* centre, float radius);
    // cylinder-cylinder separating axis test (true: separated)
    bool fn_80127468(PhCyl* a, PhCyl* b);
    // b's end discs against cylinder a
    bool fn_801276CC(PhCyl* a, PhCyl* b, bool flag, bool add);
    // disc (centre, radius) against a cylinder
    bool fn_8012793C(PhCyl* cyl, rmt::Vector* centre, rmt::Vector* normal, float* depth,
                     rmt::Vector* point0, rmt::Vector* point1, bool flag, float radius);
    void fn_80127E10(PhContact* contact);
    void fn_80127E44(PhCollEl* el0, rmt::Vector* point0, PhCollEl* el1, rmt::Vector* point1,
                     rmt::Vector* normal, float depth);

    // lbl_802A9848: keep every contact instead of the deepest one per normal
    static bool s_allContacts;

    union {
        PhPairElList* m_pairs;  // 0x4 (the element pairs to test; set by PhWorld)
        int m_unk4;             // old name, still used by game/PhSTreeObj.cpp: remove
    };
    PhCollData* m_data;       // 0x8
    PhContact* m_contact;     // 0xC
    int m_unk10;              // 0x10 (10000)
    float m_tolerance;        // 0x14
    rmt::Vector m_delta;      // 0x18 (second element's position - first's)
    rmt::Vector m_normal;     // 0x24
    float m_dist;             // 0x30 (squared centre distance, then depth / distance)
    int m_contactCount;       // 0x34
};

#endif
