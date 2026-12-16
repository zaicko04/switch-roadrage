// UNIT-NOTE: one TU (the physics collision volumes, real name probably PhCollEl.cpp):
// .text 0x80128404-0x8012BA5C (this unit plus game/PhBBox.cpp, which is the weak inline
// PhBBox::UpdatePosition emitted at the end), .data 0x8024BAE0-0x8024BCBF.
// UNIT-NOTE: compiler. This TU is built with GC/1.2.5n (-O4,p, -fp_contract off), not the
// game/ default GC/1.2.5: under 1.2.5n 29/67 match and 53/67 match ignoring reloc names (the
// remaining NONMATCHINGs below are frame sizes / register choices); under 1.2.5 every small
// dtor's epilogue is scheduled differently (lwz r0 before mr r3; mtlr before addi).
#define RMT_VECTOR_ASSIGN // float-wise Vector copies (see radmath/vector.hpp)
#include "radmath/vector.hpp"
#include "radmath/matrix.hpp"
#include "game/PhCollEl.h"
#include "game/PhSphere.h"
#include "game/PhCyl.h"
#include "game/PhOBBox.h"
#include "game/PhWall.h"
#include "game/PhBBox.h"
#include "game/PhSymMat.h"


// TODO(header): PhBasicObj (the physics object a PhCollEl is attached to; only the slots used)
class PhBasicObj {
public:
    virtual void vf08() = 0;
#ifdef PORT
    virtual void port_dtor_slot_vf08() = 0; // GCC's second destructor slot
#endif
    virtual void vf0C() = 0;
    virtual void vf10() = 0;
    virtual rmt::Vector* GetPosition() = 0;  // 0x14
    virtual void vf18() = 0;
    virtual rmt::Matrix* GetTransform() = 0; // 0x1C
    virtual void vf20() = 0;
    virtual void vf24() = 0;
    virtual void vf28() = 0;
    virtual void vf2C() = 0;
    virtual void vf30() = 0;
    virtual void vf34() = 0;
    virtual void vf38() = 0;
    virtual void vf3C() = 0;
    virtual void vf40() = 0;
    virtual void vf44() = 0;
    virtual void vf48() = 0;
    virtual void vf4C() = 0;
    virtual void vf50() = 0;
    virtual void vf54() = 0;
    virtual void vf58() = 0;
    virtual void vf5C() = 0;
    virtual int GetGroup() { return 0; }    // 0x60
    virtual void vf64() = 0;
    virtual void vf68() = 0;
    virtual void SetCollEl(PhCollEl* el) = 0; // 0x6C

    unsigned char m_pad4[0x38];
    PhCollEl* m_collEl; // 0x3C
};
// end TODO(header)

// TODO(header): rmt::Sqr (radmath square helper); not in include/radmath yet.
static inline float Sqr(float a) { return a * a; }

// TODO(header): rmt::Max / rmt::Min
static inline float Max(float a, float b) { return a < b ? b : a; }
static inline float Min(float a, float b) { return a < b ? a : b; }

// TODO(header): rmt::Vector::Add(a, b) (*this = a + b, component-wise); not in radmath/vector.hpp yet.
static inline void VecAdd(rmt::Vector& d, const rmt::Vector& a, const rmt::Vector& b) {
    d.x = a.x + b.x;
    d.y = a.y + b.y;
    d.z = a.z + b.z;
}

// 0x80128404
PhCollEl::PhCollEl() {
    m_radius = 1.0f;
    m_type = 0;
    m_group = 0;
    m_owner = 0;
    m_children = 0;
    m_depth = 1;
    m_unk34 = false;
    m_unk35 = false;
    m_offset = 0;
    m_unk3C = -1;
    m_pos.Set(0.0f, 0.0f, 0.0f);
}

// Inline accessors from the original source: each costs frame slots for its parameters/local,
// which the target frames show (dtor, Scale, UpdatePosition).
static inline PhCollEl* ChildAt(PhCollElList* l, int i) { PhCollEl* c = (*l)[i]; return c; }
static inline rmt::Vector* OwnerPos(PhBasicObj* o) { return o->GetPosition(); }

// 0x8012845C
PhCollEl::~PhCollEl() {
    if (m_children) {
        for (int i = 0; i < m_children->GetNum(); i++) {
            if (ChildAt(m_children, i)->m_owner == m_owner) {
                delete (*m_children)[i];
            }
        }
        m_children->Clear();
        delete m_children;
    }
    if (m_offset) {
        delete m_offset;
    }
}

// 0x80128560
PhCollElList::~PhCollElList() {}

// 0x801285C4
void PhCollEl::fn_801285C4(int category) {
    m_unk3C = category;
    if (m_children) {
        for (int i = 0; i < m_children->GetNum(); i++) {
            ((*m_children)[i])->fn_801285C4(category);
        }
    }
}

// 0x80128674
PhCollEl* PhCollEl::fn_80128674() {
    PhCollEl* result = 0;
    if (m_children == 0) {
        result = this;
    } else {
        for (int i = 0; i < m_children->GetNum(); i++) {
            if ((*m_children)[i]->m_owner == m_owner) {
                result = (*m_children)[i];
            }
        }
    }
    return result;
}

// 0x801286D0
PhCollEl* PhCollEl::Clone() {
    PhCollEl* copy = 0;
    switch (m_type) {
    case 0: {
        copy = new PhCollEl;
        *copy = *this;
        break;
    }
    case 1: {
        copy = new PhSphere;
        *(PhSphere*)copy = *(PhSphere*)this;
        break;
    }
    case 2: {
        copy = new PhCyl;
        *(PhCyl*)copy = *(PhCyl*)this;
        break;
    }
    case 4: {
        copy = new PhOBBox;
        *(PhOBBox*)copy = *(PhOBBox*)this;
        break;
    }
    case 5: {
        copy = new PhWall;
        *(PhWall*)copy = *(PhWall*)this;
        break;
    }
    case 6: {
        copy = new PhBBox;
        *(PhBBox*)copy = *(PhBBox*)this;
        break;
    }
    }
    if (m_offset) {
        copy->m_offset = new rmt::Vector;
        *copy->m_offset = *m_offset;
    }
    if (m_children) {
        copy->m_children = new PhCollElList;
        for (int i = 0; i < m_children->GetNum(); i++) {
            copy->m_children->Add(((*m_children)[i])->Clone());
        }
    }
    return copy;
}
// @rename 0x80128B6C __as__8PhCollElFRC8PhCollEl

// 0x80128BF0
void PhCollEl::SetDepth(int depth) {
    m_depth = depth;
    if (m_children) {
        for (int i = 0; i < m_children->GetNum(); i++) {
            ((*m_children)[i])->SetDepth(m_depth + 1);
        }
    }
}

// 0x80128CA8
void PhCollEl::fn_80128CA8() {
    fn_80128E08();
    fn_80128F00();
}

// 0x80128CDC
void PhCollEl::fn_80128CDC() {
    fn_80128E08();
    UpdateSphereExtents();
}

// 0x80128D1C
void PhCollEl::UpdateSphereExtents() {}

// 0x80128D20
void PhCollEl::UpdatePosition() {
    m_unk34 = false;
    if (m_offset) {
        rmt::Vector offset;
        rmt::Vector pos = *OwnerPos(m_owner);
        m_owner->GetTransform()->Rotate(*m_offset, &offset);
        VecAdd(m_pos, offset, pos);
    } else {
        m_pos = *m_owner->GetPosition();
    }
}

// 0x80128E08
void PhCollEl::fn_80128E08() {
    if (m_owner) {
        UpdatePosition();
    } else {
        m_unk34 = true;
    }
    if (m_children) {
        for (int i = 0; i < m_children->GetNum(); i++) {
            ((*m_children)[i])->fn_80128E08();
        }
    }
}

// 0x80128F00
void PhCollEl::fn_80128F00() {
    if (m_owner) {
        UpdateOrientation();
    }
    if (m_children) {
        for (int i = 0; i < m_children->GetNum(); i++) {
            ((*m_children)[i])->fn_80128F00();
        }
    }
}

// 0x80128FE0
void PhCollEl::UpdateOrientation() {
    m_unk34 = true;
}

// 0x80128FEC
void PhCollEl::Scale(float scale) {
    if (m_owner) {
        if (m_offset) {
            rmt::Vector pos = *OwnerPos(m_owner);
            m_offset->Scale(scale);
            VecAdd(m_pos, *m_offset, pos);
        } else if (m_type != 6) {
            m_pos = *m_owner->GetPosition();
        }
    }
    if (m_children) {
        for (int i = 0; i < m_children->GetNum(); i++) {
            ((*m_children)[i])->Scale(scale);
        }
    }
}

// 0x8012913C
void PhCollEl::AddChild(PhCollEl* child) {
    if (m_children == 0) {
        m_children = new PhCollElList;
    } else if (m_children->Contains(child)) {
        return;
    }
    m_children->Add(child);
    child->SetDepth(m_depth + 1);
    if (m_group == child->m_group && m_owner) {
        UpdateOffset();
        child->SetOwner(m_owner, true);
    }
}

// 0x80129260
bool PhCollEl::RemoveChild(PhCollEl* child) {
    if (m_children == 0) {
        return false;
    }
    bool found = false;
    if (m_children->Contains(child)) {
        m_children->Remove(child);
        if (child->m_owner == m_owner) {
            child->SetOwner(0, true);
        }
        child->SetDepth(1);
        found = true;
    } else {
        for (int i = 0; i < m_children->GetNum(); i++) {
            if (((*m_children)[i])->RemoveChild(child)) {
                found = true;
            }
        }
    }
    return found;
}

// 0x80129380
// NONMATCHING: frame 0xd0 vs 0xa0 (12 inline-helper slots missing; ChildAt/owner-list helpers
// give lwzx) and r0/r3/r4 allocation in the loop (the recursive call is inlined one level)
void PhCollEl::fn_80129380(VoidPList* owners) {
    SetOwner((PhBasicObj*)owners->Get(m_group), false);
    ((PhBasicObj*)owners->Get(m_group))->SetCollEl(this);
    if (m_children) {
        for (int i = 0; i < m_children->GetNum(); i++) {
            if (m_group != (*m_children)[i]->m_group) {
                (*m_children)[i]->fn_80129380(owners);
            }
        }
    }
}

// 0x801294D4
void PhCollEl::SetOwner(PhBasicObj* owner, bool keepOffset) {
    if (owner == m_owner) {
        return;
    }
    if (owner && m_group != owner->GetGroup()) {
        return;
    }
    m_owner = owner;
    if (m_owner == 0) {
        if (m_offset) {
            delete m_offset;
        }
        m_offset = 0;
    } else if (keepOffset) {
        UpdateOffset();
    }
    if (m_children) {
        for (int i = 0; i < m_children->GetNum(); i++) {
            ((*m_children)[i])->SetOwner(m_owner, keepOffset);
        }
    }
}
// @rename 0x801295D4 GetGroup__10PhBasicObjFv

// 0x801295DC
void PhCollEl::SetGroup(int group) {
    m_group = group;
    if (m_children) {
        for (int i = 0; i < m_children->GetNum(); i++) {
            ((*m_children)[i])->SetGroup(group);
        }
    }
}

// 0x8012968C
void PhCollEl::UpdateOffset() {
    rmt::Vector d;
    d = *m_owner->GetPosition();
    d.Sub(m_pos, d);
    if (d.MagnitudeSqr() > 0.00001f) {
        if (m_offset == 0) {
            m_offset = new rmt::Vector;
        }
        *m_offset = d;
    } else if (m_offset) {
        delete m_offset;
        m_offset = 0;
    }
}

// 0x80129768
bool PhCollEl::Overlaps(PhCollEl* other, float margin) {
    bool overlap;
    if (rmt::Abs(other->m_pos.x - m_pos.x) > margin + (m_extents.x + other->m_extents.x)) {
        overlap = false;
    } else if (rmt::Abs(other->m_pos.z - m_pos.z) > margin + (m_extents.z + other->m_extents.z)) {
        overlap = false;
    } else if (rmt::Abs(other->m_pos.y - m_pos.y) > margin + (m_extents.y + other->m_extents.y)) {
        overlap = false;
    } else {
        overlap = true;
    }
    if (!m_unk34) {
        if (overlap) {
            UpdateOrientation();
            UpdateExtents();
        } else {
            return false;
        }
    }
    if (!other->m_unk34) {
        if (overlap) {
            other->UpdateOrientation();
            other->UpdateExtents();
        } else {
            return false;
        }
    }
    return overlap;
}

// 0x801298FC
void PhCollEl::UpdateExtents() {}

// 0x80129900
PhSphere::PhSphere(const rmt::Vector& pos, float radius) {
    m_type = 1;
    m_pos = pos;
    m_baseRadius = radius;
    m_radius = radius;
    m_extents.x = m_radius;
    m_extents.y = m_radius;
    m_extents.z = m_radius;
}

// 0x801299A0
PhSphere::~PhSphere() {}

// 0x80129A04
void PhSphere::Scale(float scale) {
    PhCollEl::Scale(scale);
    m_radius = m_baseRadius * scale;
    m_extents.x = m_radius;
    m_extents.y = m_radius;
    m_extents.z = m_radius;
}

// 0x80129B78
PhCyl::PhCyl(const rmt::Vector& pos, const rmt::Vector& axis, float halfLength, float radius, bool flat)
    : m_axis(axis), m_halfLength(halfLength), m_cylRadius(radius), m_flat(flat), m_baseAxis(axis),
      m_baseHalfLength(halfLength), m_baseCylRadius(radius) {
    m_type = 2;
    if (m_flat) {
        m_radius = rmt::Sqrt(Sqr(m_halfLength) + Sqr(m_cylRadius));
    } else {
        m_radius = m_halfLength + m_cylRadius;
    }
    m_pos = pos;
}

// 0x80129CB8
PhCyl::~PhCyl() {}

// 0x80129D1C
void PhCyl::UpdateOrientation() {
    m_unk34 = true;
    m_owner->GetTransform()->Rotate(m_baseAxis, &m_axis);
}

// 0x80129D6C
void PhCyl::Scale(float scale) {
    m_halfLength = m_baseHalfLength * scale;
    m_cylRadius = m_baseCylRadius * scale;
    if (m_flat) {
        m_radius = rmt::Sqrt(Sqr(m_halfLength) + Sqr(m_cylRadius));
    } else {
        m_radius = m_halfLength + m_cylRadius;
    }
    PhCollEl::Scale(scale);
}

// 0x80129F10
void PhCyl::UpdateSphereExtents() {
    m_extents.x = m_radius;
    m_extents.y = m_radius;
    m_extents.z = m_radius;
    m_unk35 = true;
}

// 0x80129F34
void PhCyl::UpdateExtents() {
    m_extents.x = m_cylRadius + m_halfLength * rmt::Abs(m_axis.x);
    m_extents.y = m_cylRadius + m_halfLength * rmt::Abs(m_axis.y);
    m_extents.z = m_cylRadius + m_halfLength * rmt::Abs(m_axis.z);
    m_unk35 = false;
}

// 0x80129FCC
PhOBBox::PhOBBox(const rmt::Vector& pos, float ex, float ey, float ez, const rmt::Vector& ax,
                 const rmt::Vector& ay, const rmt::Vector& az) {
    m_type = 4;
    m_pos = pos;
    m_baseExtents[0] = m_halfExtents[0] = ex;
    m_baseExtents[1] = m_halfExtents[1] = ey;
    m_baseExtents[2] = m_halfExtents[2] = ez;
    m_radius = rmt::Sqrt(Sqr(ex) + Sqr(ey) + Sqr(ez));
    m_baseAxes[0] = ax;
    m_baseAxes[1] = ay;
    m_baseAxes[2] = az;
    m_axes[0] = m_baseAxes[0];
    m_axes[1] = m_baseAxes[1];
    m_axes[2] = m_baseAxes[2];
}

// 0x8012A1AC
PhOBBox::~PhOBBox() {}

// 0x8012A210
void PhOBBox::UpdateOrientation() {
    m_unk34 = true;
    m_owner->GetTransform()->Rotate(m_baseAxes[0], &m_axes[0]);
    m_owner->GetTransform()->Rotate(m_baseAxes[1], &m_axes[1]);
    m_owner->GetTransform()->Rotate(m_baseAxes[2], &m_axes[2]);
}

// 0x8012A2A0
void PhOBBox::Scale(float scale) {
    m_halfExtents[0] = m_baseExtents[0] * scale;
    m_halfExtents[1] = m_baseExtents[1] * scale;
    m_halfExtents[2] = m_baseExtents[2] * scale;
    m_radius = rmt::Sqrt(Sqr(m_halfExtents[0]) + Sqr(m_halfExtents[1]) + Sqr(m_halfExtents[2]));
    PhCollEl::Scale(scale);
}

// 0x8012A43C
void PhOBBox::UpdateSphereExtents() {
    m_extents.x = m_radius;
    m_extents.y = m_radius;
    m_extents.z = m_radius;
    m_unk35 = true;
}

// 0x8012A460
void PhOBBox::UpdateExtents() {
    m_extents.x = m_halfExtents[0] * rmt::Abs(m_axes[0].x) + m_halfExtents[1] * rmt::Abs(m_axes[1].x) +
                  m_halfExtents[2] * rmt::Abs(m_axes[2].x);
    m_extents.y = m_halfExtents[0] * rmt::Abs(m_axes[0].y) + m_halfExtents[1] * rmt::Abs(m_axes[1].y) +
                  m_halfExtents[2] * rmt::Abs(m_axes[2].y);
    m_extents.z = m_halfExtents[0] * rmt::Abs(m_axes[0].z) + m_halfExtents[1] * rmt::Abs(m_axes[1].z) +
                  m_halfExtents[2] * rmt::Abs(m_axes[2].z);
    m_unk35 = false;
}

// 0x8012A5B8
float PhOBBox::ProjectedRadius(const rmt::Vector& dir) {
    return m_halfExtents[0] * rmt::Abs(dir.DotProduct(m_axes[0])) +
           m_halfExtents[1] * rmt::Abs(dir.DotProduct(m_axes[1])) +
           m_halfExtents[2] * rmt::Abs(dir.DotProduct(m_axes[2]));
}

// 0x8012A6A4
float PhOBBox::ProjectedRadius(const rmt::Vector& dir, int skipAxis) {
    float r = 0.0f;
    if (skipAxis != 0) {
        r += m_halfExtents[0] * rmt::Abs(dir.DotProduct(m_axes[0]));
    }
    if (skipAxis != 1) {
        r += m_halfExtents[1] * rmt::Abs(dir.DotProduct(m_axes[1]));
    }
    if (skipAxis != 2) {
        r += m_halfExtents[2] * rmt::Abs(dir.DotProduct(m_axes[2]));
    }
    return r;
}

// 0x8012A7B0
void PhOBBox::GetCorner(rmt::Vector* out, int corner) {
    float s = corner > 3 ? -1.0f : 1.0f;
    float y, x, z;
    x = s * m_halfExtents[0];
    y = s * m_halfExtents[1];
    z = s * m_halfExtents[2];
    if (corner > 1) {
        y = -1.0f * y;
    }
    if (corner == 1 || corner == 3) {
        z = -1.0f * z;
    }
    out->x = x * m_axes[0].x + y * m_axes[1].x + z * m_axes[2].x;
    out->y = x * m_axes[0].y + y * m_axes[1].y + z * m_axes[2].y;
    out->z = x * m_axes[0].z + y * m_axes[1].z + z * m_axes[2].z;
}

// 0x8012A874
void PhOBBox::GetEdge(rmt::Vector* out, int axis, int negate) {
    int i = axis >= 2 ? 0 : axis + 1;
    int j = i >= 2 ? 0 : i + 1;
    float e = negate == 0 ? m_halfExtents[i] : -m_halfExtents[i];
    out->x = e * m_axes[i].x + m_halfExtents[j] * m_axes[j].x;
    out->y = e * m_axes[i].y + m_halfExtents[j] * m_axes[j].y;
    out->z = e * m_axes[i].z + m_halfExtents[j] * m_axes[j].z;
}

// 0x8012A934
PhWall::PhWall(const rmt::Vector& pos, const rmt::Vector& normal) : m_normal(normal) {
    m_type = 5;
    m_pos = pos;
    m_normal.Normalize();
    m_baseNormal = m_normal;
}

// 0x8012AA1C
PhWall::PhWall() {
    m_type = 5;
    m_pos.Set(0.0f, 0.0f, 0.0f);
    m_normal.Set(0.0f, 1.0f, 0.0f);
    m_baseNormal = m_normal;
}

// 0x8012AAB8
PhWall::~PhWall() {}

// 0x8012AB1C
void PhWall::UpdateSphereExtents() {
    m_extents.x = 1000000000.0f;
    m_extents.y = 1000000000.0f;
    m_extents.z = 1000000000.0f;
    m_unk35 = true;
}

// 0x8012AB38
void PhWall::UpdateExtents() {
    m_extents.x = 1.0f - rmt::Abs(m_normal.x) < 0.00001f ? 0.0f : 500000000.0f;
    m_extents.y = 1.0f - rmt::Abs(m_normal.y) < 0.00001f ? 0.0f : 500000000.0f;
    m_extents.z = 1.0f - rmt::Abs(m_normal.z) < 0.00001f ? 0.0f : 500000000.0f;
    m_unk35 = false;
}

// 0x8012AC00
void PhWall::UpdateOrientation() {
    m_unk34 = true;
    m_owner->GetTransform()->Rotate(m_baseNormal, &m_normal);
}

// 0x8012AC50
PhBBox::PhBBox() {
    m_type = 6;
    m_extents.x = 1.0f;
    m_extents.y = 1.0f;
    m_extents.z = 1.0f;
    m_radius = 0.0f;
    m_unk35 = false;
}

// 0x8012ACD0
PhBBox::~PhBBox() {}

// 0x8012AD34
// NONMATCHING: fcmpu operand order (target puts the converted bool first; any operand order or
// float helper gives the same fcmpu 0.0f,x here) and f30/f31 constant order; frame identical
void PhBBox::UpdateSphereExtents() {
    m_unk34 = true;
    if (m_children) {
        PhCollEl* child = (*m_children)[0];
        if (0.0f == child->m_unk35) {
            child->UpdateSphereExtents();
        }
        rmt::Vector max;
        rmt::Vector min;
        VecAdd(max, child->m_pos, child->m_extents);
        min.Sub(child->m_pos, child->m_extents);
        for (int i = 1; i < m_children->GetNum(); i++) {
            child = ((*m_children)[i]);
            if (0.0f == child->m_unk35) {
                child->UpdateSphereExtents();
            }
            fn_8012B170(&max, &min, child);
        }
        VecAdd(m_pos, max, min);
        m_pos.Scale(0.5f);
        m_extents.Sub(max, min);
        m_extents.Scale(0.5f);
    }
}

// 0x8012AF50
// NONMATCHING: frame 0x80 vs 0x70 (max/min sit 0x10 higher: 4 inline slots missing; ChildAt
// adds them but turns the child loads into lwzx); code otherwise identical
void PhBBox::UpdateExtents() {
    m_unk34 = true;
    if (m_children) {
        PhCollEl* child = (*m_children)[0];
        child->UpdateExtents();
        rmt::Vector max;
        rmt::Vector min;
        VecAdd(max, child->m_pos, child->m_extents);
        min.Sub(child->m_pos, child->m_extents);
        for (int i = 1; i < m_children->GetNum(); i++) {
            child = ((*m_children)[i]);
            child->UpdateExtents();
            fn_8012B170(&max, &min, child);
        }
        VecAdd(m_pos, max, min);
        m_pos.Scale(0.5f);
        m_extents.Sub(max, min);
        m_extents.Scale(0.5f);
        if (m_owner && m_owner->m_collEl == this) {
            m_radius = 1.732f * Max(m_extents.x, Max(m_extents.y, m_extents.z));
        }
    }
}

// 0x8012B170
void PhCollEl::fn_8012B170(rmt::Vector* max, rmt::Vector* min, PhCollEl* el) {
    max->x = Max(max->x, el->m_pos.x + el->m_extents.x);
    min->x = Min(min->x, el->m_pos.x - el->m_extents.x);
    max->y = Max(max->y, el->m_pos.y + el->m_extents.y);
    min->y = Min(min->y, el->m_pos.y - el->m_extents.y);
    max->z = Max(max->z, el->m_pos.z + el->m_extents.z);
    min->z = Min(min->z, el->m_pos.z - el->m_extents.z);
}

// 0x8012B24C
void PhCollEl::fn_8012B24C(PhSymMat* inertia, rmt::Vector* centre, float* volume, float density) {
    *volume = TotalVolume();
    if (*volume > 0.0f) {
        const rmt::Vector& moment = VolumeMoment();
        float inv = 1.0f / *volume;
        centre->x = moment.x * inv;
        centre->y = moment.y * inv;
        centre->z = moment.z * inv;
        fn_8012B52C(inertia, centre);
        inertia->Scale(*volume * density);
    }
}

// 0x8012B318
float PhCollEl::TotalVolume() {
    float volume = 0.0f;
    if (m_children) {
        for (int i = 0; i < m_children->GetNum(); i++) {
            volume += ((*m_children)[i])->TotalVolume();
        }
    } else {
        volume = Volume();
    }
    return volume;
}

// 0x8012B414
float PhCollEl::Volume() {
    return 0.0f;
}

// 0x8012B41C
// NONMATCHING: frame 0x78 vs 0x80 (one slot too many; v at 0x3c vs 0x38); code otherwise identical
rmt::Vector PhCollEl::VolumeMoment() {
    float x = 0.0f;
    float y = x;
    float z = x;
    if (m_children) {
        for (int i = 0; i < m_children->GetNum(); i++) {
            if ((*m_children)[i]->m_owner == m_owner) {
                rmt::Vector v = (*m_children)[i]->VolumeMoment();
                x += v.x;
                y += v.y;
                z += v.z;
            }
        }
    } else {
        float volume = Volume();
        x = m_pos.x * volume;
        y = m_pos.y * volume;
        z = m_pos.z * volume;
    }
    return rmt::Vector(x, y, z);
}

// 0x8012B52C
void PhCollEl::fn_8012B52C(PhSymMat* inertia, rmt::Vector* centre) {
    if (m_children) {
        inertia->Identity();
        for (int i = 0; i < m_children->GetNum(); i++) {
            if (((*m_children)[i])->m_owner == m_owner) {
                PhSymMat child;
                ((*m_children)[i])->fn_8012B52C(&child, centre);
                inertia->Add(child);
            }
        }
    } else {
        Inertia(inertia);
        rmt::Vector d;
        d.Sub(m_pos, *centre);
        inertia->m_xx += Sqr(d.y) + Sqr(d.z);
        inertia->m_xy -= d.x * d.y;
        inertia->m_xz -= d.x * d.z;
        inertia->m_yy += Sqr(d.x) + Sqr(d.z);
        inertia->m_yz -= d.y * d.z;
        inertia->m_zz += Sqr(d.x) + Sqr(d.y);
    }
}

// 0x8012B694
void PhCollEl::Inertia(PhSymMat* inertia) {
    inertia->Zero();
}

// 0x8012B6B8
float PhSphere::Volume() {
    return 4.1887903f * m_radius * m_radius * m_radius;
}

// 0x8012B6D0
float PhCyl::Volume() {
    if (m_flat) {
        return 6.2831855f * m_cylRadius * m_cylRadius * m_halfLength;
    }
    return 6.2831855f * m_cylRadius * (m_halfLength + 0.6666667f * m_cylRadius * m_cylRadius);
}

// 0x8012B720
float PhOBBox::Volume() {
    return 8.0f * m_halfExtents[0] * m_halfExtents[1] * m_halfExtents[2];
}

// 0x8012B740
void PhSphere::Inertia(PhSymMat* inertia) {
    inertia->Identity();
    float i = 0.4f * Sqr(m_radius);
    inertia->m_xx = inertia->m_yy = inertia->m_zz = i;
}

inline float SafeNormalize(rmt::Vector& v) {
    float len = v.MagnitudeSqr();
    if (len > 0.0000001f) {
        len = rmt::Sqrt(len);
        float inv = 1.0f / len;
        v.x *= inv;
        v.y *= inv;
        v.z *= inv;
    } else {
        len = 0.0f;
        v.x = v.y = v.z = len;
    }
    return len;
}

// 0x8012B798
// NONMATCHING: regalloc only: length lives in f1 instead of f0 (and Sqr(length) reads it)
void PhCyl::Inertia(PhSymMat* inertia) {
    inertia->Identity();
    float length;
    if (m_flat) {
        length = 2.0f * m_halfLength;
    } else {
        length = 2.0f * (m_halfLength + 2.0f * m_cylRadius / 3.0f);
    }
    inertia->m_xx = Sqr(m_cylRadius) * 0.5f;
    inertia->m_yy = inertia->m_zz = (Sqr(length) + 3.0f * Sqr(m_cylRadius)) / 12.0f;
    rmt::Vector xAxis(1.0f, 0.0f, 0.0f);
    rmt::Vector side;
    side.CrossProduct(xAxis, m_axis);
    if (SafeNormalize(side) < 0.000001f) {
        return;
    }
    rmt::Vector up;
    up.CrossProduct(m_axis, side);
    up.Normalize();
    rmt::Matrix m;
    m.Identity();
    m.Row(0) = m_axis;
    m.Row(1) = side;
    m.Row(2) = up;
    inertia->Rotate(m);
}

// 0x8012B960
void PhOBBox::Inertia(PhSymMat* inertia) {
    inertia->Identity();
    inertia->m_xx = (Sqr(m_halfExtents[1]) + Sqr(m_halfExtents[2])) / 3.0f;
    inertia->m_yy = (Sqr(m_halfExtents[0]) + Sqr(m_halfExtents[2])) / 3.0f;
    inertia->m_zz = (Sqr(m_halfExtents[0]) + Sqr(m_halfExtents[1])) / 3.0f;
    rmt::Matrix m;
    m.Identity();
    m.Row(0) = m_axes[0];
    m.Row(1) = m_axes[1];
    m.Row(2) = m_axes[2];
    inertia->Rotate(m);
}

// (merged from game/PhBBox.cpp)
// @rename 0x8012BA50 UpdatePosition__6PhBBoxFv
