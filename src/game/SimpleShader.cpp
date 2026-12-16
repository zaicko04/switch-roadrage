// UNIT-NOTE: TU = the GameCube "simple" shader (SimpleShader): .text 0x8019B7D4-0x8019C984 = the
// ctor, the weak ~pddiBaseShader and ~pddiShader, the class's functions (0x8019B9BC-0x8019C7B4),
// the weak pddiBaseShader GetVectorParams/GetMatrixParams and the __sinit 0x8019C7C4 that fills
// the parameter tables' member pointers. .data 0x8025A4A0-0x8025A820 (TEV argument tables,
// parameter tables, RTTI, SimpleShader + pddiShader vtables), .sdata 0x802A6F50-0x802A6F80,
// .sdata2 0x802ABCA0-0x802ABCA8, .ctors 0x801FC59C. GameCube-only backend (DECOMP.md).
#include "pddi/gc/gcShader.h"
#include "pddi/gc/gcContext.h"
#include "pddi/gc/gcTexture.h"
#include "sdk/gx.h"


// Sends a lighting channel to GX, skipping what is already set.
inline void gcSetLightChannel(int chan, const gcLightChannel& c) {
    gcChannelCache& s = lbl_8025A1DC[chan];
    u32 ambient = *(const u32*)&c.ambient;
    if (s.ambient != ambient) {
        fn_800E919C(chan, c.ambient);
        s.ambient = ambient;
    }
    u32 material = *(const u32*)&c.material;
    if (s.material != material) {
        fn_800E9304(chan, c.material);
        s.material = material;
    }
    if (!c.enable) {
        if (s.ambientSource != c.ambientSource || s.materialSource != c.materialSource) {
            s.ambientSource = c.ambientSource;
            s.materialSource = c.materialSource;
            fn_800E94B8(chan, 0, c.ambientSource, c.materialSource, 0, 0, 2);
        }
    } else {
        if (s.lightMask != c.lightMask || s.ambientSource != c.ambientSource ||
            s.materialSource != c.materialSource || s.attenuation != c.attenuation) {
            s.lightMask = c.lightMask;
            s.ambientSource = c.ambientSource;
            s.materialSource = c.materialSource;
            s.attenuation = c.attenuation;
            fn_800E94B8(chan, 1, c.ambientSource, c.materialSource, c.lightMask, 2,
                        c.attenuation);
        }
    }
}

// TEV stage settings {a, b, c, d, op, scale}: stage 0 untextured / textured, stage 1 (specular)
static gcTevCombine s_colourVertex = {{0xF, 0xF, 0xF, 0xA}, 0, 0};
static gcTevCombine s_alphaVertex = {{7, 7, 7, 5}, 0, 0};
static gcTevCombine s_colourModulate = {{0xF, 8, 0xA, 0xF}, 0, 0};
static gcTevCombine s_alphaModulate = {{7, 4, 5, 7}, 0, 0};
static gcTevCombine s_colourSpecular = {{0xA, 0xF, 0xF, 0}, 0, 0};
static gcTevCombine s_alphaSpecular = {{5, 7, 7, 0}, 0, 0};
static gcTevCombiner s_combiners[4] = {
    {&s_colourVertex, &s_alphaVertex},
    {&s_colourModulate, &s_alphaModulate},
    {&s_colourSpecular, &s_alphaSpecular},
    {&s_colourSpecular, &s_alphaSpecular},
};

static pddiShaderColourParam s_colourParams[] = {
    {PDDI_SP('A', 'M', 'B', 'I'), (pddiShaderColourFn)&SimpleShader::SetAmbient},
    {PDDI_SP('D', 'I', 'F', 'F'), (pddiShaderColourFn)&SimpleShader::SetDiffuse},
    {PDDI_SP('E', 'M', 'I', 'S'), (pddiShaderColourFn)&SimpleShader::SetEmissive},
    {PDDI_SP('S', 'P', 'E', 'C'), (pddiShaderColourFn)&SimpleShader::SetSpecular},
    {0, 0},
};
static pddiShaderTexParam s_textureParams[] = {
    {PDDI_SP('T', 'E', 'X', 0), (pddiShaderTexFn)&SimpleShader::SetTexture},
    {0, 0},
};
static pddiShaderIntParam s_intParams[] = {
    {PDDI_SP('U', 'V', 'M', 'D'), (pddiShaderIntFn)&SimpleShader::SetUVMode},
    {PDDI_SP('F', 'I', 'M', 'D'), (pddiShaderIntFn)&SimpleShader::SetFilterMode},
    {PDDI_SP('S', 'H', 'M', 'D'), (pddiShaderIntFn)&SimpleShader::SetShadeMode},
    {PDDI_SP('L', 'I', 'T', 0), (pddiShaderIntFn)&SimpleShader::EnableLighting},
    {PDDI_SP('B', 'L', 'M', 'D'), (pddiShaderIntFn)&SimpleShader::SetBlendMode},
    {PDDI_SP('A', 'T', 'S', 'T'), (pddiShaderIntFn)&SimpleShader::EnableAlphaTest},
    {PDDI_SP('A', 'C', 'M', 'P'), (pddiShaderIntFn)&SimpleShader::SetAlphaCompare},
    {PDDI_SP('2', 'S', 'I', 'D'), (pddiShaderIntFn)&SimpleShader::SetTwoSided},
    {0, 0},
};
static pddiShaderFloatParam s_floatParams[] = {
    {PDDI_SP('S', 'H', 'I', 'N'), (pddiShaderFloatFn)&SimpleShader::SetShininess},
    {0, 0},
};

// 0x8019B7D4
SimpleShader::SimpleShader(gcContext* context) {
    m_context = context;
    m_dirty = true;
    m_texture = 0;
    m_unk28 = 0;
    m_uvMode = 1;
    m_filterMode = 1;
    m_lit = false;
    m_specularPass = false;
    m_shadeMode = 1;
    m_ambient.c = 0xFFFFFFFF;
    m_diffuse.c = 0xFFFFFFFF;
    m_specular.c = 0xFF000000;
    m_emissive.c = 0xFF000000;
    m_shininess = 0.0f;
    m_alphaTest = false;
    m_alphaCompare = 4;
    m_blendMode = 0;
    m_alpha.enable = false;
    m_alpha.attenuation = 2;
    m_alpha.lightMask = 0;
    lbl_802A99E8 += sizeof(SimpleShader);
    lbl_802A99EC++;
    m_twoSided = false;
}

// 0x8019B9BC
SimpleShader::~SimpleShader() {
    if (m_texture) {
        m_texture->Release();
    }
    lbl_802A99E8 -= sizeof(SimpleShader);
    lbl_802A99EC--;
}

// 0x8019BA90
void SimpleShader::Install() {
    fn_801A17BC("simple", Create, 0);
}

// 0x8019BAC0
pddiBaseShader* SimpleShader::Create(pddiRenderContext* context, const char* name,
                                     const char* aux) {
    return new SimpleShader((gcContext*)context);
}

// 0x8019BB10
const char* SimpleShader::GetType() {
    return "simple";
}

// 0x8019BB18
int SimpleShader::GetPasses() {
    return 1;
}

// 0x8019BB20
void SimpleShader::SetPass(int pass) {
    Setup();
}

// 0x8019BB40
void SimpleShader::SetTexture(pddiTexture* texture) {
    if (texture != m_texture) {
        m_dirty = true;
        if (m_texture) {
            m_texture->Release();
        }
        m_texture = texture;
        if (m_texture) {
            m_texture->AddRef();
        }
    }
}

// 0x8019BBC4
void SimpleShader::SetUVMode(int mode) {
    m_dirty = true;
    m_uvMode = mode;
}

// 0x8019BBD4
void SimpleShader::SetFilterMode(int mode) {
    m_dirty = true;
    m_filterMode = mode;
}

// 0x8019BBE4
void SimpleShader::SetShadeMode(int mode) {
    m_dirty = true;
    m_shadeMode = mode;
}

// 0x8019BBF4
void SimpleShader::EnableLighting(int enable) {
    m_dirty = true;
    m_lit = enable != 0;
}

// 0x8019BC10
void SimpleShader::SetAmbient(pddiColour colour) {
    m_dirty = true;
    m_ambient = colour;
}

// 0x8019BC24
void SimpleShader::SetDiffuse(pddiColour colour) {
    m_dirty = true;
    m_diffuse = colour;
}

// 0x8019BC38
void SimpleShader::SetSpecular(pddiColour colour) {
    m_dirty = true;
    m_specular = colour;
}

// 0x8019BC4C
void SimpleShader::SetEmissive(pddiColour colour) {
    m_dirty = true;
    m_emissive = colour;
}

// 0x8019BC60
void SimpleShader::SetShininess(float shininess) {
    m_dirty = true;
    m_shininess = shininess;
}

// 0x8019BC70
void SimpleShader::SetBlendMode(int mode) {
    m_dirty = true;
    m_blendMode = mode;
}

// 0x8019BC80
void SimpleShader::EnableAlphaTest(int enable) {
    m_dirty = true;
    m_alphaTest = enable != 0;
}

// 0x8019BC9C
void SimpleShader::SetAlphaCompare(int compare) {
    m_dirty = true;
    m_alphaCompare = compare;
}

// 0x8019BCAC
void SimpleShader::SetTwoSided(int twoSided) {
    m_dirty = true;
    m_twoSided = twoSided != 0;
}

// 0x8019BCC8
// NONMATCHING: scheduling/register choice in the ambient colour math only (target loads
// m_ambient before the light colour and keeps them in r9/r8) and the 0x10 of pddiColour accessor
// slots sit above the gcSetLightChannel copy slots here (below them in the target); frame size matches.
// The pddiColour copy of the light reproduces the target's 0x90 frame (inline accessor locals).
void SimpleShader::Setup() {
    Update();
    m_context->SetLightModulation(m_diffuse, m_specular, m_shininess);

    if (!m_specularPass) {
        fn_800E946C(1);
        fn_800EB35C(1);
        fn_800EAFB4(0, 0, 0);
    } else {
        fn_800E946C(2);
        fn_800EB35C(2);
        fn_800EAFB4(0, 0, 0);
        fn_800EAFB4(1, 0, 0);
    }

    if (m_texture == 0) {
        fn_800E7BB4(0);
    } else {
        fn_800E7BB4(1);
        fn_800E78E4(0, 1, 0xC, 0x3C, 0, 0x7D);
        ((gcTexture*)m_texture)->Select(0);
    }

    if (m_alphaTest) {
        fn_800EB0AC(lbl_8025A14C[m_alphaCompare], 255.0f * m_context->GetAlphaRef(), 1, 0, 0);
        fn_800EB83C(0);
    } else {
        fn_800EB0AC(7, 0, 1, 7, 0);
        fn_800EB83C(1);
    }

    gcBlendMode* blend = &lbl_8025A16C[m_blendMode];
    fn_800EB640(blend->type, blend->src, blend->dst, blend->op);

    // ambient = emissive + ambient * the context's ambient light
    tColour light = m_context->GetAmbientLight();
    pddiColour lc(light.c);
    int r = (int)((m_emissive.c >> 16) & 0xFF) + (((int)((m_ambient.c >> 16) & 0xFF) * lc.Red()) >> 8);
    int g = (int)((m_emissive.c >> 8) & 0xFF) + (((int)((m_ambient.c >> 8) & 0xFF) * lc.Green()) >> 8);
    int b = (int)(m_emissive.c & 0xFF) + (((int)(m_ambient.c & 0xFF) * lc.Blue()) >> 8);
    int a = (int)(m_emissive.c >> 24) + (((int)(m_ambient.c >> 24) * lc.Alpha()) >> 8);
    if (r > 255) {
        r = 255;
    }
    if (g > 255) {
        g = 255;
    }
    if (b > 255) {
        b = 255;
    }
    if (a > 255) {
        a = 255;
    }
    m_colour0.ambient.r = r;
    m_colour0.ambient.g = g;
    m_colour0.ambient.b = b;
    m_colour0.ambient.a = a;
    m_alpha.ambient = m_colour0.ambient;

    if (m_lit) {
        unsigned int mask = 0;
        for (int i = 0; i < m_context->GetMaxLights(); i++) {
            if (m_context->IsLightEnabled(i)) {
                mask |= 1 << i;
            }
        }
        m_colour0.lightMask = mask;
        m_colour1.lightMask = m_specularPass ? mask << 4 : 0;
    }

    gcSetLightChannel(0, m_colour0);
    gcSetLightChannel(2, m_alpha);
    fn_80199864(&m_stages[0], 0);
    if (m_specularPass) {
        gcSetLightChannel(1, m_colour1);
        gcSetLightChannel(3, m_alpha);
        fn_80199864(&m_stages[1], 1);
    }
}

// 0x8019C4C4
void SimpleShader::SetupShader() {
    if (m_twoSided) {
        m_savedCullMode = m_context->GetCullMode();
        m_context->SetCullMode(0);
    }
}

// 0x8019C528
void SimpleShader::EndShader() {
    if (m_twoSided) {
        m_context->SetCullMode(m_savedCullMode);
    }
}

// 0x8019C56C
void SimpleShader::Update() {
    if (m_dirty) {
        int textured = m_texture ? 1 : 0;
        m_stages[0].combiner = &s_combiners[textured];
        m_stages[1].combiner = &s_combiners[textured + 2];

        if (m_lit) {
            m_specularPass = (m_specular.c & 0xFFFFFF) != 0;
        } else {
            m_specularPass = false;
        }

        m_stages[0].channel = 4;
        m_stages[1].channel = m_specularPass ? 5 : 0xFF;
        m_stages[1].texCoord = 0xFF;
        m_stages[1].texMap = 0xFF;
        if (m_texture == 0) {
            m_stages[0].texCoord = 0xFF;
            m_stages[0].texMap = 0xFF;
        } else {
            m_stages[0].texCoord = 0;
            m_stages[0].texMap = 0;
            ((gcTexture*)m_texture)->SetWrapMode(lbl_8025A140[m_uvMode]);
        }

        m_colour1.ambientSource = 0;
        m_colour1.materialSource = 0;
        m_colour1.ambient.r = 0;
        m_colour1.ambient.g = 0;
        m_colour1.ambient.b = 0;
        m_colour1.ambient.a = 0;
        m_stages[0].m_unk10 = 0xC;
        m_stages[0].m_unk14 = 0x1C;
        m_stages[1].m_unk10 = 0xC;
        m_stages[1].m_unk14 = 0x1C;
        m_colour0.enable = m_lit;
        m_colour1.enable = m_specularPass;

        if (m_lit) {
            m_colour0.material.r = 0xFF;
            m_colour0.material.g = 0xFF;
            m_colour0.material.b = 0xFF;
            m_colour0.material.a = 0xFF;
            m_colour0.ambientSource = 0;
            m_colour0.materialSource = 0;
            m_colour1.material = m_colour0.material;
            m_colour0.attenuation = 1;
            m_colour1.attenuation = m_specularPass ? 0 : 2;
            m_alpha.material = m_colour0.material;
            m_alpha.ambientSource = 0;
            m_alpha.materialSource = 0;
        } else {
            m_colour0.material.r = m_diffuse.Red();
            m_colour0.material.g = (m_diffuse.c >> 8) & 0xFF;
            m_colour0.material.b = m_diffuse.c & 0xFF;
            m_colour0.material.a = m_diffuse.c >> 24;
            m_colour0.ambientSource = 1;
            m_colour0.materialSource = 1;
            m_colour1.material = m_colour0.material;
            m_alpha.material = m_colour0.material;
            m_alpha.ambientSource = 1;
            m_alpha.materialSource = 1;
        }
        m_dirty = false;
    }
}

// 0x8019C784
pddiShaderTexParam* SimpleShader::GetTextureParams() {
    return s_textureParams;
}

// 0x8019C790
pddiShaderIntParam* SimpleShader::GetIntParams() {
    return s_intParams;
}

// 0x8019C79C
pddiShaderFloatParam* SimpleShader::GetFloatParams() {
    return s_floatParams;
}

// 0x8019C7A8
pddiShaderColourParam* SimpleShader::GetColourParams() {
    return s_colourParams;
}

// @rename 0x801A1D94 __ct__10pddiObjectFv
// @rename 0x801A1DB4 __dt__10pddiObjectFv
// @rename 0x8019B8CC __dt__14pddiBaseShaderFv
// @rename 0x8019B958 __dt__10pddiShaderFv
// @rename 0x8019C7B4 GetVectorParams__14pddiBaseShaderFv
// @rename 0x8019C7BC GetMatrixParams__14pddiBaseShaderFv
// @rename 0x801A17BC fn_801A17BC
// 0x8019C7C4
