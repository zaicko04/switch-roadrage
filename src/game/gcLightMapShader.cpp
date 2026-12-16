// UNIT-NOTE: TU = the GameCube light-map shader (gcLightMapShader): .text 0x8019CE30-0x8019DFD8 =
// the ctor, dtor, register/create functions, the class's slots and the __sinit 0x8019DE18 that
// fills the parameter tables' member pointers (.ctors 0x801FC5A4); .data 0x8025AA68-0x8025AE38
// (TEV setups, parameter tables, strings, RTTI, vtable). GameCube-only backend (DECOMP.md):
// functions stop at "regalloc/scheduling only" differences.
#include "pddi/pddiBaseShader.h"
#include "pddi/gc/gcContext.h"
#include "pddi/gc/gcShader.h"
#include "pddi/gc/gcTexture.h"
#include "sdk/gx.h"

// @rename 0x801A1D94 __ct__10pddiObjectFv
// @rename 0x801A1DB4 __dt__10pddiObjectFv

class gcLightMapShader : public pddiBaseShader {
public:
    gcLightMapShader(gcContext* context);
    virtual ~gcLightMapShader();

    virtual const char* GetType();
    virtual int GetPasses();
    virtual void SetPass(int pass);
    virtual pddiShaderTexParam* GetTextureParams();
    virtual pddiShaderIntParam* GetIntParams();
    virtual pddiShaderFloatParam* GetFloatParams();
    virtual pddiShaderColourParam* GetColourParams();

    void SetBaseTexture(pddiTexture* texture);  // TEX
    void SetLightMap(pddiTexture* texture);     // LMAP
    void SetUVMode(int mode);                   // UVMD
    void SetFilterMode(int mode);               // FIMD
    void SetShadeMode(int mode);                // SHMD
    void SetLighting(int enable);               // LIT
    void SetAmbient(pddiColour colour);         // AMBI
    void SetDiffuse(pddiColour colour);         // DIFF
    void SetSpecular(pddiColour colour);        // SPEC
    void SetEmissive(pddiColour colour);        // EMIS
    void SetShininess(float shininess);         // SHIN
    void SetBlendMode(int mode);                // BLMD
    void SetAlphaTest(int enable);              // ATST
    void SetAlphaCompare(int compare);          // ACMP
    void Setup();
    void Update();

    gcContext* m_context;      // 0x10
    bool m_dirty;              // 0x14
    pddiTexture* m_texture;    // 0x18
    pddiTexture* m_lightMap;   // 0x1C
    int m_shadeMode;           // 0x20
    int m_uvMode;              // 0x24
    int m_filterMode;          // 0x28
    int m_unk2C;               // 0x2C
    pddiColour m_ambient;      // 0x30
    pddiColour m_diffuse;      // 0x34
    pddiColour m_emissive;     // 0x38
    pddiColour m_specular;     // 0x3C
    float m_shininess;         // 0x40
    bool m_lit;                // 0x44
    bool m_specularEnabled;    // 0x45 lit with a non-black specular colour
    bool m_alphaTest;          // 0x46
    int m_blendMode;           // 0x48
    int m_alphaCompare;        // 0x4C
    gcTevStage m_stages[3];    // 0x50 texture, light map, specular add
    gcLightChannel m_channels[3]; // 0x98 COLOR0, ALPHA0, COLOR1/ALPHA1
};

// TEV setups: the rasterised colour, times the texture, plus the previous stage, previous times
// the texture.
static gcTevCombine s_tevConfigs[8] = {
    {{15, 15, 15, 10}, 0, 0}, // C: RASC
    {{7, 7, 7, 5}, 0, 0},     // A: RASA
    {{15, 8, 10, 15}, 0, 0},  // C: TEXC * RASC
    {{7, 4, 5, 7}, 0, 0},     // A: TEXA * RASA
    {{10, 15, 15, 0}, 0, 0},  // C: CPREV + RASC
    {{5, 7, 7, 0}, 0, 0},     // A: APREV + RASA
    {{15, 8, 0, 15}, 0, 0},   // C: TEXC * CPREV
    {{7, 4, 0, 7}, 0, 0},     // A: TEXA * APREV
};
static gcTevCombiner s_tevPairs[5] = {
    {&s_tevConfigs[0], &s_tevConfigs[1]}, {&s_tevConfigs[2], &s_tevConfigs[3]},
    {&s_tevConfigs[4], &s_tevConfigs[5]}, {&s_tevConfigs[4], &s_tevConfigs[5]},
    {&s_tevConfigs[6], &s_tevConfigs[7]},
};

static pddiShaderColourParam s_colourParams[] = {
    {PDDI_SP('A', 'M', 'B', 'I'), static_cast<pddiShaderColourFn>(&gcLightMapShader::SetAmbient)},
    {PDDI_SP('D', 'I', 'F', 'F'), static_cast<pddiShaderColourFn>(&gcLightMapShader::SetDiffuse)},
    {PDDI_SP('E', 'M', 'I', 'S'), static_cast<pddiShaderColourFn>(&gcLightMapShader::SetEmissive)},
    {PDDI_SP('S', 'P', 'E', 'C'), static_cast<pddiShaderColourFn>(&gcLightMapShader::SetSpecular)},
    {0, 0},
};
static pddiShaderTexParam s_textureParams[] = {
    {PDDI_SP('T', 'E', 'X', 0), static_cast<pddiShaderTexFn>(&gcLightMapShader::SetBaseTexture)},
    {PDDI_SP('L', 'M', 'A', 'P'), static_cast<pddiShaderTexFn>(&gcLightMapShader::SetLightMap)},
    {0, 0},
};
static pddiShaderIntParam s_intParams[] = {
    {PDDI_SP('U', 'V', 'M', 'D'), static_cast<pddiShaderIntFn>(&gcLightMapShader::SetUVMode)},
    {PDDI_SP('F', 'I', 'M', 'D'), static_cast<pddiShaderIntFn>(&gcLightMapShader::SetFilterMode)},
    {PDDI_SP('S', 'H', 'M', 'D'), static_cast<pddiShaderIntFn>(&gcLightMapShader::SetShadeMode)},
    {PDDI_SP('L', 'I', 'T', 0), static_cast<pddiShaderIntFn>(&gcLightMapShader::SetLighting)},
    {PDDI_SP('B', 'L', 'M', 'D'), static_cast<pddiShaderIntFn>(&gcLightMapShader::SetBlendMode)},
    {PDDI_SP('A', 'T', 'S', 'T'), static_cast<pddiShaderIntFn>(&gcLightMapShader::SetAlphaTest)},
    {PDDI_SP('A', 'C', 'M', 'P'), static_cast<pddiShaderIntFn>(&gcLightMapShader::SetAlphaCompare)},
    {0, 0},
};
static pddiShaderFloatParam s_floatParams[] = {
    {PDDI_SP('S', 'H', 'I', 'N'), static_cast<pddiShaderFloatFn>(&gcLightMapShader::SetShininess)},
    {0, 0},
};

// 0x8019CE30
gcLightMapShader::gcLightMapShader(gcContext* context) {
    m_context = context;
    m_dirty = true;
    m_texture = 0;
    m_lightMap = 0;
    m_unk2C = 0;
    m_uvMode = 1;
    m_filterMode = 1;
    m_lit = false;
    m_specularEnabled = false;
    m_shadeMode = 1;
    m_ambient.c = 0xFFFFFFFF;
    m_diffuse.c = 0xFFFFFFFF;
    m_specular.c = 0xFF000000;
    m_emissive.c = 0xFF000000;
    m_shininess = 0.0f;
    m_alphaTest = false;
    m_alphaCompare = 4;
    m_blendMode = 0;
    m_channels[2].enable = false;
    m_channels[2].attenuation = 2;
    m_channels[2].lightMask = 0;
}

// 0x8019CF10
gcLightMapShader::~gcLightMapShader() {
    if (m_texture) {
        m_texture->Release();
    }
    if (m_lightMap) {
        m_lightMap->Release();
    }
}

static pddiBaseShader* CreateLightMapShader(pddiRenderContext* context, const char* name,
                                            const char* aux);

// 0x8019CFE8
extern "C" void fn_8019CFE8() {
    fn_801A17BC("lightmap", CreateLightMapShader, 0);
}

// 0x8019D01C
static pddiBaseShader* CreateLightMapShader(pddiRenderContext* context, const char* name,
                                            const char* aux) {
    return new gcLightMapShader((gcContext*)context);
}

// 0x8019D06C
const char* gcLightMapShader::GetType() {
    return "lightmap";
}

// 0x8019D078
int gcLightMapShader::GetPasses() {
    return 1;
}

// 0x8019D080
void gcLightMapShader::SetPass(int pass) {
    Setup();
}

// 0x8019D0A0
void gcLightMapShader::SetBaseTexture(pddiTexture* texture) {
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

// 0x8019D124
void gcLightMapShader::SetLightMap(pddiTexture* texture) {
    if (texture != m_lightMap) {
        m_dirty = true;
        if (m_lightMap) {
            m_lightMap->Release();
        }
        m_lightMap = texture;
        if (m_lightMap) {
            m_lightMap->AddRef();
        }
    }
}

// 0x8019D1A8
void gcLightMapShader::SetUVMode(int mode) {
    m_dirty = true;
    m_uvMode = mode;
}

// 0x8019D1B8
void gcLightMapShader::SetFilterMode(int mode) {
    m_dirty = true;
    m_filterMode = mode;
}

// 0x8019D1C8
void gcLightMapShader::SetShadeMode(int mode) {
    m_dirty = true;
    m_shadeMode = mode;
}

// 0x8019D1D8
void gcLightMapShader::SetLighting(int enable) {
    m_dirty = true;
    m_lit = enable != 0;
}

// 0x8019D1F4
void gcLightMapShader::SetAmbient(pddiColour colour) {
    m_dirty = true;
    m_ambient = colour;
}

// 0x8019D208
void gcLightMapShader::SetDiffuse(pddiColour colour) {
    m_dirty = true;
    m_diffuse = colour;
}

// 0x8019D21C
void gcLightMapShader::SetSpecular(pddiColour colour) {
    m_dirty = true;
    m_specular = colour;
}

// 0x8019D230
void gcLightMapShader::SetEmissive(pddiColour colour) {
    m_dirty = true;
    m_emissive = colour;
}

// 0x8019D244
void gcLightMapShader::SetShininess(float shininess) {
    m_dirty = true;
    m_shininess = shininess;
}

// 0x8019D254
void gcLightMapShader::SetBlendMode(int mode) {
    m_dirty = true;
    m_blendMode = mode;
}

// 0x8019D264
void gcLightMapShader::SetAlphaTest(int enable) {
    m_dirty = true;
    m_alphaTest = enable != 0;
}

// 0x8019D280
void gcLightMapShader::SetAlphaCompare(int compare) {
    m_dirty = true;
    m_alphaCompare = compare;
}

// Send a lighting channel to GX, skipping what the cache says is already set.
static inline void ApplyChannel(int chan, gcLightChannel* c) {
    gcChannelCache* cache = &lbl_8025A1DC[chan];
    unsigned int ambient = *(unsigned int*)&c->ambient;
    if (cache->ambient != ambient) {
        fn_800E919C(chan, c->ambient);
        cache->ambient = ambient;
    }
    unsigned int material = *(unsigned int*)&c->material;
    if (cache->material != material) {
        fn_800E9304(chan, c->material);
        cache->material = material;
    }
    if (!c->enable) {
        if (cache->ambientSource != c->ambientSource || cache->materialSource != c->materialSource) {
            cache->ambientSource = c->ambientSource;
            cache->materialSource = c->materialSource;
            fn_800E94B8(chan, 0, c->ambientSource, c->materialSource, 0, 0, 2);
        }
    } else {
        if (cache->lightMask != (int)c->lightMask || cache->ambientSource != c->ambientSource ||
            cache->materialSource != c->materialSource || cache->attenuation != c->attenuation) {
            cache->lightMask = c->lightMask;
            cache->ambientSource = c->ambientSource;
            cache->materialSource = c->materialSource;
            cache->attenuation = c->attenuation;
            fn_800E94B8(chan, 1, c->ambientSource, c->materialSource, c->lightMask, 2,
                        c->attenuation);
        }
    }
}

// NONMATCHING: GC backend, regalloc/scheduling only (frame 8 bytes smaller, the ambient-colour
// products scheduled differently, two li swapped)
// 0x8019D290
void gcLightMapShader::Setup() {
    Update();
    m_context->SetLightModulation(m_diffuse, m_specular, m_shininess);

    int stages = 0;
    int texGens = 0;
    int texCoord = 0;
    if (m_texture) {
        stages++;
        texGens++;
        fn_800EAFB4(0, 0, 0);
        fn_800E78E4(texCoord++, 1, 4, GX_IDENTITY, 0, 125);
        ((gcTexture*)m_texture)->Select(0);
    }
    if (m_lightMap) {
        stages++;
        texGens++;
        fn_800EAFB4(1, 0, 0);
        fn_800E78E4(texCoord, 1, 5, GX_IDENTITY, 0, 125);
        ((gcTexture*)m_lightMap)->Select(1);
    }
    if (m_specularEnabled) {
        stages++;
        fn_800E946C(2);
        fn_800EAFB4(2, 0, 0);
    } else {
        fn_800E946C(1);
    }
    fn_800EB35C(stages);
    fn_800E7BB4(texGens);

    if (m_alphaTest) {
        float ref = m_context->GetAlphaRef();
        fn_800EB0AC(lbl_8025A14C[m_alphaCompare], (int)(255.0f * ref), GX_AOP_OR, GX_NEVER, 0);
        fn_800EB83C(0);
    } else {
        fn_800EB0AC(GX_ALWAYS, 0, GX_AOP_OR, GX_ALWAYS, 0);
        fn_800EB83C(1);
    }
    gcBlendMode* blend = &lbl_8025A16C[m_blendMode];
    fn_800EB640(blend->type, blend->src, blend->dst, blend->op);

    // ambient = emissive + material ambient * scene ambient
    tColour sceneAmbient = m_context->GetAmbientLight();
    int r = (int)((m_emissive.c >> 16) & 0xFF) + ((m_ambient.Red() * sceneAmbient.Red()) >> 8);
    int g = (int)((m_emissive.c >> 8) & 0xFF) + ((m_ambient.Green() * sceneAmbient.Green()) >> 8);
    int b = (int)(m_emissive.c & 0xFF) + ((m_ambient.Blue() * sceneAmbient.Blue()) >> 8);
    int a = (int)(m_emissive.c >> 24) + (((int)(m_ambient.c >> 24) * sceneAmbient.Alpha()) >> 8);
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
    m_channels[0].ambient.r = r;
    m_channels[0].ambient.g = g;
    m_channels[0].ambient.b = b;
    m_channels[0].ambient.a = a;
    m_channels[2].ambient = m_channels[0].ambient;
    m_channels[1].ambient.r = 0;
    m_channels[1].ambient.g = 0;
    m_channels[1].ambient.b = 0;
    m_channels[1].ambient.a = 0;
    m_channels[0].enable = m_lit;
    m_channels[1].enable = m_specularEnabled;
    m_stages[0].m_unk10 = 12;
    m_stages[0].m_unk14 = 28;
    m_stages[2].m_unk10 = 13;
    m_stages[2].m_unk14 = 29;
    m_stages[1].m_unk10 = 12;
    m_stages[1].m_unk14 = 28;
    if (m_lit) {
        int mask = 0;
        for (int i = 0; i < m_context->GetMaxLights(); i++) {
            if (m_context->IsLightEnabled(i)) {
                mask |= 1 << i;
            }
        }
        m_channels[0].lightMask = mask;
        m_channels[1].lightMask = m_specularEnabled ? mask << 4 : 0;
    }

    ApplyChannel(0, &m_channels[0]);
    ApplyChannel(1, &m_channels[1]);
    ApplyChannel(2, &m_channels[2]);
    ApplyChannel(3, &m_channels[2]);

    int stage = 0;
    if (m_texture) {
        fn_80199864(&m_stages[0], stage++);
    }
    if (m_lightMap) {
        fn_80199864(&m_stages[1], stage++);
    }
    if (m_specularEnabled) {
        fn_80199864(&m_stages[2], stage++);
    }
}

// NONMATCHING: GC backend, regalloc/scheduling only (the two texCoord/texMap zero stores share
// one register instead of two li)
// 0x8019DB4C
void gcLightMapShader::Update() {
    if (!m_dirty) {
        return;
    }
    int n = m_texture ? 1 : 0;
    m_stages[0].combiner = &s_tevPairs[n];
    m_stages[2].combiner = &s_tevPairs[n + 2];
    if (m_lightMap && m_texture) {
        m_stages[1].combiner = &s_tevPairs[4];
    } else if (m_lightMap && !m_texture) {
        m_stages[1].combiner = &s_tevPairs[1];
    } else if (!m_lightMap) {
        m_stages[1].combiner = &s_tevPairs[0];
    }

    if (m_lit) {
        m_specularEnabled = (m_specular.c & 0xFFFFFF) != 0;
    } else {
        m_specularEnabled = false;
    }

    m_stages[0].channel = 4;
    m_stages[1].channel = 4;
    m_stages[2].channel = m_specularEnabled ? 5 : 0xFF;
    m_stages[2].texCoord = 0xFF;
    m_stages[2].texMap = 0xFF;

    int texCoord = 0;
    if (!m_texture) {
        m_stages[0].texCoord = 0xFF;
        m_stages[0].texMap = 0xFF;
    } else {
        m_stages[0].texCoord = 0;
        m_stages[0].texMap = 0;
        texCoord = 1;
        ((gcTexture*)m_texture)->SetWrapMode(lbl_8025A140[m_uvMode]);
    }
    if (!m_lightMap) {
        m_stages[1].texCoord = 0xFF;
        m_stages[1].texMap = 0xFF;
    } else {
        m_stages[1].texCoord = texCoord;
        m_stages[1].texMap = 1;
        ((gcTexture*)m_lightMap)->SetWrapMode(lbl_8025A140[m_uvMode]);
    }

    m_channels[1].ambientSource = 0;
    m_channels[1].materialSource = 0;
    if (m_lit) {
        m_channels[0].material.r = 0xFF;
        m_channels[0].material.g = 0xFF;
        m_channels[0].material.b = 0xFF;
        m_channels[0].material.a = 0xFF;
        m_channels[0].ambientSource = 0;
        m_channels[0].materialSource = 0;
        *(unsigned int*)&m_channels[1].material = *(unsigned int*)&m_channels[0].material;
        m_channels[0].attenuation = 1;
        m_channels[1].attenuation = m_specularEnabled ? 0 : 2;
        *(unsigned int*)&m_channels[2].material = *(unsigned int*)&m_channels[0].material;
        m_channels[2].ambientSource = 0;
        m_channels[2].materialSource = 0;
    } else {
        m_channels[0].material.r = m_diffuse.Red();
        m_channels[0].material.g = m_diffuse.Green();
        m_channels[0].material.b = m_diffuse.c & 0xFF;
        m_channels[0].material.a = m_diffuse.c >> 24;
        m_channels[0].ambientSource = 1;
        m_channels[0].materialSource = 1;
        *(unsigned int*)&m_channels[1].material = *(unsigned int*)&m_channels[0].material;
        *(unsigned int*)&m_channels[2].material = *(unsigned int*)&m_channels[0].material;
        m_channels[2].ambientSource = 1;
        m_channels[2].materialSource = 1;
    }
    m_dirty = false;
}

// 0x8019DDE8
pddiShaderTexParam* gcLightMapShader::GetTextureParams() {
    return s_textureParams;
}

// 0x8019DDF4
pddiShaderIntParam* gcLightMapShader::GetIntParams() {
    return s_intParams;
}

// 0x8019DE00
pddiShaderFloatParam* gcLightMapShader::GetFloatParams() {
    return s_floatParams;
}

// 0x8019DE0C
pddiShaderColourParam* gcLightMapShader::GetColourParams() {
    return s_colourParams;
}

// @rename 0x8019DE18 __sinit_gcLightMapShader_cpp
