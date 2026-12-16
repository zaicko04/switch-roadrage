#ifndef GAME_PHCOLLEL_H
#define GAME_PHCOLLEL_H

// The pure3d physics collision volumes: PhCollEl (base, a tree of elements) and its shapes
// PhSphere, PhCyl, PhOBBox, PhWall, PhBBox (headers game/PhSphere.h ...). One TU
// (unit game/PhCollEl.cpp): .text 0x80128404-0x8012BA5C,
// .data 0x8024BAE0-0x8024BCBF (Clone's jump table, RTTI names, base lists, vtables).
// Include radmath (with RMT_VECTOR_ASSIGN: every Vector copy in this TU is float-wise) first.

#include "radmath/vector.hpp"
#include "radmath/matrix.hpp"

class PhBasicObj;
class PhSymMat;

#include "game/VoidPList.h"

class PhCollEl;

// size 0x14
class PhCollElList : public VoidPList {
public:
    PhCollElList() : VoidPList(2) {}
    virtual ~PhCollElList();
    PhCollEl*& operator[](int i) { return (PhCollEl*&)Get(i); }
    void Add(PhCollEl* el) { VoidPList::Add(el); }
};

// size 0x40. m_type: 0 PhCollEl, 1 PhSphere, 2 PhCyl, 4 PhOBBox, 5 PhWall, 6 PhBBox.
class PhCollEl {
public:
    PhCollEl();
    virtual ~PhCollEl();
    virtual void fn_80128CDC();                           // 0x0C
    virtual void Scale(float scale);                      // 0x10
    virtual void UpdateExtents();                         // 0x14 (box around the shape)
    virtual void UpdateSphereExtents();                   // 0x18 (box around the bounding sphere)
    virtual void fn_80128CA8();                           // 0x1C
    virtual bool Overlaps(PhCollEl* other, float margin); // 0x20
    virtual float Volume();                               // 0x24
    virtual void Inertia(PhSymMat* inertia);              // 0x28
    virtual void UpdateOrientation();                     // 0x2C
    virtual void UpdatePosition();                        // 0x30

    void fn_801285C4(int category);
    PhCollEl* fn_80128674();
    PhCollEl* Clone();
    void SetDepth(int depth);
    void fn_80128E08();
    void fn_80128F00();
    void AddChild(PhCollEl* child);
    bool RemoveChild(PhCollEl* child);
    void fn_80129380(VoidPList* owners);
    void SetOwner(PhBasicObj* owner, bool keepOffset);
    void SetGroup(int group);
    void UpdateOffset();
    void fn_8012B170(rmt::Vector* max, rmt::Vector* min, PhCollEl* el);
    void fn_8012B24C(PhSymMat* inertia, rmt::Vector* centre, float* volume, float density);
    float TotalVolume();
    rmt::Vector VolumeMoment();
    void fn_8012B52C(PhSymMat* inertia, rmt::Vector* centre);

    // Called through a pointer, each of these adds the 8-byte frame slot the original has.
    PhCollElList* GetChildren() { return m_children; }
    PhBasicObj* GetOwner() { return m_owner; }
    int GetType() { return m_type; }
    rmt::Vector* GetExtents() { return &m_extents; }

    rmt::Vector m_pos;        // 0x04
    rmt::Vector m_extents;    // 0x10 (axis-aligned half extents)
    float m_radius;           // 0x1C (bounding sphere)
    int m_type;               // 0x20
    int m_group;              // 0x24
    PhBasicObj* m_owner;      // 0x28
    PhCollElList* m_children; // 0x2C
    int m_depth;              // 0x30
    bool m_unk34;             // 0x34 (orientation up to date)
    bool m_unk35;             // 0x35 (m_extents is the bounding sphere's box)
    rmt::Vector* m_offset;    // 0x38 (from the owner's position)
    int m_unk3C;              // 0x3C (collision category, see PhizAICollSolver)
};

#endif
