// The FeLayer TU: .text 0x80109430-0x80109830 (ending with the compiler-generated thunks).
#include "scrooby/FeLayer.h"

// TODO(header): the Scrooby core object returned by fn_80104900 (FeApp / Fe2DCore)
class FeCore;
extern "C" FeCore* fn_80104900();
extern "C" int fn_80116420(FeCore* core); // screen width
extern "C" int fn_80116458(FeCore* core); // screen height
// end TODO(header)

// 0x80109430
FeLayer::FeLayer(const char* name) : FeOwner(name) {
}

// 0x80109524
FeLayer::~FeLayer() {
}

// 0x801095DC
void FeLayer::GetBoundingBoxSize(int& width, int& height) {
    width = fn_80116420(fn_80104900());
    height = fn_80116458(fn_80104900());
}

// 0x80109620
void FeLayer::GetBoundingBox(int& x1, int& y1, int& x2, int& y2) {
    x1 = 0;
    y1 = 0;
    x2 = fn_80116420(fn_80104900()) - 1;
    y2 = fn_80116458(fn_80104900()) - 1;
}

// Compiler-generated thunks (Scrooby::Drawable interface, FeParent dtor), in reverse slot order.
// @rename 0x80109678 @160@4@Translate__10FeDrawableFii
// @rename 0x8010968C @160@4@SetVisible__10FeDrawableFb
// @rename 0x801096A0 @160@4@SetTranslation__10FeDrawableFii
// @rename 0x801096B4 @160@4@SetTransform__10FeDrawableFRCQ23rmt6Matrix
// @rename 0x801096C8 @160@4@SetPosition__10FeDrawableFii
// @rename 0x801096DC @160@4@SetColour__10FeDrawableF7tColour
// @rename 0x801096F0 @160@4@SetAlpha__10FeDrawableFf
// @rename 0x80109704 @160@4@Scale__10FeDrawableFf
// @rename 0x80109718 @160@4@Scale__10FeDrawableFfff
// @rename 0x8010972C @160@4@RotateZ__10FeDrawableFf
// @rename 0x80109740 @160@4@RotateY__10FeDrawableFf
// @rename 0x80109754 @160@4@RotateX__10FeDrawableFf
// @rename 0x80109768 @160@4@Rotate__10FeDrawableFffff
// @rename 0x8010977C @160@4@ResetTransformation__10FeDrawableFv
// @rename 0x80109790 @160@4@IsVisible__10FeDrawableFv
// @rename 0x801097A4 @160@4@GetMatrix__10FeDrawableFv
// @rename 0x801097B8 @160@4@GetBoundingBox__7FeLayerFRiRiRiRi
// @rename 0x801097CC @160@4@GetBoundingBoxSize__7FeLayerFRiRi
// @rename 0x801097E0 @160@4@GetPosition__10FeDrawableFRiRi
// @rename 0x801097F4 @160@4@GetColour__10FeDrawableFv
// @rename 0x80109808 @160@4@GetAlpha__10FeDrawableFv
// @rename 0x8010981C @180@12@__dt__7FeLayerFv
