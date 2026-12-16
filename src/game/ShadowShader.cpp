// UNIT-NOTE: TU = the GameCube "shadow" shader (ShadowShader): .text 0x8019C984-0x8019CE30 = the
// dtor, Install, Create, the class's slots (0x8019CB04-0x8019CD5C) and the __sinit 0x8019CD5C
// that fills the parameter tables' member pointers (.ctors 0x801FC5A0). .data
// 0x8025A820-0x8025AA68 (TEV settings, parameter tables, RTTI, vtable), .sdata
// 0x802A6F80-0x802A6FA8 ("shadow" x2, RTTI). The shadow shader draws its texture's alpha
// (a shadow map) as a translucent colour. GameCube-only backend (DECOMP.md).
#include "pddi/gc/gcShader.h"
#include "pddi/gc/gcContext.h"
#include "pddi/gc/gcTexture.h"
#include "sdk/gx.h"

// TEV settings {a, b, c, d, op, scale} (not referenced by Setup, which programs GX directly)
static gcTevCombine s_colourTexture = {{0xF, 0xF, 0xF, 0xF}, 0, 0};
static gcTevCombine s_alphaTexture = {{7, 7, 7, 7}, 0, 0};
static gcTevCombine s_colourModulate = {{0xF, 8, 0xA, 0xF}, 0, 0};
static gcTevCombine s_alphaModulate = {{7, 7, 7, 4}, 0, 0};
static gcTevCombiner s_combiners[2] = {
    {&s_colourTexture, &s_alphaTexture},
    {&s_colourModulate, &s_alphaModulate},
};

static pddiShaderColourParam s_colourParams[] = {
    {PDDI_SP('S', 'H', 'C', 'L'), (pddiShaderColourFn)&ShadowShader::SetColour},
    {0, 0},
};
static pddiShaderTexParam s_textureParams[] = {
    {PDDI_SP('S', 'H', 'T', 'X'), (pddiShaderTexFn)&ShadowShader::SetTexture},
    {0, 0},
};
static pddiShaderIntParam s_intParams[] = {
    {0, 0},
};
static pddiShaderFloatParam s_floatParams[] = {
    {0, 0},
};
static pddiShaderVectorParam s_vectorParams[] = {
    {0, 0},
};
static pddiShaderMatrixParam s_matrixParams[] = {
    {0, 0},
};

// 0x8019C984
ShadowShader::~ShadowShader() {
    if (m_texture) {
        m_texture->Release();
    }
}

// 0x8019CA40
void ShadowShader::Install() {
    fn_801A17BC("shadow", Create, 0);
}

// 0x8019CA70
pddiBaseShader* ShadowShader::Create(pddiRenderContext* context, const char* name,
                                     const char* aux) {
    return new ShadowShader((gcContext*)context);
}

// 0x8019CB04
const char* ShadowShader::GetType() {
    return "shadow";
}

// 0x8019CB0C
int ShadowShader::GetPasses() {
    return 1;
}

// 0x8019CB14
void ShadowShader::SetPass(int pass) {
    Setup();
}

// 0x8019CB34
void ShadowShader::SetColour(pddiColour colour) {
    m_colour = colour;
}

// 0x8019CB40
void ShadowShader::SetTexture(pddiTexture* texture) {
    if (m_texture) {
        m_texture->Release();
    }
    m_texture = dynamic_cast<gcTexture*>(texture);
    if (m_texture) {
        m_texture->AddRef();
    }
}

// 0x8019CBC8
// NONMATCHING: only the colour conversion before GXSetTevColor differs: the target loads m_colour
// into r3 and sets the tev register argument afterwards (ours: r5, li r3 first). Frame matches
// (the two accessor calls give the target's 0x30 frame).
void ShadowShader::Setup() {
    fn_800EB35C(1);
    ((gcTexture*)m_texture)->Select(0);
    fn_800EAFB4(0, 0, 0);
    fn_800EB180(0, 0, 0, 0xFF);
    fn_800EACE8(0, 0, 0, 0, 1, 0);
    fn_800EABE4(0, 0xF, 0xF, 0xF, 2);
    fn_800EADA8(0, 0xE, 0, 0, 1, 0);
    fn_800EAC64(0, 4, 7, 1, 7);
    fn_800EB640(1, 4, 5, 3);
    fn_800EB0AC(7, 0, 1, 7, 0);
    GXColor colour;
    colour.r = m_colour.Red();
    colour.g = m_colour.Green();
    colour.b = m_colour.c & 0xFF;
    colour.a = m_colour.c >> 24;
    fn_800EAE68(1, colour);
    fn_800E7BB4(1);
    fn_800E78E4(0, 1, 0xC, 0x3C, 0, 0x7D);
}

// 0x8019CD14
pddiShaderTexParam* ShadowShader::GetTextureParams() {
    return s_textureParams;
}

// 0x8019CD20
pddiShaderIntParam* ShadowShader::GetIntParams() {
    return s_intParams;
}

// 0x8019CD2C
pddiShaderFloatParam* ShadowShader::GetFloatParams() {
    return s_floatParams;
}

// 0x8019CD38
pddiShaderColourParam* ShadowShader::GetColourParams() {
    return s_colourParams;
}

// 0x8019CD44
void* ShadowShader::GetVectorParams() {
    return s_vectorParams;
}

// 0x8019CD50
void* ShadowShader::GetMatrixParams() {
    return s_matrixParams;
}

// @rename 0x801A1D94 __ct__10pddiObjectFv
// @rename 0x801A1DB4 __dt__10pddiObjectFv
// @rename 0x801A17BC fn_801A17BC
// 0x8019CD5C
