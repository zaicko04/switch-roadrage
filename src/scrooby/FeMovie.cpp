#include "scrooby/FeMovie.h"

// 0x80109830
FeMovie::FeMovie(const char* name, int x, int y) : FeBoundedDrawable(name) {
    fn_80107D5C(x, y, m_posX, m_posY);
    fn_80107E04();
}

// 0x801099C8
FeMovie::~FeMovie() {
}

// 0x80109A98
void FeMovie::fn_80107E04() {
    FeBoundedDrawable::fn_80107E04();
    SetAlphaValue(1.0f);
    SetColourValue(255, 255, 255);
}

// 0x80109AE4
void FeMovie::Refresh() {
}

// 0x80109AE8
void FeMovie::DrawDirect(tColour colour) {
}

// 0x80109AEC
void FeMovie::fn_80109AEC(int movieClip) {
}

// 0x80109AF0
void FeMovie::SetAlpha(float alpha) {
    SetAlphaValue(alpha);
    Refresh();
}

// 0x80109B30
void FeMovie::SetAlphaValue(float alpha) {
    m_alpha = alpha;
    m_colour.Set(m_colour.Red(), m_colour.Green(), m_colour.Blue(), (int)(alpha * 255.0f));
}

// 0x80109B6C
void FeMovie::SetColour(int r, int g, int b) {
    SetColourValue(r, g, b);
    Refresh();
}

// 0x80109BAC
void FeMovie::SetColour(tColour colour) {
    fn_80108264(colour);
    Refresh();
}

// 0x80109C04
void FeMovie::fn_80108264(tColour colour) {
    SetColourValue(colour.Red(), colour.Green(), colour.Blue());
}

// 0x80109C34
void FeMovie::SetColourValue(int r, int g, int b) {
    m_colour.c = b | (g << 8) | (r << 16) | ((m_colour.c >> 24) << 24);
}

// 0x80109C58
float FeMovie::GetAlpha() {
    return m_alpha;
}

// 0x80109C60
const tColour& FeMovie::GetColour() {
    return m_colour;
}

// 0x80109C68
void FeMovie::vf08() {
}

// 0x80109C6C
void FeMovie::vf0C() {
}

// 0x80109C70
void FeMovie::vf10() {
}

// 0x80109C74
int FeMovie::vf14() {
    return 0;
}

// 0x80109C7C
void FeMovie::vf18() {
}

// Virtual-base thunks (emitted at the end of the TU).
// @rename 0x80109C80 @228@8@vf18__7FeMovieFv
// @rename 0x80109C94 @228@8@vf14__7FeMovieFv
// @rename 0x80109CA8 @228@8@vf10__7FeMovieFv
// @rename 0x80109CBC @228@8@vf0C__7FeMovieFv
// @rename 0x80109CD0 @228@8@vf08__7FeMovieFv
// @rename 0x80109CE4 @216@8@GetBoundingBox__17FeBoundedDrawableFRiRiRiRi
// @rename 0x80109CF8 @216@8@GetBoundingBoxSize__17FeBoundedDrawableFRiRi
// @rename 0x80109D0C @216@8@SetVerticalJustification__17FeBoundedDrawableFi
// @rename 0x80109D20 @216@8@SetHorizontalJustification__17FeBoundedDrawableFi
// @rename 0x80109D34 @216@8@SetBoundingBoxSize__17FeBoundedDrawableFii
// @rename 0x80109D48 @208@4@Translate__10FeDrawableFii
// @rename 0x80109D5C @208@4@SetVisible__10FeDrawableFb
// @rename 0x80109D70 @208@4@SetTranslation__10FeDrawableFii
// @rename 0x80109D84 @208@4@SetTransform__10FeDrawableFRCQ23rmt6Matrix
// @rename 0x80109D98 @208@4@SetPosition__10FeDrawableFii
// @rename 0x80109DAC @208@4@SetColour__7FeMovieF7tColour
// @rename 0x80109DC0 @208@4@SetAlpha__7FeMovieFf
// @rename 0x80109DD4 @208@4@Scale__10FeDrawableFf
// @rename 0x80109DE8 @208@4@Scale__10FeDrawableFfff
// @rename 0x80109DFC @208@4@RotateZ__10FeDrawableFf
// @rename 0x80109E10 @208@4@RotateY__10FeDrawableFf
// @rename 0x80109E24 @208@4@RotateX__10FeDrawableFf
// @rename 0x80109E38 @208@4@Rotate__10FeDrawableFffff
// @rename 0x80109E4C @208@4@ResetTransformation__10FeDrawableFv
// @rename 0x80109E60 @208@4@IsVisible__10FeDrawableFv
// @rename 0x80109E74 @208@4@GetMatrix__10FeDrawableFv
// @rename 0x80109E88 @208@4@GetBoundingBox__17FeBoundedDrawableFRiRiRiRi
// @rename 0x80109E9C @208@4@GetBoundingBoxSize__17FeBoundedDrawableFRiRi
// @rename 0x80109EB0 @208@4@GetPosition__10FeDrawableFRiRi
// @rename 0x80109EC4 @208@4@GetColour__7FeMovieFv
// @rename 0x80109ED8 @208@4@GetAlpha__7FeMovieFv
// @rename 0x80109EEC @184@__dt__7FeMovieFv
