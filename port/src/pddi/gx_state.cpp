// GX state functions for the port's renderer (see PortGX.h): each one stores its arguments in
// g_portGX, the block every draw hands to port/gfx.h. Only what the GameCube pddi code (context,
// shaders) sets is implemented; vertex-format calls are no-ops because the port never feeds
// geometry through GX.
#include <math.h>
#include "PortGX.h"
#include "port/platform.h"
#include "sdk/gx.h"

#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#if defined(__ARM_NEON) || defined(__ARM_NEON__)
#include <arm_neon.h>
#endif

GfxState g_portGX;
unsigned char g_portClearColour[4];
float g_portClearDepth = 1.0f;

// Texture coordinate generation: source UV set and matrix per texcoord (resolved at draw time,
// since the game may load a texture matrix after setting up the texgen).
static int s_texGenMtx[2] = {GX_IDENTITY, GX_IDENTITY};
static float s_texMtx[4][3][4]; // GX_TEXMTX0-3
// TEV registers that are not PREV-out (unsupported) are reported once.
static bool s_warned[16];

static void WarnOnce(int id, const char* what) {
    if (!s_warned[id]) {
        s_warned[id] = true;
        port_log("[gx] unsupported: %s", what);
    }
}

static struct StateInit {
    StateInit() {
        GfxState& s = g_portGX;
        memset(&s, 0, sizeof(s));
        s.tev.numStages = 1;
        s.tev.numChans = 1;
        for (int i = 0; i < 3; i++) {
            GfxTevStage& st = s.tev.stages[i];
            st.texCoord = st.texMap = st.channel = 0xFF;
            st.colorIn[0] = st.colorIn[1] = st.colorIn[2] = 0xF;
            st.colorIn[3] = 0xA; // RASC
            st.alphaIn[0] = st.alphaIn[1] = st.alphaIn[2] = 7;
            st.alphaIn[3] = 5; // RASA
        }
        s.tev.stages[0].channel = 4; // GX_COLOR0A0
        s.modelview[0] = s.modelview[5] = s.modelview[10] = 1.0f;
        s.blendType = 0;
        s.blendSrc = 1;
        s.alphaFunc = GX_ALWAYS;
        s.zEnable = 1;
        s.zFunc = GX_LEQUAL;
        s.zWrite = 1;
        s.cull = GX_CULL_BACK;
        s.colourWrite = s.alphaWrite = 1;
        s.stencilFunc = GX_ALWAYS;
        s.viewport[2] = GFX_FRAME_WIDTH;
        s.viewport[3] = GFX_FRAME_HEIGHT;
        s.scissor[2] = GFX_FRAME_WIDTH;
        s.scissor[3] = GFX_FRAME_HEIGHT;
        for (int i = 0; i < 4; i++) {
            s.chans[i].mat[0] = s.chans[i].mat[1] = s.chans[i].mat[2] = s.chans[i].mat[3] = 255;
            for (int r = 0; r < 3; r++) {
                s_texMtx[i][r][r] = 1.0f;
            }
        }
    }
} s_stateInit;

extern "C" {

// --- Vertex formats / arrays (the port's geometry never goes through GX) -------------------------
void fn_800E6F3C(int attr, int type) {}
void fn_800E7404(void) {}
void fn_800E7450(int fmt, int attr, int cnt, int type, u8 frac) {}
void fn_800E7848(int attr, const void* base_ptr, u8 stride) {}
void fn_800E78D4(void) {}
void fn_800E7D10(void) {}
void fn_800E7D90(void) {}
void fn_800EA174(void) {}

} // extern "C"

// --- EFB destination alpha ------------------------------------------------------------------------
// The GameCube's car shadows are stencil shadow volumes counted in the EFB's alpha channel
// (src/game/CPrimGroupShadow.cpp, ShadowRenderable::Display + fn_800BCD88):
//   1. colour writes off, alpha writes on; GXSetDstAlpha(1, 0) and a full-screen quad: alpha = 0;
//   2. per car, the extruded silhouette quads (vertex alpha 4) with the z test on and z writes off:
//      front faces with GX_BM_BLEND ONE/ONE (alpha += 4), then back faces with GX_BM_SUBTRACT
//      (alpha -= 4), both clamped; what is left non-zero is ground inside a shadow volume;
//   3. colour writes on, alpha writes off; GXCopyTex of the EFB alpha (GX_CTF_A8) into a 640x528
//      texture, then a full-screen quad with the "shadow" shader: alpha = texA > 0 ? 0x69 : 0,
//      colour black, blended SRCALPHA/INVSRCALPHA (darkens the shadowed pixels by 41%).
// Nothing else in a frame writes EFB alpha (every view sets colour writes to RGB only), so the
// port keeps that alpha plane in the stencil buffer instead of the colour target's alpha (no
// mid-frame frame-buffer read-back, which the Vita's tiled GPU would need a scene break for):
//   - a draw that writes alpha: GXSetDstAlpha -> stencil REPLACE (alpha in 6-bit EFB units, as
//     the RGBA6 EFB holds it); additive blend -> stencil INCR on z pass, GX_BM_SUBTRACT -> DECR
//     (+-1 per fragment: exact for the shadow volumes' alpha 4, one RGBA6 step; both saturate,
//     like the GX blender). Other blends that write alpha are not modelled (the game has none
//     while the plane is live). The draw's colour-target alpha is never written.
//   - GXCopyTex in an alpha format marks the destination texture as a copy of the plane; a draw
//     that samples it gets white (texA = 1) and the stencil test "plane != 0" instead. Exact for
//     the "shadow" shader's texA > 0 test and its 1:1 screen-aligned quad; a shader that used the
//     alpha value itself, or a remapped quad, is not reproduced.
static struct {
    int enable;
    int alpha;
} s_dstAlpha;
static int s_copyFormat = -1;     // GXSetTexCopyDst format
static const void* s_copiedAlpha; // destination of the last alpha-plane GXCopyTex
static GfxTexture* s_alphaPlaneTex[4]; // textures that hold a copy of the alpha plane
static unsigned s_planeGen;  // counts changes of s_alphaPlaneTex (the material cache's key)
static unsigned s_texMtxGen; // counts GXLoadTexMtxImm calls (the same)
enum { kTfIA4 = 2, kTfIA8 = 3, kCtfA8 = 0x27, kBmBlend = 1, kBmSubtract = 3, kBlOne = 1 }; // GX_TF_*, GX_CTF_A8, GX_BM_*, GX_BL_ONE

void PortGXMarkAlphaPlane(GfxTexture* tex, int isPlane) {
    int freeSlot = -1;
    for (int i = 0; i < 4; i++) {
        if (s_alphaPlaneTex[i] == tex) {
            if (!isPlane) {
                s_alphaPlaneTex[i] = 0;
                s_planeGen++;
            }
            return;
        }
        if (!s_alphaPlaneTex[i] && freeSlot < 0) {
            freeSlot = i;
        }
    }
    if (isPlane && tex) {
        if (freeSlot < 0) {
            WarnOnce(8, "more than 4 alpha-plane copy textures");
            return;
        }
        s_alphaPlaneTex[freeSlot] = tex;
        s_planeGen++;
    }
}

static bool IsAlphaPlane(GfxTexture* tex) {
    for (int i = 0; i < 4 && tex; i++) {
        if (s_alphaPlaneTex[i] == tex) {
            return true;
        }
    }
    return false;
}

int PortGXTakeAlphaCopy(const void* bits) {
    if (bits && bits == s_copiedAlpha) {
        s_copiedAlpha = 0;
        return 1;
    }
    return 0;
}

extern "C" {

// --- Frame-buffer copies (gcExtBufferCopy) ------------------------------------------------------
// Only the alpha copies are modelled (see above); colour copies leave the texture as it was.
// TODO(port): colour EFB copies (gcExtBufferCopy::CopyBuffer) if the game turns out to use them.
void fn_800E853C(u16 left, u16 top, u16 wd, u16 ht) {} // GXSetTexCopySrc
void fn_800E8640(u16 wd, u16 ht, int fmt, GXBool mipmap) { s_copyFormat = fmt; } // GXSetTexCopyDst
void fn_800E8D48(void* dest, GXBool clear) { // GXCopyTex
    // GX_CTF_A8, or GX_TF_IA4 / GX_TF_IA8 (intensity + alpha): the alpha plane's contents.
    if (s_copyFormat == kCtfA8 || s_copyFormat == kTfIA4 || s_copyFormat == kTfIA8) {
        s_copiedAlpha = dest;
    } else {
        WarnOnce(9, "colour EFB copy (texture left as it was)");
    }
}

// --- Texture coordinates ---------------------------------------------------------------------------
// GXSetTexCoordGen2: the shaders use GX_TG_MTX2x4 from a UV set (GX_TG_TEX0.. = 4.., or
// GX_TG_TEXCOORD0 = 12, which is UV set 0 for the first coordinate).
void fn_800E78E4(int dst_coord, int func, int src_param, u32 mtx, GXBool normalize, u32 pt_texmtx) {
    if (dst_coord > 1) {
        WarnOnce(0, "texcoord > 1");
        return;
    }
    int src = 0;
    if (src_param >= 4 && src_param <= 11) {
        src = src_param - 4;
    } else if (src_param >= 12) {
        src = 0;
    }
    g_portGX.tev.texGenSrc[dst_coord] = (u8)(src > 1 ? 1 : src);
    s_texGenMtx[dst_coord] = (int)mtx;
}

void fn_800E7BB4(u8 nTexGens) { g_portGX.tev.numTexGens = nTexGens; }

void fn_800EBD64(f32 mtx[3][4], u32 id, int type) {
    int i = ((int)id - GX_TEXMTX0) / 3;
    if (i >= 0 && i < 4) {
        memcpy(s_texMtx[i], mtx, sizeof(s_texMtx[i]));
        s_texMtxGen++;
    }
}

// --- Rasterizer / pixel state ----------------------------------------------------------------------
void fn_800E83C4(int mode) { g_portGX.cull = (u8)mode; }

void fn_800EB640(int type, int src_factor, int dst_factor, int op) {
    g_portGX.blendType = (u8)type;
    g_portGX.blendSrc = (u8)src_factor;
    g_portGX.blendDst = (u8)dst_factor;
}

void fn_800EB744(GXBool update_enable) { g_portGX.colourWrite = update_enable ? 1 : 0; }
void fn_800EB784(GXBool update_enable) { g_portGX.alphaWrite = update_enable ? 1 : 0; }

void fn_800EB7C4(GXBool compare_enable, int func, GXBool update_enable) {
    g_portGX.zEnable = compare_enable ? 1 : 0;
    g_portGX.zFunc = (u8)func;
    g_portGX.zWrite = update_enable ? 1 : 0;
}

void fn_800EB83C(GXBool before_tex) {}
void fn_800EB87C(int pix_fmt, int z_fmt) {}
void fn_800EB98C(GXBool dither) {}
// GXSetDstAlpha: write a constant destination alpha instead of the blended one (the alpha plane,
// see "EFB destination alpha" above).
void fn_800EB9CC(GXBool enable, u8 alpha) {
    s_dstAlpha.enable = enable ? 1 : 0;
    s_dstAlpha.alpha = alpha;
}

// GXSetAlphaCompare: the game uses one comparison (the other is NEVER with OR, or ALWAYS with AND).
void fn_800EB0AC(int comp0, int ref0, int op, int comp1, int ref1) {
    int comp = comp0, ref = ref0;
    if ((op == GX_AOP_OR && comp0 == GX_NEVER) || (op == GX_AOP_AND && comp0 == GX_ALWAYS)) {
        comp = comp1;
        ref = ref1;
    }
    g_portGX.alphaFunc = (u8)comp;
    g_portGX.alphaRef = (u8)ref;
}

void fn_800EB390(int type, f32 startz, f32 endz, f32 nearz, f32 farz, GXColor color) {
    if (type != GX_FOG_NONE && type != GX_FOG_LIN) {
        WarnOnce(1, "non-linear fog");
    }
    g_portGX.fogStart = startz;
    g_portGX.fogEnd = endz;
    g_portGX.fogNear = nearz;
    g_portGX.fogFar = farz;
    g_portGX.fogColour[0] = color.r;
    g_portGX.fogColour[1] = color.g;
    g_portGX.fogColour[2] = color.b;
    g_portGX.fogColour[3] = color.a;
    g_portGX.tev.fog = type != GX_FOG_NONE;
}

void fn_800EB540(GXBool enable, u16 center, void* table) {}

void fn_800E892C(GXColor clear_clr, u32 clear_z) {
    g_portClearColour[0] = clear_clr.r;
    g_portClearColour[1] = clear_clr.g;
    g_portClearColour[2] = clear_clr.b;
    g_portClearColour[3] = clear_clr.a;
    g_portClearDepth = clear_z / 16777215.0f;
}

void fn_800E847C(u16 left, u16 top, u16 wd, u16 ht) {}
void fn_800E85FC(u16 wd, u16 ht) {}

// --- Transform -------------------------------------------------------------------------------------
int g_portProjHudHint; // widescreen: gcContext::LoadProjection's 2D hint
static int s_projHud;
void fn_800EBB4C(f32 mtx[4][4], int type) {
    memcpy(g_portGX.projection, mtx, sizeof(g_portGX.projection));
    s_projHud = type == GX_ORTHOGRAPHIC || g_portProjHudHint; // widescreen: a 2D projection
    g_portProjHudHint = 0;
}
void fn_800EBCAC(f32 mtx[3][4], u32 id) {
    if (id == GX_PNMTX0) {
        memcpy(g_portGX.modelview, mtx, sizeof(g_portGX.modelview));
    }
}
void fn_800EBCE8(f32 mtx[3][4], u32 id) {}
void fn_800EBD28(u32 id) {}

void fn_800EBF04(f32 left, f32 top, f32 wd, f32 ht, f32 nearz, f32 farz) {
    g_portGX.viewport[0] = left;
    g_portGX.viewport[1] = top;
    g_portGX.viewport[2] = wd;
    g_portGX.viewport[3] = ht;
}

void fn_800EBF28(u32 left, u32 top, u32 wd, u32 ht) {
    g_portGX.scissor[0] = (int)left;
    g_portGX.scissor[1] = (int)top;
    g_portGX.scissor[2] = (int)wd;
    g_portGX.scissor[3] = (int)ht;
}

// GXSetScissorBoxOffset: shifts the EFB scissor box for tiled rendering. The port's scissor is
// in screen space and nothing renders tiled, so it has nothing to do (the game only sets 0, 0).
void fn_800EBFD8(s32 xOffset, s32 yOffset) {}

// C_MTXOrtho (dolphin/mtx): GX clip depth, z in [-1, 0].
void fn_800D52E0(Mtx44 m, f32 t, f32 b, f32 l, f32 r, f32 n, f32 f) {
    f32 tmp = 1.0f / (r - l);
    m[0][0] = 2.0f * tmp;
    m[0][1] = 0.0f;
    m[0][2] = 0.0f;
    m[0][3] = -(r + l) * tmp;
    tmp = 1.0f / (t - b);
    m[1][0] = 0.0f;
    m[1][1] = 2.0f * tmp;
    m[1][2] = 0.0f;
    m[1][3] = -(t + b) * tmp;
    m[2][0] = 0.0f;
    m[2][1] = 0.0f;
    tmp = 1.0f / (f - n);
    m[2][2] = -tmp;
    m[2][3] = -f * tmp;
    m[3][0] = 0.0f;
    m[3][1] = 0.0f;
    m[3][2] = 0.0f;
    m[3][3] = 1.0f;
}

// --- Lighting --------------------------------------------------------------------------------------
// A GXLightObj (64 bytes) holds a GfxLight.
static GfxLight* Light(GXLightObj* obj) { return (GfxLight*)obj; }

void fn_800E8F10(GXLightObj* lt_obj, f32 a0, f32 a1, f32 a2, f32 k0, f32 k1, f32 k2) {
    GfxLight* l = Light(lt_obj);
    l->a[0] = a0;
    l->a[1] = a1;
    l->a[2] = a2;
    l->k[0] = k0;
    l->k[1] = k1;
    l->k[2] = k2;
}

void fn_800E8F2C(GXLightObj* lt_obj, f32 x, f32 y, f32 z) {
    GfxLight* l = Light(lt_obj);
    l->pos[0] = x;
    l->pos[1] = y;
    l->pos[2] = z;
}

void fn_800E8F3C(GXLightObj* lt_obj, f32 nx, f32 ny, f32 nz) {
    GfxLight* l = Light(lt_obj);
    l->dir[0] = -nx; // GX stores the negated direction (towards the light)
    l->dir[1] = -ny;
    l->dir[2] = -nz;
}

// GXInitSpecularDir: the light "position" is the direction to the light far away, the direction
// the half-angle vector (both normalised).
void fn_800E8F58(GXLightObj* lt_obj, f32 nx, f32 ny, f32 nz) {
    GfxLight* l = Light(lt_obj);
    float hx = -nx, hy = -ny, hz = -nz + 1.0f;
    float len = hx * hx + hy * hy + hz * hz;
    if (len > 0.0f) {
        float inv = 1.0f / __builtin_sqrtf(len);
        hx *= inv;
        hy *= inv;
        hz *= inv;
    }
    l->pos[0] = -nx * 1048576.0f;
    l->pos[1] = -ny * 1048576.0f;
    l->pos[2] = -nz * 1048576.0f;
    l->dir[0] = hx;
    l->dir[1] = hy;
    l->dir[2] = hz;
}

void fn_800E902C(GXLightObj* lt_obj, GXColor color) {
    GfxLight* l = Light(lt_obj);
    l->colour[0] = color.r;
    l->colour[1] = color.g;
    l->colour[2] = color.b;
    l->colour[3] = color.a;
}

void fn_800E9054(GXLightObj* lt_obj, int light) {
    for (int i = 0; i < 8; i++) {
        if (light & (1 << i)) {
            g_portGX.lights[i] = *Light(lt_obj);
        }
    }
}

// Channel ids: GX_COLOR0 0, GX_COLOR1 1, GX_ALPHA0 2, GX_ALPHA1 3, GX_COLOR0A0 4, GX_COLOR1A1 5.
static void ChannelTargets(int chan, int* colour, int* alpha) {
    *colour = *alpha = -1;
    switch (chan) {
    case 0: *colour = 0; break;
    case 1: *colour = 1; break;
    case 2: *alpha = 2; break;
    case 3: *alpha = 3; break;
    case 4: *colour = 0; *alpha = 2; break;
    case 5: *colour = 1; *alpha = 3; break;
    }
}

void fn_800E919C(int chan, GXColor amb_color) {
    int c, a;
    ChannelTargets(chan, &c, &a);
    if (c >= 0) {
        g_portGX.chans[c].amb[0] = amb_color.r;
        g_portGX.chans[c].amb[1] = amb_color.g;
        g_portGX.chans[c].amb[2] = amb_color.b;
    }
    if (a >= 0) {
        g_portGX.chans[a].amb[3] = amb_color.a;
    }
}

void fn_800E9304(int chan, GXColor mat_color) {
    int c, a;
    ChannelTargets(chan, &c, &a);
    if (c >= 0) {
        g_portGX.chans[c].mat[0] = mat_color.r;
        g_portGX.chans[c].mat[1] = mat_color.g;
        g_portGX.chans[c].mat[2] = mat_color.b;
    }
    if (a >= 0) {
        g_portGX.chans[a].mat[3] = mat_color.a;
    }
}

void fn_800E946C(u8 nChans) { g_portGX.tev.numChans = nChans; }

void fn_800E94B8(int chan, GXBool enable, int amb_src, int mat_src, u32 light_mask, int diff_fn,
                 int attn_fn) {
    int c, a;
    ChannelTargets(chan, &c, &a);
    for (int k = 0; k < 2; k++) {
        int i = k == 0 ? c : a;
        if (i < 0) {
            continue;
        }
        GfxChannel& ch = g_portGX.chans[i];
        ch.enable = enable ? 1 : 0;
        ch.ambSrc = (u8)amb_src;
        ch.matSrc = (u8)mat_src;
        ch.lightMask = (u8)light_mask;
        ch.attnFn = (u8)attn_fn;
    }
}

// --- TEV -------------------------------------------------------------------------------------------
static GfxTevStage* Stage(int stage) {
    if (stage < 0 || stage > 2) {
        WarnOnce(2, "TEV stage > 2");
        static GfxTevStage dummy;
        return &dummy;
    }
    return &g_portGX.tev.stages[stage];
}

void fn_800EB180(int stage, int coord, int map, int color) {
    GfxTevStage* st = Stage(stage);
    st->texCoord = (u8)coord;
    st->texMap = (u8)(map & 0x100 ? 0xFF : map); // GX_TEX_DISABLE
    st->channel = (u8)color;
}

void fn_800EABE4(int stage, int a, int b, int c, int d) {
    GfxTevStage* st = Stage(stage);
    st->colorIn[0] = (u8)a;
    st->colorIn[1] = (u8)b;
    st->colorIn[2] = (u8)c;
    st->colorIn[3] = (u8)d;
}

void fn_800EAC64(int stage, int a, int b, int c, int d) {
    GfxTevStage* st = Stage(stage);
    st->alphaIn[0] = (u8)a;
    st->alphaIn[1] = (u8)b;
    st->alphaIn[2] = (u8)c;
    st->alphaIn[3] = (u8)d;
}

void fn_800EACE8(int stage, int op, int bias, int scale, GXBool clamp, int out_reg) {
    if (bias != 0 || out_reg != 0) {
        WarnOnce(3, "TEV colour bias / output register");
    }
    GfxTevStage* st = Stage(stage);
    st->colorOp = (u8)op;
    st->colorScale = (u8)scale;
}

void fn_800EADA8(int stage, int op, int bias, int scale, GXBool clamp, int out_reg) {
    if (bias != 0 || out_reg != 0) {
        WarnOnce(4, "TEV alpha bias / output register");
    }
    GfxTevStage* st = Stage(stage);
    st->alphaOp = (u8)op;
    st->alphaScale = (u8)scale;
}

void fn_800EAE68(int id, GXColor color) {
    if (id < 0 || id > 3) {
        return;
    }
    g_portGX.tevColour[id][0] = color.r;
    g_portGX.tevColour[id][1] = color.g;
    g_portGX.tevColour[id][2] = color.b;
    g_portGX.tevColour[id][3] = color.a;
}

void fn_800EAFB4(int stage, int ras_sel, int tex_sel) {}

void fn_800EB35C(u8 nStages) { g_portGX.tev.numStages = nStages; }

} // extern "C"

// --- Drawing ---------------------------------------------------------------------------------------
// The state as a draw sends it: the key reduced to what the stage / texgen counts use (so equal
// setups share one GPU program), texture matrices resolved.
// Copies for the state snapshots: small blocks as 16-byte NEON moves (no call), big ones with
// memcpy (measured on the Vita: faster than the NEON loop for the ~800-byte state).
static inline void CopyState(void* dst, const void* src, size_t n) {
#if defined(__ARM_NEON) || defined(__ARM_NEON__)
    if (n > 64) {
        memcpy(dst, src, n);
        return;
    }
    uint8_t* d = (uint8_t*)dst;
    const uint8_t* s = (const uint8_t*)src;
    for (; n >= 64; n -= 64, d += 64, s += 64) {
        uint8x16_t a = vld1q_u8(s), b = vld1q_u8(s + 16), c = vld1q_u8(s + 32), e = vld1q_u8(s + 48);
        vst1q_u8(d, a);
        vst1q_u8(d + 16, b);
        vst1q_u8(d + 32, c);
        vst1q_u8(d + 48, e);
    }
    for (; n >= 16; n -= 16, d += 16, s += 16) {
        vst1q_u8(d, vld1q_u8(s));
    }
    if (n) {
        memcpy(d, s, n);
    }
#else
    memcpy(dst, src, n);
#endif
}

extern "C" int g_portSectOn;
extern "C" long long g_portSect[8];
static void Resolve(GfxState* out) {
#ifdef __vita__
    // The Vita backend reads only the lights some channel's mask selects (gfx_gxm.c UsedLights):
    // the others are not copied (~400 of the state's ~800 bytes, ~560 draws a frame). The texture
    // matrices are written below.
    unsigned usedLights = g_portGX.chans[0].lightMask | g_portGX.chans[1].lightMask |
                          g_portGX.chans[2].lightMask | g_portGX.chans[3].lightMask;
    CopyState(out, &g_portGX, offsetof(GfxState, texMtx));
    CopyState((char*)out + offsetof(GfxState, textures), (const char*)&g_portGX + offsetof(GfxState, textures),
              offsetof(GfxState, lights) - offsetof(GfxState, textures));
    for (int i = 0; i < 8; i++) {
        if (usedLights >> i & 1) {
            out->lights[i] = g_portGX.lights[i];
        }
    }
    CopyState((char*)out + offsetof(GfxState, blendType), (const char*)&g_portGX + offsetof(GfxState, blendType),
              sizeof(GfxState) - offsetof(GfxState, blendType));
#else
    *out = g_portGX;
#endif
    GfxTevKey& k = out->tev;
    if (k.numStages < 1) {
        k.numStages = 1;
    }
    for (int i = k.numStages; i < 3; i++) {
        memset(&k.stages[i], 0, sizeof(k.stages[i]));
    }
    if (k.numTexGens > 2) {
        k.numTexGens = 2;
    }
    for (int i = k.numTexGens; i < 2; i++) {
        k.texGenSrc[i] = 0;
    }
    // The EFB alpha plane (see "EFB destination alpha"): kept in the stencil buffer.
    out->stencilFunc = GX_ALWAYS;
    out->stencilRef = 0;
    out->stencilPass = GFX_STENCIL_KEEP;
    out->stencilZFail = GFX_STENCIL_KEEP;
    bool anyPlane = s_alphaPlaneTex[0] || s_alphaPlaneTex[1] || s_alphaPlaneTex[2] || s_alphaPlaneTex[3];
    for (int i = 0; i < k.numStages; i++) {
        GfxTevStage& st = k.stages[i];
        if (st.texMap != 0xFF && st.texMap > 1) {
            WarnOnce(5, "texmap > 1");
            st.texMap = 1;
        }
        if (st.texMap != 0xFF && !out->textures[st.texMap]) {
            st.texMap = 0xFF; // nothing bound: GX would sample garbage; use white
        }
        if (st.texCoord != 0xFF && st.texCoord > 1) {
            st.texCoord = 1;
        }
        if (anyPlane && st.texMap != 0xFF && IsAlphaPlane(out->textures[st.texMap])) {
            st.texMap = 0xFF; // texA = 1 where the plane is non-zero...
            out->stencilFunc = GX_NEQUAL; // ...and nothing drawn elsewhere (texA = 0 there)
        }
    }
    if (out->alphaWrite) {
        if (s_dstAlpha.enable) {
            out->stencilPass = GFX_STENCIL_REPLACE;
            out->stencilRef = (u8)(s_dstAlpha.alpha >> 2);
        } else if (out->blendType == kBmBlend && out->blendSrc == kBlOne && out->blendDst == kBlOne) {
            out->stencilPass = GFX_STENCIL_INCR;
        } else if (out->blendType == kBmSubtract) {
            out->stencilPass = GFX_STENCIL_DECR;
        }
        if (out->stencilPass == GFX_STENCIL_REPLACE && out->stencilFunc == GX_NEQUAL) {
            out->stencilFunc = GX_ALWAYS; // the constant alpha goes everywhere the quad covers
        }
        out->alphaWrite = 0;
    }
    k.alphaTest = !(out->alphaFunc == GX_ALWAYS);
    k.pad = 0;
    // texcoord i = texMtx[i] * (UV set texGenSrc[i]); the GL vertex shader reads uv[i], so the UV
    // set choice is folded in by the backends through texGenSrc.
    static const float kIdentity[8] = {1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f};
    for (int i = 0; i < 2; i++) {
        float* m = out->texMtx[i];
        int id = s_texGenMtx[i];
        if (id == GX_IDENTITY || id < GX_TEXMTX0) {
            CopyState(m, kIdentity, sizeof(kIdentity));
        } else {
            int t = (id - GX_TEXMTX0) / 3;
            if (t > 3) {
                t = 3;
            }
            CopyState(m, s_texMtx[t][0], 4 * sizeof(float));
            CopyState(m + 4, s_texMtx[t][1], 4 * sizeof(float));
        }
    }
}


// PORT_DRAWTRACE=<seconds>: logs the state of every draw of the first frame begun that long after
// start - a debugging aid for wrong-looking materials.
static int s_frame;
static int s_traceFrame = -1;
static int s_traceDraw;
static long long s_traceAt = -2;

static bool Tracing() {
    return s_frame == s_traceFrame;
}

static void TraceFrameBegin() {
    if (s_traceAt == -2) {
        const char* env = getenv("PORT_DRAWTRACE");
        s_traceAt = env && *env ? (long long)port_time_us() + atoll(env) * 1000000LL : -1;
    }
    if (s_traceAt >= 0 && s_traceFrame < 0 && (long long)port_time_us() >= s_traceAt) {
        s_traceFrame = s_frame;
        port_log("[draw] trace of frame %d", s_frame);
    }
}

// The frame-pixel x (and y) of a model-space position under the state's modelview, projection and
// viewport.
static float PortWsPixelX(const GfxState& s, const float* p, float* yOut = 0) {
    const float* m = s.modelview;
    float e[4];
    for (int r = 0; r < 3; r++) {
        e[r] = m[r * 4 + 0] * p[0] + m[r * 4 + 1] * p[1] + m[r * 4 + 2] * p[2] + m[r * 4 + 3];
    }
    e[3] = 1.0f;
    const float* P = s.projection;
    float cx = P[0] * e[0] + P[1] * e[1] + P[2] * e[2] + P[3] * e[3];
    float cw = P[12] * e[0] + P[13] * e[1] + P[14] * e[2] + P[15] * e[3];
    if (cw > -1e-6f && cw < 1e-6f) {
        cw = 1e-6f;
    }
    if (yOut) {
        float cy = P[4] * e[0] + P[5] * e[1] + P[6] * e[2] + P[7] * e[3];
        *yOut = s.viewport[1] + (0.5f - cy / cw * 0.5f) * s.viewport[3];
    }
    return s.viewport[0] + (cx / cw * 0.5f + 0.5f) * s.viewport[2];
}

static void TraceDraw(const GfxState& s, int numVerts, const GfxVertex* v) {
    const GfxTevKey& k = s.tev;
    char line[2048];
    int n = snprintf(line, sizeof(line), "[draw] #%d %s %d: tex %p/%p gens %d(%d,%d) chans %d", s_traceDraw++,
                     v ? "imm" : "mesh", numVerts, (void*)s.textures[0], (void*)s.textures[1], k.numTexGens,
                     k.texGenSrc[0], k.texGenSrc[1], k.numChans);
    for (int i = 0; i < k.numStages && n < (int)sizeof(line); i++) {
        const GfxTevStage& st = k.stages[i];
        n += snprintf(line + n, sizeof(line) - n, " | s%d tc%d map%d ch%d c%d,%d,%d,%d op%d sc%d a%d,%d,%d,%d", i,
                      st.texCoord == 0xFF ? -1 : st.texCoord, st.texMap == 0xFF ? -1 : st.texMap,
                      st.channel == 0xFF ? -1 : st.channel, st.colorIn[0], st.colorIn[1], st.colorIn[2],
                      st.colorIn[3], st.colorOp, st.colorScale, st.alphaIn[0], st.alphaIn[1], st.alphaIn[2],
                      st.alphaIn[3]);
    }
    for (int i = 0; i < 4 && n < (int)sizeof(line); i++) {
        const GfxChannel& c = s.chans[i];
        n += snprintf(line + n, sizeof(line) - n, " | ch%d en%d amb%d:%02x%02x%02x%02x mat%d:%02x%02x%02x%02x lm%02x",
                      i, c.enable, c.ambSrc, c.amb[0], c.amb[1], c.amb[2], c.amb[3], c.matSrc, c.mat[0],
                      c.mat[1], c.mat[2], c.mat[3], c.lightMask);
    }
    if (n < (int)sizeof(line)) {
        n += snprintf(line + n, sizeof(line) - n, " | cull %d blend %d %d %d atest %d z %d%d%d cw %d aw %d st %d,%d,%d,%d", s.cull, s.blendType,
                      s.blendSrc, s.blendDst, s.alphaFunc, s.zEnable, s.zFunc, s.zWrite, s.colourWrite, g_portGX.alphaWrite,
                      s.stencilFunc, s.stencilRef, s.stencilPass, s.stencilZFail);
    }
    for (int i = 0; i < 3 && (s.chans[0].lightMask >> i & 1) && n < (int)sizeof(line); i++) {
        const GfxLight& l = s.lights[i];
        n += snprintf(line + n, sizeof(line) - n, " | L%d %02x%02x%02x pos %.1f,%.1f,%.1f dir %.2f,%.2f,%.2f k %.2f,%.2f,%.2f a %.2f,%.2f,%.2f", i,
                      l.colour[0], l.colour[1], l.colour[2], l.pos[0], l.pos[1], l.pos[2], l.dir[0], l.dir[1], l.dir[2],
                      l.k[0], l.k[1], l.k[2], l.a[0], l.a[1], l.a[2]);
    }
    if (n < (int)sizeof(line)) {
        n += snprintf(line + n, sizeof(line) - n, " | proj %.4f %.4f %.4f %.4f w%.1f vp %.0f,%.0f,%.0f,%.0f sc %d,%d,%d,%d",
                      s.projection[0], s.projection[3], s.projection[5], s.projection[15], s.projection[14],
                      s.viewport[0], s.viewport[1], s.viewport[2], s.viewport[3], s.scissor[0], s.scissor[1],
                      s.scissor[2], s.scissor[3]);
    }
    if (v && n < (int)sizeof(line)) {
        float x0 = 1e9f, x1 = -1e9f;
        for (int i = 0; i < numVerts; i++) {
            float px = PortWsPixelX(s, v[i].pos);
            x0 = px < x0 ? px : x0;
            x1 = px > x1 ? px : x1;
        }
        n += snprintf(line + n, sizeof(line) - n, " | bx %.1f..%.1f", x0, x1);
    }
    if (v && n < (int)sizeof(line)) {
        snprintf(line + n, sizeof(line) - n, " | v0 col %02x%02x%02x%02x nrm %.2f,%.2f,%.2f", v->colour[0],
                 v->colour[1], v->colour[2], v->colour[3], v->nrm[0], v->nrm[1], v->nrm[2]);
    }
    port_log("%s", line);
}

int PortGXToList(int gxPrim, int n, unsigned short** indices, int* numIndices) {
    *indices = 0;
    *numIndices = 0;
    switch (gxPrim & 0xF8) {
    case GX_TRIANGLES:
        return GFX_PRIM_TRIANGLES;
    case GX_LINES:
        return GFX_PRIM_LINES;
    case GX_POINTS:
        return GFX_PRIM_POINTS;
    case GX_TRIANGLESTRIP: {
        int tris = n - 2 > 0 ? n - 2 : 0;
        unsigned short* idx = new unsigned short[tris * 3 + 1];
        for (int i = 0; i < tris; i++) {
            // keep GX's winding: odd triangles are flipped
            idx[i * 3 + 0] = (unsigned short)i;
            idx[i * 3 + 1] = (unsigned short)(i & 1 ? i + 2 : i + 1);
            idx[i * 3 + 2] = (unsigned short)(i & 1 ? i + 1 : i + 2);
        }
        *indices = idx;
        *numIndices = tris * 3;
        return GFX_PRIM_TRIANGLES;
    }
    case GX_TRIANGLEFAN: {
        int tris = n - 2 > 0 ? n - 2 : 0;
        unsigned short* idx = new unsigned short[tris * 3 + 1];
        for (int i = 0; i < tris; i++) {
            idx[i * 3 + 0] = 0;
            idx[i * 3 + 1] = (unsigned short)(i + 1);
            idx[i * 3 + 2] = (unsigned short)(i + 2);
        }
        *indices = idx;
        *numIndices = tris * 3;
        return GFX_PRIM_TRIANGLES;
    }
    case GX_QUADS: {
        int quads = n / 4;
        unsigned short* idx = new unsigned short[quads * 6 + 1];
        for (int i = 0; i < quads; i++) {
            unsigned short b = (unsigned short)(i * 4);
            idx[i * 6 + 0] = b;
            idx[i * 6 + 1] = (unsigned short)(b + 1);
            idx[i * 6 + 2] = (unsigned short)(b + 2);
            idx[i * 6 + 3] = b;
            idx[i * 6 + 4] = (unsigned short)(b + 2);
            idx[i * 6 + 5] = (unsigned short)(b + 3);
        }
        *indices = idx;
        *numIndices = quads * 6;
        return GFX_PRIM_TRIANGLES;
    }
    case GX_LINESTRIP: {
        int lines = n - 1 > 0 ? n - 1 : 0;
        unsigned short* idx = new unsigned short[lines * 2 + 1];
        for (int i = 0; i < lines; i++) {
            idx[i * 2 + 0] = (unsigned short)i;
            idx[i * 2 + 1] = (unsigned short)(i + 1);
        }
        *indices = idx;
        *numIndices = lines * 2;
        return GFX_PRIM_LINES;
    }
    }
    WarnOnce(6, "unknown GX primitive");
    return GFX_PRIM_POINTS;
}

// --- Widescreen (PORT_WIDESCREEN, default on) -----------------------------------------------------
// In races the picture fills the wide output instead of a pillarboxed 4:3 frame. Frame coordinates
// stay the game's 640x528; the visible frame becomes x in [-E, 640 + E] (E = gfx_wide_extent(),
// the frame pixels that fit beside the 4:3 picture), and:
//   - 3D: a draw whose viewport is the whole frame width gets the viewport widened to the visible
//     frame and the projection's x row scaled by 640 / (640 + 2E). Every pixel keeps its place, the
//     sides just show more: Hor+ (same vertical field of view). The game's culling is widened to
//     match (tCamera::SetFOV / ClipCode, cGrid::ComputeFrustum: port_ws_cull_scale).
//   - 2D: the HUD keeps its size and aspect and is moved by whole elements. 2D draws are the ones
//     with an orthographic projection or the HUD's fov-1.5707 perspective one (gcContext.cpp
//     LoadProjection: g_portProjHudHint). Draws inside one IRenderable::Display (cDrawObject.cpp,
//     port_ws_group) are gathered and anchored together from the union of their screen boxes:
//     centre in the left third -> moved to the left edge (-E), right third -> right edge (+E),
//     else left where it is (centred). A 2D draw that covers the whole 4:3 width (fades, the
//     shadow-plane quads) is stretched over the visible frame instead.
// Front-end menus stay 4:3 (pillarboxed): the extension is only on between cRenderEngine's race
// OnEnter / OnLeave (port_ws_set_race).
static int s_wsEnabled = -1;
static int s_wsRace;
static float s_wsExt;   // this frame's extent (0: 4:3)
static int s_wsDepth;   // port_ws_group nesting
static const void* s_wsPage; // the Scrooby page being drawn (port_ws_page), 0 outside one
// RoadRage-NX R21 (R24 backdrops: WsBackdrop): the front end (menus, loading, results) fills the wide output too ("ampliar"):
// 3D views widen as in races; 2D elements keep their size and stay where the 4:3 layout put them
// (no edge anchoring: menu layouts are centred); a full-width 2D draw is stretched, and one that
// also covers the full height (a background picture, a fade) follows PORT_MENU_FILL: zoom (default,
// scaled up keeping its aspect, top and bottom cut), stretch, or 4:3 (kept in the 4:3 frame).
// PORT_WIDESCREEN_MENUS=0 keeps the front end 4:3 (pillarboxed), as the Vita does.
static int s_wsFront;   // this frame is a front-end frame drawn wide
static int s_menuFill = -1; // 0 zoom, 1 stretch, 2 4:3
// R25: a menu picture made of several 2D pieces (the main menu's Burns building: pieces side by side, none
// full width, so R21 left it 4:3 with black sides) is one element; when the element spans the 4:3 width it
// is widened like a single full-width draw (PORT_MENU_TILES=0: off). [R25 menu] lines log each new layout.
static int s_menuTiles = -1;
static int s_menuFillFull; // R27: PORT_MENU_FILL=zoom-full
static int s_menuLogLines;
static unsigned s_menuLogSig[2];
static int s_menusWide = -1;

static bool WsEnabled() {
    if (s_wsEnabled < 0) {
        const char* e = getenv("PORT_WIDESCREEN");
        int on = (e && e[0] == '0') ? 0 : 1;
        if (s_frame == 0) {
            return on != 0; // static constructors run before the Vita reads env.txt: ask again later
        }
        s_wsEnabled = on;
    }
    return s_wsEnabled != 0;
}

extern "C" void port_ws_set_race(int race) { s_wsRace = race; }
extern "C" int port_ws_in_race(void) { return s_wsRace; } // R26: single Joy-Con stick as + pad in menus

// How much wider than the 4:3 frustum the game should cull (the widest output: 16:9).
extern "C" float port_ws_cull_scale(void) { return WsEnabled() ? (16.0f / 9.0f) / (4.0f / 3.0f) : 1.0f; }

// --- Draw distance (PORT_DRAWDIST, PORT_DRAWDIST_ACTORS, PORT_DDCULL) ------------------------------
// Multipliers on the GameCube's draw distances (1 = GameCube). Scenery (kind 0): the world grid
// layers' far planes (cGridManager::CreateRenderables / cGridRenderable::Display); in a fogged
// level the static scenery reaches the (moved out) fog end so nothing pops (port_dd_fog). Actors
// (kind 1): traffic, AI cars, pedestrians, passengers, the Burns limo; traffic population is
// pushed out to match (TrafficManager.cpp). Kind 2: PORT_DDCULL (default 1) culls static meshes
// against the camera frustum and the scenery's far plane, per grid object in
// cGridRenderable::DrawObject and per prim buffer in gcContext::DrawPrimBuffer (the GameCube draws
// every mesh in the cells under the frustum's bounding box); beyond the GameCube's distance,
// details under PORT_DDDETAIL pixels are left out. Read at race start (after the Vita's env.txt).
// Vita default: measured on device in Evergreen Terrace races, the main thread (one draw ~13 us)
// holds 60 fps at x1.4 / x1.25. At x1.6 / x1.5 the race start (the first ~5 s: all AI cars and
// traffic close by, ~780 draws) takes ~17 ms a frame and drops to ~58.6 fps. A location can get
// its own defaults (s_ddLocDefault).
// RoadRage-NX (ARM32 Switch) uses the Vita's measured defaults too: on console R17 x2.0 gave 600-1200
// draws and 11-17 ms of game time per race frame, x1.4 / x1.25 400-700 draws and 8-12 ms (R17 logs).
#if defined(__vita__) || defined(__arm__)
#define PORT_DD_SCENERY_DEFAULT 1.4f
#define PORT_DD_ACTORS_DEFAULT 1.25f
#else
#define PORT_DD_SCENERY_DEFAULT 2.0f
#define PORT_DD_ACTORS_DEFAULT 2.0f
#endif
static float s_dd[3] = {-1.0f, -1.0f, -1.0f};
static float s_ddFogFar; // this frame's fog end (0: no fog), from port_dd_fog

static float DdEnv(const char* name, float def, float lo, float hi) {
    const char* e = getenv(name);
    float v = e ? (float)atof(e) : def;
    return v < lo ? lo : v > hi ? hi : v;
}

// Per starting location (CGameSettings 0x18, set by port_dd_location at each race start): the Vita's
// defaults where a location needs its own. {scenery, actors}; 0 = the default. Since the material
// cache (PORT_MATCACHE) every location uses Evergreen Terrace's x1.4 / x1.25 (2026-12-07); before
// it Entertainment District, Springfield Dam, Nuclear Power Plant, Downtown and Springfield
// Mountains were held at x1. A user-driven Entertainment District race at x1 with the cache: main
// thread 9.4 ms mean, worst second 14 ms; scripted x1.6 / x1.5 adds ~3-4 ms in busy moments.
#if defined(__vita__)
static const float s_ddLocDefault[6][2] = {
    {0.0f, 0.0f}, // Evergreen Terrace
    {0.0f, 0.0f}, // Entertainment District
    {0.0f, 0.0f}, // Springfield Dam
    {0.0f, 0.0f}, // Nuclear Power Plant
    {0.0f, 0.0f}, // Downtown
    {0.0f, 0.0f}, // Springfield Mountains
};
#endif
static int s_ddLocation = -1;

extern "C" void port_dd_location(int location) {
    if (location != s_ddLocation) {
        s_ddLocation = location;
        s_dd[0] = -1.0f; // read again with this location's defaults
    }
}

extern "C" float port_drawdist(int kind) {
    if (s_dd[0] < 0.0f) {
        float defS = PORT_DD_SCENERY_DEFAULT, defA = PORT_DD_ACTORS_DEFAULT;
#if defined(__vita__)
        if (s_ddLocation >= 0 && s_ddLocation < 6 && s_ddLocDefault[s_ddLocation][0] > 0.0f) {
            defS = s_ddLocDefault[s_ddLocation][0];
            defA = s_ddLocDefault[s_ddLocation][1];
        }
#endif
        float s = DdEnv("PORT_DRAWDIST", defS, 0.25f, 4.0f);
        float a = DdEnv("PORT_DRAWDIST_ACTORS", s < defA ? s : defA, 0.25f, 4.0f);
        float c = DdEnv("PORT_DDCULL", 1.0f, 0.0f, 1.0f);
        if (s_frame == 0) {
            return kind == 0 ? s : kind == 1 ? a : c; // before env.txt: ask again later
        }
        s_dd[0] = s;
        s_dd[1] = a;
        s_dd[2] = c;
        port_log("[drawdist] scenery x%.2f, actors x%.2f, frustum cull %s (location %d)", s, a, c > 0.0f ? "on" : "off",
                 s_ddLocation);
    }
    return s_dd[kind];
}

// The far plane for one of the world grid's layers (GameCube value gcFar). The static scenery layer
// (objects: the GameCube's farthest scenery layer) also reaches the fog end in a fogged level.
// The frame-time governor (PORT_DDGOV=1, off by default): s_ddGov in [s_ddGovMin, 1] scales how far
// the scenery layers reach beyond the GameCube's distance. It drops at once on a main-thread frame
// near the 60 fps budget and grows back slowly while there is room. On device at x1.6 / x1.5 it
// mostly sat at its floor (x1.3) and barely helped: the scenery's extension costs ~50 draws, the
// actors' and the game logic most of the rest.
static float s_ddGov = 1.0f, s_ddGovMin = 1.0f, s_ddGovLo = 1.0f, s_ddGovSum;
static int s_ddGovOn = -1, s_ddGovFrames, s_ddGovLow;

extern "C" float port_dd_far(float gcFar, int kind, int scenery) {
    float far = gcFar * port_drawdist(kind);
    if (scenery && port_drawdist(0) > 1.0f && s_ddFogFar > far) {
        far = s_ddFogFar;
    }
    if (kind == 0 && s_ddGov < 1.0f && far > gcFar) {
        far = gcFar + (far - gcFar) * s_ddGov;
    }
    return far;
}

// Once a frame (gcDisplay::SwapBuffers) with the main thread's time for the frame, in ms.
extern "C" void port_dd_governor(float gameMs) {
    if (s_ddGovOn < 0) {
        if (s_frame == 0) {
            return;
        }
        s_ddGovOn = DdEnv("PORT_DDGOV", 0.0f, 0.0f, 1.0f) > 0.0f;
        // At most half of the extension is given up (x1.6 -> x1.3).
        s_ddGovMin = 0.5f;
    }
    if (!s_ddGovOn || port_drawdist(0) <= 1.0f || gameMs > 30.0f) {
        return; // (a loading screen or a one-off hitch is not the draw distance's doing)
    }
    if (gameMs > 15.4f) {
        s_ddGov -= gameMs > 16.2f ? 0.08f : 0.03f;
        s_ddGovLow = 0;
    } else if (gameMs < 14.6f) {
        if (++s_ddGovLow >= 30) { // half a second with room first
            s_ddGov += 0.004f;
        }
    } else {
        s_ddGovLow = 0;
    }
    s_ddGov = s_ddGov < s_ddGovMin ? s_ddGovMin : s_ddGov > 1.0f ? 1.0f : s_ddGov;
    s_ddGovLo = s_ddGov < s_ddGovLo ? s_ddGov : s_ddGovLo;
    s_ddGovSum += s_ddGov;
    if (++s_ddGovFrames >= 60) {
        if (s_ddGovLo < 1.0f) {
            float s = port_drawdist(0);
            port_log("[ddgov] scenery x%.2f avg, x%.2f min", 1.0f + (s - 1.0f) * s_ddGovSum / s_ddGovFrames,
                     1.0f + (s - 1.0f) * s_ddGovLo);
        }
        s_ddGovFrames = 0;
        s_ddGovSum = 0.0f;
        s_ddGovLo = 1.0f;
    }
}

// Moves the fog out with the draw distance (cViewDisplay::Render): the fog end is pushed to at
// least the scenery distance (scaled GameCube static-scenery far plane, sceneryFar), near and far
// together so the fog keeps its shape. A short stylistic fog (one that ends before the GameCube's
// own scenery distance) is left alone.
extern "C" void port_dd_fog(int enabled, float* fogNear, float* fogFar, float gcSceneryFar) {
    s_ddFogFar = 0.0f;
    if (!enabled) {
        return;
    }
    float s = port_drawdist(0);
    if (s > 1.0f && *fogFar > gcSceneryFar) {
        float want = gcSceneryFar * s;
        if (*fogFar < want) {
            float k = want / *fogFar;
            *fogNear *= k;
            *fogFar = want;
        }
        s_ddFogFar = *fogFar;
    }
}

// Screen-space bounds of small meshes (HUD digits etc. are prim buffers), keyed by mesh.
struct WsMeshBox {
    const GfxMesh* mesh;
    float lo[3], hi[3];
};
enum { kWsMeshSlots = 4096, kWsMeshMaxVerts = 256 };
static WsMeshBox s_wsMeshBox[kWsMeshSlots];

static unsigned WsMeshSlot(const GfxMesh* m) {
    return (unsigned)(((size_t)m >> 4) * 2654435761u) & (kWsMeshSlots - 1);
}

void PortGXNoteMesh(GfxMesh* mesh, const GfxVertex* verts, int numVerts) {
    if (!mesh || numVerts <= 0 || numVerts > kWsMeshMaxVerts) {
        return;
    }
    WsMeshBox& b = s_wsMeshBox[WsMeshSlot(mesh)];
    b.mesh = mesh;
    for (int c = 0; c < 3; c++) {
        b.lo[c] = b.hi[c] = verts[0].pos[c];
    }
    for (int i = 1; i < numVerts; i++) {
        for (int c = 0; c < 3; c++) {
            float v = verts[i].pos[c];
            b.lo[c] = v < b.lo[c] ? v : b.lo[c];
            b.hi[c] = v > b.hi[c] ? v : b.hi[c];
        }
    }
}

static bool FullWidth(float x, float w) {
    return x > -0.5f && x < 0.5f && x + w > GFX_FRAME_WIDTH - 0.5f && x + w < GFX_FRAME_WIDTH + 0.5f;
}

// The draw's screen box in frame pixels (b: x0, y0, x1, y1), clipped to its viewport and scissor.
// false if unknown (a mesh with no recorded bounds) or empty.
static bool WsBounds(const GfxState& s, const GfxVertex* v, int n, const GfxMesh* mesh, float* b) {
    float lo = 1e9f, hi = -1e9f, ylo = 1e9f, yhi = -1e9f;
    if (v) {
        for (int i = 0; i < n; i++) {
            float py;
            float px = PortWsPixelX(s, v[i].pos, &py);
            lo = px < lo ? px : lo;
            hi = px > hi ? px : hi;
            ylo = py < ylo ? py : ylo;
            yhi = py > yhi ? py : yhi;
        }
    } else {
        const WsMeshBox& m = s_wsMeshBox[WsMeshSlot(mesh)];
        if (m.mesh != mesh) {
            return false;
        }
        for (int i = 0; i < 8; i++) {
            float p[3] = {(i & 1) ? m.hi[0] : m.lo[0], (i & 2) ? m.hi[1] : m.lo[1], (i & 4) ? m.hi[2] : m.lo[2]};
            float py;
            float px = PortWsPixelX(s, p, &py);
            lo = px < lo ? px : lo;
            hi = px > hi ? px : hi;
            ylo = py < ylo ? py : ylo;
            yhi = py > yhi ? py : yhi;
        }
    }
    float c0 = s.viewport[0], c1 = s.viewport[0] + s.viewport[2];
    float s0 = (float)s.scissor[0], s1 = (float)(s.scissor[0] + s.scissor[2]);
    c0 = s0 > c0 ? s0 : c0;
    c1 = s1 < c1 ? s1 : c1;
    lo = lo > c0 ? lo : c0;
    hi = hi < c1 ? hi : c1;
    float d0 = s.viewport[1], d1 = s.viewport[1] + s.viewport[3];
    float t0 = (float)s.scissor[1], t1 = (float)(s.scissor[1] + s.scissor[3]);
    d0 = t0 > d0 ? t0 : d0;
    d1 = t1 < d1 ? t1 : d1;
    ylo = ylo > d0 ? ylo : d0;
    yhi = yhi < d1 ? yhi : d1;
    if (hi < lo || yhi < ylo) {
        return false;
    }
    b[0] = lo;
    b[1] = ylo;
    b[2] = hi;
    b[3] = yhi;
    return true;
}

static void WsClampScissor(GfxState* s) {
    float e = s_wsExt;
    int x0 = s->scissor[0], x1 = s->scissor[0] + s->scissor[2];
    int lo = -(int)(e + 0.999f), hi = GFX_FRAME_WIDTH + (int)(e + 0.999f);
    x0 = x0 > lo ? x0 : lo;
    x1 = x1 < hi ? x1 : hi;
    s->scissor[0] = x0;
    s->scissor[2] = x1 > x0 ? x1 - x0 : 0;
}

static void WsWidenScissor(GfxState* s) {
    if (s->scissor[0] <= 0 && s->scissor[0] + s->scissor[2] >= GFX_FRAME_WIDTH) {
        int e = (int)(s_wsExt + 0.999f);
        s->scissor[0] = -e;
        s->scissor[2] = GFX_FRAME_WIDTH + 2 * e;
    }
}

// 3D: widen a full-width view (same pixel mapping, more visible at the sides).
static void WsApply3D(GfxState* s) {
    if (FullWidth(s->viewport[0], s->viewport[2])) {
        float w = GFX_FRAME_WIDTH + 2.0f * s_wsExt;
        float k = GFX_FRAME_WIDTH / w;
        for (int c = 0; c < 4; c++) {
            s->projection[c] *= k;
        }
        s->viewport[0] = -s_wsExt;
        s->viewport[2] = w;
        WsWidenScissor(s);
    }
    WsClampScissor(s);
}

// R24: front-end backdrops. The menus' sky-and-buildings picture is a 3D card that exactly fills
// the 4:3 view: widening the view (Hor+) left black at its sides (user's photos of the main menu
// and character select, R21). A 3D draw whose unclipped screen box is the 4:3 frame (within a few
// pixels) is drawn scaled about the frame centre instead, both axes by the same factor: it fills
// the wide frame keeping its aspect, its top and bottom cut. The road, the cars and the rest of the
// 3D scene still widen as in races.
static bool WsBackdrop(const GfxState& s, const GfxVertex* v, int n, const GfxMesh* mesh, float* out = 0) {
    bool fw = FullWidth(s.viewport[0], s.viewport[2]);
    if (!fw && !out) {
        return false;
    }
    float lo = 1e9f, hi = -1e9f, ylo = 1e9f, yhi = -1e9f;
    int count = v ? n : 8;
    const WsMeshBox* m = 0;
    if (!v) {
        m = &s_wsMeshBox[WsMeshSlot(mesh)];
        if (m->mesh != mesh) {
            return false;
        }
    }
    for (int i = 0; i < count; i++) {
        float p[3];
        if (v) {
            p[0] = v[i].pos[0]; p[1] = v[i].pos[1]; p[2] = v[i].pos[2];
        } else {
            p[0] = (i & 1) ? m->hi[0] : m->lo[0];
            p[1] = (i & 2) ? m->hi[1] : m->lo[1];
            p[2] = (i & 4) ? m->hi[2] : m->lo[2];
        }
        float py;
        float px = PortWsPixelX(s, p, &py);
        lo = px < lo ? px : lo;
        hi = px > hi ? px : hi;
        ylo = py < ylo ? py : ylo;
        yhi = py > yhi ? py : yhi;
    }
    if (out) {
        out[0] = lo; out[1] = ylo; out[2] = hi; out[3] = yhi;
    }
    const float slack = 24.0f;
    return fw && lo > -slack && lo < 2.0f && hi > GFX_FRAME_WIDTH - 2.0f && hi < GFX_FRAME_WIDTH + slack &&
           yhi - ylo > 0.5f * GFX_FRAME_HEIGHT;
}

static void WsZoom3D(GfxState* s) {
    float w = GFX_FRAME_WIDTH + 2.0f * s_wsExt, k = w / GFX_FRAME_WIDTH;
    s->viewport[0] = -s_wsExt;
    s->viewport[2] = w;
    s->viewport[1] = s->viewport[1] * k - 0.5f * (k - 1.0f) * GFX_FRAME_HEIGHT;
    s->viewport[3] *= k;
    WsWidenScissor(s);
    WsClampScissor(s);
}

// 2D: stretch a full-width draw over the visible frame, else move it by dx.
static void WsApply2D(GfxState* s, bool full, float dx, bool fullH = false) {
    if (full && fullH && s_wsFront && s_menuFill == 2) {
        WsClampScissor(s); // R21: PORT_MENU_FILL=4:3, the picture keeps the 4:3 frame
        return;
    }
    if (full && fullH && s_wsFront && s_menuFill == 0) {
        // R27: a full-screen menu picture (the main menu's Burns building and road: one draw, 0..528) fills
        // the width; its height grows by the square root of that (half the stretch, distortion 15% instead
        // of 33%), kept against the bottom so the road strip and its prompts stay where the menu put them and
        // only sky is cut at the top. R21 zoomed only a draw whose viewport was exactly the frame; this one's
        // was not, it was stretched (R25 photo). PORT_MENU_FILL=zoom-full: same scale both ways, centred.
        float w = GFX_FRAME_WIDTH + 2.0f * s_wsExt, k = w / GFX_FRAME_WIDTH;
        float kv = s_menuFillFull ? k : sqrtf(k);
        float H = GFX_FRAME_HEIGHT;
        s->viewport[0] = -s_wsExt + k * s->viewport[0];
        s->viewport[2] *= k;
        if (s_menuFillFull) {
            s->viewport[1] = 0.5f * H - k * (0.5f * H - s->viewport[1]);
        } else {
            s->viewport[1] = H - kv * (H - s->viewport[1]);
        }
        s->viewport[3] *= kv;
        WsWidenScissor(s);
        WsClampScissor(s);
        return;
    }
    if (full && FullWidth(s->viewport[0], s->viewport[2])) {
        s->viewport[0] = -s_wsExt;
        s->viewport[2] = GFX_FRAME_WIDTH + 2.0f * s_wsExt;
        WsWidenScissor(s);
    } else if (dx != 0.0f) {
        s->viewport[0] += dx;
        if (s->scissor[0] <= 0 && s->scissor[0] + s->scissor[2] >= GFX_FRAME_WIDTH) {
            WsWidenScissor(s);
        } else {
            s->scissor[0] += (int)(dx < 0 ? dx - 0.5f : dx + 0.5f);
        }
    }
    WsClampScissor(s);
}

static float WsAnchor(float x0, float x1) {
    if (s_wsFront) {
        return 0.0f; // R21: menu layouts stay as laid out (centred in the wide frame)
    }
    float c = 0.5f * (x0 + x1);
    if (c < GFX_FRAME_WIDTH / 3.0f) {
        return -s_wsExt;
    }
    if (c > GFX_FRAME_WIDTH * 2.0f / 3.0f) {
        return s_wsExt;
    }
    return 0.0f;
}

static bool WsIsFull(float x0, float x1) {
    return x0 <= 1.0f && x1 >= GFX_FRAME_WIDTH - 1.0f;
}

static void DrawNow(GfxState* state, int gxPrim, const GfxVertex* verts, int numVerts, GfxMesh* mesh) {
    if (Tracing()) {
        TraceDraw(*state, mesh ? 0 : numVerts, mesh ? 0 : verts);
    }
    if (mesh) {
        gfx_draw_mesh(state, mesh);
        return;
    }
    unsigned short* indices;
    int numIndices;
    int prim = PortGXToList(gxPrim, numVerts, &indices, &numIndices);
    gfx_draw(state, prim, verts, numVerts, indices, numIndices);
    delete[] indices;
}

// The 2D draws of the current group, held until its end.
struct WsHeld {
    GfxState state;
    int gxPrim;
    int firstVert, numVerts;
    GfxMesh* mesh;
    bool known, full, fullH;
    float box[4]; // x0, y0, x1, y1
    int cluster;
    const void* page; // s_wsPage when held
};
static WsHeld* s_wsHeld;
static int s_wsHeldCount, s_wsHeldCap;
static GfxVertex* s_wsVerts;
static int s_wsVertCount, s_wsVertCap;

// Union-find over the held draws: draws whose boxes touch (within kWsGapX / kWsGapY frame pixels)
// are one element (a string's glyphs, an icon and its number) and move together. Draws on either
// side of a full-width one are never joined (the HUD under a pause menu's dimmer keeps its place),
// nor draws of different Scrooby pages (a mission message such as "Avoid obstacles" next to the
// destination picture's frame moved the frame away from the picture, a sprite of its own).
enum { kWsGapX = 20, kWsGapY = 6 };

static int WsRoot(int i) {
    while (s_wsHeld[i].cluster != i) {
        s_wsHeld[i].cluster = s_wsHeld[s_wsHeld[i].cluster].cluster;
        i = s_wsHeld[i].cluster;
    }
    return i;
}

static bool WsTouch(const float* a, const float* b) {
    return a[0] - kWsGapX <= b[2] && b[0] - kWsGapX <= a[2] && a[1] - kWsGapY <= b[3] && b[1] - kWsGapY <= a[3];
}

static unsigned WsSig(unsigned h, float v) {
    return (h ^ (unsigned)(int)(v * 0.125f)) * 16777619u;
}

// R25: one line per element of a menu layout not seen before (at most 400 lines in a run).
static bool WsMenuLog(int kind, unsigned sig) {
    static int on = -1;
    if (on < 0) {
        const char* e = getenv("PORT_MENULOG"); // R27: off by default (R25's SD writes stalled the menus)
        on = e && e[0] == '1';
    }
    if (!on || !s_wsFront || s_menuLogLines >= 400 || s_menuLogSig[kind] == sig) {
        return false;
    }
    s_menuLogSig[kind] = sig;
    return true;
}

static void WsFlush() {
    if (s_wsHeldCount == 0) {
        return;
    }
    int count = s_wsHeldCount;
    s_wsHeldCount = 0;
    for (int i = 0; i < count; i++) {
        s_wsHeld[i].cluster = i;
    }
    for (int i = 0; i < count; i++) {
        WsHeld& a = s_wsHeld[i];
        if (!a.known || a.full) {
            continue;
        }
        for (int j = i + 1; j < count; j++) {
            WsHeld& b = s_wsHeld[j];
            if (b.full) {
                break; // a full-width draw (a dimmer under a pause menu) starts a new layer
            }
            if (b.known && b.page == a.page && WsTouch(a.box, b.box)) {
                int ra = WsRoot(i), rb = WsRoot(j);
                if (ra != rb) {
                    s_wsHeld[rb].cluster = ra;
                }
            }
        }
    }
    // Each cluster's box, kept in its root; a draw with unknown bounds follows the draw before it.
    static float s_lo[1024], s_hi[1024], s_ylo[1024], s_yhi[1024];
    static int s_rootOf[1024], s_members[1024];
    int last = -1;
    for (int i = 0; i < count; i++) {
        WsHeld& h = s_wsHeld[i];
        int r = (h.known && !h.full) ? WsRoot(i) : last;
        s_rootOf[i < 1024 ? i : 1023] = r;
        if (h.known && !h.full) {
            last = r;
        }
    }
    for (int i = 0; i < count && i < 1024; i++) {
        s_lo[i] = 1e9f;
        s_hi[i] = -1e9f;
        s_ylo[i] = 1e9f;
        s_yhi[i] = -1e9f;
        s_members[i] = 0;
    }
    for (int i = 0; i < count && i < 1024; i++) {
        WsHeld& h = s_wsHeld[i];
        if (h.known && !h.full) {
            int r = WsRoot(i);
            if (r < 1024) {
                s_lo[r] = h.box[0] < s_lo[r] ? h.box[0] : s_lo[r];
                s_hi[r] = h.box[2] > s_hi[r] ? h.box[2] : s_hi[r];
                s_ylo[r] = h.box[1] < s_ylo[r] ? h.box[1] : s_ylo[r];
                s_yhi[r] = h.box[3] > s_yhi[r] ? h.box[3] : s_yhi[r];
                s_members[r]++;
            }
        }
    }
    if (s_wsFront) {
        unsigned sig = 2166136261u;
        for (int i = 0; i < count && i < 1024; i++) {
            WsHeld& h = s_wsHeld[i];
            if (h.full) {
                sig = WsSig(WsSig(sig, h.box[1]), h.box[3] + 1000.0f);
            } else if (h.known && WsRoot(i) == i) {
                sig = WsSig(WsSig(WsSig(WsSig(sig, s_lo[i]), s_ylo[i]), s_hi[i]), s_yhi[i]);
            }
        }
        if (WsMenuLog(0, sig)) {
            int n = 0;
            for (int i = 0; i < count && i < 1024 && s_menuLogLines < 400; i++) {
                WsHeld& h = s_wsHeld[i];
                if (h.full) {
                    port_log("[R25 menu] 2D full-width draw %d: y %.0f..%.0f", i, h.box[1], h.box[3]);
                    s_menuLogLines++;
                } else if (h.known && WsRoot(i) == i && n++ < 40) {
                    port_log("[R25 menu] 2D element %d: %d pieces, x %.0f..%.0f y %.0f..%.0f page %p%s", i,
                             s_members[i], s_lo[i], s_hi[i], s_ylo[i], s_yhi[i], h.page,
                             s_menuTiles > 0 && s_lo[i] <= 2.0f && s_hi[i] >= GFX_FRAME_WIDTH - 2.0f &&
                                     s_members[i] > 1 ? " -> widened" : "");
                    s_menuLogLines++;
                }
            }
        }
    }
    for (int i = 0; i < count; i++) {
        WsHeld& h = s_wsHeld[i];
        int r = i < 1024 ? s_rootOf[i] : -1;
        if (s_wsFront && s_menuTiles > 0 && h.known && !h.full && r >= 0 && r < 1024 && s_members[r] > 1 &&
            s_lo[r] <= 2.0f && s_hi[r] >= GFX_FRAME_WIDTH - 2.0f) {
            GfxState* s = gfx_state_slot(); // R25: a picture in pieces across the 4:3 width
            memcpy(s, &h.state, sizeof(GfxState));
            WsApply2D(s, true, 0.0f, false);
            DrawNow(s, h.gxPrim, s_wsVerts + h.firstVert, h.numVerts, h.mesh);
            continue;
        }
        float dx = (r >= 0 && r < 1024 && s_hi[r] >= s_lo[r]) ? WsAnchor(s_lo[r], s_hi[r]) : 0.0f;
        if (Tracing() && r == i) {
            port_log("[draw] ws element: %.1f..%.1f -> dx %.1f", s_lo[r], s_hi[r], dx);
        }
        GfxState* s = gfx_state_slot();
        memcpy(s, &h.state, sizeof(GfxState));
        WsApply2D(s, h.full, dx, h.fullH);
        DrawNow(s, h.gxPrim, s_wsVerts + h.firstVert, h.numVerts, h.mesh);
    }
    s_wsVertCount = 0;
}

extern "C" void port_ws_group(int begin) {
    if (begin) {
        s_wsDepth++;
    } else if (s_wsDepth > 0 && --s_wsDepth == 0) {
        WsFlush();
        s_wsPage = 0;
    }
}

// Scrooby (Pure2D::Core::DrawEntry): the page whose draws follow (0: none).
extern "C" void port_ws_page(const void* page) { s_wsPage = page; }

// state: Resolve()d, in the gfx_state_slot. Draws now or holds the draw for its group.
static void WsDraw(GfxState* state, int gxPrim, const GfxVertex* verts, int numVerts, GfxMesh* mesh) {
    if (s_wsExt <= 0.0f) {
        DrawNow(state, gxPrim, verts, numVerts, mesh);
        return;
    }
    if (!s_projHud || s_wsHeldCount >= 1024) {
        if (s_wsHeldCount > 0) { // keep the order: the held 2D draws first
            GfxState tmp;
            memcpy(&tmp, state, sizeof(GfxState));
            WsFlush();
            state = gfx_state_slot();
            memcpy(state, &tmp, sizeof(GfxState));
        }
    }
    if (!s_projHud) {
        if (s_wsFront && s_menuLogLines < 400) {
            float b[4] = {0, 0, 0, 0};
            bool bd = WsBackdrop(*state, mesh ? 0 : verts, numVerts, mesh, b);
            unsigned sig = WsSig(WsSig(WsSig(WsSig(WsSig(2166136261u, b[0]), b[1]), b[2]), b[3]), state->viewport[2]);
            if ((b[2] - b[0] > 0.5f * GFX_FRAME_WIDTH || bd) && WsMenuLog(1, sig)) {
                port_log("[R25 menu] 3D %s %d: x %.0f..%.0f y %.0f..%.0f viewport %.0f,%.0f %.0fx%.0f%s",
                         mesh ? "mesh" : "imm", numVerts, b[0], b[2], b[1], b[3], state->viewport[0],
                         state->viewport[1], state->viewport[2], state->viewport[3], bd ? " -> zoomed" : "");
                s_menuLogLines++;
            }
        }
        if (s_wsFront && WsBackdrop(*state, mesh ? 0 : verts, numVerts, mesh)) {
            WsZoom3D(state); // R24: a 4:3 backdrop card fills the wide frame (scaled, not widened)
        } else {
            WsApply3D(state);
        }
        DrawNow(state, gxPrim, verts, numVerts, mesh);
        return;
    }
    float box[4] = {0, 0, 0, 0};
    bool known = WsBounds(*state, mesh ? 0 : verts, numVerts, mesh, box);
    bool full = known && WsIsFull(box[0], box[2]);
    bool fullH = full && box[1] <= 1.0f && box[3] >= GFX_FRAME_HEIGHT - 1.0f;
    if (s_wsDepth == 0) {
        WsApply2D(state, full, known && !full ? WsAnchor(box[0], box[2]) : 0.0f, fullH);
        DrawNow(state, gxPrim, verts, numVerts, mesh);
        return;
    }
    if (s_wsHeldCount == s_wsHeldCap) {
        int cap = s_wsHeldCap ? s_wsHeldCap * 2 : 64;
        WsHeld* n = new WsHeld[cap];
        if (s_wsHeldCount) {
            memcpy(n, s_wsHeld, sizeof(WsHeld) * (size_t)s_wsHeldCount);
        }
        delete[] s_wsHeld;
        s_wsHeld = n;
        s_wsHeldCap = cap;
    }
    WsHeld& h = s_wsHeld[s_wsHeldCount++];
    memcpy(&h.state, state, sizeof(GfxState));
    h.gxPrim = gxPrim;
    h.mesh = mesh;
    h.known = known;
    h.full = full;
    h.fullH = fullH;
    h.page = s_wsPage;
    memcpy(h.box, box, sizeof(box));
    h.firstVert = s_wsVertCount;
    h.numVerts = numVerts;
    if (!mesh) {
        if (s_wsVertCount + numVerts > s_wsVertCap) {
            int cap = s_wsVertCap ? s_wsVertCap : 1024;
            while (cap < s_wsVertCount + numVerts) {
                cap *= 2;
            }
            GfxVertex* n = new GfxVertex[cap];
            if (s_wsVertCount) {
                memcpy(n, s_wsVerts, sizeof(GfxVertex) * (size_t)s_wsVertCount);
            }
            delete[] s_wsVerts;
            s_wsVerts = n;
            s_wsVertCap = cap;
        }
        memcpy(s_wsVerts + s_wsVertCount, verts, sizeof(GfxVertex) * (size_t)numVerts);
        s_wsVertCount += numVerts;
    }
}

// Shadow volumes (CPrimGroupShadow::Display): instead of GXBegin .. GXEnd on the game thread,
// room for the triangles' vertices that a job deferred with gfx_defer fills (on the Vita: the
// submission thread; ~4400 vertices a frame cost the game thread 0.6-0.9 ms), then the draw.
// NULL: draw the usual way (2D, tracing, nothing deferred, PORT_SHADOWJOB=0).
extern long long g_portImmVerts, g_portImmDraws;
extern "C" GfxVertex* port_gx_ring_vertices(int n) {
    static int s_on = -1;
    if (s_on < 0) {
        const char* e = getenv("PORT_SHADOWJOB");
        s_on = !(e && *e == '0');
    }
    if (!s_on || n <= 0 || s_projHud || Tracing()) {
        return 0;
    }
    return gfx_frame_vertices(n);
}

// (the game reaches the backend through this file)
extern "C" void* port_gx_defer(void (*fn)(void* data), int size) { return gfx_defer(fn, size); }
extern "C" void port_gx_deferred_flush(const void* key) { gfx_deferred_flush(key); }

extern "C" void port_gx_draw_ring(GfxVertex* verts, int n) {
    GfxState* state = gfx_state_slot();
    Resolve(state);
    if (s_wsExt > 0.0f) { // as WsDraw does for 3D draws
        if (s_wsHeldCount > 0) {
            GfxState tmp;
            memcpy(&tmp, state, sizeof(GfxState));
            WsFlush();
            state = gfx_state_slot();
            memcpy(state, &tmp, sizeof(GfxState));
        }
        WsApply3D(state);
    }
    gfx_draw_frame_vertices(state, verts, n);
    g_portImmDraws++;
    g_portImmVerts += n;
}

void PortGXDraw(int gxPrim, const GfxVertex* verts, int numVerts) {
    if (numVerts <= 0) {
        return;
    }
    GfxState& state = *gfx_state_slot();
    Resolve(&state);
    WsDraw(&state, gxPrim, verts, numVerts, 0);
}

// --- The material cache (PortGX.h) --------------------------------------------------------------
// A block is the Resolve()d state of one draw, widescreen applied: everything but the model-view
// matrix and the cull mode (the context's, or a two-sided shader's), which each draw brings itself. What
// decides a block besides the shader: the surroundings, i.e. the GfxState fields from `projection`
// on plus the few values Resolve reads from elsewhere (McAround). They are compared at each draw
// (~170 bytes) and numbered: a block belongs to one surroundings serial.
//
// Blocks are read by the backend's submission thread up to a frame after the draw, so a block is
// only reused for another material two frames after its last draw.
#include "port/mark.h"
struct McAround {
    int dstEnable, dstAlpha;
    int texGenMtx[2];
    unsigned texMtxGen, planeGen;
    float wsExt;
    int fog;
};
enum { kMcTail = sizeof(GfxState) - offsetof(GfxState, projection), kMcEnvs = 8, kMcSets = 2048 };
struct McEnv {
    unsigned serial;
    int used; // s_frame of the last draw
    McAround around;
    unsigned char tail[kMcTail];
};
struct McEntry {
    unsigned id, env, light;
    int frame; // s_frame of the last draw
    GfxTexture* tex;
    GfxState* block; // 0: empty
    int wrap;
};
static McEnv s_mcEnvs[kMcEnvs];
static McEnv* s_mcEnv;
static unsigned s_mcEnvSerial;
static McEntry s_mc[kMcSets][2];
static const float* s_mcLights; // PortMcLights
static unsigned s_mcLightsSerial;

void PortMcLights(const float* posDir, unsigned serial) {
    s_mcLights = posDir;
    s_mcLightsSerial = serial;
}
static long long s_mcHits, s_mcMisses, s_mcFull, s_mcBad, s_mcChecked;

int PortMcMode() {
    static int s_mode = -1;
    if (s_mode < 0) {
        const char* e = getenv("PORT_MATCACHE");
        s_mode = e && *e ? atoi(e) : 1;
    }
    return s_mode;
}

static unsigned McSurroundings() {
    McAround a;
    a.dstEnable = s_dstAlpha.enable;
    a.dstAlpha = s_dstAlpha.alpha;
    a.texGenMtx[0] = s_texGenMtx[0];
    a.texGenMtx[1] = s_texGenMtx[1];
    a.texMtxGen = s_texMtxGen;
    a.planeGen = s_planeGen;
    a.wsExt = s_wsExt;
    a.fog = g_portGX.tev.fog;
    const void* tail = &g_portGX.projection;
    McEnv* e = s_mcEnv;
    if (e && memcmp(&e->around, &a, sizeof(a)) == 0 && memcmp(e->tail, tail, kMcTail) == 0) {
        e->used = s_frame;
        return e->serial;
    }
    McEnv* victim = &s_mcEnvs[0];
    for (int i = 0; i < kMcEnvs; i++) {
        e = &s_mcEnvs[i];
        if (e->serial && memcmp(&e->around, &a, sizeof(a)) == 0 && memcmp(e->tail, tail, kMcTail) == 0) {
            e->used = s_frame;
            s_mcEnv = e;
            return e->serial;
        }
        if (e->used < victim->used) {
            victim = e;
        }
    }
    victim->serial = ++s_mcEnvSerial; // the blocks of the surroundings it held are never found again
    victim->used = s_frame;
    victim->around = a;
    memcpy(victim->tail, tail, kMcTail);
    s_mcEnv = victim;
    return victim->serial;
}

static inline McEntry* McSet(unsigned id, unsigned env, unsigned light) {
    unsigned h = id * 0x9E3779B1u + env * 0x85EBCA6Bu + light * 0xC2B2AE35u;
    return s_mc[h >> 21];
}

static inline McEntry* McFind(unsigned id, unsigned env, unsigned light, GfxTexture* tex, int wrap) {
    McEntry* e = McSet(id, env, light);
    for (int w = 0; w < 2; w++, e++) {
        if (e->id == id && e->env == env && e->light == light && e->tex == tex && e->wrap == wrap && e->block) {
            return e;
        }
    }
    return 0;
}

static inline bool McUsable() { return !s_projHud && !Tracing() && g_portSectOn <= 0; }

const GfxState* PortMcPeek(unsigned id, unsigned light, GfxTexture* tex, int wrap) {
    if (!McUsable()) {
        return 0;
    }
    McEntry* e = McFind(id, McSurroundings(), light, tex, wrap);
    return e ? e->block : 0;
}

int PortMcDraw(unsigned id, unsigned light, GfxTexture* tex, int wrap, GfxMesh* mesh, int* capture) {
    *capture = 0;
    if (!McUsable()) {
        return 0;
    }
    McEntry* e = McFind(id, McSurroundings(), light, tex, wrap);
    if (!e) {
        *capture = 1;
        s_mcMisses++;
        return 0;
    }
    e->frame = s_frame;
    s_mcHits++;
    if (s_wsExt > 0.0f && s_wsHeldCount > 0) {
        WsFlush(); // as WsDraw: the held 2D draws come first
    }
    g_portMark = 9;
    gfx_draw_mesh_shared(e->block, s_mcLights, s_mcLightsSerial, g_portGX.modelview, g_portGX.cull, mesh);
    return 1;
}

// The state as PortGXDrawMesh would send it now (the shader is set up).
static void McResolve(GfxState* out) {
    Resolve(out);
    if (s_wsExt > 0.0f) {
        WsApply3D(out);
    }
    // Only the maps a stage samples are read; the others may be stale pointers.
    bool used[2] = {false, false};
    for (int i = 0; i < out->tev.numStages; i++) {
        if (out->tev.stages[i].texMap < 2) {
            used[out->tev.stages[i].texMap] = true;
        }
    }
    for (int m = 0; m < 2; m++) {
        if (!used[m]) {
            out->textures[m] = 0;
        }
    }
}

void PortMcCapture(unsigned id, unsigned light, GfxTexture* tex, int wrap) {
    if (!McUsable()) {
        return;
    }
    unsigned env = McSurroundings();
    McEntry* set = McSet(id, env, light);
    McEntry* e = 0;
    // An empty way, else the way drawn longest ago if no frame in flight can still read its block.
    for (int w = 0; w < 2; w++) {
        if (!set[w].block) {
            e = &set[w];
            break;
        }
        if (set[w].frame + 2 <= s_frame && (!e || set[w].frame < e->frame)) {
            e = &set[w];
        }
    }
    if (!e) {
        s_mcFull++;
        return;
    }
    if (!e->block) {
        e->block = new GfxState;
        memset(e->block, 0, sizeof(GfxState));
    }
    McResolve(e->block);
    e->id = id;
    e->env = env;
    e->light = light;
    e->tex = tex;
    e->wrap = wrap;
    e->frame = s_frame;
}

// PORT_MATCACHE=2: `block` against the state the game's own setup gives now.
void PortMcCheck(const GfxState* block, unsigned id) {
    static GfxState now;
    McResolve(&now);
    s_mcChecked++;
    const char* what = 0;
    unsigned lights = 0;
    int numChans = now.tev.numChans < 2 ? 1 : 2;
    for (int c = 0; c < numChans; c++) { // COLORc and ALPHAc
        for (int k = 0; k < 4; k += 2) {
            const GfxChannel& a = block->chans[c + k];
            const GfxChannel& b = now.chans[c + k];
            if (a.enable != b.enable || a.matSrc != b.matSrc || memcmp(a.mat, b.mat, 4) != 0) {
                what = "channel";
            }
            if (b.enable) {
                if (a.ambSrc != b.ambSrc || a.attnFn != b.attnFn || a.lightMask != b.lightMask ||
                    memcmp(a.amb, b.amb, 4) != 0) {
                    what = "lit channel";
                }
                lights |= b.lightMask;
            }
        }
    }
    for (int i = 0; i < 8; i++) {
        if (!(lights >> i & 1)) {
            continue;
        }
        if (memcmp(block->lights[i].a, now.lights[i].a, sizeof(GfxLight) - offsetof(GfxLight, a)) != 0) {
            what = "light";
        }
        if (memcmp(s_mcLights + i * 6, now.lights[i].pos, 6 * sizeof(float)) != 0) {
            what = "light geometry";
        }
    }
    if (memcmp(&block->tev, &now.tev, sizeof(GfxTevKey)) != 0) {
        what = "tev";
    }
    for (int m = 0; m < 2; m++) {
        if (block->textures[m] != now.textures[m] ||
            (now.textures[m] && (block->wrapS[m] != now.wrapS[m] || block->wrapT[m] != now.wrapT[m] ||
                                 block->linear[m] != now.linear[m]))) {
            what = "texture";
        }
    }
    for (int g = 0; g < now.tev.numTexGens && g < 2; g++) {
        if (memcmp(block->texMtx[g], now.texMtx[g], sizeof(now.texMtx[g])) != 0) {
            what = "texture matrix";
        }
    }
    if (block->blendType != now.blendType || block->blendSrc != now.blendSrc || block->blendDst != now.blendDst) {
        what = "blend";
    }
    if (block->alphaFunc != now.alphaFunc || block->alphaRef != now.alphaRef) {
        what = "alpha test";
    }
    if (block->stencilFunc != now.stencilFunc || block->stencilRef != now.stencilRef ||
        block->stencilPass != now.stencilPass || block->stencilZFail != now.stencilZFail) {
        what = "stencil";
    }
    if (memcmp(&block->projection, &now.projection, kMcTail) != 0) {
        what = "surroundings";
    }
    if (what) {
        if (s_mcBad++ < 40) {
            port_log("[matcache] MISMATCH (%s) for shader id %u in frame %d", what, id, s_frame);
        }
    }
}

static void McFrameLog() {
    if (PortMcMode() > 0 && s_frame % 600 == 0 && (s_mcHits || s_mcMisses)) {
        port_log("[matcache] 600 frames: %.1f draws/frame from the cache, %.2f set up (%.2f not kept: set in use), "
                 "surroundings serial %u%s",
                 s_mcHits / 600.0, s_mcMisses / 600.0, s_mcFull / 600.0, s_mcEnvSerial,
                 PortMcMode() == 2 ? "" : "");
        if (PortMcMode() == 2) {
            port_log("[matcache] checked %lld hits: %lld mismatches", s_mcChecked, s_mcBad);
        }
        s_mcHits = s_mcMisses = s_mcFull = 0;
    }
}

#include "port/mark.h"
void PortGXDrawMesh(GfxMesh* mesh) {
    long long t0 = g_portSectOn > 0 ? (long long)port_time_us() : 0;
    PortMark mk(8);
    GfxState& state = *gfx_state_slot();
    Resolve(&state);
    g_portMark = 9;
    if (g_portSectOn > 0) {
        long long t1 = (long long)port_time_us();
        g_portSect[5] += t1 - t0;
        WsDraw(&state, 0, 0, 0, mesh);
        g_portSect[6] += (long long)port_time_us() - t1;
        return;
    }
    WsDraw(&state, 0, 0, 0, mesh);
}

GfxMesh* PortGXCreateMesh(int gxPrim, const GfxVertex* verts, int numVerts) {
    if (numVerts <= 0) {
        return 0;
    }
    if (numVerts > 0xFFFF) {
        port_log("[gx] mesh with %d vertices (over 16-bit indices); not drawn", numVerts);
        return 0;
    }
    unsigned short* indices;
    int numIndices;
    int prim = PortGXToList(gxPrim, numVerts, &indices, &numIndices);
    GfxMesh* mesh = gfx_mesh_create(prim, verts, numVerts, indices, numIndices);
    delete[] indices;
    return mesh;
}

static void DdFrameStats();
void PortGXBeginFrame() {
    s_frame++;
    McFrameLog();
    DdFrameStats();
    TraceFrameBegin();
    gfx_begin_frame();
    WsFlush();
    s_wsDepth = 0;
    if (s_menusWide < 0 && s_frame > 0) {
        const char* e = getenv("PORT_WIDESCREEN_MENUS");
        s_menusWide = !(e && e[0] == '0');
        e = getenv("PORT_MENU_FILL");
        s_menuFill = !e ? 0 : !strcmp(e, "stretch") ? 1 : !strcmp(e, "4:3") ? 2 : 0;
        s_menuFillFull = e && !strcmp(e, "zoom-full");
        e = getenv("PORT_MENU_TILES");
        s_menuTiles = !(e && !strcmp(e, "0"));
        port_log("[R25] menu pictures in pieces: %s", s_menuTiles ? "widened" : "kept 4:3");
        port_log("[R21] wide front end %s, full-screen pictures: %s", s_menusWide ? "on" : "off",
                 s_menuFill == 1 ? "stretch" : s_menuFill == 2 ? "4:3" : s_menuFillFull ? "zoom-full" : "zoom (R27: width, half the height)");
    }
    s_wsFront = WsEnabled() && !s_wsRace && s_menusWide > 0;
    s_wsExt = (WsEnabled() && (s_wsRace || s_wsFront)) ? gfx_wide_extent() : 0.0f;
    gfx_set_frame_extent(s_wsExt);
    gfx_clear(1, 1, g_portClearColour, g_portClearDepth);
}

// --- Immediate mode (GXBegin ... GXEnd; the FIFO inlines in sdk/gx.h call these) ----------------
// Only CPrimGroupShadow's shadow volumes still draw this way: the pddi immediate-mode prims go
// through port/src/pddi/gcContext.cpp.
static GfxVertex* s_immVerts; // kept with zero normals and UVs unless s_immDirty
static int s_immCap, s_immCount, s_immExpected, s_immPrim = -1;
static bool s_immDirty; // a normal or UV was written since the buffer was last cleared

long long g_portImmUs, g_portImmVerts, g_portImmDrawUs, g_portImmDraws; // GXBegin..GXEnd time and vertices (the [time] log line)
static long long s_immStart;

extern "C" void fn_800E8150(int prim, int fmt, u16 nverts) { // GXBegin
    s_immStart = port_time_us();
    if (nverts > s_immCap) {
        delete[] s_immVerts;
        s_immCap = nverts;
        s_immVerts = new GfxVertex[s_immCap];
        s_immDirty = true;
    }
    if (s_immDirty) {
        memset(s_immVerts, 0, sizeof(GfxVertex) * (size_t)s_immCap);
        s_immDirty = false;
    }
    s_immPrim = prim;
    s_immExpected = nverts;
    s_immCount = 0;
}

static GfxVertex* ImmCurrent() {
    return s_immCount > 0 ? &s_immVerts[s_immCount - 1] : 0;
}

extern "C" void port_gx_position(f32 x, f32 y, f32 z) {
    if (s_immPrim < 0 || s_immCount >= s_immExpected) {
        WarnOnce(7, "immediate-mode vertex outside GXBegin/GXEnd");
        return;
    }
    GfxVertex* v = &s_immVerts[s_immCount++]; // normal and UVs are zero (see GXBegin)
    v->pos[0] = x;
    v->pos[1] = y;
    v->pos[2] = z;
    v->colour[0] = v->colour[1] = v->colour[2] = v->colour[3] = 0xFF;
}

// The next n vertices of the current GXBegin to fill in place (normal and UVs are zero; the caller
// writes position and colour), for hot loops (CPrimGroupShadow::Display). NULL if they do not fit.
extern "C" GfxVertex* port_gx_vertices(int n) {
    if (s_immPrim < 0 || n < 0 || s_immCount + n > s_immExpected) {
        return 0;
    }
    GfxVertex* v = &s_immVerts[s_immCount];
    s_immCount += n;
    return v;
}

extern "C" void port_gx_normal(f32 x, f32 y, f32 z) {
    if (GfxVertex* v = ImmCurrent()) {
        s_immDirty = true;
        v->nrm[0] = x;
        v->nrm[1] = y;
        v->nrm[2] = z;
    }
}

extern "C" void port_gx_colour(u8 r, u8 g, u8 b, u8 a) {
    if (GfxVertex* v = ImmCurrent()) {
        v->colour[0] = r;
        v->colour[1] = g;
        v->colour[2] = b;
        v->colour[3] = a;
    }
}

extern "C" void port_gx_texcoord(f32 s, f32 t) {
    if (GfxVertex* v = ImmCurrent()) {
        s_immDirty = true;
        v->uv[0][0] = s;
        v->uv[0][1] = t;
    }
}

extern "C" void port_gx_end(void) {
    if (s_immPrim >= 0) {
        long long t0 = port_time_us();
        PortGXDraw(s_immPrim, s_immVerts, s_immCount);
        g_portImmDrawUs += port_time_us() - t0;
        g_portImmDraws++;
        g_portImmVerts += s_immCount;
        g_portImmUs += port_time_us() - s_immStart;
    }
    s_immPrim = -1;
    s_immCount = 0;
}

// Per-mesh frustum culling (draw distance; gcContext::DrawPrimBuffer). sphere: a model-space
// bounding sphere (x, y, z, r); tested against the current modelview and perspective projection
// before the shader is set up. Side planes are those of the widest (16:9) view; spheres behind
// the camera, or beyond the far distance set by port_dd_mesh_far (the scenery layer's far plane
// while the world grid draws it; 0: none), are culled.
static float s_meshFar, s_meshDetailDepth, s_meshDetailPx = -1.0f;
static long long s_meshTested, s_meshCulled, s_meshDetail;
extern "C" void port_dd_mesh_far(float far, float gcFar) {
    bool extended = port_drawdist(0) > 1.0f; // 1: the GameCube's distances, whole cells
    s_meshFar = extended ? far : 0.0f;
    s_meshDetailDepth = extended ? gcFar : 0.0f;
    if (s_meshDetailPx < 0.0f && s_frame > 0) {
        s_meshDetailPx = DdEnv("PORT_DDDETAIL", 1.5f, 0.0f, 16.0f);
    }
}

// Small-detail culling for an actor drawn beyond its GameCube distance gcFar (0: off again).
extern "C" void port_dd_detail(float gcFar) {
    port_dd_mesh_far(0.0f, gcFar);
}

extern "C" int PortGXSphereVisible(const float* sphere) {
    if (s_projHud || g_portGX.projection[14] != -1.0f || port_drawdist(2) <= 0.0f) {
        return 1; // 2D, or not the game's perspective projection
    }
    const float* m = g_portGX.modelview; // 3x4, rows
    const float* P = g_portGX.projection;
    float x = sphere[0], y = sphere[1], z = sphere[2];
    // View-space centre and the modelview's largest scale.
    float v[3];
    float scale2 = 0.0f;
    for (int r = 0; r < 3; r++) {
        v[r] = m[r * 4] * x + m[r * 4 + 1] * y + m[r * 4 + 2] * z + m[r * 4 + 3];
        float n2 = m[r] * m[r] + m[4 + r] * m[4 + r] + m[8 + r] * m[8 + r]; // column r
        scale2 = n2 > scale2 ? n2 : scale2;
    }
    s_meshTested++;
    float radius = sphere[3] * __builtin_sqrtf(scale2);
    float depth = -v[2]; // GX views down -z
    if (depth + radius < 0.0f || (s_meshFar > 0.0f && depth - radius > s_meshFar)) {
        s_meshCulled++;
        return 0;
    }
    // Beyond the GameCube's distance, details smaller than PORT_DDDETAIL pixels (bounding-sphere
    // radius on the 544-line output, default 1.5) are left out: they cost a draw each and are
    // barely visible there.
    if (depth > s_meshDetailDepth && s_meshDetailDepth > 0.0f &&
        radius * P[5] * 272.0f < s_meshDetailPx * depth) {
        s_meshCulled++;
        s_meshDetail++;
        return 0;
    }
    // Clip coordinates of the centre: P * (v, 1); a side plane w +- c >= -radius * |plane normal|.
    float w = P[12] * v[0] + P[13] * v[1] + P[14] * v[2] + P[15];
    float kx = 1.0f / port_ws_cull_scale();
    // The side planes' normal lengths depend on the projection only: kept until it changes.
    static float s_cullP[8], s_cullKx, s_cullN[4];
    if (P[0] != s_cullP[0] || P[1] != s_cullP[1] || P[2] != s_cullP[2] || P[4] != s_cullP[3] || P[5] != s_cullP[4] ||
        P[6] != s_cullP[5] || P[12] != s_cullP[6] || P[13] != s_cullP[7] || kx != s_cullKx) {
        for (int axis = 0; axis < 2; axis++) {
            const float* row = P + axis * 4;
            float k = axis == 0 ? kx : 1.0f;
            for (int sgn = -1; sgn <= 1; sgn += 2) {
                float nx = P[12] + sgn * k * row[0], ny = P[13] + sgn * k * row[1], nz = P[14] + sgn * k * row[2];
                s_cullN[axis * 2 + (sgn + 1) / 2] = __builtin_sqrtf(nx * nx + ny * ny + nz * nz);
            }
        }
        s_cullP[0] = P[0];
        s_cullP[1] = P[1];
        s_cullP[2] = P[2];
        s_cullP[3] = P[4];
        s_cullP[4] = P[5];
        s_cullP[5] = P[6];
        s_cullP[6] = P[12];
        s_cullP[7] = P[13];
        s_cullKx = kx;
    }
    for (int axis = 0; axis < 2; axis++) {
        const float* row = P + axis * 4;
        float k = axis == 0 ? kx : 1.0f;
        float c = k * (row[0] * v[0] + row[1] * v[1] + row[2] * v[2] + row[3]);
        for (int sgn = -1; sgn <= 1; sgn += 2) {
            float n = s_cullN[axis * 2 + (sgn + 1) / 2];
            if (w + sgn * c < -radius * n) {
                s_meshCulled++;
                return 0;
            }
        }
    }
    return 1;
}

// Called once a frame: the per-mesh cull's numbers every 10 s.
static void DdFrameStats() {
    static int frames;
    if (++frames >= 600) {
        if (s_meshTested) {
            port_log("[drawdist] mesh cull: %.0f of %.0f draws per frame culled (%.0f small details)",
                     (double)s_meshCulled / frames, (double)s_meshTested / frames, (double)s_meshDetail / frames);
        }
        frames = 0;
        s_meshTested = s_meshCulled = s_meshDetail = 0;
    }
}

