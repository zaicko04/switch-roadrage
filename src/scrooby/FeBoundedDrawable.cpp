// The FeBoundedDrawable TU: .text 0x801053E0-0x80105C2C (ending with the compiler-generated
// Scrooby::BoundedDrawable and Scrooby::Drawable interface thunks), .data 0x80246348-0x80246640.
#include "scrooby/FeBoundedDrawable.h"

// TODO(header): pure3d tBox3D (as in game/SimpsonGeometry.h)
#ifndef PURE3D_TBOX3D_TODO_SCROOBY
#define PURE3D_TBOX3D_TODO_SCROOBY
struct tBox3D {
    rmt::Vector low;  // 0x0
    rmt::Vector high; // 0xC
};
#endif
// end TODO(header)

// TODO(header): the pure3d drawable resolved from a Scrooby resource (only the slot used here)
class FeResourceDrawable {
public:
    virtual void vf08();
#ifdef PORT
    virtual void port_dtor_slot_vf08(); // GCC's second destructor slot (tDrawable's dtor is vf08)
#endif
    virtual void vf0C();
    virtual void vf10();
    virtual void vf14();
    virtual void GetBoundingBox(tBox3D* box); // +0x18
};
// end TODO(header)

// TODO(header): FeScreenResolution (instance getter fn_80104A3C) / p3d context / matrix stack
extern "C" void* fn_80104A3C();
extern "C" int fn_80104AC0(void* resolution);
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
class tMatrixStack {
public:
    virtual void vf08();
#ifdef PORT
    virtual void port_dtor_slot_vf08(); // GCC's second destructor slot
#endif
    virtual void vf0C();
    virtual void LoadIdentity();                 // +0x10
    virtual void Push();                         // +0x14
    virtual void Pop();                          // +0x18
    virtual void Multiply(const rmt::Matrix& m); // +0x1C
    virtual void vf20();
    virtual void vf24();
    virtual void vf28();
    virtual void vf2C();
    virtual void vf30();
    virtual void vf34();
    virtual void Translate(float x, float y, float z); // +0x38
};
struct tContextData {
    unsigned char m_pad0[0xF0];
    pddiDisplay* GetDisplay() { return m_display; }
    pddiDisplay* m_display; // 0xF0
};
struct tPlatformData {
    tContextData* GetContext() { return m_context; }
    tContextData* m_context; // 0x0
};
extern "C" tPlatformData* fn_801402F0();
extern "C" tMatrixStack* fn_80143198(tContextData* ctx, int i);
// end TODO(header)

// 0x801053E0
FeBoundedDrawable::FeBoundedDrawable(const char* name) : FeDrawable(name) {
    FeBoundedDrawable::fn_80107E04();
}

// 0x801054C8
FeBoundedDrawable::~FeBoundedDrawable() {
}

// 0x80105560
// Matches ignoring reloc names (the display comes through the GetContext()/GetDisplay() accessors).
void FeBoundedDrawable::GetBoundingBox(int& x1, int& y1, int& x2, int& y2) {
    int x;
    int y;
    FeDrawable::GetPosition(x, y);
    x1 = x;
    y1 = y;
    x2 = x1 + m_width;
    y2 = y1 + m_height;
    pddiDisplay* display = fn_801402F0()->GetContext()->GetDisplay();
    float height = fn_80104AC0(fn_80104A3C());
    float scale = display->GetHeight() / height;
    y2 = y2 * scale;
}

// 0x80105668
void FeBoundedDrawable::GetBoundingBoxSize(int& width, int& height) {
    width = m_width;
    height = m_height;
}

// 0x8010567C
void FeBoundedDrawable::fn_80107E04() {
    FeDrawable::fn_80107E04();
    m_width = 0;
    m_height = 0;
    m_hJustify = Left;
    m_vJustify = Top;
    m_dirty = true;
}

// 0x801056C8
void FeBoundedDrawable::SetHorizontalJustification(int justification) {
    m_hJustify = justification;
    m_dirty = true;
}

// 0x801056D8
void FeBoundedDrawable::SetVerticalJustification(int justification) {
    m_vJustify = justification;
    m_dirty = true;
}

// 0x801056E8
void FeBoundedDrawable::fn_801056E8() {
    fn_80143198(fn_801402F0()->m_context, 0)->Translate(m_offsetX, m_offsetY, 0.0f);
}

// 0x8010573C
void FeBoundedDrawable::SetBoundingBoxSize(int width, int height) {
    m_width = width;
    m_height = height;
    m_dirty = true;
}

// 0x80105750
void FeBoundedDrawable::UpdateJustification() {
    float boxWidth;
    float boxHeight;
    float x0;
    float y0;
    tBox3D box;
    fn_80107D5C(0, 0, x0, y0);
    FeResourceDrawable* drawable = (FeResourceDrawable*)fn_80107B0C();
    if (drawable != 0) {
        drawable->GetBoundingBox(&box);
        float width = box.high.x - box.low.x;
        float height = box.high.y - box.low.y;
        fn_80107D5C(m_width, m_height, boxWidth, boxHeight);
        switch (m_hJustify) {
        case Right:
            m_offsetX = boxWidth - width;
            break;
        case Centre:
            m_offsetX = (boxWidth - width) / 2.0f;
            break;
        case Left:
        default:
            m_offsetX = x0;
            break;
        }
        switch (m_vJustify) {
        case Bottom:
            m_offsetY = y0;
            break;
        case Centre:
            m_offsetY = boxHeight / 2.0f - height / 2.0f;
            break;
        case Top:
        default:
            m_offsetY = boxHeight - height;
            break;
        }
    } else {
        m_offsetX = 0.0f;
        m_offsetY = 0.0f;
    }
}

// The offset vector comes from a by-value inline (its result temporary leaves the target's extra
// 4-byte slot below the Vector).
inline rmt::Vector MakeOffset(float x, float y) {
    return rmt::Vector(x, y, 0.0f);
}

// 0x801058A4
rmt::Matrix* FeBoundedDrawable::fn_80107A34() {
    if (m_dirty) {
        UpdateJustification();
        m_dirty = false;
    }
    static rmt::Matrix translation;
    static rmt::Matrix result;
    translation.Identity();
    translation.FillTranslate(MakeOffset(m_offsetX, m_offsetY));
    result.Mult(translation, m_matrix);
    return &result;
}

// 0x80105964
rmt::Matrix* FeBoundedDrawable::fn_80107A3C() {
    if (m_dirty) {
        UpdateJustification();
        m_dirty = false;
    }
    static rmt::Matrix translation;
    static rmt::Matrix result;
    translation.Identity();
    translation.FillTranslate(MakeOffset(m_offsetX, m_offsetY));
    result.Mult(translation, m_matrix);
    return &result;
}

// Compiler-generated thunks (Scrooby::BoundedDrawable, then Scrooby::Drawable interface), in reverse slot order.
// @rename 0x80105A24 @192@8@GetBoundingBox__17FeBoundedDrawableFRiRiRiRi
// @rename 0x80105A38 @192@8@GetBoundingBoxSize__17FeBoundedDrawableFRiRi
// @rename 0x80105A4C @192@8@SetVerticalJustification__17FeBoundedDrawableFi
// @rename 0x80105A60 @192@8@SetHorizontalJustification__17FeBoundedDrawableFi
// @rename 0x80105A74 @192@8@SetBoundingBoxSize__17FeBoundedDrawableFii
// @rename 0x80105A88 @184@4@Translate__10FeDrawableFii
// @rename 0x80105A9C @184@4@SetVisible__10FeDrawableFb
// @rename 0x80105AB0 @184@4@SetTranslation__10FeDrawableFii
// @rename 0x80105AC4 @184@4@SetTransform__10FeDrawableFRCQ23rmt6Matrix
// @rename 0x80105AD8 @184@4@SetPosition__10FeDrawableFii
// @rename 0x80105AEC @184@4@SetColour__10FeDrawableF7tColour
// @rename 0x80105B00 @184@4@SetAlpha__10FeDrawableFf
// @rename 0x80105B14 @184@4@Scale__10FeDrawableFf
// @rename 0x80105B28 @184@4@Scale__10FeDrawableFfff
// @rename 0x80105B3C @184@4@RotateZ__10FeDrawableFf
// @rename 0x80105B50 @184@4@RotateY__10FeDrawableFf
// @rename 0x80105B64 @184@4@RotateX__10FeDrawableFf
// @rename 0x80105B78 @184@4@Rotate__10FeDrawableFffff
// @rename 0x80105B8C @184@4@ResetTransformation__10FeDrawableFv
// @rename 0x80105BA0 @184@4@IsVisible__10FeDrawableFv
// @rename 0x80105BB4 @184@4@GetMatrix__10FeDrawableFv
// @rename 0x80105BC8 @184@4@GetBoundingBox__17FeBoundedDrawableFRiRiRiRi
// @rename 0x80105BDC @184@4@GetBoundingBoxSize__17FeBoundedDrawableFRiRi
// @rename 0x80105BF0 @184@4@GetPosition__10FeDrawableFRiRi
// @rename 0x80105C04 @184@4@GetColour__10FeDrawableFv
// @rename 0x80105C18 @184@4@GetAlpha__10FeDrawableFv
