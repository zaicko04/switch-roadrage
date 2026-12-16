
// @rename 0x8011DEE0 __nw__17FeAllocatesMemoryFUli

#include "scrooby/FeOwner.h"
#include "scrooby/FeSprite.h"
#include "scrooby/FeMovie.h"
#include "scrooby/FePolygon.h"
#include "scrooby/FeGroup.h"
#include "scrooby/FeText.h"
#include "scrooby/FePure3dObject.h"

// TODO(header): the Scrooby core object returned by fn_80104900 (FeApp; slots used here)
class FeCore {
public:
    virtual void vf08() = 0;
    virtual void vf0C() = 0;
    virtual void* vf10(FeDrawable* drawable) = 0; // +0x10 (resolve a drawable's resource)
};
extern "C" FeCore* fn_80104900();
extern "C" void fn_80115AB0(FeCore* core, FeDrawable* drawable, void* resource);
// end TODO(header)

// TODO(header): p3d context matrix stack (only what is used here)
class tContext;
class tMatrixStack {
public:
    virtual void vf08();
#ifdef PORT
    virtual void port_dtor_slot_vf08(); // GCC's second destructor slot
#endif
    virtual void Load(const rmt::Matrix* matrix); // +0x0C
    virtual void vf10();
    virtual void Push();                          // +0x14
    virtual void Pop();                           // +0x18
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
    virtual rmt::Matrix* Top();                   // +0x48
};
extern "C" tContext** fn_801402F0();                             // p3d::context
extern "C" tMatrixStack* fn_80143198(tContext* context, int i); // tContext::GetMatrixStack
inline tMatrixStack* p3dStack() { return fn_80143198(*fn_801402F0(), 0); }
// end TODO(header)

// Re-resolves a drawable's resource through the core (inlined into fn_8010842C and Refresh).
inline void UpdateResource(FeDrawable* drawable, void* resource) {
    if (!resource) {
        drawable->fn_80108370(fn_80104900()->vf10(drawable));
    } else {
        fn_80115AB0(fn_80104900(), drawable, resource);
    }
}

// 0x80109EF4
FeOwner::FeOwner(const char* name) : FeDrawable(name) {
}

// 0x80109FB4
FeOwner::~FeOwner() {
}

// 0x8010A05C
// NONMATCHING: matches (100% ignoring reloc names) once FeAllocatesMemory::operator new(size_t, int) (0x8011DEE0) is declared out of line
FeGroup* FeOwner::AddGroup(const char* name) {
    FeGroup* group = new (lbl_802A4D4C) FeGroup(name);
    AddChild(group);
    return group;
}

// 0x8010A0C0
void FeOwner::AddChild(FeDrawable* child) {
    child->fn_80108280(this);
    FeParent::AddChild(child);
}

// 0x8010A104
void FeOwner::fn_8010842C() {
    m_resource = 0;
    UpdateResource(this, m_resource);
    ResetChildren();
    SetVisible(IsVisible());
}

// 0x8010A1B8
void FeOwner::ResetChildren() {
    tLinearTableIterator it(m_children);
    for (FeEntity* child = it.First(); child != 0; child = it.Next()) {
        dynamic_cast<FeDrawable*>(child)->fn_8010842C();
    }
}

// 0x8010A230
void FeOwner::RefreshChildren() {
    tLinearTableIterator it(m_children);
    for (FeDrawable* child = dynamic_cast<FeDrawable*>(it.First()); child != 0;
         child = dynamic_cast<FeDrawable*>(it.Next())) {
        child->Refresh();
    }
}

// 0x8010A2BC
void FeOwner::DrawDirect(tColour colour) {
    DrawChildren(colour, 0, 0);
}

// 0x8010A2F8
void FeOwner::DrawBeforeDivider(const tColour& colour) {
    DrawChildren(colour, 0, MakeUID("FeDivider"));
}

// 0x8010A35C
void FeOwner::DrawAfterDivider(const tColour& colour) {
    DrawChildren(colour, MakeUID("FeDivider"), 0);
}

// 0x8010A3C0
// NONMATCHING: 95%; the target frame is 0x28 bytes larger and passes the local colour to DrawDirect without the by-value copy
void FeOwner::DrawChildren(const tColour& colour, tUID first, tUID last) {
    if (m_visible) {
        tColour c = colour;
        fn_80108610(c);
        p3dStack()->Push();
        rmt::Matrix* top = p3dStack()->Top();
        rmt::Matrix translate;
        translate.Identity();
        float x;
        float y;
        fn_80108784(x, y);
        translate.FillTranslate(rmt::Vector(x, y, 0.0f));
        top->Mult(translate, *top);
        rmt::Matrix* matrix = FeDrawable::fn_80107A3C();
        rmt::Matrix m;
        m.Identity();
        m.Mult(*matrix, *top);
        p3dStack()->Load(&m);
        bool drawing = false;
        for (int i = 0; i < GetChildCount(); i++) {
            FeEntity* child = GetChild(i);
            if (first == 0) {
                drawing = true;
            }
            if (first == child->m_uid) {
                drawing = true;
            }
            if (drawing) {
                if (last == child->m_uid) {
                    break;
                }
                dynamic_cast<FeDrawable*>(child)->DrawDirect(c);
            }
        }
        p3dStack()->Pop();
    }
}

// 0x8010A5B0
void FeOwner::Refresh() {
    UpdateResource(this, m_resource);
    RefreshChildren();
    SetVisible(IsVisible());
}

// 0x8010A65C
// NONMATCHING: matches (100% ignoring reloc names) once FeAllocatesMemory::operator new(size_t, int) (0x8011DEE0) is declared out of line
FeText* FeOwner::AddText(const char* name, int x, int y) {
    FeText* text = new (lbl_802A4D4C) FeText(name, x, y);
    AddChild(text);
    return text;
}

// 0x8010A6DC
// NONMATCHING: matches (100% ignoring reloc names) once FeAllocatesMemory::operator new(size_t, int) (0x8011DEE0) is declared out of line
FeSprite* FeOwner::AddSprite(const char* name, int x, int y) {
    FeSprite* sprite = new (lbl_802A4D4C) FeSprite(name, x, y);
    AddChild(sprite);
    return sprite;
}

// 0x8010A76C
// NONMATCHING: matches (100% ignoring reloc names) once FeAllocatesMemory::operator new(size_t, int) (0x8011DEE0) is declared out of line
FePolygon* FeOwner::AddPolygon(const char* name) {
    FePolygon* polygon = new (lbl_802A4D4C) FePolygon(name);
    AddChild(polygon);
    return polygon;
}

// 0x8010A7DC
// NONMATCHING: matches (100% ignoring reloc names) once FeAllocatesMemory::operator new(size_t, int) (0x8011DEE0) is declared out of line
FeMovie* FeOwner::AddMovie(const char* name, int x, int y) {
    FeMovie* movie = new (lbl_802A4D4C) FeMovie(name, x, y);
    AddChild(movie);
    return movie;
}

// 0x8010A85C
// NONMATCHING: matches (100% ignoring reloc names) once FeAllocatesMemory::operator new(size_t, int) (0x8011DEE0) is declared out of line
FePure3dObject* FeOwner::AddPure3dObject(const char* name, int x, int y) {
    FePure3dObject* object = new (lbl_802A4D4C) FePure3dObject(name, x, y);
    AddChild(object);
    return object;
}

// Virtual-base thunks and weak functions (emitted at the end of the TU).
// @rename 0x8010A8DC @156@4@Translate__10FeDrawableFii
// @rename 0x8010A8F0 @156@4@SetVisible__10FeDrawableFb
// @rename 0x8010A904 @156@4@SetTranslation__10FeDrawableFii
// @rename 0x8010A918 @156@4@SetTransform__10FeDrawableFRCQ23rmt6Matrix
// @rename 0x8010A92C @156@4@SetPosition__10FeDrawableFii
// @rename 0x8010A940 @156@4@SetColour__10FeDrawableF7tColour
// @rename 0x8010A954 @156@4@SetAlpha__10FeDrawableFf
// @rename 0x8010A968 @156@4@Scale__10FeDrawableFf
// @rename 0x8010A97C @156@4@Scale__10FeDrawableFfff
// @rename 0x8010A990 @156@4@RotateZ__10FeDrawableFf
// @rename 0x8010A9A4 @156@4@RotateY__10FeDrawableFf
// @rename 0x8010A9B8 @156@4@RotateX__10FeDrawableFf
// @rename 0x8010A9CC @156@4@Rotate__10FeDrawableFffff
// @rename 0x8010A9E0 @156@4@ResetTransformation__10FeDrawableFv
// @rename 0x8010A9F4 @156@4@IsVisible__10FeDrawableFv
// @rename 0x8010AA08 @156@4@GetMatrix__10FeDrawableFv
// @rename 0x8010AA1C @156@4@GetPosition__10FeDrawableFRiRi
// @rename 0x8010AA30 @156@4@GetColour__10FeDrawableFv
// @rename 0x8010AA44 @156@4@GetAlpha__10FeDrawableFv
// @rename 0x8010AA58 @168@12@__dt__7FeOwnerFv
