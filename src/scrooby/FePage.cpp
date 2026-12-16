
// @rename 0x8011DEE0 __nw__17FeAllocatesMemoryFUli

#include "scrooby/FePage.h"
#include "scrooby/FeProject.h"
#include "scrooby/FeLayer.h"
#include "scrooby/FeResourceTextBible.h" // TODO(header): lPath

// TODO(header): Scrooby core (fn_80104900) and the debug print
class FeCore {
public:
    virtual void vf08() = 0;
    virtual void vf0C() = 0;
    virtual void* vf10(FeDrawable* drawable) = 0; // +0x10 (resolve a drawable's resource)
};
extern "C" FeCore* fn_80104900();
extern "C" int fn_80116420(FeCore* core); // screen width
extern "C" int fn_80116458(FeCore* core); // screen height
extern "C" void fn_8011DD8C(const char* message); // debug print (empty in this build)
extern "C" int sprintf(char* buf, const char* fmt, ...);
// end TODO(header)

// 0x8010AA6C
FePage::FePage(const char* name, FeProject* project) : FeOwner(name), m_project(project) {
    m_fileName = name;
    lPath path(name);
    SetName(path.m_name);
    FeStringBuffer fullName(m_project->m_fullPath.c_str());
    fullName.Append(GetFileName());
}

// 0x8010ABFC
FePage::~FePage() {
    char message[256] = "";
    sprintf(message, "Destroying Page %s\n", m_name);
    fn_8011DD8C(message);
}

// 0x8010AD30
const char* FePage::GetFileName() {
    return m_fileName.c_str();
}

// 0x8010AD54
// NONMATCHING: matches (100% ignoring reloc names) once FeAllocatesMemory::operator new(size_t, int) (0x8011DEE0) is declared out of line
FeLayer* FePage::AddLayer(const char* name) {
    FeLayer* layer = new (lbl_802A4D4C) FeLayer(name);
    layer->fn_80108280(this);
    FeParent::AddChild(layer);
    return layer;
}

// 0x8010ADC4
void FePage::GetBoundingBoxSize(int& width, int& height) {
    width = fn_80116420(fn_80104900());
    height = fn_80116458(fn_80104900());
}

// 0x8010AE08
void FePage::GetBoundingBox(int& x1, int& y1, int& x2, int& y2) {
    x1 = 0;
    y1 = 0;
    x2 = fn_80116420(fn_80104900()) - 1;
    y2 = fn_80116458(fn_80104900()) - 1;
}

// 0x8010AE60
void FePage::Refresh() {
    m_resource = fn_80104900()->vf10(this);
    tLinearTableIterator it(m_children);
    for (FeLayer* layer = dynamic_cast<FeLayer*>(it.First()); layer != 0;
         layer = dynamic_cast<FeLayer*>(it.Next())) {
        layer->fn_8010842C();
    }
}

// 0x8010AF14
Scrooby::Sprite* FePage::GetSprite(tUID uid) {
    return FeParent::GetSprite(uid);
}

// 0x8010AF38
Scrooby::Sprite* FePage::GetSprite(const char* name) {
    return FeParent::GetSprite(name);
}

// 0x8010AF5C
Scrooby::Text* FePage::GetText(tUID uid) {
    return FeParent::GetText(uid);
}

// 0x8010AF80
Scrooby::Text* FePage::GetText(const char* name) {
    return FeParent::GetText(name);
}

// 0x8010AFA4
Scrooby::Group* FePage::GetGroup(tUID uid) {
    return FeParent::GetGroup(uid);
}

// 0x8010AFC8
Scrooby::Group* FePage::GetGroup(const char* name) {
    return FeParent::GetGroup(name);
}

// 0x8010AFEC
Scrooby::Polygon* FePage::GetPolygon(tUID uid) {
    return FeParent::GetPolygon(uid);
}

// 0x8010B010
Scrooby::Polygon* FePage::GetPolygon(const char* name) {
    return FeParent::GetPolygon(name);
}

// 0x8010B034
Scrooby::Layer* FePage::GetLayer(tUID uid) {
    return FeParent::GetLayer(uid);
}

// 0x8010B058
Scrooby::Layer* FePage::GetLayer(const char* name) {
    return FeParent::GetLayer(name);
}

// 0x8010B07C
Scrooby::Layer* FePage::GetLayerByIndex(int index) {
    return dynamic_cast<Scrooby::Layer*>(GetChild(index));
}

// 0x8010B0B4
Scrooby::Movie* FePage::GetMovie(tUID uid) {
    return FeParent::GetMovie(uid);
}

// 0x8010B0D8
Scrooby::Movie* FePage::GetMovie(const char* name) {
    return FeParent::GetMovie(name);
}

// 0x8010B0FC
int FePage::GetNumberOfLayers() {
    return GetChildCount();
}

// 0x8010B120
Scrooby::Pure3dObject* FePage::GetPure3dObject(tUID uid) {
    return FeParent::GetPure3dObject(uid);
}

// 0x8010B144
Scrooby::Pure3dObject* FePage::GetPure3dObject(const char* name) {
    return FeParent::GetPure3dObject(name);
}

// 0x8010B168
int FePage::fn_80107BE0() {
    return 1;
}

// 0x8010B170
void FePage::SetAlpha(float alpha) {
    tLinearTableIterator it(m_children);
    for (FeLayer* layer = dynamic_cast<FeLayer*>(it.First()); layer != 0;
         layer = dynamic_cast<FeLayer*>(it.Next())) {
        layer->SetAlpha(alpha);
    }
}

// Virtual-base thunks (emitted at the end of the TU).
// @rename 0x8010B20C @212@8@GetLayerByIndex__6FePageFi
// @rename 0x8010B220 @212@8@GetLayer__6FePageFUx
// @rename 0x8010B234 @212@8@GetLayer__6FePageFPCc
// @rename 0x8010B248 @212@8@GetPure3dObject__6FePageFUx
// @rename 0x8010B25C @212@8@GetPure3dObject__6FePageFPCc
// @rename 0x8010B270 @212@8@GetNumberOfLayers__6FePageFv
// @rename 0x8010B284 @212@8@GetMovie__6FePageFUx
// @rename 0x8010B298 @212@8@GetMovie__6FePageFPCc
// @rename 0x8010B2AC @212@8@GetPolygon__6FePageFUx
// @rename 0x8010B2C0 @212@8@GetPolygon__6FePageFPCc
// @rename 0x8010B2D4 @212@8@GetGroup__6FePageFUx
// @rename 0x8010B2E8 @212@8@GetGroup__6FePageFPCc
// @rename 0x8010B2FC @212@8@GetText__6FePageFUx
// @rename 0x8010B310 @212@8@GetText__6FePageFPCc
// @rename 0x8010B324 @212@8@GetSprite__6FePageFUx
// @rename 0x8010B338 @212@8@GetSprite__6FePageFPCc
// @rename 0x8010B34C @204@4@Translate__10FeDrawableFii
// @rename 0x8010B360 @204@4@SetVisible__10FeDrawableFb
// @rename 0x8010B374 @204@4@SetTranslation__10FeDrawableFii
// @rename 0x8010B388 @204@4@SetTransform__10FeDrawableFRCQ23rmt6Matrix
// @rename 0x8010B39C @204@4@SetPosition__10FeDrawableFii
// @rename 0x8010B3B0 @204@4@SetColour__10FeDrawableF7tColour
// @rename 0x8010B3C4 @204@4@SetAlpha__6FePageFf
// @rename 0x8010B3D8 @204@4@Scale__10FeDrawableFf
// @rename 0x8010B3EC @204@4@Scale__10FeDrawableFfff
// @rename 0x8010B400 @204@4@RotateZ__10FeDrawableFf
// @rename 0x8010B414 @204@4@RotateY__10FeDrawableFf
// @rename 0x8010B428 @204@4@RotateX__10FeDrawableFf
// @rename 0x8010B43C @204@4@Rotate__10FeDrawableFffff
// @rename 0x8010B450 @204@4@ResetTransformation__10FeDrawableFv
// @rename 0x8010B464 @204@4@IsVisible__10FeDrawableFv
// @rename 0x8010B478 @204@4@GetMatrix__10FeDrawableFv
// @rename 0x8010B48C @204@4@GetBoundingBox__6FePageFRiRiRiRi
// @rename 0x8010B4A0 @204@4@GetBoundingBoxSize__6FePageFRiRi
// @rename 0x8010B4B4 @204@4@GetPosition__10FeDrawableFRiRi
// @rename 0x8010B4C8 @204@4@GetColour__10FeDrawableFv
// @rename 0x8010B4DC @204@4@GetAlpha__10FeDrawableFv
// @rename 0x8010B4F0 @228@12@__dt__6FePageFv
// @rename 0x8010B504 @156@__dt__6FePageFv
