// @rename 0x8011DEE0 __nw__17FeAllocatesMemoryFUli

#include "scrooby/FePure3dObject.h"
#include "scrooby/FeResourceEntry.h"

// TODO(header): Pure3D objects used here (slot names are guesses; only the offsets are known)
#ifndef TODO_HEADER_FEPURE3D_P3D
#define TODO_HEADER_FEPURE3D_P3D
class tCamera : public tRefCounted {
public:
    virtual void vf0C();
    virtual void vf10();
    virtual void vf14();
    virtual void vf18();
    virtual void vf1C();
    virtual void vf20();
    virtual int GetNear(); // +0x24
    virtual int GetFar(); // +0x28
    virtual void vf2C();
    virtual void vf30();
    virtual void vf34();
    virtual void vf38();
    virtual void vf3C();
    virtual void vf40();
    virtual void vf44();
    virtual void vf48();
    virtual void vf4C();
    virtual void vf50();
    virtual void vf54();
    virtual void SetupProjection(); // +0x58
};
class tDrawable : public tRefCounted {
public:
    virtual void Display(); // +0xC
};
class tFrameController : public tRefCounted {
public:
    virtual void Reset(int mode); // +0xC
};
class FePddiContext {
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
    virtual void vf20();
    virtual void vf24();
    virtual void vf28();
    virtual void vf2C();
    virtual void vf30();
    virtual void vf34();
    virtual void vf38();
    virtual void vf3C();
    virtual void vf40();
    virtual void vf44();
    virtual void vf48();
    virtual void vf4C();
    virtual void vf50();
    virtual void vf54();
    virtual void vf58();
    virtual void SetScissor(float x1, float y1, float x2, float y2); // +0x5C
    virtual void vf60();
    virtual void vf64();
    virtual void vf68();
    virtual void SetViewWindow(int* rect); // +0x6C
    virtual void vf70();
    virtual void vf74();
    virtual void vf78();
    virtual void vf7C();
    virtual void vf80();
    virtual void vf84();
    virtual void vf88();
    virtual void vf8C();
    virtual void vf90();
    virtual void vf94();
    virtual void vf98();
    virtual void vf9C();
    virtual void vfA0();
    virtual void vfA4();
    virtual void vfA8();
    virtual void vfAC();
    virtual void vfB0();
    virtual void vfB4();
    virtual void vfB8();
    virtual void vfBC();
    virtual void vfC0();
    virtual void vfC4();
    virtual void vfC8();
    virtual void vfCC();
    virtual void vfD0();
    virtual void vfD4();
    virtual void vfD8();
    virtual void vfDC();
    virtual void SetZCompare(int mode); // +0xE0
    virtual void vfE4();
    virtual void vfE8();
    virtual void vfEC();
    virtual void vfF0();
    virtual void vfF4();
    virtual void vfF8();
    virtual void vfFC();
    virtual void vf100();
    virtual void vf104();
    virtual void vf108();
    virtual void vf10C();
    virtual void vf110();
    virtual void vf114();
    virtual void vf118();
    virtual void vf11C();
    virtual void vf120();
    virtual void vf124();
    virtual void vf128();
    virtual void vf12C();
    virtual void vf130();
    virtual void vf134();
    virtual void vf138();
    virtual void vf13C();
    virtual void vf140();
    virtual void vf144();
    virtual void vf148();
    virtual void vf14C();
    virtual void vf150();
    virtual void vf154();
    virtual void vf158();
    virtual void vf15C();
    virtual void vf160();
    virtual void vf164();
    virtual void vf168();
    virtual void PushState(int mask); // +0x16C
    virtual void PopState(int mask); // +0x170
};
class FeMatrixStack {
public:
    virtual void vf08();
#ifdef PORT
    virtual void port_dtor_slot_vf08(); // GCC's second destructor slot
#endif
    virtual void vf0C();
    virtual void LoadIdentity(); // +0x10
    virtual void Push(); // +0x14
    virtual void Pop(); // +0x18
    virtual void Multiply(const rmt::Matrix& m); // +0x1C
};
struct FeP3dContext {
    char m_unk0[0xEC];
    FePddiContext* GetPddi() { return m_pddi; }
    FePddiContext* m_pddi; // 0xEC
};
struct FeP3dContextRef {
    FeP3dContext* GetContext() { return m_context; }
    FeP3dContext* m_context; // 0x0
};
struct tView {
    char m_unk0[0x18];
    tCamera* m_camera; // 0x18
};
extern "C" FeP3dContextRef* fn_801402F0();                           // p3d context accessor
extern "C" FeMatrixStack* fn_80143198(FeP3dContext* ctx, int index); // matrix stack
extern "C" tView* fn_8014315C(FeP3dContext* ctx);                    // current view
extern "C" void fn_80143154(FeP3dContext* ctx, tView* view);         // set view
extern "C" void fn_801431A0(FeP3dContext* ctx, int nearPlane, int farPlane);
extern "C" void fn_801645CC(tView* view, tCamera* camera);           // tView::SetCamera
// p3d::context / p3d::pddi / p3d::stack. The forms (accessor vs field, named local) are fitted to
// the frame sizes of DrawDirect and DrawWithCamera: each accessor level leaves a stack slot.
inline FeP3dContext* P3dContextRaw() { return fn_801402F0()->m_context; }
inline FeP3dContext* P3dContextAcc() { return fn_801402F0()->GetContext(); }
inline FeP3dContext* P3dContext() {
    FeP3dContext* context = fn_801402F0()->GetContext();
    return context;
}
inline FePddiContext* P3dPddi() { return P3dContextRaw()->GetPddi(); }
inline FeMatrixStack* P3dStack() { return fn_80143198(P3dContextAcc(), 0); }
#endif
// end TODO(header)

// TODO(header): FeApp / FeResourceManager / Fe2DCore
#ifndef TODO_HEADER_FEPURE3D_APP
#define TODO_HEADER_FEPURE3D_APP
class FeApp;
class FeResourceManager;
class Fe2DCore;
struct FePure3dFileEntry {
    tDrawable* m_drawable;         // 0x0
    tCamera* m_camera;             // 0x4
    tFrameController* m_animation; // 0x8
};
extern "C" FeApp* fn_80104A3C();                       // FeApp::GetInstance
extern "C" FeResourceManager* fn_80105090(FeApp* app); // FeApp::GetResourceManager
extern "C" FePure3dFileEntry* fn_8011A1F0(FeResourceManager* rm, int resource);
extern "C" Fe2DCore* fn_80104900();                    // Fe2DCore::GetInstance
extern "C" void fn_80115CE8(Fe2DCore* core, FeDrawable* owner, void* resource, tDrawable* drawable);
extern "C" void* fn_80115C9C(Fe2DCore* core, FeDrawable* owner, tDrawable* drawable);
#endif
// end TODO(header)

// 0x8011022C
FePure3dObject::FePure3dObject(const char* name, int x, int y)
    : FeBoundedDrawable(name), m_camera(0), m_animation(0), m_drawable(0) {
    fn_80107D5C(x, y, m_posX, m_posY);
    fn_80107E04();
}

// 0x801103D4
FePure3dObject::~FePure3dObject() {
    if (m_camera) {
        fn_8015A4C0(m_camera);
        m_camera = 0;
    }
    if (m_animation) {
        fn_8015A4C0(m_animation);
        m_animation = 0;
    }
    if (m_drawable) {
        fn_8015A4C0(m_drawable);
        m_drawable = 0;
    }
}

// 0x801104EC
void FePure3dObject::fn_80107E04() {
    FeBoundedDrawable::fn_80107E04();
    SetAlphaValue(1.0f);
    SetColourValue(255, 255, 255);
    m_translateY = 0;
    m_translateX = 0;
}

// 0x80110544
void FePure3dObject::Refresh() {
    tCamera* oldCamera = m_camera;
    m_camera = GetCamera();
    if (m_camera) {
        m_camera->AddRef();
    }
    if (oldCamera) {
        fn_8015A4C0(oldCamera);
    }

    tFrameController* oldAnimation = m_animation;
    m_animation = GetAnimation();
    if (m_animation) {
        m_animation->AddRef();
    }
    if (oldAnimation) {
        fn_8015A4C0(oldAnimation);
    }

    tDrawable* drawable = GetDrawable();
    if (drawable) {
        if (m_resource) {
            fn_80115CE8(fn_80104900(), this, m_resource, drawable);
        } else {
            fn_80108370(fn_80115C9C(fn_80104900(), this, drawable));
        }
    }
}

// 0x80110640
// Matches ignoring reloc names (frame size comes from the p3d accessor inlines above).
void FePure3dObject::DrawDirect(tColour colour) {
    tColour c = colour;
    fn_80108610(c);
    P3dPddi()->PushState(-1);
    P3dPddi()->SetZCompare(1);
    P3dStack()->Push();
    rmt::Matrix* matrix = fn_80107A3C();
    rmt::Matrix scale;
    scale.Identity();
    scale.FillScale(0.01f, 0.01f, 0.01f);
    rmt::Matrix translate;
    translate.Identity();
    translate.FillTranslate(rmt::Vector(0.0f, 0.0f, -5.0f));
    P3dStack()->LoadIdentity();
    P3dStack()->Multiply(*matrix);
    P3dStack()->Multiply(scale);
    P3dStack()->Multiply(translate);
    ((tDrawable*)fn_80107B0C())->Display();
    P3dStack()->Pop();
    P3dPddi()->PopState(-1);
}

// 0x80110818
// NONMATCHING: matches once FeAllocatesMemory::operator new(size_t, int) (0x8011DEE0) is declared
// out of line in scrooby/FeAllocatesMemory.h; the inline wrapper there moves the heap load.
void FePure3dObject::AddPure3dFile(int resource) {
    FeResourceEntry* entry = new (lbl_802A4D4C) FeResourceEntry("", resource);
    AddChild(entry);
}

// 0x80110874
void FePure3dObject::SetAlpha(float alpha) {
    SetAlphaValue(alpha);
    Refresh();
}

// 0x801108B4
void FePure3dObject::SetAlphaValue(float alpha) {
    m_alpha = alpha;
    m_colour.Set(m_colour.Red(), m_colour.Green(), m_colour.Blue(), (int)(alpha * 255.0f));
}

// 0x801108F0
void FePure3dObject::SetCamera(tCamera* camera) {
    if (m_camera) {
        fn_8015A4C0(m_camera);
    }
    m_camera = camera;
    m_camera->AddRef();
}

// 0x80110940
void FePure3dObject::SetColour(int r, int g, int b) {
    SetColourValue(r, g, b);
    Refresh();
}

// 0x80110980
void FePure3dObject::SetColour(tColour colour) {
    fn_80108264(colour);
    Refresh();
}

// 0x801109D8
void FePure3dObject::fn_80108264(tColour colour) {
    SetColourValue(colour.Red(), colour.Green(), colour.Blue());
}

// 0x80110A08
void FePure3dObject::SetColourValue(int r, int g, int b) {
    m_colour.c = b | (g << 8) | (r << 16) | ((m_colour.c >> 24) << 24);
}

// 0x80110A2C
float FePure3dObject::GetAlpha() {
    return m_alpha;
}

// 0x80110A34
tCamera* FePure3dObject::GetCamera() {
    int resource = dynamic_cast<FeResourceEntry*>(GetChild(0))->m_resource;
    FePure3dFileEntry* file = fn_8011A1F0(fn_80105090(fn_80104A3C()), resource);
    if (file->m_camera) {
        return file->m_camera;
    }
    return m_camera;
}

// 0x80110AA4
tDrawable* FePure3dObject::GetDrawable() {
    if (m_drawable) {
        return m_drawable;
    }
    int resource = dynamic_cast<FeResourceEntry*>(GetChild(0))->m_resource;
    m_drawable = fn_8011A1F0(fn_80105090(fn_80104A3C()), resource)->m_drawable;
    return m_drawable;
}

// 0x80110B1C
// Matches ignoring reloc names (the early `return m_animation` in the if keeps it in r3).
tFrameController* FePure3dObject::GetAnimation() {
    if (m_animation == 0) {
        int resource = dynamic_cast<FeResourceEntry*>(GetChild(0))->m_resource;
        m_animation = fn_8011A1F0(fn_80105090(fn_80104A3C()), resource)->m_animation;
        return m_animation;
    }
    return m_animation;
}

// 0x80110B90
const tColour& FePure3dObject::GetColour() {
    return m_colour;
}

// 0x80110B98
void FePure3dObject::RestartAnimation() {
    if (m_animation) {
        m_animation->Reset(1);
    }
}

// 0x80110BD4
// NONMATCHING: frame size right (p3d accessor inlines above), but width/height sit 4 bytes lower
// in the target (0xA8/0xA4 vs 0xAC/0xA8): 4 bytes less below them, absorbed by frame rounding.
void FePure3dObject::DrawWithCamera() {
    tView* view = fn_8014315C(P3dContext());
    tCamera* oldCamera = view->m_camera;
    P3dPddi()->PushState(-1);
    P3dPddi()->SetZCompare(1);
    P3dStack()->Push();
    float width;
    float height;
    fn_80107D5C(m_width, m_height, width, height);
    float x1 = m_posX;
    float x2 = m_posX + width;
    float y1 = 1.0f - (height + m_posY);
    float y2 = 1.0f - m_posY;
    P3dStack()->LoadIdentity();
    fn_801645CC(view, m_camera);
    fn_80143154(P3dContext(), view);
    if (m_camera) {
        m_camera->SetupProjection();
        int nearPlane = m_camera->GetNear();
        int farPlane = m_camera->GetFar();
        fn_801431A0(P3dContext(), nearPlane, farPlane);
    }
    P3dPddi()->SetScissor(x1, y1, x2, y2);
    P3dPddi()->SetViewWindow(m_unk74);
    P3dStack()->Multiply(*FeDrawable::fn_80107A34());
    m_drawable->Display();
    fn_801645CC(view, oldCamera);
    fn_80143154(P3dContext(), view);
    P3dStack()->Pop();
    oldCamera->SetupProjection();
    P3dPddi()->PopState(-1);
}

// 0x80110E64
rmt::Matrix* FePure3dObject::fn_80107A34() {
    if (m_dirty) {
        UpdateBoundingBox();
        m_dirty = false;
    }
    return &m_matrix;
}

// 0x80110EAC
rmt::Matrix* FePure3dObject::fn_80107A3C() {
    return &m_matrix;
}

// 0x80110EB4
// NONMATCHING: width is loaded into f0 instead of f2 (register choice only; direct-expression,
// named x1/y1/x2/y2 and in-place `width += x1` variants are all much worse)
void FePure3dObject::UpdateBoundingBox() {
    float width;
    float height;
    fn_80107D5C(m_width, m_height, width, height);
    float x1 = m_posX;
    float x2 = width;
    x2 = x1 + x2;
    float y2 = m_posY;
    float y1 = y2;
    y2 += height;
    fn_80108108(x1, y1, x2, y2);
}

// 0x80110F14
void FePure3dObject::Translate(int x, int y) {
    m_translateX += x;
    m_translateY += y;
    m_dirty = true;
}

// 0x80110F38
void FePure3dObject::SetTranslation(int x, int y) {
    m_translateX = x;
    m_translateY = y;
    m_dirty = true;
}

// 0x80110F4C
void FePure3dObject::ResetTransformation() {
    FeDrawable::ResetTransformation();
    m_translateY = 0;
    m_translateX = 0;
    m_dirty = true;
}

// 0x80110F8C
void FePure3dObject::SetDrawable(tDrawable* drawable) {
    m_drawable = drawable;
}

// Compiler-generated virtual-base and FeParent thunks (end of the TU).
// @rename 0x80110F94 @248@8@SetDrawable__14FePure3dObjectFP9tDrawable
// @rename 0x80110FA8 @248@8@SetCamera__14FePure3dObjectFP7tCamera
// @rename 0x80110FBC @248@8@GetDrawable__14FePure3dObjectFv
// @rename 0x80110FD0 @248@8@GetCamera__14FePure3dObjectFv
// @rename 0x80110FE4 @248@8@RestartAnimation__14FePure3dObjectFv
// @rename 0x80110FF8 @236@8@GetBoundingBox__17FeBoundedDrawableFRiRiRiRi
// @rename 0x8011100C @236@8@GetBoundingBoxSize__17FeBoundedDrawableFRiRi
// @rename 0x80111020 @236@8@SetVerticalJustification__17FeBoundedDrawableFi
// @rename 0x80111034 @236@8@SetHorizontalJustification__17FeBoundedDrawableFi
// @rename 0x80111048 @236@8@SetBoundingBoxSize__17FeBoundedDrawableFii
// @rename 0x8011105C @228@4@Translate__14FePure3dObjectFii
// @rename 0x80111070 @228@4@SetVisible__10FeDrawableFb
// @rename 0x80111084 @228@4@SetTranslation__14FePure3dObjectFii
// @rename 0x80111098 @228@4@SetTransform__10FeDrawableFRCQ23rmt6Matrix
// @rename 0x801110AC @228@4@SetPosition__10FeDrawableFii
// @rename 0x801110C0 @228@4@SetColour__14FePure3dObjectF7tColour
// @rename 0x801110D4 @228@4@SetAlpha__14FePure3dObjectFf
// @rename 0x801110E8 @228@4@Scale__10FeDrawableFf
// @rename 0x801110FC @228@4@Scale__10FeDrawableFfff
// @rename 0x80111110 @228@4@RotateZ__10FeDrawableFf
// @rename 0x80111124 @228@4@RotateY__10FeDrawableFf
// @rename 0x80111138 @228@4@RotateX__10FeDrawableFf
// @rename 0x8011114C @228@4@Rotate__10FeDrawableFffff
// @rename 0x80111160 @228@4@ResetTransformation__14FePure3dObjectFv
// @rename 0x80111174 @228@4@IsVisible__10FeDrawableFv
// @rename 0x80111188 @228@4@GetMatrix__10FeDrawableFv
// @rename 0x8011119C @228@4@GetBoundingBox__17FeBoundedDrawableFRiRiRiRi
// @rename 0x801111B0 @228@4@GetBoundingBoxSize__17FeBoundedDrawableFRiRi
// @rename 0x801111C4 @228@4@GetPosition__10FeDrawableFRiRi
// @rename 0x801111D8 @228@4@GetColour__14FePure3dObjectFv
// @rename 0x801111EC @228@4@GetAlpha__14FePure3dObjectFv
// @rename 0x80111200 @184@__dt__14FePure3dObjectFv
