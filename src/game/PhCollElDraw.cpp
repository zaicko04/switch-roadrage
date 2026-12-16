// UNIT-NOTE: a game-side collision debug-draw TU (draws PhCollEl trees; its __sinit 0x8013E63C
// builds the usual game header statics): .text 0x8013DBD4-0x8013E678, .data 0x8024D508-0x8024D524
// (the switch jump table), .sdata2 0x802AB7E0-0x802AB7F0, .sbss 0x802A98D8-0x802A98E8,
// .bss 0x8029B3B0-0x8029B3D8. In the physics library's address range, so built with GC/1.2.5n.
#define RMT_VECTOR_ASSIGN // float-wise Vector copies (see radmath/vector.hpp)
#include "radmath/vector.hpp"
#include "radmath/matrix.hpp"
#include "game/PhBasicObj.h"
#include "game/PhCollEl.h"
#include "game/PhCyl.h"
#include "game/PhSphere.h"
#include "game/PhOBBox.h"
#include "game/PhWall.h"

// TODO(header): pure3d context / matrix stack (see game/CNis.h)
class tMatrixStack {
public:
    virtual void vf08();
#ifdef PORT
    virtual void port_dtor_slot_vf08(); // GCC's second destructor slot
#endif
    virtual void vf0C();
    virtual void LoadIdentity();                 // 0x10
    virtual void Push();                         // 0x14
    virtual void Pop();                          // 0x18
    virtual void Multiply(const rmt::Matrix& m); // 0x1C
};
struct tContextData;
struct tContext {
    tContextData* m_data; // 0x0
};
extern "C" tContext* fn_801402F0();                             // p3d::context
extern "C" tMatrixStack* fn_80143198(tContextData* ctx, int i); // matrix stack accessor
static inline tMatrixStack* P3dStack() {
    return fn_80143198(fn_801402F0()->m_data, 0);
}
// end TODO(header)

// TODO(header): pure3d debug shapes (a refcounted 0x18-byte shader/drawable, ctor 0x8015A510)
struct tColour {
    tColour(unsigned int c) : m_c(c) {}
    unsigned int m_c;
};
class tDebugShader : public tRefCounted {
public:
    tDebugShader();
    unsigned char m_pad8[0x10];
};
extern "C" void fn_801438EC(rmt::Vector lo, rmt::Vector hi, tDebugShader* shader, tColour colour,
                            bool solid); // box
extern "C" void fn_80144870(rmt::Vector centre, tDebugShader* shader, tColour colour,
                            float radius, float a, float b); // sphere
extern "C" void fn_8014528C(rmt::Vector a, rmt::Vector b, tDebugShader* shader, tColour colour,
                            float radius, float c, float d); // cylinder
// end TODO(header)


// Header-level statics seen in many game TUs (each TU has its own copy).
// TODO(header): unknown 8-byte type whose constructor sets its first word to -1
struct UnkHandle {
    UnkHandle() : m_id(-1) {}
    int m_id;     // 0x0
    int m_unk4;   // 0x4
};
// end TODO(header)
static rmt::Vector s_unkVector0(0.0f, 1.0f, 0.0f);
static UnkHandle s_unkHandle;
static rmt::Vector s_unkVector1(0.0f, 0.0f, 0.0f);
static rmt::Vector s_unkVector2(0.0f, 0.0f, 0.0f);

static int s_maxDepth;  // 0x802A98DC
static int s_onlyDepth; // 0x802A98E0

void DrawBox(PhCollEl* el);
void DrawCyl(PhCyl* cyl);
void DrawSphere(PhSphere* sphere);
void DrawOBBox(PhOBBox* box);
void DrawWall(PhWall* wall);
void DrawOBBoxShape(PhOBBox* box);
void DrawSphereShape(PhSphere* sphere);
void DrawCylShape(PhCyl* cyl);

// 0x8013DBD4
void DrawCollEl(PhCollEl* el) {
    PhCollElList* children = el->m_children;
    if (children != 0 && children->m_count != 0) {
        for (int i = 0; i < children->GetNum(); i++) {
            DrawCollEl((*children)[i]);
        }
    }
    switch ((unsigned int)el->m_type) {
    case 6:
        DrawBox(el);
        break;
    case 1:
        DrawSphere((PhSphere*)el);
        DrawSphereShape((PhSphere*)el);
        break;
    case 2:
        DrawCyl((PhCyl*)el);
        DrawCylShape((PhCyl*)el);
        break;
    case 0:
    case 3:
        break;
    case 4:
        DrawOBBox((PhOBBox*)el);
        DrawOBBoxShape((PhOBBox*)el);
        break;
    case 5:
        DrawWall((PhWall*)el);
        break;
    }
}

// 0x8013DCD0
// NONMATCHING: target frame 0x40 (colour at sp+0x38, 0x2C of unexplained locals below it), the g clamp
// as a ternary-like ble/b pair, and the colour packed with the 0xFF000000 oris last
void DrawBox(PhCollEl* el) {
    if (s_maxDepth != 0 && el->m_depth > s_maxDepth) {
        return;
    }
    if (s_onlyDepth != 0 && s_onlyDepth != el->m_depth) {
        return;
    }
    int r = (el->m_depth - 1) * 25;
    int g = 255 - r;
    if (g <= 0) {
        g = 0;
    }
    if (r > 255) {
        r = 255;
    }
    pddiColour colour(r, 0, g, 255);
    fn_8013EA64(el->m_pos, el->m_extents, colour);
}

// 0x8013DD6C
void DrawCyl(PhCyl* cyl) {
    rmt::Vector a;
    rmt::Vector b;
    pddiColour colour(0xFF00FF00);
    float h = cyl->m_halfLength;
    a.x = cyl->m_pos.x + cyl->m_axis.x * h;
    a.y = cyl->m_pos.y + cyl->m_axis.y * h;
    a.z = cyl->m_pos.z + cyl->m_axis.z * h;
    float nh = -cyl->m_halfLength;
    b.x = cyl->m_pos.x + cyl->m_axis.x * nh;
    b.y = cyl->m_pos.y + cyl->m_axis.y * nh;
    b.z = cyl->m_pos.z + cyl->m_axis.z * nh;
    fn_8013E848(a, b, colour, colour);
    if (!cyl->m_flat) {
        rmt::Vector p;
        h = cyl->m_halfLength;
        p.x = cyl->m_pos.x + cyl->m_axis.x * h;
        p.y = cyl->m_pos.y + cyl->m_axis.y * h;
        p.z = cyl->m_pos.z + cyl->m_axis.z * h;
        fn_8013EC40(p, cyl->m_cylRadius, colour);
        nh = -cyl->m_halfLength;
        p.x = cyl->m_pos.x + cyl->m_axis.x * nh;
        p.y = cyl->m_pos.y + cyl->m_axis.y * nh;
        p.z = cyl->m_pos.z + cyl->m_axis.z * nh;
        fn_8013EC40(p, cyl->m_cylRadius, colour);
    }
}

// 0x8013DEE8
void DrawSphere(PhSphere* sphere) {
    pddiColour colour(0xFF00FF00);
    fn_8013EC40(sphere->m_pos, sphere->m_radius, colour);
}

// 0x8013DF24
void DrawOBBox(PhOBBox* box) {
    rmt::Vector c;
    rmt::Vector a;
    rmt::Vector b;
    pddiColour colour(0xFF00FF00);
    for (int i = 0; i < 4; i++) {
        box->GetCorner(&c, i);
        a.x = box->m_pos.x + c.x;
        a.y = box->m_pos.y + c.y;
        a.z = box->m_pos.z + c.z;
        b.x = box->m_pos.x - c.x;
        b.y = box->m_pos.y - c.y;
        b.z = box->m_pos.z - c.z;
        fn_8013E848(a, b, colour, colour);
    }
}

// 0x8013DFE8
// NONMATCHING: target declares u, v, a, b before the colour (stack order u/v/a/b/colour), has 0x10 more
// of inline temps below, keeps the "* 1.0f" multiply and packs the colour with the 0xFF000000 oris last
void DrawWall(PhWall* wall) {
    int r = (wall->m_depth - 1) * 25;
    pddiColour colour(r, 0, 255 - r, 255);
    rmt::Vector v(1.0f, 1.0f, 1.0f);
    rmt::Vector u;
    u.CrossProduct(v, wall->m_normal);
    v.CrossProduct(u, wall->m_normal);
    u.Normalize();
    v.Normalize();
    u.x *= 4.0f;
    u.y *= 4.0f;
    u.z *= 4.0f;
    v.x *= 4.0f;
    v.y *= 4.0f;
    v.z *= 4.0f;
    rmt::Vector a;
    rmt::Vector b;
    a.x = wall->m_pos.x + (u.x + v.x);
    a.y = wall->m_pos.y + (u.y + v.y);
    a.z = wall->m_pos.z + (u.z + v.z);
    b.x = wall->m_pos.x + (-u.x - v.x);
    b.y = wall->m_pos.y + (-u.y - v.y);
    b.z = wall->m_pos.z + (-u.z - v.z);
    fn_8013E848(a, b, colour, colour);
    a.x = wall->m_pos.x + (-u.x + v.x);
    a.y = wall->m_pos.y + (-u.y + v.y);
    a.z = wall->m_pos.z + (-u.z + v.z);
    b.x = wall->m_pos.x + (u.x - v.x);
    b.y = wall->m_pos.y + (u.y - v.y);
    b.z = wall->m_pos.z + (u.z - v.z);
    fn_8013E848(a, b, colour, colour);
    a = wall->m_pos;
    u.x = wall->m_normal.x * 1.0f;
    u.y = wall->m_normal.y * 1.0f;
    u.z = wall->m_normal.z * 1.0f;
    b.x = u.x + wall->m_pos.x;
    b.y = u.y + wall->m_pos.y;
    b.z = u.z + wall->m_pos.z;
    fn_8013E848(a, b, colour, colour);
}

// 0x8013E270
// NONMATCHING: stack layout
void DrawOBBoxShape(PhOBBox* box) {
    tDebugShader* shader = new tDebugShader;
    shader->AddRef();
    rmt::Vector lo(-box->m_halfExtents[0], -box->m_halfExtents[1], -box->m_halfExtents[2]);
    rmt::Vector hi(box->m_halfExtents[0], box->m_halfExtents[1], box->m_halfExtents[2]);
    P3dStack()->Push();
    rmt::Matrix m;
    m.Row(0) = box->m_axes[0];
    m.Row(1) = box->m_axes[1];
    m.Row(2) = box->m_axes[2];
    m.Row(3) = box->m_pos;
    P3dStack()->Multiply(m);
    hi.x *= 1.1f;
    hi.y *= 1.1f;
    hi.z *= 1.1f;
    lo.x *= 1.1f;
    lo.y *= 1.1f;
    lo.z *= 1.1f;
    tColour colour(0xFFFF0000);
    fn_801438EC(lo, hi, shader, colour, true);
    P3dStack()->Pop();
    fn_8015A4C0(shader);
}

// 0x8013E474
// NONMATCHING: stack frame size and fmuls operand order
void DrawSphereShape(PhSphere* sphere) {
    tDebugShader* shader = new tDebugShader;
    shader->AddRef();
    fn_80144870(sphere->m_pos, shader, tColour(0xFFFF0000), 1.1f * sphere->m_baseRadius, 4.0f, 4.0f);
    fn_8015A4C0(shader);
}

// 0x8013E51C
// NONMATCHING: end-point computation order and stack layout
void DrawCylShape(PhCyl* cyl) {
    tDebugShader* shader = new tDebugShader;
    shader->AddRef();
    rmt::Vector axis(cyl->m_axis.x * cyl->m_halfLength, cyl->m_axis.y * cyl->m_halfLength, cyl->m_axis.z * cyl->m_halfLength);
    rmt::Vector top(cyl->m_pos.x + axis.x, cyl->m_pos.y + axis.y, cyl->m_pos.z + axis.z);
    rmt::Vector bottom(cyl->m_pos.x - axis.x, cyl->m_pos.y - axis.y, cyl->m_pos.z - axis.z);
    fn_8014528C(bottom, top, shader, tColour(0xFF00FF00), 1.1f * cyl->m_cylRadius, 4.0f, 4.0f);
    fn_8015A4C0(shader);
}

// 0x8013E63C
// (__sinit_PhSTreeObj_cpp: the header statics)

