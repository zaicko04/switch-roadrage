// UNIT-NOTE: the PhBasicObj + PhObj TU: .text 0x80132E98-0x80133F54 (weak: the iPhTime/iPhLength
// dtors right after the PhBasicObj ctor; at the end PhBasicObj slots 0x20/0x24/0x28/0x74/0x80 and
// PhUnits slot 0x0C), .sdata2 0x802AB6C8-0x802AB6D7, .sbss 0x802A9880-0x802A988F,
// .bss 0x8029B370 (GetTransform's static identity). Physics library: GC/1.2.5n, -O4,p, no fused
// multiply-add.
#define RMT_VECTOR_ASSIGN // float-wise Vector copies (see radmath/vector.hpp)
#include "radmath/vector.hpp"
#include "radmath/matrix.hpp"
#include "game/PhObj.h"
#include "game/PhCollEl.h"
#include "game/PhUnits.h"
#include "game/iPhBasicObjParam.h"

// Weak (inline / compiler-generated) functions in this unit's range:
// @rename 0x80132FA8 __dt__7iPhTimeFv
// @rename 0x8013300C __dt__9iPhLengthFv
// @rename 0x80133F1C Scale__10PhBasicObjFf
// @rename 0x80133F20 SetTransform__10PhBasicObjFPCQ23rmt6VectorPCQ23rmt6Matrix
// @rename 0x80133F24 GetScaledTransform__10PhBasicObjFPQ23rmt6Matrix
// @rename 0x80133F48 RestoreState__10PhBasicObjFP15PhBasicObjState
// @rename 0x80133F4C SaveState__10PhBasicObjFP15PhBasicObjState
// @rename 0x80133F50 UpdateUnits__7PhUnitsFv

// physics helpers (game/unk_80122020.cpp)
void fn_801222D0(const rmt::Matrix* m, float scale, rmt::Matrix* out);
extern "C" void fn_801A2BE0(rmt::Matrix* m);                              // re-orthonormalise
extern "C" char* fn_80100E74(char* dst, const char* src, unsigned long n); // strncpy

#ifdef PORT
// PhSubSTreeObj reads this through its GameCube name (extern "C" lbl_802A9880).
float s_unitScale __asm__(PORT_SYM("lbl_802A9880")); // 0x802A9880 (length per time unit)
#else
static float s_unitScale; // 0x802A9880 (length per time unit)
#endif
static int s_nextId;      // 0x802A9884

// 0x80132E98
PhBasicObj::PhBasicObj() {
    m_class = 2;
    m_type = 2;
    m_collEl = 0;
    m_unk40 = false;
    m_world = 0;
    m_param = 0;
    m_marked = true;
    m_unk4D = false;
    m_unk54 = false;
    m_id = s_nextId++;
    m_position.Set(0.0f, 0.0f, 0.0f);
    SetParam(0);
    if (0.0f == s_unitScale) {
        iPhLength length(0.1f);
        iPhTime time(1.0f);
        s_unitScale = length.Get() / time.Get();
    }
    m_unk10 = 0;
}

// 0x80133070
PhBasicObj::~PhBasicObj() {
    if (m_collEl) {
        delete m_collEl;
    }
    m_param->Release();
}

// 0x80133100
PhBasicObj* PhBasicObj::Clone() {
    PhBasicObj* clone = new PhBasicObj();
    clone->SetParam(m_param);
    int id = clone->m_id;
    int refCount = clone->m_refCount;
    *clone = *this;
    clone->m_id = id;
    clone->m_refCount = refCount;
    fn_80133310(clone);
    return clone;
}

// 0x80133238
void PhBasicObj::fn_80133238() {
    if (!m_unk40) {
        if (m_unk54 && m_collEl->GetChildren() == 0) {
            fn_801332B8();
        } else {
            m_unk40 = true;
            m_collEl->fn_80128CDC();
        }
    }
    m_unk54 = false;
}

// 0x801332B8
void PhBasicObj::fn_801332B8() {
    m_unk40 = true;
    m_collEl->fn_80128CA8();
    m_collEl->UpdateExtents();
}

// 0x80133310
void PhBasicObj::fn_80133310(PhBasicObj* clone) {
    if (m_collEl && !m_unk40) {
        fn_80133238();
    }
    if (m_class != 0x150) {
        clone->m_collEl = m_collEl->Clone();
        clone->m_collEl->SetOwner(clone, true);
    }
    fn_80100E74(clone->m_name, m_name, 0x17);
    clone->m_name[0x17] = 0;
}

// 0x80133410
void PhBasicObj::SetParam(iPhBasicObjParam* param) {
    if (m_param) {
        m_param->Release();
    }
    if (param == 0) {
        param = new iPhBasicObjParam();
    }
    m_param = param;
    m_param->AddRef();
}

// 0x80133488
void PhBasicObj::SetCollEl(PhCollEl* el) {
    m_collEl = el;
    if (m_collEl) {
        m_collEl->SetOwner(this, true);
    }
    m_unk40 = false;
}

// 0x801334D4
rmt::Matrix* PhBasicObj::GetTransform() {
    static rmt::Matrix identity;
    identity.Identity();
    return &identity;
}

// 0x80133520
PhBasicObjState* PhBasicObj::CreateState() {
    return new PhBasicObjState(m_class);
}

// 0x8013356C
void PhBasicObj::DebugDraw(int mode) {
    if (mode == 2) {
        rmt::Vector size;
        if (m_collEl) {
            size.Scale(m_collEl->m_extents, 0.05f);
        } else {
            size.x = size.y = size.z = 0.1f;
        }
        fn_8013EA64(m_position, size, pddiColour(0xFF32C800));
    }
}

// 0x801335F4
PhObj::PhObj() {
    m_scale = 1.0f;
    m_class = 4;
    m_transform.Identity();
    m_position.Set(0.0f, 0.0f, 0.0f);
}

// 0x80133660
PhObj::~PhObj() {}

// 0x80133700
PhBasicObj* PhObj::Clone() {
    PhObj* clone = new PhObj();
    clone->SetParam(m_param);
    int id = clone->m_id;
    int refCount = clone->m_refCount;
    *clone = *this;
    clone->m_id = id;
    clone->m_refCount = refCount;
    fn_80133860(clone);
    return clone;
}

// 0x80133860
void PhObj::fn_80133860(PhObj* clone) {
    PhBasicObj::fn_80133310(clone);
}

// 0x801338F4
void PhObj::Scale(float scale) {
    m_scale = scale;
    if (m_collEl) {
        m_collEl->Scale(scale);
    }
}

// 0x80133930
void PhObj::SetTransform(const rmt::Vector* pos, const rmt::Matrix* rot) {
    m_position = *pos;
    m_transform = *rot;
    m_transform.IdentityTranslation();
    m_unk40 = false;
}

// 0x80133A00
void PhObj::Translate(const rmt::Vector* delta) {
    m_position.x += delta->x;
    m_position.y += delta->y;
    m_position.z += delta->z;
    m_unk40 = false;
}

// 0x80133A3C
void PhObj::Move(const rmt::Vector* delta, const rmt::Matrix* rot) {
    m_position.x += delta->x;
    m_position.y += delta->y;
    m_position.z += delta->z;
    rmt::Matrix r = *rot;
    r.IdentityTranslation();
    r.IdentityProjection();
    r.Mult(m_transform);
    m_transform = r;
    fn_801A2BE0(&m_transform);
    m_unk40 = false;
}

// 0x80133CBC
void PhObj::GetScaledTransform(rmt::Matrix* out) {
    fn_801222D0(&m_transform, m_scale, out);
    out->FillTranslate(m_position);
}

// 0x80133D08
void PhObj::RestoreState(PhBasicObjState* state) {
    PhObjState* s = (PhObjState*)state;
    if (m_scale != s->m_scale) {
        Scale(s->m_scale);
    }
    SetTransform(&s->m_position, &s->m_transform);
    fn_80133238();
}

// 0x80133DFC
void PhObj::SaveState(PhBasicObjState* state) {
    PhObjState* s = (PhObjState*)state;
    s->m_position = m_position;
    s->m_transform = m_transform;
    s->m_scale = m_scale;
}

// 0x80133EA0
PhBasicObjState* PhObj::CreateState() {
    PhObjState* state = new PhObjState(m_class);
    SaveState(state);
    return state;
}
