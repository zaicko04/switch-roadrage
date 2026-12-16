// The FeDrawable TU: .text 0x8010788C-0x80108AB0, .data 0x80246740-0x80246900.
// UNIT-NOTE: scrooby/FeDrawable_2.cpp (0x80108934-0x80108AB0) is this TU's tail: the
// compiler-generated Scrooby::Drawable-interface thunks; it #includes this file.
#include "scrooby/FeDrawable.h"

// TODO(header): the Scrooby core object returned by fn_80104900 (FeApp / Fe2DCore; slots used here)
class FeCore {
public:
    virtual void vf08() = 0;
    virtual void vf0C() = 0;
    virtual void* vf10(FeDrawable* drawable) = 0;          // +0x10 (resolve a drawable's resource)
    virtual void vf14() = 0;
    virtual void vf18() = 0;
    virtual void vf1C() = 0;
    virtual void vf20() = 0;
    virtual void ReleaseResource(void* resource) = 0;      // +0x24
    virtual void vf28() = 0;
    virtual void vf2C(void* parentResource, void* resource) = 0; // +0x2C
};
extern "C" FeCore* fn_80104900();
extern "C" void* fn_80104A28(FeCore* core, void* resource);
extern "C" int fn_80116420(FeCore* core);                 // screen width
extern "C" int fn_80116458(FeCore* core);                 // screen height
extern "C" void fn_80116394(FeCore* core, void* resource, void* arg);
// end TODO(header)

// TODO(header): FeScreenResolution (Singleton; instance pointer lbl_802A9808)
struct FeResolution {
    int m_unk0;   // 0x0
    int m_width;  // 0x4
    int m_height; // 0x8
};
extern "C" FeResolution* lbl_802A9808;
extern "C" void* fn_80104A3C();
extern "C" int fn_80104AC0(void* resolution);
// end TODO(header)

// TODO(header): p3d context / pddi display (only what is used here)
class pddiDisplay {
public:
    virtual void vf08();
    virtual void vf0C();
    virtual void vf10();
    virtual void vf14();
#ifdef PORT
    virtual void port_dtor_slot_vf14(); // GCC's second destructor slot
#endif
    virtual void vf18();
    virtual void vf1C();
    virtual int GetHeight(); // +0x20 (meaning guessed)
};
struct tContextData {
    unsigned char m_pad0[0xF0];
    pddiDisplay* m_display; // 0xF0
};
extern "C" tContextData** fn_801402F0();
// end TODO(header)

// TODO(header): radmath functions not yet in radmath/matrix.hpp
extern "C" void fn_801A2194(rmt::Matrix* m, float angle, const rmt::Vector* axis); // FillRotate
// end TODO(header)

// Header-level statics seen in many TUs (each TU has its own copy).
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

inline int ResW() { int w = lbl_802A9808->m_width; return w; }
inline int ResH() { int h = lbl_802A9808->m_height; return h; }

// 0x8010788C
FeDrawable::FeDrawable(const char* name) {
    m_resource = 0;
    m_unk24 = 0;
    m_parent = 0;
    m_colour.c = 0xFFFFFFFF;
    m_alpha = 1.0f;
    m_posX = 0.0f;
    m_posY = 0.0f;
    SetName(name);
    FeDrawable::fn_80107E04();
}

// 0x8010795C
FeDrawable::~FeDrawable() {
    if (m_resource != 0) {
        fn_80104900()->ReleaseResource(m_resource);
    }
    if (m_unk24 != 0) {
        fn_8015A4C0(m_unk24);
        m_unk24 = 0;
    }
}

// 0x80107A10
int* FeDrawable::fn_80107A10() {
    return m_unk74;
}

// 0x80107A18
void FeDrawable::DrawDirect(tColour colour) {
}

// 0x80107A1C
float FeDrawable::GetAlpha() {
    return m_alpha;
}

// 0x80107A24
const tColour& FeDrawable::GetColour() {
    return m_colour;
}

// 0x80107A2C
float FeDrawable::fn_80107A2C() {
    return m_unk84;
}

// 0x80107A34
rmt::Matrix* FeDrawable::fn_80107A34() {
    return &m_matrix;
}

// 0x80107A3C
rmt::Matrix* FeDrawable::fn_80107A3C() {
    return &m_matrix;
}

// 0x80107A44
void FeDrawable::GetPosition(int& x, int& y) {
    float fh = ResH(); // unused (dead conversion slot, see fn_80107B40)
    fn_80107B40(m_posX, m_posY, x, y);
    pddiDisplay* display = (*fn_801402F0())->m_display;
    float height = fn_80104AC0(fn_80104A3C());
    float scale = display->GetHeight() / height;
    y = y * scale;
}

// 0x80107B0C
void* FeDrawable::fn_80107B0C() {
    return fn_80104A28(fn_80104900(), m_resource);
}

// 0x80107B40
void FeDrawable::fn_80107B40(float x, float y, int& outX, int& outY) {
    float fw = ResW(); // unused (kept: reproduces the target's dead conversion slots)
    float fh = ResH(); // unused
    int height = lbl_802A9808->m_height;
    int width = lbl_802A9808->m_width;
    float fy = y * height;
    fy = fy * width / height;
    outY = fy;
    outX = x * width;
}

// 0x80107BD8
bool FeDrawable::fn_80107BD8() {
    return m_unk70;
}

// 0x80107BE0
int FeDrawable::fn_80107BE0() {
    return 0;
}

// 0x80107BE8
bool FeDrawable::IsVisible() {
    return m_visible;
}

// 0x80107BF0
// NONMATCHING: int->float conversion temps get other stack slots/scheduling (target groups mod/col/fctiwz per channel, red highest); frame 8 smaller. Inline per-channel helpers and dead locals don't reproduce it
void FeDrawable::fn_80107BF0(tColour& colour, const tColour& modulate) {
    float a = modulate.Alpha() / 255.0f;
    float r = modulate.Red() / 255.0f;
    float g = modulate.Green() / 255.0f;
    float b = modulate.Blue() / 255.0f;
    float ca = colour.Alpha();
    float cr = colour.Red();
    float cg = colour.Green();
    float cb = colour.Blue();
    colour.SetAlpha(a * ca);
    colour.SetRed(r * cr);
    colour.SetGreen(g * cg);
    colour.SetBlue(b * cb);
}

// 0x80107D5C
void FeDrawable::fn_80107D5C(int x, int y, float& outX, float& outY) {
    float fw = ResW(); // unused (kept: reproduces the target's dead conversion slots)
    float fh = ResH(); // unused
    float fx = (float)x / ResW();
    float fy = (float)y / ResH() * ResH() / ResW();
    outX = fx;
    outY = fy;
}

// 0x80107E04
void FeDrawable::fn_80107E04() {
    m_visible = true;
    m_unk70 = false;
    m_unk84 = 1.0f;
    FeDrawable::ResetTransformation();
}

// 0x80107E3C
void FeDrawable::ResetTransformation() {
    m_matrix.Identity();
}

// 0x80107E60
void FeDrawable::Rotate(float axisX, float axisY, float axisZ, float degrees) {
    rmt::Matrix rotation;
    rotation.Identity();
    rmt::Vector axis(axisX, axisY, axisZ);
#ifdef PORT
    // The stand-in above has the GameCube register order; on x86 call the real member.
    rotation.FillRotation(axis, 6.2831855f * (degrees / 360.0f));
#else
    fn_801A2194(&rotation, 6.2831855f * (degrees / 360.0f), &axis);
#endif
    m_matrix.Mult(rotation);
}

// 0x80107F0C
void FeDrawable::RotateX(float degrees) {
    Rotate(1.0f, 0.0f, 0.0f, degrees);
}

// 0x80107F48
void FeDrawable::RotateY(float degrees) {
    Rotate(0.0f, 1.0f, 0.0f, degrees);
}

// 0x80107F84
void FeDrawable::RotateZ(float degrees) {
    Rotate(0.0f, 0.0f, 1.0f, degrees);
}

// 0x80107FC0
void FeDrawable::Scale(float scale) {
    Scale(scale, scale, scale);
}

// 0x80107FF4
void FeDrawable::Scale(float x, float y, float z) {
    rmt::Matrix scale;
    scale.Identity();
    scale.FillScale(x, y, z);
    m_matrix.Mult(scale);
}

// 0x80108088
void FeDrawable::SetAlpha(float alpha) {
    fn_801080C8(alpha);
    Refresh();
}

// 0x801080C8
void FeDrawable::fn_801080C8(float alpha) {
    m_alpha = alpha;
    m_colour.Set(m_colour.Red(), m_colour.Green(), m_colour.Blue(), (char)(255.0f * alpha));
}

// 0x80108108
void FeDrawable::fn_80108108(float x1, float y1, float x2, float y2) {
    int width = fn_80116420(fn_80104900());
    int height = fn_80116458(fn_80104900());
    m_unk70 = true;
    m_unk74[1] = y2 * height;
    m_unk74[3] = y1 * height;
    m_unk74[0] = x1 * width;
    m_unk74[2] = x2 * width;
}

// 0x8010820C
void FeDrawable::SetColour(tColour colour) {
    fn_80108264(colour);
    Refresh();
}

// 0x80108264
void FeDrawable::fn_80108264(tColour colour) {
    m_colour.Set(colour.Red(), colour.Green(), colour.Blue(), colour.Alpha());
}

// 0x80108280
void FeDrawable::fn_80108280(FeDrawable* parent) {
    m_parent = parent;
}

// 0x80108288
void FeDrawable::SetTransform(const rmt::Matrix& matrix) {
    m_matrix = matrix;
}

// 0x801082B0
void FeDrawable::SetTranslation(int x, int y) {
    float fx;
    float fy;
    fn_80107D5C(x, y, fx, fy);
    fn_80108364(fx, fy);
}

// 0x80108364
void FeDrawable::fn_80108364(float x, float y) {
    rmt::Vector& row = m_matrix.Row(3);
    row.x = x;
    row.y = y;
}

// Inline helper (its parameters let CW reuse this/resource's saved registers).
inline void AttachResource(FeDrawable* parent, void* own) {
    fn_80104900()->vf2C(parent->m_resource, own);
}

// 0x80108370
void FeDrawable::fn_80108370(void* resource) {
    if (m_resource != 0) {
        if (m_parent != 0) {
            m_parent->fn_801085D4(m_resource);
        }
        fn_80104900()->ReleaseResource(m_resource);
    }
    m_resource = resource;
    FeDrawable* parent = m_parent;
    if (parent != 0) {
        AttachResource(parent, m_resource);
    }
}

// 0x80108404
void FeDrawable::SetVisible(bool visible) {
    if (visible == true) {
        m_unk84 = 1.0f;
    } else {
        m_unk84 = 0.0f;
    }
    m_visible = visible;
}

// 0x8010842C
void FeDrawable::fn_8010842C() {
    m_resource = 0;
    Refresh();
}

// 0x80108460
// NONMATCHING: frame 0xC8 smaller (target 0x1E0) and conversion scheduling differs; inlined fn_80107D5C calls give worse code
void FeDrawable::Translate(int x, int y) {
    rmt::Matrix translation;
    int width;
    int height;
    height = lbl_802A9808->m_height;
    width = lbl_802A9808->m_width;
    translation.Identity();
    float y1 = (float)y / height * height / width;
    float x1 = (float)x / width;
    float y0 = (float)0 / height * height / width;
    float x0 = (float)0 / width;
    translation.FillTranslate(rmt::Vector(x1 - x0, y1 - y0, 0.0f));
    m_matrix.Mult(translation);
}

// 0x801085D4
void FeDrawable::fn_801085D4(void* arg) {
    fn_80116394(fn_80104900(), m_resource, arg);
}

// 0x80108610
// NONMATCHING: same conversion-slot/scheduling issue as fn_80107BF0 (inlined)
void FeDrawable::fn_80108610(tColour& colour) {
    fn_80107BF0(colour, m_colour);
}

// 0x8010877C
rmt::Matrix& FeDrawable::GetMatrix() {
    return m_matrix;
}

// 0x80108784
void FeDrawable::fn_80108784(float& x, float& y) {
    x = m_posX;
    y = m_posY;
}

// 0x80108798
void FeDrawable::SetPosition(int x, int y) {
    fn_80107D5C(x, y, m_posX, m_posY);
}

// 0x80108840
void FeDrawable::fn_80108840(int dx, int dy) {
    float fx;
    float fy;
    fn_80107D5C(dx, dy, fx, fy);
    m_posX += fx;
    m_posY += fy;
}

// @rename 0x801088F8 __sinit_FeDrawable_cpp

// (merged from scrooby/FeDrawable_2.cpp)
// @rename 0x80108934 @152@4@Translate__10FeDrawableFii
// @rename 0x80108948 @152@4@SetVisible__10FeDrawableFb
// @rename 0x8010895C @152@4@SetTranslation__10FeDrawableFii
// @rename 0x80108970 @152@4@SetTransform__10FeDrawableFRCQ23rmt6Matrix
// @rename 0x80108984 @152@4@SetPosition__10FeDrawableFii
// @rename 0x80108998 @152@4@SetColour__10FeDrawableF7tColour
// @rename 0x801089AC @152@4@SetAlpha__10FeDrawableFf
// @rename 0x801089C0 @152@4@Scale__10FeDrawableFf
// @rename 0x801089D4 @152@4@Scale__10FeDrawableFfff
// @rename 0x801089E8 @152@4@RotateZ__10FeDrawableFf
// @rename 0x801089FC @152@4@RotateY__10FeDrawableFf
// @rename 0x80108A10 @152@4@RotateX__10FeDrawableFf
// @rename 0x80108A24 @152@4@Rotate__10FeDrawableFffff
// @rename 0x80108A38 @152@4@ResetTransformation__10FeDrawableFv
// @rename 0x80108A4C @152@4@IsVisible__10FeDrawableFv
// @rename 0x80108A60 @152@4@GetMatrix__10FeDrawableFv
// @rename 0x80108A74 @152@4@GetPosition__10FeDrawableFRiRi
// @rename 0x80108A88 @152@4@GetColour__10FeDrawableFv
// @rename 0x80108A9C @152@4@GetAlpha__10FeDrawableFv
