// The port's gcContext (replaces src/game/gcContext.cpp, see port/excluded_units.txt).
//
// The context part is the decompiled code: its GX calls are state stores in the port
// (gx_state.cpp). What differs is geometry: gcPrimBuffer converts its contents into a GfxMesh
// once (when created / loaded, rebuilt only if a stream rewrites it), and gcPrimStream gathers
// immediate-mode vertices and draws them in one call at the end.
//
// Extensions: buffer copy (0x600001; the copies themselves are no-ops in gx_state.cpp).
// Hardware skinning (0x102) is not offered yet.
#include "pddi/gc/gcContext.h"
#include "pddi/pddiBaseShader.h"
#include "pddi/pddiDisplay.h"
#include "pddi/pddiDevice.h"
#include "pddi/pddiPrimBuffer.h"
#include "pddi/pddiPrimStream.h"
#include "pddi/gc/gcPrimBuffer.h"
#include "pddi/gc/gcExtBufferCopy.h"
#include "pure3d/tColour.h"
#include "sdk/gx.h"
#include "sdk/os.h"

#include "msl/math.h"

#include "PortGX.h"
#include "port/platform.h"

#include <stdlib.h>
#include <string.h>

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
// PORT_SECT=1: main-thread section times for the [sect] log line (gcDisplay.cpp).
extern "C" int g_portSectOn;
extern "C" long long g_portSect[8];
extern "C" long long g_portSectMark;

void gcContext::BeginFrame() {
    if (g_portSectOn > 0) {
        long long t = (long long)port_time_us();
        g_portSect[0] += t - g_portSectMark;
        g_portSectMark = t;
    }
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
    if (g_portSectOn > 0) {
        long long t = (long long)port_time_us();
        g_portSect[1] += t - g_portSectMark;
        g_portSectMark = t;
    }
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

extern "C" int g_portProjHudHint;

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
        g_portProjHudHint = p[2] == 1.5707f; // widescreen: the HUD's 2D projection (gx_state.cpp)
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

#include "port/mark.h"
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
    unsigned char mprev = g_portMark;
    g_portMark = 13;
    SelectShader(shader);
    g_portMark = mprev;
    stream->m_total = 0;
    stream->Begin(this, lbl_802585F8[primType], format, count);
    return stream;
}

// 0x80194098
void gcContext::EndPrims(gcPrimStream* stream) {
    pddiBaseContext::EndPrims(stream);
    PortMark mk(14);
    stream->Flush();
}

extern "C" int PortGXSphereVisible(const float* sphere);

// The material cache's serial for what SimpleShader::Setup reads from the context: the ambient
// light, the alpha reference, which lights are on, their colours and (set by SetupLight only)
// their view-space geometry in m_lights. Equal serials mean equal values.
#include "pddi/gc/gcShader.h"
static bool s_mcLightGeoDirty = true; // SetupLight ran since the last draw
static unsigned s_mcOpenId = (unsigned)-1; // the shader DrawPrimBuffer's cached path started last
enum { kMcLightGeo = 4 * 24 }; // GfxLight a/k of the 4 lights (their specular twins': the shader's shininess)
static float s_mcLightPosDir[48]; // the 8 lights' view-space pos, dir (PortMcLights)
static unsigned s_mcLightPosDirSerial;
struct McLight {
    unsigned serial;
    int used;
    unsigned ambient;
    float alphaRef;
    unsigned colour[4]; // 0 when off
    unsigned char enabled[4];
    unsigned char geo[kMcLightGeo];
};
static McLight s_mcLights[8];
static McLight* s_mcLight;
static unsigned s_mcLightSerial;
static int s_mcLightClock;

static unsigned McLightSerial(gcContext* c) {
    pddiLightingState* ls = c->m_lightState;
    float alphaRef = c->m_renderState->m_alphaRef;
    McLight* L = s_mcLight;
    if (L && !s_mcLightGeoDirty && L->ambient == ls->m_ambient && L->alphaRef == alphaRef) {
        bool same = true;
        for (int i = 0; i < 4; i++) {
            bool on = ls->lights[i].enabled;
            if ((L->enabled[i] != 0) != on || (on && L->colour[i] != ls->lights[i].colour)) {
                same = false;
                break;
            }
        }
        if (same) {
            return L->serial;
        }
    }
    static McLight now;
    now.ambient = ls->m_ambient;
    now.alphaRef = alphaRef;
    for (int i = 0; i < 4; i++) {
        bool on = ls->lights[i].enabled;
        now.enabled[i] = on ? 1 : 0;
        now.colour[i] = on ? ls->lights[i].colour : 0;
        memcpy(now.geo + i * 24, (const char*)&c->m_lights[i] + 24, 24);
    }
    if (s_mcLightGeoDirty || !s_mcLightPosDirSerial) {
        float posDir[48];
        for (int i = 0; i < 8; i++) {
            memcpy(posDir + i * 6, &c->m_lights[i], 24);
        }
        if (!s_mcLightPosDirSerial || memcmp(posDir, s_mcLightPosDir, sizeof(posDir)) != 0) {
            memcpy(s_mcLightPosDir, posDir, sizeof(posDir));
            s_mcLightPosDirSerial++;
            if (!s_mcLightPosDirSerial) {
                s_mcLightPosDirSerial = 1;
            }
        }
        PortMcLights(s_mcLightPosDir, s_mcLightPosDirSerial);
    }
    s_mcLightGeoDirty = false;
    s_mcLightClock++;
    McLight* victim = &s_mcLights[0];
    for (int i = 0; i < 8; i++) {
        L = &s_mcLights[i];
        if (L->serial && L->ambient == now.ambient && L->alphaRef == now.alphaRef &&
            memcmp(L->colour, now.colour, sizeof(now.colour)) == 0 &&
            memcmp(L->enabled, now.enabled, sizeof(now.enabled)) == 0 && memcmp(L->geo, now.geo, kMcLightGeo) == 0) {
            L->used = s_mcLightClock;
            s_mcLight = L;
            return L->serial;
        }
        if (L->used < victim->used) {
            victim = L;
        }
    }
    now.serial = ++s_mcLightSerial;
    now.used = s_mcLightClock;
    *victim = now;
    s_mcLight = victim;
    return victim->serial;
}

static inline bool McIsSimple(pddiShader* shader) {
    static const char* s_simple; // SimpleShader::GetType's literal
    const char* type = ((pddiBaseShader*)shader)->GetType();
    if (type == s_simple) {
        return true;
    }
    if (!s_simple && type[0] == 's' && type[1] == 'i' && type[2] == 'm' && type[3] == 'p' && type[4] == 'l' &&
        type[5] == 'e' && type[6] == 0) {
        s_simple = type;
        return true;
    }
    return false;
}

// 0x801940CC
// NONMATCHING: GC backend, regalloc/scheduling only
void gcContext::DrawPrimBuffer(pddiShader* shader, pddiPrimBuffer* buffer) {
    // Draw distance: a static mesh outside the view is skipped before its shader is set up.
    const float* bounds = ((gcPrimBuffer*)buffer)->m_portBounds;
    PortMark mk(12);
    if (bounds[3] >= 0.0f) {
        LoadMatrices();
        if (!PortGXSphereVisible(bounds)) {
            return;
        }
    }
    if (g_portSectOn > 0) {
        long long t0 = (long long)port_time_us();
        SelectShader(shader);
        long long t1 = (long long)port_time_us();
        ((gcPrimBuffer*)buffer)->Display();
        g_portSect[3] += t1 - t0;
        g_portSect[4] += (long long)port_time_us() - t1;
        return;
    }
    gcPrimBuffer* pb = (gcPrimBuffer*)buffer;
    int mode = PortMcMode();
    if (mode > 0 && pb->m_mesh && !pb->m_meshDirty && McIsSimple(shader)) {
        g_portMark = 6;
        SimpleShader* ss = (SimpleShader*)shader;
        LoadMatrices();
        // SelectShader's bookkeeping (the shader before ends, this one starts: a two-sided
        // shader's cull mode), but its setup (SetPass) only when the cache has no block. After a
        // cached draw GX does not hold the shader's state: lbl_802A70A0 names no shader, so
        // whatever selects one next sets it up in full; s_mcOpenId keeps "started" for this path.
        unsigned id = shader->m_id;
        if (lbl_802A99FC != (pddiBaseShader*)shader || (lbl_802A70A0 != id && s_mcOpenId != id)) {
            if (lbl_802A99FC != 0) {
                lbl_802A99FC->EndShader();
            }
            ss->SetupShader();
            lbl_802A99FC = ss;
        }
        s_mcOpenId = id;
        int wrap = 0;
        GfxTexture* tex = ss->m_texture ? PortTextureTouch(ss->m_texture, &wrap) : 0;
        unsigned light = McLightSerial(this);
        bool setUp = lbl_802A70A0 == id; // GX holds this shader's state already
        if (mode == 2 && !ss->m_dirty) {
            const GfxState* block = PortMcPeek(id, light, tex, wrap);
            if (block) {
                if (!setUp) {
                    ss->SetPass(0);
                    setUp = true;
                }
                PortMcCheck(block, id);
            }
        }
        int capture = 0;
        g_portMark = 8;
        if (!ss->m_dirty && PortMcDraw(id, light, tex, wrap, pb->m_mesh, &capture)) {
            lbl_802A70A0 = setUp ? id : (unsigned int)-1;
            return;
        }
        g_portMark = 6;
        if (!setUp) {
            ss->SetPass(0);
        }
        lbl_802A70A0 = id;
        if (capture) {
            PortMcCapture(id, light, tex, wrap);
        }
        g_portMark = 7;
        pb->Display();
        return;
    }
    g_portMark = 6;
    SelectShader(shader);
    g_portMark = 7;
    pb->Display();
}

// 0x801941F8
int gcContext::GetMaxLights() {
    return 4;
}

// 0x80194200
// NONMATCHING: GC backend, regalloc/scheduling only (also lwzx vs add+lwz for the light colour load)
void gcContext::SetupLight(int handle) {
    s_mcLightGeoDirty = true;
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
    // TODO(port): 0x102 hardware skinning.
    if (id == 0x600001) {
        return (pddiObject*)new gcExtBufferCopy(this, m_device);
    }
    return pddiBaseContext::GetExtension(id);
}

// 0x80194F38
bool gcContext::VerifyExtension(unsigned int id) {
    if (id == 0x600001) {
        return true;
    }
    return pddiBaseContext::VerifyExtension(id);
}

// --- gcPrimBuffer ---------------------------------------------------------------------------------
// Storage while the game fills a buffer is the GameCube layout (the inline gcPrimBufferStream in
// gcPrimBuffer.h writes it): interleaved vertices after a 4-byte header when there are no
// indices, separate arrays in m_vertexData otherwise. The port keeps the indices as plain u16 in
// m_displayList. Mem-image buffers (SetMemImage) hold big-endian GX vertex arrays and a GX
// display list straight from the file. Build() turns any of these into a GfxMesh.

// 0x80195004
pddiPrimBuffer::~pddiPrimBuffer() {}
// 0x80195DD4
void pddiPrimBuffer::vf38() {}
// 0x80195DD8
void pddiPrimBuffer::vf3C() {}
// 0x80195DDC
void pddiPrimBuffer::vf40() {}
// 0x80195DD0
void gcPrimBuffer::fn_80195DD0() {}

static inline unsigned int BE32(const unsigned char* p) {
    return ((unsigned int)p[0] << 24) | ((unsigned int)p[1] << 16) | ((unsigned int)p[2] << 8) | p[3];
}
static inline unsigned int BE16(const unsigned char* p) { return ((unsigned int)p[0] << 8) | p[1]; }
static inline unsigned short Swap16(unsigned short v) { return (unsigned short)((v >> 8) | (v << 8)); }
static inline unsigned int Swap32(unsigned int v) {
    return (v >> 24) | ((v >> 8) & 0xFF00) | ((v << 8) & 0xFF0000) | (v << 24);
}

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
    m_mesh = 0;
    m_meshDirty = false;
    m_prewarmQueued = false;
    m_portBounds[3] = -1.0f;
}

// 0x80195068
gcPrimBuffer::~gcPrimBuffer() {
    if (m_prewarmQueued) {
        PortPrewarmRemove(1, this);
    }
    delete[] m_displayList;
    delete[] m_arrays;
    delete[] m_vertexData;
    gfx_mesh_destroy(m_mesh);
}

// A buffer with no mesh changed: queued to be built before its first draw (PortGX.h, prewarm).
static void Fresh(gcPrimBuffer* b) {
    if (!b->m_mesh && !b->m_prewarmQueued) {
        b->m_prewarmQueued = true;
        PortPrewarmAdd(1, b);
    }
}

// The layout or the indices change: the next Display builds a new mesh.
static void DropMesh(gcPrimBuffer* b) {
    gfx_mesh_destroy(b->m_mesh);
    b->m_mesh = 0;
    b->m_meshDirty = true;
    Fresh(b);
}

// 0x80195110
void gcPrimBuffer::Create(int primType, unsigned int format, int unk, int numVertices,
                          int numIndices) {
    DropMesh(this);
    m_primType = primType;
    m_format = format;
    m_numVertices = numVertices;
    m_numIndices = numIndices;
    m_arrayCount = 0;
    m_arrays = 0;
    m_vertexDataSize = 0;

    int vertexSize = 12;
    if (m_format & 0x10) {
        vertexSize += 12;
    }
    if (m_format & 0x20) {
        vertexSize += 4;
    }
    vertexSize += (m_format & 0xF) * 8;
    if (m_numIndices > 0) {
        m_vertexDataSize = vertexSize * m_numVertices;
    }
    m_vertexData = new char[m_vertexDataSize > 0 ? m_vertexDataSize : 1];
    memset(m_vertexData, 0, m_vertexDataSize > 0 ? m_vertexDataSize : 1);

    if (m_numIndices == 0) {
        m_displayListSize = 4 + vertexSize * m_numVertices;
    } else {
        m_displayListSize = m_numIndices * 2;
    }
    m_displayList = new unsigned char[m_displayListSize + 4];
    memset(m_displayList, 0, m_displayListSize + 4);
    m_meshDirty = true;
}

// 0x80195358
// The descriptors come from the file (big-endian): the data offset and count are swapped here;
// SetMemImageParam (inline, gcPrimBuffer.h) then rebases the offsets onto the mem image.
void gcPrimBuffer::SetMemImage(int size, void* data) {
    DropMesh(this);
    m_primType = 0;
    m_format = 0;
    m_numIndices = 0;
    m_arrayCount = size / sizeof(gcVertexArray);
    m_arrays = new gcVertexArray[m_arrayCount];
    for (int i = 0; i < m_arrayCount; i++) {
        memcpy(&m_arrays[i], &((gcVertexArray*)data)[i], sizeof(gcVertexArray));
        m_arrays[i].data = (void*)Swap32((unsigned int)m_arrays[i].data);
        m_arrays[i].count = Swap16(m_arrays[i].count);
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
    m_meshDirty = true;
}

// 0x80195450
void gcPrimBuffer::SetIndexImageSize(int size) {
    DropMesh(this);
    delete[] m_displayList;
    m_displayListSize = size;
    m_displayList = new unsigned char[m_displayListSize + 4];
    memset(m_displayList, 0, m_displayListSize + 4);
}

// 0x8019548C
pddiPrimBufferStream* gcPrimBuffer::GetStream() {
    gcPrimBufferStream* stream = 0;
    for (int i = 0; i < 3; i++) {
        if (s_streams[i].m_buffer == 0) {
            s_streams[i].m_buffer = this;
            stream = &s_streams[i];
            break;
        }
    }
    if (!stream) {
        port_fatal("[pddi] more than three prim buffer streams open");
    }
    stream->m_coord = 0;
    stream->m_normal = 0;
    stream->m_colour = 0;
    stream->m_uv = 0;
    if (m_arrayCount != 0) {
        stream->m_stride = 0; // mem image: only GetMemImage / SetMemImageParam are used
    } else if (m_numIndices == 0) {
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
        if (m_format & 0xF) {
            stream->m_uv = (float*)(m_vertexData + offset);
        }
    }
    return stream;
}

// 0x801955D4
void gcPrimBuffer::CloseStream(pddiPrimBufferStream* stream) {
    m_meshDirty = true;
    Fresh(this);
    for (int i = 0; i < 3; i++) {
        if (s_streams[i].m_buffer == this) {
            s_streams[i].m_buffer = 0;
            return;
        }
    }
}

// 0x80195684
void gcPrimBuffer::SetIndices(unsigned short* indices, int count) {
    DropMesh(this);
    if (count * 2 > m_displayListSize) {
        count = m_displayListSize / 2;
    }
    memcpy(m_displayList, indices, count * 2);
    m_meshDirty = true;
}

// 0x80195748
void* gcPrimBuffer::GetIndexImage() {
    return m_displayList;
}

// 0x80195750
// The index image is a GX display list from the file; its first command gives the primitive.
void gcPrimBuffer::SetIndexCount(int count) {
    DropMesh(this);
    m_numIndices = count;
    m_primType = 0;
    switch (m_displayList[0] & 0xF8) {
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
    m_numVertices = BE16(m_displayList + 1);
    m_meshDirty = true;
}

static void DefaultVertex(GfxVertex* v) {
    memset(v, 0, sizeof(*v));
    v->nrm[2] = 1.0f;
    v->colour[0] = v->colour[1] = v->colour[2] = v->colour[3] = 255;
}

// The buffer's vertices in its own layout (interleaved after the display list's 4-byte header, or
// separate arrays; UV sets are interleaved per vertex there: the stream advances by uvCount * 2
// floats), with defaults for what the format leaves out.
static void ConvertPlain(const gcPrimBuffer* b, GfxVertex* out) {
    int n = b->m_numVertices;
    int uvCount = b->m_format & 0xF;
    bool hasNrm = (b->m_format & 0x10) != 0, hasCol = (b->m_format & 0x20) != 0;
    int uvUsed = uvCount < 2 ? uvCount : 2;
    const unsigned char *pos, *nrm = 0, *col = 0, *uv = 0;
    int posStep, nrmStep, colStep, uvStep;
    if (b->m_numIndices == 0) {
        int stride = 12 + (hasNrm ? 12 : 0) + (hasCol ? 4 : 0) + uvCount * 8;
        pos = b->m_displayList + 4;
        int offset = 12;
        if (hasNrm) {
            nrm = pos + offset;
            offset += 12;
        }
        if (hasCol) {
            col = pos + offset;
            offset += 4;
        }
        uv = pos + offset;
        posStep = nrmStep = colStep = uvStep = stride;
    } else {
        pos = (const unsigned char*)b->m_vertexData;
        int offset = n * 12;
        if (hasNrm) {
            nrm = pos + offset;
            offset += n * 12;
        }
        if (hasCol) {
            col = pos + offset;
            offset += n * 4;
        }
        uv = pos + offset;
        posStep = nrmStep = 12;
        colStep = 4;
        uvStep = uvCount * 8;
    }
    static const float defNrm[3] = {0.0f, 0.0f, 1.0f};
    static const unsigned char defCol[4] = {255, 255, 255, 255};
    for (int i = 0; i < n; i++, out++) {
        memcpy(out->pos, pos, 12);
        pos += posStep;
        if (nrm) {
            memcpy(out->nrm, nrm, 12);
            nrm += nrmStep;
        } else {
            memcpy(out->nrm, defNrm, 12);
        }
        if (col) {
            memcpy(out->colour, col, 4);
            col += colStep;
        } else {
            memcpy(out->colour, defCol, 4);
        }
        memcpy(out->uv, uv, uvUsed * 8);
        if (uvUsed < 2) {
            memset(&out->uv[uvUsed], 0, (2 - uvUsed) * 8);
        }
        uv += uvStep;
    }
}

// --- Mem-image decoding (GX vertex arrays + display list) ---
static float ReadComp(const unsigned char* p, int type, bool host) {
    if (host) {
        float f;
        memcpy(&f, p, 4);
        return f;
    }
    switch (type) {
    case GX_U8: return (float)p[0];
    case GX_S8: return (float)(signed char)p[0];
    case GX_U16: return (float)BE16(p);
    case GX_S16: return (float)(short)BE16(p);
    default: {
        unsigned int w = BE32(p);
        float f;
        memcpy(&f, &w, 4);
        return f;
    }
    }
}

static int CompSize(int type) {
    switch (type) {
    case GX_U8:
    case GX_S8: return 1;
    case GX_U16:
    case GX_S16: return 2;
    default: return 4;
    }
}

static int ColourSize(int type) {
    switch (type) {
    case GX_RGB565:
    case GX_RGBA4: return 2;
    case GX_RGB8:
    case GX_RGBA6: return 3;
    default: return 4;
    }
}

static void ReadColour(const unsigned char* p, int type, bool host, unsigned char* out) {
    if (host) { // the shared grey table: host words 0xRRGGBBAA
        unsigned int c;
        memcpy(&c, p, 4);
        out[0] = (unsigned char)(c >> 24);
        out[1] = (unsigned char)(c >> 16);
        out[2] = (unsigned char)(c >> 8);
        out[3] = (unsigned char)c;
        return;
    }
    switch (type) {
    case GX_RGB565: {
        unsigned int v = BE16(p);
        out[0] = (unsigned char)(((v >> 11) & 0x1F) * 255 / 31);
        out[1] = (unsigned char)(((v >> 5) & 0x3F) * 255 / 63);
        out[2] = (unsigned char)((v & 0x1F) * 255 / 31);
        out[3] = 255;
        break;
    }
    case GX_RGB8:
    case GX_RGBX8:
        out[0] = p[0];
        out[1] = p[1];
        out[2] = p[2];
        out[3] = 255;
        break;
    case GX_RGBA4: {
        unsigned int v = BE16(p);
        out[0] = (unsigned char)(((v >> 12) & 0xF) * 17);
        out[1] = (unsigned char)(((v >> 8) & 0xF) * 17);
        out[2] = (unsigned char)(((v >> 4) & 0xF) * 17);
        out[3] = (unsigned char)((v & 0xF) * 17);
        break;
    }
    case GX_RGBA6: {
        unsigned int v = (p[0] << 16) | (p[1] << 8) | p[2];
        out[0] = (unsigned char)(((v >> 18) & 0x3F) * 255 / 63);
        out[1] = (unsigned char)(((v >> 12) & 0x3F) * 255 / 63);
        out[2] = (unsigned char)(((v >> 6) & 0x3F) * 255 / 63);
        out[3] = (unsigned char)((v & 0x3F) * 255 / 63);
        break;
    }
    default:
        out[0] = p[0];
        out[1] = p[1];
        out[2] = p[2];
        out[3] = p[3];
        break;
    }
}

// Size of one direct (inline) attribute in the display list.
static int DirectSize(const gcVertexArray* a) {
    if (a->attr <= GX_VA_TEX7MTXIDX) {
        return 1;
    }
    if (a->attr == GX_VA_CLR0 || a->attr == GX_VA_CLR1) {
        return ColourSize(a->compType);
    }
    int comps = 3;
    if (a->attr == GX_VA_POS) {
        comps = a->compCount == GX_POS_XYZ ? 3 : 2;
    } else if (a->attr >= GX_VA_TEX0) {
        comps = a->compCount == GX_TEX_ST ? 2 : 1;
    }
    return comps * CompSize(a->compType);
}

static void ReadAttribute(const gcVertexArray* a, const unsigned char* p, bool host, GfxVertex* v) {
    int size = CompSize(a->compType);
    if (a->attr == GX_VA_POS) {
        float scale = a->compType == GX_F32 ? 1.0f : 1.0f / (float)(1 << a->frac);
        v->pos[0] = ReadComp(p, a->compType, false) * scale;
        v->pos[1] = ReadComp(p + size, a->compType, false) * scale;
        v->pos[2] = a->compCount == GX_POS_XYZ ? ReadComp(p + size * 2, a->compType, false) * scale : 0.0f;
    } else if (a->attr == GX_VA_NRM) {
        float scale = 1.0f;
        if (!host) {
            if (a->compType == GX_S8) {
                scale = 1.0f / 64.0f;
            } else if (a->compType == GX_S16) {
                scale = 1.0f / 16384.0f;
            }
        }
        int s = host ? 4 : size;
        v->nrm[0] = ReadComp(p, a->compType, host) * scale;
        v->nrm[1] = ReadComp(p + s, a->compType, host) * scale;
        v->nrm[2] = ReadComp(p + s * 2, a->compType, host) * scale;
    } else if (a->attr == GX_VA_CLR0) {
        ReadColour(p, a->compType, host, v->colour);
    } else if (a->attr >= GX_VA_TEX0 && a->attr <= GX_VA_TEX1) {
        int set = a->attr - GX_VA_TEX0;
        float scale = a->compType == GX_F32 ? 1.0f : 1.0f / (float)(1 << a->frac);
        v->uv[set][0] = ReadComp(p, a->compType, false) * scale;
        v->uv[set][1] = a->compCount == GX_TEX_ST ? ReadComp(p + size, a->compType, false) * scale : 0.0f;
    }
}

static GfxVertex* s_buildVerts;
static int s_buildCap;
static unsigned short* s_buildIdx;
static int s_buildIdxCap;

static GfxVertex* BuildVerts(int n) {
    if (n > s_buildCap) {
        delete[] s_buildVerts;
        s_buildCap = n + n / 2 + 64;
        s_buildVerts = new GfxVertex[s_buildCap];
    }
    return s_buildVerts;
}

static unsigned short* BuildIdx(int n) {
    if (n > s_buildIdxCap) {
        unsigned short* p = new unsigned short[n + n / 2 + 64];
        if (s_buildIdx) {
            memcpy(p, s_buildIdx, s_buildIdxCap * 2);
        }
        delete[] s_buildIdx;
        s_buildIdx = p;
        s_buildIdxCap = n + n / 2 + 64;
    }
    return s_buildIdx;
}

// Draw distance: the model-space bounding sphere of a buffer's vertices (PortGXSphereVisible).
static void NoteBounds(gcPrimBuffer* b, const GfxVertex* v, int n) {
    if (n <= 0) {
        b->m_portBounds[3] = -1.0f;
        return;
    }
    float lo[3], hi[3];
    for (int c = 0; c < 3; c++) {
        lo[c] = hi[c] = v[0].pos[c];
    }
    for (int i = 1; i < n; i++) {
        for (int c = 0; c < 3; c++) {
            float p = v[i].pos[c];
            lo[c] = p < lo[c] ? p : lo[c];
            hi[c] = p > hi[c] ? p : hi[c];
        }
    }
    float r2 = 0.0f;
    for (int c = 0; c < 3; c++) {
        b->m_portBounds[c] = 0.5f * (lo[c] + hi[c]);
    }
    for (int i = 0; i < n; i++) {
        float dx = v[i].pos[0] - b->m_portBounds[0], dy = v[i].pos[1] - b->m_portBounds[1],
              dz = v[i].pos[2] - b->m_portBounds[2];
        float d2 = dx * dx + dy * dy + dz * dz;
        r2 = d2 > r2 ? d2 : r2;
    }
    b->m_portBounds[3] = __builtin_sqrtf(r2) * 1.001f + 0.01f;
}

static GfxMesh* BuildMemImage(gcPrimBuffer* b) {
    // Attributes in GX vertex order (by attribute id).
    const gcVertexArray* order[24];
    int count = 0;
    for (int attr = 0; attr <= GX_VA_TEX7; attr++) {
        for (int i = 0; i < b->m_arrayCount; i++) {
            if (b->m_arrays[i].attr == attr && b->m_arrays[i].type != GX_NONE && count < 24) {
                order[count++] = &b->m_arrays[i];
            }
        }
    }
    // First pass: how many vertices.
    int total = 0;
    const unsigned char* p = b->m_displayList;
    const unsigned char* end = p + b->m_displayListSize;
    int vtxSize = 0;
    for (int i = 0; i < count; i++) {
        const gcVertexArray* a = order[i];
        vtxSize += a->type == GX_DIRECT ? DirectSize(a) : a->type == GX_INDEX8 ? 1 : 2;
    }
    while (p + 3 <= end && (p[0] & 0x80)) {
        int n = BE16(p + 1);
        total += n;
        p += 3 + n * vtxSize;
    }
    if (total == 0 || total > 0xFFFF) {
        if (total) {
            port_log("[pddi] mem-image prim buffer with %d vertices skipped", total);
        }
        return 0;
    }
    GfxVertex* verts = BuildVerts(total);
    int numIdx = 0;
    int numVerts = 0;
    p = b->m_displayList;
    while (p + 3 <= end && (p[0] & 0x80)) {
        int prim = p[0] & 0xF8;
        int n = BE16(p + 1);
        p += 3;
        int first = numVerts;
        for (int k = 0; k < n; k++) {
            GfxVertex* v = &verts[numVerts++];
            DefaultVertex(v);
            for (int i = 0; i < count; i++) {
                const gcVertexArray* a = order[i];
                const unsigned char* src;
                bool host = a->data == (void*)lbl_80258618 || a->data == (void*)lbl_80259218;
                if (a->type == GX_DIRECT) {
                    src = p;
                    p += DirectSize(a);
                } else {
                    int index = a->type == GX_INDEX8 ? p[0] : BE16(p);
                    p += a->type == GX_INDEX8 ? 1 : 2;
                    int stride = host ? (a->attr == GX_VA_NRM ? 12 : 4) : a->stride;
                    src = (const unsigned char*)a->data + index * stride;
                }
                if (a->attr > GX_VA_TEX7MTXIDX) {
                    ReadAttribute(a, src, host, v);
                }
            }
        }
        unsigned short* list;
        int listCount;
        PortGXToList(prim, n, &list, &listCount);
        if (!list) { // already a list: identity
            unsigned short* idx = BuildIdx(numIdx + n);
            for (int k = 0; k < n; k++) {
                idx[numIdx++] = (unsigned short)(first + k);
            }
        } else {
            unsigned short* idx = BuildIdx(numIdx + listCount);
            for (int k = 0; k < listCount; k++) {
                idx[numIdx++] = (unsigned short)(first + list[k]);
            }
            delete[] list;
        }
    }
    int gfxPrim = GFX_PRIM_TRIANGLES;
    switch (b->m_displayList[0] & 0xF8) {
    case GX_LINES:
    case GX_LINESTRIP: gfxPrim = GFX_PRIM_LINES; break;
    case GX_POINTS: gfxPrim = GFX_PRIM_POINTS; break;
    }
    GfxMesh* mesh = gfx_mesh_create(gfxPrim, verts, numVerts, s_buildIdx, numIdx);
    PortGXNoteMesh(mesh, verts, numVerts);
    NoteBounds(b, verts, numVerts);
    return mesh;
}

static GfxMesh* BuildPlain(gcPrimBuffer* b) {
    int gxPrim = lbl_8025860C[b->m_primType];
    if (b->m_numIndices == 0) {
        GfxVertex* verts = BuildVerts(b->m_numVertices);
        ConvertPlain(b, verts);
        GfxMesh* mesh = PortGXCreateMesh(gxPrim, verts, b->m_numVertices);
        PortGXNoteMesh(mesh, verts, b->m_numVertices);
        NoteBounds(b, verts, b->m_numVertices);
        return mesh;
    }
    GfxVertex* verts = BuildVerts(b->m_numVertices);
    ConvertPlain(b, verts);
    const unsigned short* indices = (const unsigned short*)b->m_displayList;
    unsigned short* list;
    int listCount;
    int prim = PortGXToList(gxPrim, b->m_numIndices, &list, &listCount);
    GfxMesh* mesh;
    if (!list) {
        mesh = gfx_mesh_create(prim, verts, b->m_numVertices, indices, b->m_numIndices);
    } else {
        unsigned short* idx = BuildIdx(listCount);
        for (int k = 0; k < listCount; k++) {
            idx[k] = indices[list[k]];
        }
        mesh = gfx_mesh_create(prim, verts, b->m_numVertices, idx, listCount);
        delete[] list;
    }
    PortGXNoteMesh(mesh, verts, b->m_numVertices);
    NoteBounds(b, verts, b->m_numVertices);
    return mesh;
}

// For tPrimGroupSkinnedStreamed::Display (src/pure3d/tPrimGroup.cpp): skins its vertices straight
// into this frame's position (and normal) stream of the buffer's mesh (gfx_mesh_stream) instead
// of streaming them through the GameCube layout, which is then left behind: only that Display
// writes those buffers. 0 when the buffer has no current mesh of that size (the caller streams).
// skinVerts are SkinVertex records (0x28 bytes: weights[3] at 0, matrix indices[4] at 0xC, normal
// at 0x10, position at 0x1C), matrices its rmt::Matrix pointers (row vectors, float[4][4]). The
// same products and sums in the same order as the game's scalar loop (VFP and NEON multiply-
// accumulate both round the product), all four terms as the game does.
#if defined(__ARM_NEON) || defined(__ARM_NEON__)
#include <arm_neon.h>
#endif

// The skinning's time and vertices, for the frame-time log.
long long g_portSkinUs, g_portSkinVerts, g_portSkinCalls;

static void SkinRange(float* out, const unsigned char* v, int count, const float* mats, int normals) {
    for (int i = 0; i < count; i++, v += 0x28, out += normals ? 6 : 3) {
        const float* wt = (const float*)v;
        const unsigned char* idx = v + 0xC;
        const float* nrm = (const float*)(v + 0x10);
        const float* pos = (const float*)(v + 0x1C);
        __builtin_prefetch(v + 0x28 * 8);
        __builtin_prefetch(v + 0x28 * 8 + 32);
#if defined(__ARM_NEON) || defined(__ARM_NEON__)
        // Everything stays in NEON registers (moving a value back to the core stalls the A9), and
        // the terms are independent chains: NEON latency, not issue, is what limits this.
        float32x2_t pxy = vld1_f32(pos), pz = vld1_dup_f32(pos + 2);
        float32x2_t nxy = vld1_f32(nrm), nz = vld1_dup_f32(nrm + 2);
        float32x2_t w01 = vld1_f32(wt), w2 = vld1_dup_f32(wt + 2);
        float32x2_t w3 = vsub_f32(vdup_n_f32(1.0f), vadd_f32(vpadd_f32(w01, w01), w2)); // 1 - ((w0 + w1) + w2)
        const float* m0 = mats + idx[0] * 16;
        const float* m1 = mats + idx[1] * 16;
        const float* m2 = mats + idx[2] * 16;
        const float* m3 = mats + idx[3] * 16;
        float32x4_t t0 = vmulq_lane_f32(vld1q_f32(m0), pxy, 0);
        float32x4_t t1 = vmulq_lane_f32(vld1q_f32(m1), pxy, 0);
        float32x4_t t2 = vmulq_lane_f32(vld1q_f32(m2), pxy, 0);
        float32x4_t t3 = vmulq_lane_f32(vld1q_f32(m3), pxy, 0);
        float32x4_t n = vmulq_lane_f32(vld1q_f32(m0), nxy, 0);
        t0 = vmlaq_lane_f32(t0, vld1q_f32(m0 + 4), pxy, 1);
        t1 = vmlaq_lane_f32(t1, vld1q_f32(m1 + 4), pxy, 1);
        t2 = vmlaq_lane_f32(t2, vld1q_f32(m2 + 4), pxy, 1);
        t3 = vmlaq_lane_f32(t3, vld1q_f32(m3 + 4), pxy, 1);
        n = vmlaq_lane_f32(n, vld1q_f32(m0 + 4), nxy, 1);
        t0 = vmlaq_lane_f32(t0, vld1q_f32(m0 + 8), pz, 0);
        t1 = vmlaq_lane_f32(t1, vld1q_f32(m1 + 8), pz, 0);
        t2 = vmlaq_lane_f32(t2, vld1q_f32(m2 + 8), pz, 0);
        t3 = vmlaq_lane_f32(t3, vld1q_f32(m3 + 8), pz, 0);
        n = vmlaq_lane_f32(n, vld1q_f32(m0 + 8), nz, 0);
        t0 = vaddq_f32(t0, vld1q_f32(m0 + 12));
        t1 = vaddq_f32(t1, vld1q_f32(m1 + 12));
        t2 = vaddq_f32(t2, vld1q_f32(m2 + 12));
        t3 = vaddq_f32(t3, vld1q_f32(m3 + 12));
        float32x4_t acc = vmulq_lane_f32(t0, w01, 0);
        acc = vmlaq_lane_f32(acc, t1, w01, 1);
        acc = vmlaq_lane_f32(acc, t2, w2, 0);
        acc = vmlaq_lane_f32(acc, t3, w3, 0);
        vst1_f32(out, vget_low_f32(acc));
        if (normals) {
            // x y | z nx | ny nz: whole 8-byte stores (the stream is write-combined GPU memory)
            vst1_f32(out + 2, vtrn_f32(vget_high_f32(acc), vget_low_f32(n)).val[0]);
            vst1_f32(out + 4, vext_f32(vget_low_f32(n), vget_high_f32(n), 1));
        } else {
            vst1q_lane_f32(out + 2, acc, 2);
        }
#else
        float w[4];
        w[0] = wt[0];
        w[1] = wt[1];
        w[2] = wt[2];
        w[3] = 1.0f - (w[0] + w[1] + w[2]);
        float p[3] = {0.0f, 0.0f, 0.0f};
        for (int k = 0; k < 4; k++) {
            const float* m = mats + idx[k] * 16;
            for (int c = 0; c < 3; c++) {
                p[c] += w[k] * (m[c] * pos[0] + m[4 + c] * pos[1] + m[8 + c] * pos[2] + m[12 + c]);
            }
        }
        out[0] = p[0];
        out[1] = p[1];
        out[2] = p[2];
        if (normals) {
            const float* m = mats + idx[0] * 16;
            for (int c = 0; c < 3; c++) {
                out[3 + c] = m[c] * nrm[0] + m[4 + c] * nrm[1] + m[8 + c] * nrm[2];
            }
        }
#endif
    }
}

// One model's skinning: deferred with gfx_defer when the backend submits later (the Vita's
// submission thread runs it before the model's draw, while the game thread goes on), else run at
// once. The bone matrices are copied (the game animates them again next frame); the skin
// vertices are read in place (PortSkinRelease runs pending work before they are freed).
struct SkinJob {
    const unsigned char* v; // first: the gfx_deferred_flush key
    float* out;
    int count, half;
    int normals;
    int numMatrices;
    // numMatrices matrices (16 floats each) follow
};

static void SkinPart(void* arg, int part) {
    SkinJob* j = (SkinJob*)arg;
    const float* mats = (const float*)(j + 1);
    int from = part ? j->half : 0, to = part ? j->count : j->half;
    SkinRange(j->out + from * (j->normals ? 6 : 3), j->v + from * 0x28, to - from, mats, j->normals);
}

static void RunSkinJob(void* data) {
    SkinJob* j = (SkinJob*)data;
    long long start = (long long)port_time_us();
    // Bigger models are split with a helper core (waking it costs about as much as skinning a few
    // dozen vertices).
    if (j->count >= 128) {
        port_split2(SkinPart, j);
    } else {
        SkinRange(j->out, j->v, j->count, (const float*)(j + 1), j->normals);
    }
    g_portSkinUs += (long long)port_time_us() - start;
}

int PortSkinPrimBuffer(pddiPrimBuffer* buffer, const void* skinVerts, int count, const float* const* matrices,
                       int numMatrices, int normals) {
    static int s_off = -1; // PORT_SKIN_STREAM=1: the game's own path (for comparisons)
    if (s_off < 0) {
        const char* e = getenv("PORT_SKIN_STREAM");
        s_off = e && *e == '1';
    }
    gcPrimBuffer* b = (gcPrimBuffer*)buffer;
    if (s_off || !b || b->m_meshDirty || !b->m_mesh || b->m_arrayCount != 0 || b->m_numVertices != (unsigned)count ||
        gfx_mesh_vertex_count(b->m_mesh) != count || numMatrices < 0) {
        return 0;
    }
    b->m_portBounds[3] = -1.0f; // skinned: the bind pose bounds do not hold
    float* out = gfx_mesh_stream(b->m_mesh, normals);
    if (!out) {
        return 0;
    }
    int size = (int)sizeof(SkinJob) + numMatrices * 64;
    static unsigned char* s_local;
    static int s_localSize;
    void* mem = gfx_defer(RunSkinJob, size);
    bool now = mem == 0;
    if (now) {
        if (size > s_localSize) {
            delete[] s_local;
            s_localSize = size * 2;
            s_local = new unsigned char[s_localSize];
        }
        mem = s_local;
    }
    SkinJob* job = (SkinJob*)mem;
    job->v = (const unsigned char*)skinVerts;
    job->out = out;
    job->count = count;
    job->half = count / 2;
    job->normals = normals;
    job->numMatrices = numMatrices;
    float* mats = (float*)(job + 1);
    for (int i = 0; i < numMatrices; i++) {
        memcpy(mats + i * 16, matrices[i], 64);
    }
    if (now) {
        RunSkinJob(job);
    }
    g_portSkinVerts += count;
    g_portSkinCalls++;
    return 1;
}

// For ~tPrimGroupSkinnedStreamed: its skin vertices are about to be freed.
void PortSkinRelease(const void* skinVerts) {
    if (skinVerts) {
        gfx_deferred_flush(skinVerts);
    }
}

// Builds the mesh of a buffer queued as fresh (PortGX.h, prewarm) as its first Display would.
int PortPrimBufferPrewarm(void* buffer) {
    gcPrimBuffer* b = (gcPrimBuffer*)buffer;
    b->m_prewarmQueued = false;
    if (!b->m_meshDirty || b->m_mesh) {
        return 0;
    }
    extern long long g_portPrewarmMeshes; // gcDisplay.cpp
    b->m_meshDirty = false;
    b->m_mesh = b->m_arrayCount != 0 ? BuildMemImage(b) : BuildPlain(b);
    g_portPrewarmMeshes++;
    return 1;
}

// 0x80195828
void gcPrimBuffer::Display() {
    m_context->LoadMatrices();
    if (m_meshDirty) {
        m_meshDirty = false;
        GfxVertex* verts = 0;
        // Only a stream rewrote the vertices of a buffer already built (each frame for CPU-skinned
        // models): overwrite the mesh's vertices; the calls that change the layout or the indices
        // drop the mesh instead.
        if (m_mesh && m_arrayCount == 0 && gfx_mesh_vertex_count(m_mesh) == m_numVertices) {
            verts = gfx_mesh_vertices(m_mesh);
        }
        if (verts) {
            ConvertPlain(this, verts);
            m_portBounds[3] = -1.0f; // vertices rewritten in place (dynamic): never culled
        } else {
            extern long long g_portBuildMeshUs, g_portBuildMeshes; // gcDisplay.cpp (hitch log)
            PortPrewarmDrainBig();
            long long t0 = port_time_us();
            gfx_mesh_destroy(m_mesh);
            m_mesh = m_arrayCount != 0 ? BuildMemImage(this) : BuildPlain(this);
            g_portBuildMeshUs += port_time_us() - t0;
            g_portBuildMeshes++;
        }
    }
    if (m_mesh) {
        PortGXDrawMesh(m_mesh);
    }
}

// --- gcPrimStream ---------------------------------------------------------------------------------
// Vertices are gathered for the whole Begin/End and drawn in one call, so the GameCube's batch
// restarts (count 0 = open-ended) are not needed.
static GfxVertex* s_streamVerts;
static int s_streamCount;
static int s_streamCap;

// 0x80195AB4
void gcPrimStream::Begin(gcContext* context, int primType, unsigned int format, int count) {
    m_context = context;
    m_primType = primType;
    m_format = format;
    m_restart = count == 0;
    m_context->LoadMatrices();
    m_remaining = count == 0 ? 0x30 : count;
    m_current = 0;
    s_streamCount = 0;
}

// 0x800527D0
void gcPrimStream::Next() {
    m_total++;
    if (s_streamCount == s_streamCap) {
        int cap = s_streamCap ? s_streamCap * 2 : 1024;
        GfxVertex* p = new GfxVertex[cap];
        if (s_streamVerts) {
            memcpy(p, s_streamVerts, s_streamCount * sizeof(GfxVertex));
        }
        delete[] s_streamVerts;
        s_streamVerts = p;
        s_streamCap = cap;
    }
    const Vert& src = m_verts[m_current];
    GfxVertex* v = &s_streamVerts[s_streamCount++];
    DefaultVertex(v);
    v->pos[0] = src.position.x;
    v->pos[1] = src.position.y;
    v->pos[2] = src.position.z;
    if (m_format & 0x10) {
        v->nrm[0] = src.normal.x;
        v->nrm[1] = src.normal.y;
        v->nrm[2] = src.normal.z;
    }
    if (m_format & 0x20) {
        v->colour[0] = (unsigned char)(src.colour >> 24);
        v->colour[1] = (unsigned char)(src.colour >> 16);
        v->colour[2] = (unsigned char)(src.colour >> 8);
        v->colour[3] = (unsigned char)src.colour;
    }
    int uvCount = m_format & 0xF;
    for (int i = 0; i < uvCount && i < 2; i++) {
        v->uv[i][0] = src.uv[i].u;
        v->uv[i][1] = src.uv[i].v;
    }
    m_current = (m_current + 1) & 1;
    m_remaining--;
}

// 0x80195C48
void gcPrimStream::Flush() {
    PortGXDraw(m_primType, s_streamVerts, s_streamCount);
    s_streamCount = 0;
    m_remaining = 0;
}
