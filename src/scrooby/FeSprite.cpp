#include "scrooby/FeSprite.h"

#define PURE3D_P3DCONTEXT_GAME_FORM
#include "pure3d/tShader.h"
#include "pddi/pddiShader.h"
#include "pure3d/tSprite.h"
#include "pure3d/tMatrixStack.h"
#include "scrooby/FeResourceManager.h"

inline tMatrixStack* p3dStack() {
    tMatrixStack* stack = p3dContext()->GetMatrixStack(0);
    return stack;
}

// TODO(header): Scrooby app / resource manager / Pure2D (unnamed units)
class Pure2DCore {
public:
    virtual void vf08();
    virtual void vf0C();
    virtual void vf10();
    virtual void vf14();
    virtual void* CreateSprite(FeSprite* sprite, tSprite* image); // +0x18
};
extern "C" Pure2DCore* fn_80104900();
extern "C" void fn_80115D7C(Pure2DCore* core, FeSprite* sprite, void* resource, tSprite* image);
extern "C" void* fn_80104A3C();                          // the Scrooby app
extern "C" FeResourceManager* fn_80105090(void* app);    // app -> resource manager
extern "C" void fn_8011DD94(const char* message);        // debug print (empty)
// end TODO(header)

// 0x801121DC
FeSprite::FeSprite(const char* name, int x, int y) : FeBoundedDrawable(name) {
    fn_80107D5C(x, y, m_posX, m_posY);
    fn_80107E04();
}

// 0x8011237C
FeSprite::~FeSprite() {}

// 0x8011244C
void FeSprite::fn_80107E04() {
    FeBoundedDrawable::fn_80107E04();
    m_index = 0;
}

// 0x80112484
void FeSprite::Refresh() {
    int id = dynamic_cast<FeResourceEntry*>(GetChild(m_index))->m_resource;
    tSprite* image = fn_80105090(fn_80104A3C())->GetSprite(id);
    if (image != 0) {
        if (m_resource != 0) {
            fn_80115D7C(fn_80104900(), this, m_resource, image);
        } else {
            fn_80108370(fn_80104900()->CreateSprite(this, image));
        }
    }
}

// 0x80112530
// The pddiColour arg copies go through the inline tShader::SetColour; the first matrix-stack call
// skips the p3dStack() helper (one 4-byte inline slot fewer).
void FeSprite::DrawDirect(tColour colour) {
    int id = dynamic_cast<FeResourceEntry*>(GetChild(m_index))->m_resource;
    tSprite* image = fn_80105090(fn_80104A3C())->GetSprite(id);
    if (image != 0) {
        tColour c = colour;
        fn_80108610(c);
        tShader* shader = image->GetShader();
        if (shader->m_shader != 0) {
            shader->m_shader->SetInt(0x444D4C42, 1);
            shader->m_shader->SetInt(0x444D4946, 0);
            shader->m_shader->SetInt(0x444D5655, 1);
            shader->m_shader->SetInt(0x54494C, 0);
            shader->SetColour(0x49424D41, pddiColour(255, 255, 255));
            shader->SetColour(0x46464944, pddiColour(255, 255, 255));
        } else {
            fn_8011DD94("FeSprite::DrawDirect - ERROR: no material found for this sprite");
            fn_8011DD94(m_name);
            fn_8011DD94("\n");
        }
        image->SetColour(c);
        p3dContext()->GetMatrixStack(0)->Push();
        rmt::Matrix* top = p3dStack()->Top();
        rmt::Matrix translate;
        translate.Identity();
        float x, y;
        fn_80108784(x, y);
        translate.FillTranslate(rmt::Vector(x, y, 0.0f));
        top->Mult(translate, *top);
        rmt::Matrix* local = FeDrawable::fn_80107A3C();
        rmt::Matrix world;
        world.Identity();
        world.Mult(*local, *top);
        p3dStack()->Load(world);
        FeBoundedDrawable::UpdateJustification();
        fn_801056E8();
        image->Display();
        p3dStack()->Pop();
    }
}

// 0x801127E0
void FeSprite::AddImage(int resource) {
    FeResourceEntry* entry;
    AddChild(entry = new FeResourceEntry("", resource));
}

// 0x8011283C
void FeSprite::SetIndex(int index) {
    if (index < GetChildCount() && m_index != index) {
        m_index = index;
        m_dirty = true;
        Refresh();
    }
}

// 0x801128A0
int FeSprite::GetIndex() {
    return m_index;
}

// 0x801128A8
int FeSprite::GetNumOfImages() {
    return GetChildCount();
}

// Compiler-generated virtual-base and this-adjusting thunks.
// @rename 0x801128C8 @232@8@GetNumOfImages__8FeSpriteFv
// @rename 0x801128DC @232@8@GetIndex__8FeSpriteFv
// @rename 0x801128F0 @232@8@SetIndex__8FeSpriteFi
// @rename 0x80112904 @204@8@GetBoundingBox__17FeBoundedDrawableFRiRiRiRi
// @rename 0x80112918 @204@8@GetBoundingBoxSize__17FeBoundedDrawableFRiRi
// @rename 0x8011292C @204@8@SetVerticalJustification__17FeBoundedDrawableFi
// @rename 0x80112940 @204@8@SetHorizontalJustification__17FeBoundedDrawableFi
// @rename 0x80112954 @204@8@SetBoundingBoxSize__17FeBoundedDrawableFii
// @rename 0x80112968 @196@4@Translate__10FeDrawableFii
// @rename 0x8011297C @196@4@SetVisible__10FeDrawableFb
// @rename 0x80112990 @196@4@SetTranslation__10FeDrawableFii
// @rename 0x801129A4 @196@4@SetTransform__10FeDrawableFRCQ23rmt6Matrix
// @rename 0x801129B8 @196@4@SetPosition__10FeDrawableFii
// @rename 0x801129CC @196@4@SetColour__10FeDrawableF7tColour
// @rename 0x801129E0 @196@4@SetAlpha__10FeDrawableFf
// @rename 0x801129F4 @196@4@Scale__10FeDrawableFf
// @rename 0x80112A08 @196@4@Scale__10FeDrawableFfff
// @rename 0x80112A1C @196@4@RotateZ__10FeDrawableFf
// @rename 0x80112A30 @196@4@RotateY__10FeDrawableFf
// @rename 0x80112A44 @196@4@RotateX__10FeDrawableFf
// @rename 0x80112A58 @196@4@Rotate__10FeDrawableFffff
// @rename 0x80112A6C @196@4@ResetTransformation__10FeDrawableFv
// @rename 0x80112A80 @196@4@IsVisible__10FeDrawableFv
// @rename 0x80112A94 @196@4@GetMatrix__10FeDrawableFv
// @rename 0x80112AA8 @196@4@GetBoundingBox__17FeBoundedDrawableFRiRiRiRi
// @rename 0x80112ABC @196@4@GetBoundingBoxSize__17FeBoundedDrawableFRiRi
// @rename 0x80112AD0 @196@4@GetPosition__10FeDrawableFRiRi
// @rename 0x80112AE4 @196@4@GetColour__10FeDrawableFv
// @rename 0x80112AF8 @196@4@GetAlpha__10FeDrawableFv
// @rename 0x80112B0C @16@DrawDirect__8FeSpriteF7tColour
// @rename 0x80112B14 @16@Refresh__8FeSpriteFv
// @rename 0x80112B1C @16@fn_80107E04__8FeSpriteFv
// @rename 0x80112B24 @16@__dt__8FeSpriteFv

#ifdef PORT
// Pure2D_Core.cpp cannot include FeSprite.h and its stand-in places the FeDrawable part at
// CodeWarrior's +0x10; it converts through this instead.
FeDrawable* port_FeSpriteAsDrawable(FeSprite* sprite) {
    return sprite;
}
#endif
