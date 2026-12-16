// UNIT-NOTE: TU gcContext.cpp (the pddi GameCube render context file: gcContext, gcPrimBuffer,
// gcPrimStream, gcPrimBufferStream) = .text 0x80193550-0x801963DC: gcContext members
// (0x80193550-0x80194F7C), gcPrimBuffer / gcPrimStream (0x80194F7C-0x80195DE0), the weak gcContext
// accessors 0x80195DE0-0x80195DF4, __sinit 0x80195DF4 and the weak inlines it pulls in
// (gcPrimBufferStream, gcPrimStream::Vert, pddiVector2: 0x80195E68-0x801963DC). .ctors 0x801FC588.
// .data 0x802585F8-0x80259A34 (prim/normal/colour tables lbl_802585F8, lbl_8025860C, lbl_80258618,
// lbl_80259218 -- still extern, see gcPrimBuffer.h --, s_cullModes 0x80259614, s_compareModes
// 0x80259620, then RTTI and the gcPrimBuffer/gcContext/gcPrimBufferStream vtables, gcContext's
// vtable at 0x80259798). .bss 0x8029BC38-0x8029BD20 (the static gcPrimStream 0x94 and the three
// gcPrimBufferStreams 0x54).
// GameCube-only backend (DECOMP.md): functions stop at "regalloc/scheduling only" differences.
#include "pddi/gc/gcContext.h"
#include "pddi/pddiBaseShader.h"
#include "pddi/pddiDisplay.h"
#include "pddi/pddiDevice.h"
#include "pddi/pddiPrimBuffer.h"
#include "pddi/pddiPrimStream.h"
#include "pddi/gc/gcPrimBuffer.h"
#include "pddi/gc/gcSkinBuffer.h"
#include "pddi/gc/gcExtBufferCopy.h"
#include "pure3d/tColour.h"
#include "sdk/gx.h"
#include "sdk/os.h"

#include "msl/math.h"

// pddi shader state shared by every GameCube shader (gc*Shader, pddiBaseShader)
extern "C" int lbl_802585F8[5];        // pddi primitive type -> GX primitive (shared)

// pddi cull mode -> GXCullMode
static int s_cullModes[3] = {GX_CULL_NONE, GX_CULL_BACK, GX_CULL_FRONT};
// pddi compare mode -> GXCompare
static int s_compareModes[8] = {GX_NEVER,  GX_ALWAYS, GX_LESS,  GX_LEQUAL,
                                GX_GREATER, GX_GEQUAL, GX_EQUAL, GX_NEQUAL};

// The prim stream handed out by gcContext::BeginPrims and the buffer streams.
static gcPrimStream s_primStream; // .bss 0x8029BC38
static gcPrimBufferStream s_streams[3];

// Frees all three stream slots at startup (reproduces the three stores after the
// __construct_array calls in __sinit; a guess -- it adds a 1-byte static the target may not have).
static struct StreamSlotInit {
    StreamSlotInit() {
        s_streams[0].m_buffer = 0;
        s_streams[1].m_buffer = 0;
        s_streams[2].m_buffer = 0;
    }
} s_streamSlotInit;

// @rename 0x8019E6EC __ct__15pddiBaseContextFP11pddiDisplayP10pddiDevice
// @rename 0x8019E880 __dt__15pddiBaseContextFv
// @rename 0x8019F80C BeginFrame__15pddiBaseContextFv
// @rename 0x8019F890 EndFrame__15pddiBaseContextFv
// @rename 0x8019F8F4 SetClearColour__15pddiBaseContextF7tColour
// @rename 0x8019F914 SetClearDepth__15pddiBaseContextFf
// @rename 0x8019F944 Clear__15pddiBaseContextFUi
// @rename 0x8019FF20 SetScissor__15pddiBaseContextFP8pddiRect
// @rename 0x8019FF70 BeginPrims__15pddiBaseContextFP10pddiShaderiUii
// @rename 0x8019FF78 EndPrims__15pddiBaseContextFP12gcPrimStream
// @rename 0x801A0148 SetAmbientLight__15pddiBaseContextF7tColour
// @rename 0x801A0584 SetCullMode__15pddiBaseContextFi
// @rename 0x801A059C SetColourWrite__15pddiBaseContextFbbbb
// @rename 0x801A05F4 EnableZBuffer__15pddiBaseContextFb
// @rename 0x801A060C SetZCompare__15pddiBaseContextFi
// @rename 0x801A0624 SetZWrite__15pddiBaseContextFb
// @rename 0x801A0654 vf100__15pddiBaseContextFff
// @rename 0x801A0684 EnableStencilBuffer__15pddiBaseContextFb
// @rename 0x801A069C SetStencilCompare__15pddiBaseContextFi
// @rename 0x801A06B4 SetStencilRef__15pddiBaseContextFi
// @rename 0x801A06CC SetStencilMask__15pddiBaseContextFUi
// @rename 0x801A06E4 SetStencilWriteMask__15pddiBaseContextFUi
// @rename 0x801A06FC SetStencilOp__15pddiBaseContextFiii
// @rename 0x801A0740 SetAlphaRef__15pddiBaseContextFf
// @rename 0x801A0758 vf140__15pddiBaseContextFi
// @rename 0x801A0770 EnableFog__15pddiBaseContextFb
// @rename 0x801A0788 SetFog__15pddiBaseContextF7tColourff
// @rename 0x801A0D10 GetExtension__15pddiBaseContextFUi
// @rename 0x801A0D30 VerifyExtension__15pddiBaseContextFUi
// @rename 0x80196FF0 __ct__21gcExtHardwareSkinningFP9gcContext
// @rename 0x8019AFB4 __ct__15gcExtBufferCopyFP9gcContextP10pddiDevice

// tColour (ARGB word) -> GXColor
#define TO_GXCOLOR(gx, colour)                                                                         gx.r = ((colour) >> 16) & 0xFF;                                                                    gx.g = ((colour) >> 8) & 0xFF;                                                                     gx.b = (colour) & 0xFF;                                                                            gx.a = (colour) >> 24

static inline GXColor ToGXColor(tColour c) {
    GXColor gx;
    gx.r = c.Red();
    gx.g = c.Green();
    gx.b = c.Blue();
    gx.a = c.Alpha();
    return gx;
}

// pddi matrices are row-vector 4x4; GX wants column-vector 3x4.
static inline void ToGXMtx(Mtx dst, const rmt::Matrix& src) {
    dst[0][0] = src.m[0][0];
    dst[0][1] = src.m[1][0];
    dst[0][2] = src.m[2][0];
    dst[0][3] = src.m[3][0];
    dst[1][0] = src.m[0][1];
    dst[1][1] = src.m[1][1];
    dst[1][2] = src.m[2][1];
    dst[1][3] = src.m[3][1];
    dst[2][0] = src.m[0][2];
    dst[2][1] = src.m[1][2];
    dst[2][2] = src.m[2][2];
    dst[2][3] = src.m[3][2];
}

// 0x80193550
// NONMATCHING: GC backend, regalloc/scheduling only (stack frame 8 bytes smaller)
gcContext::gcContext(pddiDevice* device, pddiDisplay* display) : pddiBaseContext(display, device) {
    m_device = device;
    m_display = display;
    m_device->AddRef();
    m_display->AddRef();
    fn_800E83C4(GX_CULL_BACK);
    vf188();
    m_diffuseMod = pddiColour(0);
    m_specularMod = pddiColour(0);
    m_shininess = 0.0f;
    for (int i = 0; i < 8; i++) {
        m_matrixTypeDirty[i] = true;
    }
}

// 0x80193648
gcContext::~gcContext() {
    m_display->Release();
    m_device->Release();
}

// 0x801936D4
void gcContext::BeginFrame() {
    pddiBaseContext::BeginFrame();
    fn_800E7404();
}

// 0x801936F8
void gcContext::EndFrame() {
    if (lbl_802A99FC != 0) {
        lbl_802A99FC->EndShader();
    }
    lbl_802A70A0 = (unsigned int)-1;
    lbl_802A99FC = 0;
    bool saved = m_unk100;
    pddiBaseContext::EndFrame();
    m_unk100 = saved;
}

// 0x80193768
void gcContext::Clear(unsigned int bufferMask) {
    pddiBaseContext::Clear(bufferMask);
}

// 0x80193788
// NONMATCHING: GC backend, regalloc/scheduling only (GXColor argument copied before, not after, the float->u32 call; frame smaller)
void gcContext::SetClearColour(tColour colour) {
    pddiBaseContext::SetClearColour(colour);
    pddiViewState* view = m_viewState;
    GXColor clear;
    TO_GXCOLOR(clear, view->m_clearColour);
    fn_800E892C(clear, (unsigned int)(16777215.0f * view->m_clearDepth));
}

// 0x80193808
// NONMATCHING: GC backend, regalloc/scheduling only (GXColor argument copied before, not after, the float->u32 call; frame smaller)
void gcContext::SetClearDepth(float depth) {
    pddiBaseContext::SetClearDepth(depth);
    pddiViewState* view = m_viewState;
    GXColor clear;
    TO_GXCOLOR(clear, view->m_clearColour);
    fn_800E892C(clear, (unsigned int)(16777215.0f * view->m_clearDepth));
}

// 0x8019387C
// NONMATCHING: GC backend, regalloc/scheduling only
void gcContext::LoadProjection() {
    pddiViewState* view = m_viewState;
    Mtx44 m;
    switch (view->m_projectionMode) {
    case 2: {
        float width = m_display->GetWidth();
        float height = m_display->GetHeight();
        fn_800D52E0(m, 0.0f, height, 0.0f, width, view->m_camera.nearPlane, view->m_camera.farPlane);
        fn_800EBB4C(m, GX_ORTHOGRAPHIC);
        break;
    }
    case 1:
        fn_800D52E0(m, 0.5f / view->m_camera.aspect, -0.5f / view->m_camera.aspect, -0.5f, 0.5f, view->m_camera.nearPlane,
                    view->m_camera.farPlane);
        fn_800EBB4C(m, GX_ORTHOGRAPHIC);
        break;
    case 0: {
        float* p = &view->m_camera.nearPlane;
        float cot = 1.0f / fn_8010328C(0.5f * p[2]);
        float n = p[0];
        float f = p[1];
        float sy = p[3] * cot;
        float depth = n - f;
        m[0][0] = cot;
        m[0][1] = 0.0f;
        m[0][2] = 0.0f;
        m[0][3] = 0.0f;
        m[1][0] = 0.0f;
        m[1][1] = sy;
        m[1][2] = 0.0f;
        m[1][3] = 0.0f;
        m[2][0] = 0.0f;
        m[2][1] = 0.0f;
        m[2][2] = n / depth;
        m[2][3] = f * n / depth;
        m[3][0] = 0.0f;
        m[3][1] = 0.0f;
        m[3][2] = -1.0f;
        m[3][3] = 0.0f;
        fn_800EBB4C(m, GX_PERSPECTIVE);
        break;
    }
    }

    float width = m_display->GetWidth();
    float height = m_display->GetHeight();
    float* w = &m_viewState->m_window.left;
    fn_800EBF04(w[0] * width, w[1] * height, width * (w[2] - w[0]), height * (w[3] - w[1]), 0.0f, 1.0f);
}

// 0x80193AC4
void gcContext::MarkMatrixDirty(int type) {
    m_matrixDirty = true;
    m_matrixTypeDirty[type] = true;
}

// 0x80193AD8
// NONMATCHING: GC backend, regalloc/scheduling only (stack offsets)
void gcContext::LoadMatrices() {
    if (!m_matrixDirty) {
        return;
    }
    m_matrixDirty = false;
    for (int i = 0; i < 5; i++) {
        if (m_matrixTypeDirty[i]) {
            m_matrixTypeDirty[i] = false;
            rmt::Matrix m = *m_matrixStack[i]->Top();
            Mtx gm;
            switch (i) {
            case 0:
                m.m[0][2] = -m.m[0][2];
                m.m[1][2] = -m.m[1][2];
                m.m[2][2] = -m.m[2][2];
                m.m[3][2] = -m.m[3][2];
                ToGXMtx(gm, m);
                fn_800EBCAC(gm, GX_PNMTX0);
                fn_800EBCE8(gm, GX_PNMTX0);
                fn_800EBD28(GX_PNMTX0);
                break;
            case 1:
                ToGXMtx(gm, m);
                fn_800EBD64(gm, GX_TEXMTX0, GX_MTX3x4);
                break;
            case 2:
                ToGXMtx(gm, m);
                fn_800EBD64(gm, GX_TEXMTX1, GX_MTX3x4);
                break;
            case 3:
                ToGXMtx(gm, m);
                fn_800EBD64(gm, GX_TEXMTX2, GX_MTX3x4);
                break;
            case 4:
                ToGXMtx(gm, m);
                fn_800EBD64(gm, GX_TEXMTX3, GX_MTX3x4);
                break;
            }
        }
    }
}

// 0x80193E98
void gcContext::SetScissor(pddiRect* rect) {
    pddiBaseContext::SetScissor(rect);
    if (rect == 0) {
        fn_800EBF28(0, 0, m_display->GetWidth(), m_display->GetHeight());
    } else {
        fn_800EBF28(rect->left, rect->top, rect->right - rect->left, rect->bottom - rect->top);
    }
}

static inline void IgnoreFloat(float) {}

// Make `shader` the current GX shader (inlined into BeginPrims and DrawPrimBuffer).
static inline void SelectShader(pddiShader* shader) {
    bool current = false;
    if (shader->m_id == lbl_802A70A0 && shader->GetPasses() == 1) {
        current = true;
    }
    IgnoreFloat(!current);
    if (shader->m_id != lbl_802A70A0) {
        if (lbl_802A99FC != 0) {
            lbl_802A99FC->EndShader();
        }
        lbl_802A70A0 = shader->m_id;
        ((pddiBaseShader*)shader)->SetupShader();
        ((pddiBaseShader*)shader)->SetPass(0);
        lbl_802A99FC = (pddiBaseShader*)shader;
    } else if (shader->GetPasses() != 1) {
        ((pddiBaseShader*)shader)->SetPass(0);
    }
}

// 0x80193F38
// NONMATCHING: GC backend, regalloc/scheduling only
gcPrimStream* gcContext::BeginPrims(pddiShader* shader, int primType, unsigned int format, int count) {
    gcPrimStream* stream = &s_primStream;
    pddiBaseContext::BeginPrims(shader, primType, format, count);
    SelectShader(shader);
    stream->m_total = 0;
    stream->Begin(this, lbl_802585F8[primType], format, count);
    return stream;
}

// 0x80194098
void gcContext::EndPrims(gcPrimStream* stream) {
    pddiBaseContext::EndPrims(stream);
    stream->Flush();
}

// 0x801940CC
// NONMATCHING: GC backend, regalloc/scheduling only
void gcContext::DrawPrimBuffer(pddiShader* shader, pddiPrimBuffer* buffer) {
    SelectShader(shader);
    ((gcPrimBuffer*)buffer)->Display();
}

// 0x801941F8
int gcContext::GetMaxLights() {
    return 4;
}

// 0x80194200
// NONMATCHING: GC backend, regalloc/scheduling only (also lwzx vs add+lwz for the light colour load)
void gcContext::SetupLight(int handle) {
    m_diffuseMod = pddiColour(0);
    m_specularMod = pddiColour(0);
    m_shininess = 0.0f;
    if (!m_lightState->lights[handle].enabled) {
        return;
    }

    GXLightObj* specular = &m_lights[handle + 4];
    GXLightObj* diffuse = &m_lights[handle];
    GXInitLightShininess(specular, 10.0f);
    GXColor colour;
    TO_GXCOLOR(colour, m_lightState->lights[handle].colour);
    fn_800E902C(diffuse, colour);
    fn_800E902C(specular, colour);

    rmt::Vector dir;
    dir.x = m_lightState->lights[handle].direction.x;
    dir.y = m_lightState->lights[handle].direction.y;
    dir.z = m_lightState->lights[handle].direction.z;
    fn_801A1300(&dir);

    float a0 = 1.0f;
    float a1 = 0.0f;
    float a2 = 0.0f;
    rmt::Vector lightDir;
    rmt::Vector lightPos;
    switch (m_lightState->lights[handle].type) {
    case 0: // directional: a far-away point light
        lightPos.x = 1000000.0f * -m_lightState->lights[handle].direction.x;
        lightPos.y = 1000000.0f * -m_lightState->lights[handle].direction.y;
        lightPos.z = 1000000.0f * -m_lightState->lights[handle].direction.z;
        lightDir = dir;
        break;
    case 1: // point
        lightPos.x = m_lightState->lights[handle].position.x;
        lightPos.y = m_lightState->lights[handle].position.y;
        lightPos.z = m_lightState->lights[handle].position.z;
        lightDir = rmt::Vector(0.0f, -1.0f, 0.0f);
        break;
    case 2: // spot
        lightPos.x = m_lightState->lights[handle].position.x;
        lightPos.y = m_lightState->lights[handle].position.y;
        lightPos.z = m_lightState->lights[handle].position.z;
        lightDir.x = m_lightState->lights[handle].direction.x;
        lightDir.y = m_lightState->lights[handle].direction.y;
        lightDir.z = m_lightState->lights[handle].direction.z;
        fn_801A1300(&lightDir);
        a1 = 1.0f / (0.01f + m_lightState->lights[handle].theta);
        a0 = a1 * -(m_lightState->lights[handle].theta + m_lightState->lights[handle].phi);
        a2 = 0.0f;
        break;
    }
    fn_800E8F10(diffuse, a0, a1, a2, m_lightState->lights[handle].attenuation[0],
                m_lightState->lights[handle].attenuation[1],
                m_lightState->lights[handle].attenuation[2]);

    // into view space (pddi's view matrix with z flipped)
    rmt::Matrix view = *m_matrixStack[0]->Top();
    view.m[0][2] = -view.m[0][2];
    view.m[1][2] = -view.m[1][2];
    view.m[2][2] = -view.m[2][2];
    view.m[3][2] = -view.m[3][2];
    rmt::Vector specDir;
    rmt::Vector viewDir;
    rmt::Vector viewPos;
    fn_801A126C(&dir, &view, &specDir);
    fn_801A126C(&lightDir, &view, &viewDir);
    fn_801A11C0(&lightPos, &view, &viewPos);
    fn_800E8F2C(diffuse, viewPos.x, viewPos.y, viewPos.z);
    fn_800E8F3C(diffuse, viewDir.x, viewDir.y, viewDir.z);
    fn_800E8F58(specular, specDir.x, specDir.y, specDir.z);
}

// GXColor = light colour scaled by a modulation colour (both ARGB words)
#define MODULATE(gx, light, mod)                                                                       gx.r = ((int)(((mod) >> 16) & 0xFF) * (int)(((light) >> 16) & 0xFF)) >> 8;                        gx.g = ((int)(((mod) >> 8) & 0xFF) * (int)(((light) >> 8) & 0xFF)) >> 8;                          gx.b = ((int)((mod) & 0xFF) * (int)((light) & 0xFF)) >> 8;                                         gx.a = ((int)((mod) >> 24) * (int)((light) >> 24)) >> 8

// 0x8019460C
// NONMATCHING: GC backend, regalloc/scheduling only (frame smaller)
void gcContext::SetLightModulation(pddiColour diffuse, pddiColour specular, float shininess) {
    if (diffuse.c == m_diffuseMod.c && specular.c == m_specularMod.c && shininess == m_shininess) {
        return;
    }
    for (int i = 0; i < 4; i++) {
        if (m_lightState->lights[i].enabled) {
            GXLightObj* diffuseObj = &m_lights[i];
            GXLightObj* specularObj = &m_lights[i + 4];
            GXColor c;
            MODULATE(c, m_lightState->lights[i].colour, diffuse.c);
            fn_800E902C(diffuseObj, c);
            MODULATE(c, m_lightState->lights[i].colour, specular.c);
            fn_800E902C(specularObj, c);
            GXInitLightShininess(specularObj, shininess);
            fn_800E9054(diffuseObj, 1 << i);
            fn_800E9054(specularObj, 1 << (i + 4));
        }
    }
    m_diffuseMod = diffuse;
    m_specularMod = specular;
    m_shininess = shininess;
}

// 0x80194804
void gcContext::SetAmbientLight(tColour colour) {
    pddiBaseContext::SetAmbientLight(colour);
}

// 0x80194830
void gcContext::SetColourWrite(bool r, bool g, bool b, bool a) {
    pddiBaseContext::SetColourWrite(r, g, b, a);
    fn_800EB744(r || g || b);
    fn_800EB784(a);
}

// 0x801948BC
void gcContext::SetCullMode(int mode) {
    pddiBaseContext::SetCullMode(mode);
    fn_800E83C4(s_cullModes[mode]);
}

// 0x80194900
void gcContext::EnableZBuffer(bool enable) {
    pddiBaseContext::EnableZBuffer(enable);
    fn_800EB7C4(IsZBufferEnabled(), s_compareModes[GetZCompare()], GetZWrite());
}

// 0x80194990
void gcContext::SetZCompare(int compare) {
    pddiBaseContext::SetZCompare(compare);
    fn_800EB7C4(IsZBufferEnabled(), s_compareModes[GetZCompare()], GetZWrite());
}

// 0x80194A20
void gcContext::SetZWrite(bool enable) {
    pddiBaseContext::SetZWrite(enable);
    fn_800EB7C4(IsZBufferEnabled(), s_compareModes[GetZCompare()], GetZWrite());
}

// 0x80194AB0
void gcContext::vfF8(float v) {}

// 0x80194AB4
void gcContext::vf100(float a, float b) {
    pddiBaseContext::vf100(a, b);
}

// 0x80194AD4
void gcContext::EnableStencilBuffer(bool enable) {
    pddiBaseContext::EnableStencilBuffer(enable);
}

// 0x80194AF4
void gcContext::SetStencilCompare(int compare) {
    pddiBaseContext::SetStencilCompare(compare);
}

// 0x80194B14
void gcContext::SetStencilRef(int ref) {
    pddiBaseContext::SetStencilRef(ref);
}

// 0x80194B34
void gcContext::SetStencilMask(unsigned int mask) {
    pddiBaseContext::SetStencilMask(mask);
}

// 0x80194B54
void gcContext::SetStencilWriteMask(unsigned int mask) {
    pddiBaseContext::SetStencilWriteMask(mask);
}

// 0x80194B74
void gcContext::SetStencilOp(int failOp, int zFailOp, int zPassOp) {
    pddiBaseContext::SetStencilOp(failOp, zFailOp, zPassOp);
}

// 0x80194B94
void gcContext::SetAlphaRef(float ref) {
    pddiBaseContext::SetAlphaRef(ref);
    fn_800EB0AC(GX_GREATER, (int)(255.0f * ref), GX_AOP_OR, GX_NEVER, 0);
}

// 0x80194BE8
void gcContext::vf140(int mode) {
    pddiBaseContext::vf140(mode);
}

// 0x80194C08
// NONMATCHING: GC backend, regalloc/scheduling only (frame smaller)
void gcContext::EnableFog(bool enable) {
    pddiBaseContext::EnableFog(enable);
    pddiColour colour;
    float start;
    float end;
    GetFog(&colour, &start, &end);
    GXColor c;
    TO_GXCOLOR(c, colour.c);
    float* planes = &m_viewState->m_camera.nearPlane;
    float nearZ = planes[0];
    float farZ = planes[1];
    if (enable) {
        fn_800EB390(GX_FOG_LIN, start, end, nearZ, farZ, c);
        fn_800EB540(0, 0, 0);
    } else {
        fn_800EB390(GX_FOG_NONE, start, end, nearZ, farZ, c);
        fn_800EB540(0, 0, 0);
    }
}

// 0x80194CF0
// NONMATCHING: GC backend, regalloc/scheduling only (GXColor argument copy placement; frame smaller)
void gcContext::SetFog(tColour colour, float start, float end) {
    pddiBaseContext::SetFog(colour, start, end);
    GXColor c;
    TO_GXCOLOR(c, colour.c);
    if (IsFogEnabled()) {
        float* planes = &m_viewState->m_camera.nearPlane;
        fn_800EB390(GX_FOG_LIN, start, end, planes[0], planes[1], c);
    } else {
        fn_800EB390(GX_FOG_NONE, start, end, start, end, c);
    }
}

// 0x80194DD8
int gcContext::GetMaxTextureDimension() {
    return 1024;
}

// 0x80194DE0
void gcContext::StartTiming() {
    m_timerStart = OSGetTime();
}

// 0x80194E14
// NONMATCHING: GC backend, regalloc/scheduling only (instruction order of the bus-clock divide)
float gcContext::GetElapsedTime() {
    OSTime elapsed = OSGetTime() - m_timerStart;
    return OSTicksToMicroseconds(elapsed) / 1000.0f;
}

// 0x80194EA0
pddiObject* gcContext::GetExtension(unsigned int id) {
    if (id == 0x102) {
        return (pddiObject*)new gcExtHardwareSkinning(this);
    }
    if (id == 0x600001) {
        return (pddiObject*)new gcExtBufferCopy(this, m_device);
    }
    return pddiBaseContext::GetExtension(id);
}

// 0x80194F38
bool gcContext::VerifyExtension(unsigned int id) {
    if (id == 0x102) {
        return true;
    }
    if (id == 0x600001) {
        return true;
    }
    return pddiBaseContext::VerifyExtension(id);
}

// TODO(header): pddi memory (pddiObject TU)
// end TODO(header)

// 32-byte aligned display-list memory. The helpers' locals reproduce the target's 8-byte frame
// slots (SetIndexImageSize, the indexed branch of Create, the dtor); probably pddi memory inlines.
inline unsigned char* AllocDisplayList(int size) {
    unsigned char* p = (unsigned char*)fn_801A1E68(size, 32);
    return p;
}

inline void FreeDisplayList(unsigned char* list) {
    void* p = list;
    fn_801A1EC8(p);
}

extern "C" void* memcpy(void* dst, const void* src, unsigned long n);

// 0x80194F7C
gcPrimBuffer::gcPrimBuffer(gcContext* context) {
    m_context = context;
    m_primType = 4;
    m_format = 0;
    m_displayList = 0;
    m_displayListSize = 0;
    m_vertexDataSize = 0;
    m_vertexData = 0;
    m_arrayCount = 0;
    m_arrays = 0;
    m_numVertices = 0;
    m_numIndices = 0;
}

// 0x80195004
pddiPrimBuffer::~pddiPrimBuffer() {}

// 0x80195068
gcPrimBuffer::~gcPrimBuffer() {
    if (m_displayList) {
        FreeDisplayList(m_displayList);
    }
    if (m_arrays) {
        delete[] m_arrays;
    }
    if (m_vertexData) {
        delete[] m_vertexData;
    }
}

// 0x80195110
void gcPrimBuffer::Create(int primType, unsigned int format, int unk, int numVertices,
                          int numIndices) {
    m_primType = primType;
    m_format = format;
    m_numVertices = numVertices;
    m_numIndices = numIndices;
    m_arrayCount = 0;
    m_arrays = 0;
    m_vertexDataSize = 0;

    if (m_numIndices > 0) {
        m_vertexDataSize += m_numVertices * 12;
    }
    int attrCount = 1;
    int vertexSize = 12;
    if (m_format & 0x10) {
        if (m_numIndices > 0) {
            m_vertexDataSize += m_numVertices * 12;
        }
        attrCount++;
        vertexSize += 12;
    }
    if (m_format & 0x20) {
        if (m_numIndices > 0) {
            m_vertexDataSize += m_numVertices * 4;
        }
        attrCount++;
        vertexSize += 4;
    }
    int uvCount = m_format & 0xF;
    if (uvCount > 0) {
        if (m_numIndices > 0) {
            m_vertexDataSize += uvCount * (m_numVertices * 8);
        }
        attrCount += uvCount;
        vertexSize += uvCount * 8;
    }
    m_vertexData = new char[m_vertexDataSize];

    if (m_numIndices == 0) {
        m_displayListSize = (vertexSize * m_numVertices + 3 + 32) & ~31;
        m_displayList = (unsigned char*)fn_801A1E68(m_displayListSize, 32);
        m_displayList[0] = 0;
        m_displayList[1] = lbl_8025860C[m_primType];
        *(unsigned short*)(m_displayList + 2) = m_numVertices;
        for (int i = 4; i < m_displayListSize; i++) {
            m_displayList[i] = 0;
        }
    } else {
        if (m_numVertices < 0xFF) {
            m_displayListSize = (m_numIndices * attrCount + 3 + 32) & ~31;
            m_displayList = AllocDisplayList(m_displayListSize);
        } else {
            m_displayListSize = (m_numIndices * attrCount * 2 + 3 + 32) & ~31;
            m_displayList = AllocDisplayList(m_displayListSize);
        }
        m_displayList[0] = 0;
        m_displayList[1] = lbl_8025860C[m_primType];
        *(unsigned short*)(m_displayList + 2) = m_numIndices;
    }
}

// 0x80195358
void gcPrimBuffer::SetMemImage(int size, void* data) {
    m_primType = 0;
    m_format = 0;
    m_numIndices = 0;
    m_arrayCount = size / sizeof(gcVertexArray);
    m_arrays = new gcVertexArray[m_arrayCount];
    for (int i = 0; i < m_arrayCount; i++) {
        memcpy(&m_arrays[i], &((gcVertexArray*)data)[i], sizeof(gcVertexArray));
        if (m_arrays[i].frac == 0xFF) {
            if (m_arrays[i].attr == GX_VA_NRM) {
                m_arrays[i].data = lbl_80258618;
            }
            if (m_arrays[i].attr == GX_VA_CLR0) {
                m_arrays[i].data = lbl_80259218;
            }
            m_arrays[i].frac = 0;
        }
    }
}

// 0x80195450
void gcPrimBuffer::SetIndexImageSize(int size) {
    m_displayListSize = size;
    m_displayList = AllocDisplayList(m_displayListSize);
}

// 0x8019548C
// NONMATCHING: GC backend, regalloc/scheduling only
pddiPrimBufferStream* gcPrimBuffer::GetStream() {
    gcPrimBufferStream* stream;
    for (int i = 0; i < 3; i++) {
        if (s_streams[i].m_buffer == 0) {
            s_streams[i].m_buffer = this;
            stream = &s_streams[i];
            goto found;
        }
    }
    stream = 0;
found:
    if (m_numIndices == 0) {
        int offset = 4;
        stream->m_coord = (float*)(m_displayList + offset);
        offset += 12;
        if (m_format & 0x10) {
            stream->m_normal = (float*)(m_displayList + offset);
            offset += 12;
        }
        if (m_format & 0x20) {
            stream->m_colour = m_displayList + offset;
            offset += 4;
        }
        int uvCount = m_format & 0xF;
        if (uvCount > 0) {
            stream->m_uv = (float*)(m_displayList + offset);
            offset += uvCount * 8;
        }
        stream->m_stride = offset - 4;
    } else {
        stream->m_stride = 0;
        stream->m_coord = (float*)m_vertexData;
        int offset = m_numVertices * 12;
        if (m_format & 0x10) {
            stream->m_normal = (float*)(m_vertexData + offset);
            offset += m_numVertices * 12;
        }
        if (m_format & 0x20) {
            stream->m_colour = (unsigned char*)(m_vertexData + offset);
            offset += m_numVertices * 4;
        }
        int uvCount = m_format & 0xF;
        if (uvCount > 0) {
            stream->m_uv = (float*)(m_vertexData + offset);
        }
    }
    return stream;
}

// 0x801955D4
// NONMATCHING: GC backend, regalloc/scheduling only
void gcPrimBuffer::CloseStream(pddiPrimBufferStream* stream) {
    if (m_numIndices > 0) {
        DCFlushRange(m_vertexData, m_vertexDataSize);
    } else {
        DCFlushRange(m_displayList, m_displayListSize);
        if (m_vertexData) {
            DCFlushRange(m_vertexData, m_vertexDataSize);
        }
    }
    fn_800E78D4();
    for (int i = 0; i < 3; i++) {
        if (s_streams[i].m_buffer == this) {
            s_streams[i].m_buffer = 0;
            return;
        }
    }
}

// 0x80195684
void gcPrimBuffer::SetIndices(unsigned short* indices, int count) {
    int pos = 4;
    int attrCount = (m_format & 0xF) + 1;
    if (m_format & 0x10) {
        attrCount++;
    }
    if (m_format & 0x20) {
        attrCount++;
    }
    for (int i = 0; i < count; i++) {
        for (int j = 0; j < attrCount; j++) {
            if (m_numVertices < 0xFF) {
                m_displayList[pos] = *indices;
                pos++;
            } else {
                *(unsigned short*)(m_displayList + pos) = *indices;
                pos += 2;
            }
        }
        indices++;
    }
    for (; pos < m_displayListSize; pos++) {
        m_displayList[pos] = 0;
    }
    DCFlushRange(m_displayList, m_displayListSize);
}

// 0x80195748
void* gcPrimBuffer::GetIndexImage() {
    return m_displayList;
}

// 0x80195750
// Called after the index image (a ready-made display list) was loaded: read the primitive type
// and vertex count back from its GXBegin header.
void gcPrimBuffer::SetIndexCount(int count) {
    m_numIndices = count;
    DCFlushRange(m_displayList, m_displayListSize);
    m_primType = 0;
    switch (m_displayList[0]) {
    case GX_TRIANGLES:
        m_primType = 0;
        break;
    case GX_TRIANGLESTRIP:
        m_primType = 1;
        break;
    case GX_LINES:
        m_primType = 2;
        break;
    case GX_LINESTRIP:
        m_primType = 3;
        break;
    case GX_POINTS:
        m_primType = 4;
        break;
    }
    m_numVertices = 0;
    ((unsigned char*)&m_numVertices)[2] = m_displayList[1];
    ((unsigned char*)&m_numVertices)[3] = m_displayList[2];
}

// 0x80195828
// NONMATCHING: GC backend, regalloc/scheduling only
void gcPrimBuffer::Display() {
    m_context->LoadMatrices();
    fn_800E7404();
    if (m_arrayCount != 0) {
        for (int i = 0; i < m_arrayCount; i++) {
            gcVertexArray* array = &m_arrays[i];
            fn_800E7450(GX_VTXFMT0, array->attr, array->compCount, array->compType, array->frac);
            fn_800E6F3C(array->attr, array->type);
            if (array->type != GX_DIRECT) {
                fn_800E7848(array->attr, array->data, array->stride);
            }
        }
        fn_800EBADC(m_displayList, m_displayListSize);
        return;
    }

    int type = GX_DIRECT;
    if (m_numIndices > 0) {
        if (m_numVertices < 0xFF) {
            type = GX_INDEX8;
        } else {
            type = GX_INDEX16;
        }
    }
    fn_800E7450(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    fn_800E6F3C(GX_VA_POS, type);
    if (m_format & 0x10) {
        fn_800E7450(GX_VTXFMT0, GX_VA_NRM, GX_NRM_XYZ, GX_F32, 0);
        fn_800E6F3C(GX_VA_NRM, type);
    }
    if (m_format & 0x20) {
        fn_800E7450(GX_VTXFMT0, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
        fn_800E6F3C(GX_VA_CLR0, type);
    }
    int uvCount = m_format & 0xF;
    if (uvCount > 0) {
        for (int i = 0; i < uvCount; i++) {
            int attr = GX_VA_TEX0 + i;
            fn_800E7450(GX_VTXFMT0, attr, GX_TEX_ST, GX_F32, 0);
            fn_800E6F3C(attr, type);
        }
    }

    if (m_numIndices > 0) {
        fn_800E7848(GX_VA_POS, m_vertexData, 12);
        int offset = m_numVertices * 12;
        if (m_format & 0x10) {
            fn_800E7848(GX_VA_NRM, m_vertexData + offset, 12);
            offset += m_numVertices * 12;
        }
        if (m_format & 0x20) {
            fn_800E7848(GX_VA_CLR0, m_vertexData + offset, 4);
            offset += m_numVertices * 4;
        }
        int count = m_format & 0xF;
        if (count > 0) {
            for (int i = 0; i < count; i++) {
                fn_800E7848(GX_VA_TEX0 + i, offset + (m_vertexData + i * 2), count * 8);
                offset += count * (m_numVertices * 8);
            }
        }
    }
    fn_800EBADC(m_displayList, m_displayListSize);
}

// 0x80195AB4
// count 0 = an open-ended stream: batches of 0x30 vertices, restarted by Next.
void gcPrimStream::Begin(gcContext* context, int primType, unsigned int format, int count) {
    m_context = context;
    m_primType = primType;
    m_format = format;
    m_restart = false;
    m_context->LoadMatrices();
    if (count == 0) {
        m_restart = true;
        count = 0x30;
    }
    m_remaining = count;
    m_current = 0;
    fn_800E7404();
    fn_800E7450(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    fn_800E6F3C(GX_VA_POS, GX_DIRECT);
    if (m_format & 0x10) {
        fn_800E7450(GX_VTXFMT0, GX_VA_NRM, GX_NRM_XYZ, GX_F32, 0);
        fn_800E6F3C(GX_VA_NRM, GX_DIRECT);
    } else {
        fn_800E6F3C(GX_VA_NRM, GX_NONE);
    }
    if (m_format & 0x20) {
        fn_800E7450(GX_VTXFMT0, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
        fn_800E6F3C(GX_VA_CLR0, GX_DIRECT);
    } else {
        fn_800E6F3C(GX_VA_CLR0, GX_NONE);
    }
    int uvCount = m_format & 0xF;
    if (uvCount != 0) {
        for (int i = 0; i < uvCount; i++) {
            int attr = GX_VA_TEX0 + i;
            fn_800E7450(GX_VTXFMT0, attr, GX_TEX_ST, GX_F32, 0);
            fn_800E6F3C(attr, GX_DIRECT);
        }
    } else {
        fn_800E6F3C(GX_VA_TEX0, GX_NONE);
    }
    fn_800E8150(m_primType, GX_VTXFMT0, m_remaining);
}

// 0x80195C48
// NONMATCHING: GC backend, regalloc/scheduling only
// Pads the current GXBegin batch with copies of the last vertex written.
void gcPrimStream::Flush() {
    int last = m_current - 1;
    if (last < 0) {
        last = 1;
    }
    int uvCount = m_format & 0xF;
    while (m_remaining != 0) {
        GXPosition3f32(m_verts[last].position.x, m_verts[last].position.y, m_verts[last].position.z);
        if (m_format & 0x10) {
            GXNormal3f32(m_verts[last].normal.x, m_verts[last].normal.y, m_verts[last].normal.z);
        }
        if (m_format & 0x20) {
            GXColor1u32(m_verts[last].colour);
        }
        for (int i = 0; i < uvCount; i++) {
            GXTexCoord2f32(m_verts[last].uv[i].u, m_verts[last].uv[i].v);
        }
        m_remaining--;
    }
}

// 0x80195DD0
void gcPrimBuffer::fn_80195DD0() {}

// 0x80195DD4
void pddiPrimBuffer::vf38() {}

// 0x80195DD8
void pddiPrimBuffer::vf3C() {}

// 0x80195DDC
void pddiPrimBuffer::vf40() {}

// 0x80195DF4
// (__sinit_gcContext_cpp: constructs s_primStream, s_streams)

// weak gcContext / pddiBaseContext inlines emitted before __sinit
// @rename 0x80195DE0 vf1B8__9gcContextFv
// @rename 0x80195DE8 vf17C__15pddiBaseContextFv
// @rename 0x80195DEC vf180__15pddiBaseContextFv

// weak inlines emitted after __sinit
// @rename 0x80195E68 __ct__18gcPrimBufferStreamFv
// @rename 0x80195E8C __ct__Q212gcPrimStream4VertFv
// @rename 0x80195ED4 __ct__11pddiVector2Fv
// @rename 0x80195ED8 Next__18gcPrimBufferStreamFv
// @rename 0x80195F98 Coord__18gcPrimBufferStreamFfff
// @rename 0x80195FDC Normal__18gcPrimBufferStreamFfff
// @rename 0x80195FF8 Colour__18gcPrimBufferStreamF7tColour
// @rename 0x80196038 UV__18gcPrimBufferStreamFffi
// @rename 0x80196054 vf18__18gcPrimBufferStreamFv
// @rename 0x80196058 MatrixIndices__18gcPrimBufferStreamFiiii
// @rename 0x8019605C Weights__18gcPrimBufferStreamFfff
// @rename 0x80196060 Vertex__18gcPrimBufferStreamFPCQ23rmt6VectorPCQ23rmt6VectorPC11pddiVector2
// @rename 0x801960EC Vertex__18gcPrimBufferStreamFPCQ23rmt6Vector7tColourPC11pddiVector2
// @rename 0x80196190 Vertex__18gcPrimBufferStreamFPCQ23rmt6VectorPC11pddiVector2
// @rename 0x801961F8 Vertex__18gcPrimBufferStreamFPCQ23rmt6VectorPCQ23rmt6Vector
// @rename 0x8019626C Vertex__18gcPrimBufferStreamFPCQ23rmt6Vector7tColour
// @rename 0x801962F8 CheckMemImageVersion__18gcPrimBufferStreamFUi
// @rename 0x80196314 GetMemImage__18gcPrimBufferStreamFv
// @rename 0x80196320 GetMemImageLength__18gcPrimBufferStreamFv
// @rename 0x8019632C SetMemImageParam__18gcPrimBufferStreamFi
