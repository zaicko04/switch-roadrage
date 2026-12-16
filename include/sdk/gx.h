#ifndef SDK_GX_H
#define SDK_GX_H

// Dolphin SDK GX prototypes (the SDK itself stays linked from asm and is not decompiled).
// Functions symbols.txt names are declared with their real SDK names; the others keep their fn_
// names (so relocations match) with the SDK name in a comment. Rename them here once
// symbols.txt names them. Enum-typed parameters are passed as plain ints/unsigned so that
// callers' argument codegen does not depend on CW's enum sizing.
#include "sdk/types.h"

#ifdef __cplusplus
extern "C" {
#endif

// ---- types --------------------------------------------------------------------------------
typedef struct _GXColor {
    u8 r, g, b, a;
} GXColor;

typedef struct _GXColorS10 {
    s16 r, g, b, a;
} GXColorS10;

typedef struct _GXFifoObj {
    u8 pad[128];
} GXFifoObj;

typedef struct _GXTexObj {
    u32 dummy[8];
} GXTexObj;

typedef struct _GXTlutObj {
    u32 dummy[3];
} GXTlutObj;

typedef struct _GXLightObj {
    u32 dummy[16];
} GXLightObj;

typedef struct _GXTexRegion {
    u32 dummy[4];
} GXTexRegion;

typedef struct _GXTlutRegion {
    u32 dummy[4];
} GXTlutRegion;

typedef struct _GXRenderModeObj {
    u32 viTVmode;           // 0x0
    u16 fbWidth;            // 0x4
    u16 efbHeight;          // 0x6
    u16 xfbHeight;          // 0x8
    u16 viXOrigin;          // 0xA
    u16 viYOrigin;          // 0xC
    u16 viWidth;            // 0xE
    u16 viHeight;           // 0x10
    u32 xFBmode;            // 0x14
    u8 field_rendering;     // 0x18
    u8 aa;                  // 0x19
    u8 sample_pattern[12][2]; // 0x1A
    u8 vfilter[7];          // 0x32
} GXRenderModeObj;          // size 0x3C

// Write-gather pipe (the GX command FIFO).
typedef union {
    u8 u8;
    u16 u16;
    u32 u32;
    u64 u64;
    s8 s8;
    s16 s16;
    s32 s32;
    s64 s64;
    f32 f32;
    f64 f64;
} PPCWGPipe;

#define GXFIFO_ADDR 0xCC008000
#define GXWGFifo (*(volatile PPCWGPipe*)GXFIFO_ADDR)

// ---- enums (values as in the SDK) -----------------------------------------------------------
enum {
    GX_POINTS = 0xB8,
    GX_LINES = 0xA8,
    GX_LINESTRIP = 0xB0,
    GX_TRIANGLES = 0x90,
    GX_TRIANGLESTRIP = 0x98,
    GX_TRIANGLEFAN = 0xA0,
    GX_QUADS = 0x80
};

enum { GX_VTXFMT0 = 0, GX_VTXFMT1, GX_VTXFMT2, GX_VTXFMT3, GX_VTXFMT4, GX_VTXFMT5, GX_VTXFMT6, GX_VTXFMT7 };

enum {
    GX_VA_PNMTXIDX = 0,
    GX_VA_TEX0MTXIDX,
    GX_VA_TEX1MTXIDX,
    GX_VA_TEX2MTXIDX,
    GX_VA_TEX3MTXIDX,
    GX_VA_TEX4MTXIDX,
    GX_VA_TEX5MTXIDX,
    GX_VA_TEX6MTXIDX,
    GX_VA_TEX7MTXIDX,
    GX_VA_POS = 9,
    GX_VA_NRM,
    GX_VA_CLR0,
    GX_VA_CLR1,
    GX_VA_TEX0,
    GX_VA_TEX1,
    GX_VA_TEX2,
    GX_VA_TEX3,
    GX_VA_TEX4,
    GX_VA_TEX5,
    GX_VA_TEX6,
    GX_VA_TEX7
};

enum { GX_NONE = 0, GX_DIRECT, GX_INDEX8, GX_INDEX16 };
enum { GX_POS_XY = 0, GX_POS_XYZ = 1, GX_NRM_XYZ = 0, GX_CLR_RGB = 0, GX_CLR_RGBA = 1, GX_TEX_S = 0, GX_TEX_ST = 1 };
enum { GX_U8 = 0, GX_S8, GX_U16, GX_S16, GX_F32 };
enum { GX_RGB565 = 0, GX_RGB8, GX_RGBX8, GX_RGBA4, GX_RGBA6, GX_RGBA8 };

enum { GX_PERSPECTIVE = 0, GX_ORTHOGRAPHIC };
enum { GX_PNMTX0 = 0, GX_PNMTX1 = 3, GX_PNMTX2 = 6 };
enum { GX_CULL_NONE = 0, GX_CULL_FRONT, GX_CULL_BACK, GX_CULL_ALL };
enum { GX_NEVER = 0, GX_LESS, GX_EQUAL, GX_LEQUAL, GX_GREATER, GX_NEQUAL, GX_GEQUAL, GX_ALWAYS };
enum { GX_FOG_NONE = 0, GX_FOG_LIN = 2, GX_FOG_EXP = 4, GX_FOG_EXP2 = 5 };
enum { GX_AOP_AND = 0, GX_AOP_OR, GX_AOP_XOR, GX_AOP_XNOR };
enum { GX_MTX3x4 = 0, GX_MTX2x4 };
enum { GX_TEXMTX0 = 30, GX_TEXMTX1 = 33, GX_TEXMTX2 = 36, GX_TEXMTX3 = 39, GX_IDENTITY = 60 };
enum {
    GX_LIGHT0 = 0x001,
    GX_LIGHT1 = 0x002,
    GX_LIGHT2 = 0x004,
    GX_LIGHT3 = 0x008,
    GX_LIGHT4 = 0x010,
    GX_LIGHT5 = 0x020,
    GX_LIGHT6 = 0x040,
    GX_LIGHT7 = 0x080
};

// ---- named in symbols.txt -------------------------------------------------------------------
GXFifoObj* GXInit(void* base, u32 size);
void GXInitFifoBase(GXFifoObj* fifo, void* base, u32 size);
void GXSetCPUFifo(GXFifoObj* fifo);
void GXSetGPFifo(GXFifoObj* fifo);
void GXInitTexCacheRegion(GXTexRegion* region, GXBool is_32b_mipmap, u32 tmem_even,
                          u32 size_even, u32 tmem_odd, u32 size_odd);
void GXInitTlutRegion(GXTlutRegion* region, u32 tmem_addr, u32 tlut_size);

// ---- not named yet (fn_ names; identified SDK function in the comment) ----------------------
void fn_800E6B2C(void* ptr);                                        // GXRedirectWriteGatherPipe
void fn_800E6C30(void);                                             // GXRestoreWriteGatherPipe
void fn_800E6F3C(int attr, int type);                               // GXSetVtxDesc
void fn_800E7404(void);                                             // GXClearVtxDesc
void fn_800E7450(int fmt, int attr, int cnt, int type, u8 frac);    // GXSetVtxAttrFmt
void fn_800E7848(int attr, const void* base_ptr, u8 stride);            // GXSetArray
void fn_800E78D4(void);                                             // GXInvalidateVtxCache
void fn_800E78E4(int dst_coord, int func, int src_param, u32 mtx, GXBool normalize,
                 u32 pt_texmtx);                                   // GXSetTexCoordGen2
void fn_800E7BB4(u8 nTexGens);                                      // GXSetNumTexGens
void fn_800E7C58(u16 token);                                        // GXSetDrawSync
void fn_800E7D10(void);                                             // GXFlush? (before a copy)
void fn_800E7D90(void);                                             // (after a copy)
void fn_800E7EF4(void (*callback)(u16 token));                      // GXSetDrawSyncCallback
void fn_800E8150(int prim, int fmt, u16 nverts);                    // GXBegin
void fn_800E83C4(int mode);                                         // GXSetCullMode
void fn_800E847C(u16 left, u16 top, u16 wd, u16 ht);                // GXSetDispCopySrc
void fn_800E853C(u16 left, u16 top, u16 wd, u16 ht);                // GXSetTexCopySrc
void fn_800E85FC(u16 wd, u16 ht);                                   // GXSetDispCopyDst
void fn_800E8640(u16 wd, u16 ht, int fmt, GXBool mipmap);           // GXSetTexCopyDst
void fn_800E892C(GXColor clear_clr, u32 clear_z);                   // GXSetCopyClear
void fn_800E8BD8(void* dest, GXBool clear);                         // GXCopyDisp
void fn_800E8D48(void* dest, GXBool clear);                         // GXCopyTex
void fn_800E919C(int chan, GXColor amb_color);                      // GXSetChanAmbColor
void fn_800E9304(int chan, GXColor mat_color);                      // GXSetChanMatColor
void fn_800E946C(u8 nChans);                                        // GXSetNumChans
void fn_800E94B8(int chan, GXBool enable, int amb_src, int mat_src, u32 light_mask,
                 int diff_fn, int attn_fn);                         // GXSetChanCtrl
u32 fn_800E969C(u16 width, u16 height, u16 format, GXBool mipmap, u32 maxLod); // GXGetTexBufferSize
void fn_800E98C0(GXTexObj* obj, void* image, u16 width, u16 height, u32 format, u32 wrapS,
                 u32 wrapT, GXBool mipmap); // GXInitTexObj
void fn_800E9B34(GXTexObj* obj, void* image, u16 width, u16 height, u32 format, u32 wrapS,
                 u32 wrapT, GXBool mipmap, u32 tlutName); // GXInitTexObjCI
void fn_800E9B7C(GXTexObj* obj, u32 minFilt, u32 magFilt, f32 minLod, f32 maxLod, f32 lodBias,
                 GXBool biasClamp, GXBool doEdgeLod, u32 maxAniso); // GXInitTexObjLOD
void fn_800E9EC0(GXTexObj* obj, u32 id);                            // GXLoadTexObj
void fn_800E9F14(GXTlutObj* obj, void* lut, u32 fmt, u16 nEntries); // GXInitTlutObj
void* fn_800E9F5C(GXTlutObj* obj);                                  // GXGetTlutObjData
u16 fn_800E9F68(GXTlutObj* obj);                                    // GXGetTlutObjNumEntries
void fn_800E9F70(GXTlutObj* obj, u32 tlutName);                     // GXLoadTlut
void fn_800EA174(void);                                             // GXInvalidateTexAll
void fn_800EABE4(int stage, int a, int b, int c, int d);            // GXSetTevColorIn
void fn_800EAC64(int stage, int a, int b, int c, int d);            // GXSetTevAlphaIn
void fn_800EACE8(int stage, int op, int bias, int scale, GXBool clamp,
                 int out_reg);                                      // GXSetTevColorOp
void fn_800EADA8(int stage, int op, int bias, int scale, GXBool clamp,
                 int out_reg);                                      // GXSetTevAlphaOp
void fn_800EAE68(int id, GXColor color);                            // GXSetTevColor
void fn_800EAFB4(int stage, int ras_sel, int tex_sel);              // GXSetTevSwapMode
void fn_800EB180(int stage, int coord, int map, int color);         // GXSetTevOrder
void fn_800EB35C(u8 nStages);                                       // GXSetNumTevStages
void fn_800E8F10(GXLightObj* lt_obj, f32 a0, f32 a1, f32 a2, f32 k0, f32 k1,
                 f32 k2);                                           // GXInitLightAttn
void fn_800E8F2C(GXLightObj* lt_obj, f32 x, f32 y, f32 z);          // GXInitLightPos
void fn_800E8F3C(GXLightObj* lt_obj, f32 nx, f32 ny, f32 nz);       // GXInitLightDir
void fn_800E8F58(GXLightObj* lt_obj, f32 nx, f32 ny, f32 nz);       // GXInitSpecularDir
void fn_800E902C(GXLightObj* lt_obj, GXColor color);                // GXInitLightColor
void fn_800E9054(GXLightObj* lt_obj, int light);                    // GXLoadLightObjImm
void fn_800EB0AC(int comp0, int ref0, int op, int comp1, int ref1); // GXSetAlphaCompare
void fn_800EB390(int type, f32 startz, f32 endz, f32 nearz, f32 farz,
                 GXColor color);                                    // GXSetFog
void fn_800EB540(GXBool enable, u16 center, void* table);           // GXSetFogRangeAdj
void fn_800EB640(int type, int src_factor, int dst_factor, int op);  // GXSetBlendMode
void fn_800EB744(GXBool update_enable);                             // GXSetColorUpdate
void fn_800EB784(GXBool update_enable);                             // GXSetAlphaUpdate
void fn_800EB7C4(GXBool compare_enable, int func, GXBool update_enable); // GXSetZMode
void fn_800EB83C(GXBool before_tex);                                // GXSetZCompLoc
void fn_800EB87C(int pix_fmt, int z_fmt);                           // GXSetPixelFmt
void fn_800EB98C(GXBool dither);                                    // GXSetDither
void fn_800EBADC(void* list, unsigned int nbytes);                        // GXCallDisplayList
void fn_800EBB4C(f32 mtx[4][4], int type);                          // GXSetProjection
void fn_800EBCAC(f32 mtx[3][4], u32 id);                            // GXLoadPosMtxImm
void fn_800EBCE8(f32 mtx[3][4], u32 id);                            // GXLoadNrmMtxImm
void fn_800EBD28(u32 id);                                           // GXSetCurrentMtx
void fn_800EBD64(f32 mtx[3][4], u32 id, int type);                  // GXLoadTexMtxImm
void fn_800EBF04(f32 left, f32 top, f32 wd, f32 ht, f32 nearz, f32 farz); // GXSetViewport
void fn_800EBF28(u32 left, u32 top, u32 wd, u32 ht);                // GXSetScissor

// GXInitLightShininess (GXLighting.h macro)
#define GXInitLightShininess(lobj, shininess)                                                   \
    (fn_800E8F10(lobj, 0.0F, 0.0F, 1.0F, (shininess) / 2.0F, 0.0F, 1.0F - (shininess) / 2.0F))

// ---- MTX library (dolphin/mtx.h) -------------------------------------------------------------
typedef f32 Mtx[3][4];
typedef f32 Mtx44[4][4];
void fn_800D52E0(Mtx44 m, f32 t, f32 b, f32 l, f32 r, f32 n, f32 f); // C_MTXOrtho

// ---- inline FIFO writers (GXVert.h) ---------------------------------------------------------
#ifdef PORT
// The port has no write-gather FIFO: immediate-mode vertices are gathered between GXBegin and
// GXEnd and drawn by the port renderer (port/src/pddi/gx_state.cpp). A position starts a vertex.
void port_gx_position(f32 x, f32 y, f32 z);
void port_gx_normal(f32 x, f32 y, f32 z);
void port_gx_colour(u8 r, u8 g, u8 b, u8 a);
void port_gx_texcoord(f32 s, f32 t);
void port_gx_end(void);
static inline void GXPosition3f32(f32 x, f32 y, f32 z) { port_gx_position(x, y, z); }
static inline void GXPosition2f32(f32 x, f32 y) { port_gx_position(x, y, 0.0f); }
static inline void GXNormal3f32(f32 x, f32 y, f32 z) { port_gx_normal(x, y, z); }
static inline void GXColor1u32(u32 c) { port_gx_colour(c >> 24, c >> 16, c >> 8, c); }
static inline void GXColor4u8(u8 r, u8 g, u8 b, u8 a) { port_gx_colour(r, g, b, a); }
static inline void GXTexCoord2f32(f32 s, f32 t) { port_gx_texcoord(s, t); }
static inline void GXEnd(void) { port_gx_end(); }
#else
static inline void GXPosition3f32(f32 x, f32 y, f32 z) {
    GXWGFifo.f32 = x;
    GXWGFifo.f32 = y;
    GXWGFifo.f32 = z;
}
static inline void GXPosition2f32(f32 x, f32 y) {
    GXWGFifo.f32 = x;
    GXWGFifo.f32 = y;
}
static inline void GXNormal3f32(f32 x, f32 y, f32 z) {
    GXWGFifo.f32 = x;
    GXWGFifo.f32 = y;
    GXWGFifo.f32 = z;
}
static inline void GXColor1u32(u32 c) { GXWGFifo.u32 = c; }
static inline void GXColor4u8(u8 r, u8 g, u8 b, u8 a) {
    GXWGFifo.u8 = r;
    GXWGFifo.u8 = g;
    GXWGFifo.u8 = b;
    GXWGFifo.u8 = a;
}
static inline void GXTexCoord2f32(f32 s, f32 t) {
    GXWGFifo.f32 = s;
    GXWGFifo.f32 = t;
}
static inline void GXEnd(void) {}
#endif

#ifdef __cplusplus
}
#endif

#endif
