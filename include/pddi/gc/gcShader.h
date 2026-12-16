#ifndef PDDI_GC_GCSHADER_H
#define PDDI_GC_GCSHADER_H

// The GameCube pddi shaders built on pddiBaseShader (pddi/pddiBaseShader.h). Each registers a
// factory under its type name with pddiBaseShader::InstallShader (0x801A17BC); gcDevice's ctor
// calls the registration functions.
//   SimpleShader ("simple"): TU game/SimpleShader.cpp: .text 0x8019B7D4-0x8019C984,
//     .data 0x8025A4A0-0x8025A820, .ctors 0x801FC59C.
//   ShadowShader ("shadow"): TU game/ShadowShader.cpp: .text 0x8019C984-0x8019CE30,
//     .data 0x8025A820-0x8025AA68, .ctors 0x801FC5A0.
//   gcLightMapShader ("lightmap"): TU game/gcLightMapShader.cpp; gcErrorShader ("error"):
//     TU game/gcErrorShader.cpp.
#include "pddi/pddiBaseShader.h"
#include "pure3d/tColour.h"
#include "sdk/gx.h"

class gcContext;
class pddiTexture;

// One TEV combiner setting (colour or alpha): the four inputs, the op and the scale. size 0x18
struct gcTevCombine {
    int in[4]; // 0x0 (a, b, c, d)
    int op;    // 0x10
    int scale; // 0x14
};

// The colour and alpha settings of one TEV stage. size 0x8
struct gcTevCombiner {
    gcTevCombine* color; // 0x0
    gcTevCombine* alpha; // 0x4
};

// A TEV stage setup the shaders embed (SimpleShader +0x50/+0x68, gcLightMapShader);
// fn_80199864 programs a TEV stage from it. Real name unknown. size 0x18
struct gcTevStage {
    gcTevCombiner* combiner; // 0x0
    int texCoord;            // 0x4 GXTexCoordID (0xFF = none)
    int texMap;              // 0x8 GXTexMapID (0xFF = none)
    int channel;             // 0xC GXChannelID (0xFF = none)
    int m_unk10;             // 0x10 (SimpleShader: 0xC)
    int m_unk14;             // 0x14 (SimpleShader: 0x1C)
};

// One GX lighting channel (GXSetChanAmbColor / GXSetChanMatColor / GXSetChanCtrl). size 0x1C
struct gcLightChannel {
    GXColor ambient;        // 0x0
    GXColor material;       // 0x4
    bool enable;            // 0x8
    int ambientSource;      // 0xC GXColorSrc
    int materialSource;     // 0x10
    int lightMask;          // 0x14
    int attenuation;        // 0x18 GXAttnFn
};

// Programs TEV stage `index` from `stage` (order, colour/alpha ops and inputs). First function of
// the gcTexture TU (game/gcTexture.cpp). A free function: callers evaluate the index before the
// stage pointer, which a member call doesn't do. Real name unknown.
extern "C" void fn_80199864(gcTevStage* stage, int index);

// What was last sent to GX for each lighting channel (GX_COLOR0, GX_COLOR1, GX_ALPHA0,
// GX_ALPHA1); the shaders skip GX calls that would not change it. size 0x18
struct gcChannelCache {
    int lightMask;         // 0x0
    unsigned int ambient;  // 0x4 (GXColor bits)
    unsigned int material; // 0x8 (GXColor bits)
    int ambientSource;     // 0xC
    int materialSource;    // 0x10
    int attenuation;       // 0x14
};

// GXSetBlendMode arguments for one pddi blend mode. size 0x10
struct gcBlendMode {
    int type; // 0x0
    int src;  // 0x4
    int dst;  // 0x8
    int op;   // 0xC
};

// Tables of the gcTexture TU (.data 0x8025A140-), kept under their lbl_ names until named.
extern "C" int lbl_8025A140[];             // pddi UV mode -> gcTexture wrap mode
extern "C" int lbl_8025A14C[];             // pddi compare mode -> GXCompare
extern "C" gcBlendMode lbl_8025A16C[];     // pddi blend mode -> GXSetBlendMode arguments
extern "C" gcChannelCache lbl_8025A1DC[4]; // the GX lighting channel cache

// The shader factory registry: pddiBaseShader::InstallShader (0x801A17BC, pddiObject TU)
// registers `create` under the shader type name; the third argument is always 0.
typedef pddiBaseShader* (*pddiShaderCreateFn)(pddiRenderContext* context, const char* name,
                                              const char* aux);
extern "C" void fn_801A17BC(const char* name, pddiShaderCreateFn create, const char* aux);

// vtable 0x8025A78C. size 0xD4
class SimpleShader : public pddiBaseShader {
public:
    SimpleShader(gcContext* context); // 0x8019B7D4
    virtual ~SimpleShader();          // 0x14 0x8019B9BC

    static void Install();                                   // 0x8019BA90 (fn_8019BA90)
    static pddiBaseShader* Create(pddiRenderContext* context, const char* name,
                                  const char* aux); // 0x8019BAC0

    virtual const char* GetType();                            // 0x18 0x8019BB10 ("simple")
    virtual int GetPasses();                                  // 0x34 0x8019BB18 (1)
    virtual void SetPass(int pass);                           // 0x38 0x8019BB20
    virtual void SetupShader();                               // 0x3C 0x8019C4C4
    virtual void EndShader();                                 // 0x40 0x8019C528
    virtual pddiShaderTexParam* GetTextureParams();           // 0x44 0x8019C784
    virtual pddiShaderIntParam* GetIntParams();               // 0x48 0x8019C790
    virtual pddiShaderFloatParam* GetFloatParams();           // 0x4C 0x8019C79C
    virtual pddiShaderColourParam* GetColourParams();         // 0x50 0x8019C7A8

    // parameter setters (through the tables)
    void SetTexture(pddiTexture* texture);      // 0x8019BB40 "TEX"
    void SetUVMode(int mode);                   // 0x8019BBC4 "UVMD"
    void SetFilterMode(int mode);               // 0x8019BBD4 "FIMD"
    void SetShadeMode(int mode);                // 0x8019BBE4 "SHMD"
    void EnableLighting(int enable);            // 0x8019BBF4 "LIT"
    void SetAmbient(pddiColour colour);         // 0x8019BC10 "AMBI"
    void SetDiffuse(pddiColour colour);         // 0x8019BC24 "DIFF"
    void SetSpecular(pddiColour colour);        // 0x8019BC38 "SPEC"
    void SetEmissive(pddiColour colour);        // 0x8019BC4C "EMIS"
    void SetShininess(float shininess);         // 0x8019BC60 "SHIN"
    void SetBlendMode(int mode);                // 0x8019BC70 "BLMD"
    void EnableAlphaTest(int enable);           // 0x8019BC80 "ATST"
    void SetAlphaCompare(int compare);          // 0x8019BC9C "ACMP"
    void SetTwoSided(int twoSided);             // 0x8019BCAC "2SID"

    void Setup();  // 0x8019BCC8 (SetPass): pushes the state into GX
    void Update(); // 0x8019C56C: rebuilds the TEV / channel state when dirty

    gcContext* m_context;          // 0x10
    bool m_dirty;                  // 0x14
    pddiTexture* m_texture;        // 0x18
    int m_shadeMode;               // 0x1C
    int m_uvMode;                  // 0x20
    int m_filterMode;              // 0x24
    int m_unk28;                   // 0x28
    pddiColour m_ambient;          // 0x2C
    pddiColour m_diffuse;          // 0x30
    pddiColour m_emissive;         // 0x34
    pddiColour m_specular;         // 0x38
    float m_shininess;             // 0x3C
    bool m_lit;                    // 0x40
    bool m_specularPass;           // 0x41 (lit and the specular colour is not black)
    bool m_alphaTest;              // 0x42
    bool m_twoSided;               // 0x43
    int m_savedCullMode;           // 0x44
    int m_blendMode;               // 0x48
    int m_alphaCompare;            // 0x4C
    gcTevStage m_stages[2];        // 0x50
    gcLightChannel m_colour0;      // 0x80
    gcLightChannel m_colour1;      // 0x9C
    gcLightChannel m_alpha;        // 0xB8
};

// vtable 0x8025A9D4. size 0x1C
class ShadowShader : public pddiBaseShader {
public:
    ShadowShader(gcContext* context) {
        m_context = context;
        m_texture = 0;
        m_colour.c = 0x7F000000;
    }
    virtual ~ShadowShader(); // 0x14 0x8019C984

    static void Install();                             // 0x8019CA40 (fn_8019CA40)
    static pddiBaseShader* Create(pddiRenderContext* context, const char* name,
                                  const char* aux); // 0x8019CA70

    virtual const char* GetType();                     // 0x18 0x8019CB04 ("shadow")
    virtual int GetPasses();                           // 0x34 0x8019CB0C (1)
    virtual void SetPass(int pass);                    // 0x38 0x8019CB14
    virtual pddiShaderTexParam* GetTextureParams();    // 0x44 0x8019CD14
    virtual pddiShaderIntParam* GetIntParams();        // 0x48 0x8019CD20 (empty)
    virtual pddiShaderFloatParam* GetFloatParams();    // 0x4C 0x8019CD2C (empty)
    virtual pddiShaderColourParam* GetColourParams();  // 0x50 0x8019CD38
    virtual void* GetVectorParams();                   // 0x54 0x8019CD44 (empty)
    virtual void* GetMatrixParams();                   // 0x58 0x8019CD50 (empty)

    void SetColour(pddiColour colour);      // 0x8019CB34 "SHCL"
    void SetTexture(pddiTexture* texture);  // 0x8019CB40 "SHTX"
    void Setup();                           // 0x8019CBC8 (SetPass)

    gcContext* m_context;   // 0x10
    pddiTexture* m_texture; // 0x14 (a gcTexture)
    pddiColour m_colour;    // 0x18
};

#endif
