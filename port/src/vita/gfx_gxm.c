// port/gfx.h on the PS Vita's libgxm (native, no vitaGL). Mirrors port/src/pc/gfx_gl.c, which
// renders the game correctly: read that first; the comments here are about what differs on GXM.
//
// Shape:
//   - One GXM scene per frame on the display render target (960x544, triple-buffered, vsync in
//     the display queue callback). The game's 640x528 frame is shown at 4:3: 726x544 at x = 117,
//     black bars either side.
//   - GPU memory: two first-fit heaps (CDRAM and uncached LPDDR, both GPU-mapped). Immediate
//     vertices/indices, uniform blocks and the movie texture go into a per-frame ring (RING_SEGS
//     segments, one per frame in flight). Frees of resources the GPU may still read are deferred
//     until the frame they were freed in has finished (the notification region).
//   - Programs: Cg compiled on the device with vitashark, cached as GXP files in
//     ux0:data/roadrage/shaders/<hash>.gxp. One uber vertex program (GX lighting per vertex), one
//     fragment program per GfxTevKey (generated like gfx_gl.c's AppendStage), patched fragment
//     programs cached per (TEV key, blend info incl. colour mask).
//   - Scissor: GXM's region clip is tile-granular only, so the exact clip rectangle (scissor ∩
//     viewport ∩ frame, mapped to the pillarbox) is kept in the depth buffer's mask bit with
//     GXM's mask-update fragment program (vitaGL's scissor technique). That also keeps geometry
//     out of the black bars: GXM clips x/y at the guard band, not at the viewport.
//   - Clears are quads (GXM has no clear).
#include "port/gfx.h"
#include "port/platform.h"
#include "vita.h"

#include <psp2/kernel/processmgr.h>
#include <psp2/display.h>
#include <psp2/gxm.h>
#include <psp2/io/fcntl.h>
#include <psp2/io/stat.h>
#include <psp2/kernel/sysmem.h>
#include <psp2/kernel/threadmgr.h>
#include <vitashark.h>

#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define ALIGN(x, a) (((x) + ((a) - 1)) & ~((a) - 1))

// --- Display geometry --------------------------------------------------------------------------
#define DISP_W 960
#define DISP_H 544
#define DISP_STRIDE 960 // pixels; a multiple of 64
#define DISP_BUFS 3
// The 4:3 picture: 544 * 4 / 3 = 725.3 -> 726 wide, centred.
#define OUT_X 117
#define OUT_Y 0
#define OUT_W 726
#define OUT_H 544
#define FRAME_SX ((float)OUT_W / GFX_FRAME_WIDTH)
#define FRAME_SY ((float)OUT_H / GFX_FRAME_HEIGHT)
// The display's left / right edges in frame x (widescreen frames draw out to them).
#define FRAME_MIN_X (-(float)OUT_X / FRAME_SX)
#define FRAME_MAX_X ((float)(DISP_W - OUT_X) / FRAME_SX)

// --- Culling -----------------------------------------------------------------------------------
// GX's front faces are the ones that are clockwise as seen on the TV. gfx_gl.c confirms it: in
// GL window space (y up, so visual orientation) GX fronts come out CW and glFrontFace(GL_CW) is
// what keeps the road and the sky.
//
// GXM decides winding in screen space with y down. Our viewport keeps the picture upright (NDC
// +y goes to the top row: yScale < 0), so what is visually clockwise on the display is what GXM
// calls CW. The Journey backend (rgx_draw.c set_cull, checked on the device) shows the same
// thing: on the display, GL's default (front = CCW, cull back) needs SCE_GXM_CULL_CW, i.e.
// SCE_GXM_CULL_CW removes the visually clockwise triangles.
//
// So: GX_CULL_BACK (remove visually CCW) -> SCE_GXM_CULL_CCW, GX_CULL_FRONT -> SCE_GXM_CULL_CW,
// GX_CULL_ALL -> the triangles are not drawn. If the device shows the road/sky missing (as the
// CCW mistake did on PC), set this to 1.
static int g_flip_cull = 0;

// --- Ring / limits -----------------------------------------------------------------------------
#define RING_SEGS 3
#define RING_SEG (8 * 1024 * 1024)
#define RING_MAIN (5 * 1024 * 1024) // the game thread's part of a segment; the rest is the submission thread's
#define SEQ16_COUNT 64000 // GXM: 16-bit index values must be below 64000
#define SEQ32_COUNT 65536
#define SHADER_SALT "roadrage-gxm-1" // bump when the generated Cg changes meaning (not text)

// --- State -------------------------------------------------------------------------------------
static int g_ok;
static SceGxmContext* g_ctx;
static SceGxmShaderPatcher* g_patcher;
static SceGxmRenderTarget* g_rt;
static void* g_dispMem[DISP_BUFS];
static SceGxmSyncObject* g_dispSync[DISP_BUFS];
static SceGxmColorSurface g_dispCs[DISP_BUFS];
static SceGxmDepthStencilSurface g_ds;
static int g_back, g_front;
static volatile unsigned int* g_notif; // [0]: the last frame the GPU finished
static unsigned g_frame = 1;           // the frame being built
static int g_open;                     // a scene is open

static uint16_t* g_seq16; // 0..63999
static uint32_t* g_seq32; // 0..65535
static SceGxmTexture g_dummyTex;
static float g_u8f[256]; // i / 255

static int s_statDraws, s_statVerts;
// Periodic log (every LOG_FRAMES frames).
#define LOG_FRAMES 600
static unsigned g_logDraws, g_logMasks, g_logSpills, g_logRingPeak, g_logRRingPeak, g_logOrphans;

// Timing (the [time] log line, gfx_take_timing): microseconds summed over the frames since the
// last take.
static uint64_t t_submit;  // gfx_draw / gfx_draw_mesh / gfx_clear
// PORT_GFXTIME=1, inside those: clip mask + stencil, programs, vertex uniforms, fragment uniforms,
// textures + fixed state, vertex / index copies, sceGxmDraw
static uint64_t t_ph[7];
static uint64_t t_phAt;
#define PHASE(i) PhaseMark(i)
static uint64_t t_end;    // sceGxmEndScene
static uint64_t t_queue;   // sceGxmDisplayQueueAddEntry (blocks while the queue is full)
static uint64_t t_ring;    // waiting for the GPU to release a ring segment
static uint64_t t_shot;    // PORT_SHOTS
static uint64_t t_gpu;     // PORT_GPUSYNC: the GPU's time for the frame (sceGxmFinish after the scene)
static int g_gpuSync = -1;
// PORT_GFXTIME=1: also time each draw (two clock reads per recorded draw, eight per replayed one;
// a clock read is a system call). Only every TIME_EVERY-th frame is timed and the sums scaled:
// timing every frame cost the submission thread ~7 ms and the game thread ~1.5 ms at 1200 draws,
// enough to drop frames by itself.
static int g_drawTime = -1;
enum { TIME_EVERY = 8 };
static int r_timeOn; // the frame being replayed is timed

static void PhaseMark(int i) {
    if (r_timeOn) {
        uint64_t now = port_time_us();
        t_ph[i] += now - t_phAt;
        t_phAt = now;
    }
}

static void FatalInit(const char* what, int r) {
    port_log("[gfx] %s failed: 0x%08X", what, (unsigned)r);
}

// --- GPU memory heaps --------------------------------------------------------------------------
typedef struct {
    uint32_t off, size;
    uint8_t free;
} Blk;

typedef struct {
    uint8_t* base;
    uint32_t size;
    SceUID uid;
    Blk* b;
    int n, cap;
    uint32_t freeBytes;
} Heap;

enum { HEAP_VRAM, HEAP_RAM, HEAP_PHYCONT, HEAP_COUNT };
static Heap g_heap[HEAP_COUNT];

static int HeapInit(Heap* H, const char* name, SceKernelMemBlockType type, uint32_t size, uint32_t gran) {
    size = ALIGN(size, gran);
    H->uid = -1;
    while (size >= gran) {
        H->uid = sceKernelAllocMemBlock(name, type, size, NULL);
        if (H->uid >= 0) {
            break;
        }
        size -= gran;
    }
    if (H->uid < 0 || size < gran) {
        port_log("[gfx] heap %s: no memory block", name);
        return 0;
    }
    sceKernelGetMemBlockBase(H->uid, (void**)&H->base);
    int r = sceGxmMapMemory(H->base, size, SCE_GXM_MEMORY_ATTRIB_READ | SCE_GXM_MEMORY_ATTRIB_WRITE);
    if (r < 0) {
        FatalInit("sceGxmMapMemory", r);
        return 0;
    }
    H->size = size;
    H->cap = 1024;
    H->b = (Blk*)malloc(sizeof(Blk) * H->cap);
    H->b[0].off = 0;
    H->b[0].size = size;
    H->b[0].free = 1;
    H->n = 1;
    H->freeBytes = size;
    return 1;
}

static void BlkInsert(Heap* H, int at, uint32_t off, uint32_t size, int isFree) {
    if (H->n == H->cap) {
        H->cap *= 2;
        H->b = (Blk*)realloc(H->b, sizeof(Blk) * H->cap);
    }
    memmove(&H->b[at + 1], &H->b[at], sizeof(Blk) * (H->n - at));
    H->b[at].off = off;
    H->b[at].size = size;
    H->b[at].free = (uint8_t)isFree;
    H->n++;
}

static void BlkRemove(Heap* H, int at) {
    memmove(&H->b[at], &H->b[at + 1], sizeof(Blk) * (H->n - at - 1));
    H->n--;
}

static void* HeapAlloc(Heap* H, uint32_t size, uint32_t align) {
    if (!H->base || !size) {
        return NULL;
    }
    size = ALIGN(size, 16);
    if (align < 16) {
        align = 16;
    }
    for (int i = 0; i < H->n; i++) {
        Blk* B = &H->b[i];
        if (!B->free) {
            continue;
        }
        uint32_t a = ALIGN(B->off, align), pad = a - B->off;
        if (B->size < pad + size) {
            continue;
        }
        if (pad) { // the alignment gap stays a free block
            BlkInsert(H, i, B->off, pad, 1);
            i++;
            B = &H->b[i];
            B->off += pad;
            B->size -= pad;
        }
        if (B->size > size) {
            BlkInsert(H, i + 1, B->off + size, B->size - size, 1);
        }
        B = &H->b[i];
        B->size = size;
        B->free = 0;
        H->freeBytes -= size;
        return H->base + B->off;
    }
    return NULL;
}

static int HeapFree(Heap* H, void* p) {
    if (!H->base || (uint8_t*)p < H->base || (uint8_t*)p >= H->base + H->size) {
        return 0;
    }
    uint32_t off = (uint32_t)((uint8_t*)p - H->base);
    int lo = 0, hi = H->n - 1, i = -1;
    while (lo <= hi) {
        int m = (lo + hi) >> 1;
        if (H->b[m].off == off) {
            i = m;
            break;
        }
        if (H->b[m].off < off) {
            lo = m + 1;
        } else {
            hi = m - 1;
        }
    }
    if (i < 0 || H->b[i].free) {
        port_log("[gfx] bad GPU free %p", p);
        return 1;
    }
    H->b[i].free = 1;
    H->freeBytes += H->b[i].size;
    if (i + 1 < H->n && H->b[i + 1].free) {
        H->b[i].size += H->b[i + 1].size;
        BlkRemove(H, i + 1);
    }
    if (i > 0 && H->b[i - 1].free) {
        H->b[i - 1].size += H->b[i].size;
        BlkRemove(H, i);
    }
    return 1;
}

static void* GpuAlloc(int heap, uint32_t size, uint32_t align) {
    return HeapAlloc(&g_heap[heap], size, align);
}

static unsigned g_gpuAllocFailures;

// CDRAM first (textures, meshes), then LPDDR, then the physically contiguous pool.
static void* GpuAllocAny(uint32_t size, uint32_t align) {
    void* p = HeapAlloc(&g_heap[HEAP_VRAM], size, align);
    if (!p) {
        p = HeapAlloc(&g_heap[HEAP_RAM], size, align);
    }
    if (!p) {
        p = HeapAlloc(&g_heap[HEAP_PHYCONT], size, align);
    }
    if (!p) {
        if (g_gpuAllocFailures++ < 20) { // the prewarm queue retries every frame
            port_log("[gfx] out of GPU memory (%u bytes; free vram %u ram %u phycont %u)", (unsigned)size,
                     (unsigned)g_heap[HEAP_VRAM].freeBytes, (unsigned)g_heap[HEAP_RAM].freeBytes,
                     (unsigned)g_heap[HEAP_PHYCONT].freeBytes);
        }
    }
    return p;
}

static void GpuFree(void* p) {
    if (!p) {
        return;
    }
    for (int h = 0; h < HEAP_COUNT; h++) {
        if (HeapFree(&g_heap[h], p)) {
            return;
        }
    }
    port_log("[gfx] free of a pointer outside the heaps %p", p);
}

// Deferred frees: released once the GPU has finished the frame they were freed in.
typedef struct {
    void* p;
    unsigned frame;
} Later;
static Later* g_later;
static int g_nLater, g_capLater;

static unsigned FrameDone(void) {
    return g_notif ? g_notif[0] : 0;
}

static void GpuFreeLater(void* p) {
    if (!p) {
        return;
    }
    if (g_nLater == g_capLater) {
        g_capLater = g_capLater ? 2 * g_capLater : 256;
        g_later = (Later*)realloc(g_later, sizeof(Later) * g_capLater);
    }
    g_later[g_nLater].p = p;
    g_later[g_nLater].frame = g_frame;
    g_nLater++;
}

static void ProcessFrees(void) {
    unsigned done = FrameDone();
    int k = 0;
    for (int i = 0; i < g_nLater; i++) {
        if ((int)(done - g_later[i].frame) >= 0) {
            GpuFree(g_later[i].p);
        } else {
            g_later[k++] = g_later[i];
        }
    }
    g_nLater = k;
}

static void WaitFrame(unsigned f) {
    // A frame whose notification never comes (sceGxmEndScene failed, GPU fault) would hang here
    // silently forever: after 2 s, log it and go on (at worst the ring is overwritten while the
    // GPU still reads it, which shows as garbage, not a hang with nothing in the log).
    uint64_t t0 = port_time_us();
    while ((int)(g_notif[0] - f) < 0) {
        if (port_time_us() - t0 > 2000000) {
            static int warned;
            if (warned++ < 8) {
                port_log("[gfx] frame %u not finished by the GPU after 2 s (last done %u); going on", f,
                         (unsigned)g_notif[0]);
            }
            return;
        }
        sceKernelDelayThread(100);
    }
}

// The per-frame ring: RING_SEGS segments in LPDDR, one per frame in flight.
static uint8_t* g_ringBase;
static uint32_t g_ringOff, g_ringSeg;

static void RingFrame(void) {
    if (g_frame > RING_SEGS) {
        uint64_t t0 = port_time_us();
        WaitFrame(g_frame - RING_SEGS); // the GPU is done with this segment's last use
        t_ring += port_time_us() - t0;
    }
    if (g_ringOff > g_logRingPeak) {
        g_logRingPeak = g_ringOff;
    }
    g_ringSeg = g_frame % RING_SEGS;
    g_ringOff = 0;
}

static void* RingAlloc(uint32_t size, uint32_t align) {
    uint32_t a = ALIGN(g_ringOff, align);
    if (a + size <= RING_MAIN) {
        g_ringOff = a + size;
        return g_ringBase + (size_t)g_ringSeg * RING_SEG + a;
    }
    if (!g_logSpills++) {
        port_log("[gfx] frame ring full (%u KB): spilling to the heap", RING_SEG / 1024);
    }
    void* p = GpuAllocAny(size, align); // NULL when the heaps are full too: callers check
    GpuFreeLater(p);
    return p;
}

// The submission thread's part of the current replayed frame's ring segment. Nothing to wait
// for: the game thread recorded this frame only after the GPU finished the segment's last frame.
static uint32_t r_ringOff;
static unsigned r_frame; // the frame being replayed

static void* RRingAlloc(uint32_t size, uint32_t align) {
    uint32_t a = ALIGN(r_ringOff, align);
    if (RING_MAIN + a + size <= RING_SEG) {
        r_ringOff = a + size;
        return g_ringBase + (size_t)(r_frame % RING_SEGS) * RING_SEG + RING_MAIN + a;
    }
    static int warned;
    if (warned++ < 4) {
        port_log("[gfx] submission ring full (%u KB): draw skipped", (RING_SEG - RING_MAIN) / 1024);
    }
    return NULL;
}

static void* UsseAlloc(int fragment, uint32_t size, unsigned* offset) {
    size = ALIGN(size, 4096);
    SceUID uid = sceKernelAllocMemBlock(fragment ? "gfx_fusse" : "gfx_vusse", SCE_KERNEL_MEMBLOCK_TYPE_USER_RW_UNCACHE,
                                        size, NULL);
    if (uid < 0) {
        FatalInit("USSE memory block", uid);
        return NULL;
    }
    void* p;
    sceKernelGetMemBlockBase(uid, &p);
    int r = fragment ? sceGxmMapFragmentUsseMemory(p, size, offset) : sceGxmMapVertexUsseMemory(p, size, offset);
    if (r < 0) {
        FatalInit(fragment ? "sceGxmMapFragmentUsseMemory" : "sceGxmMapVertexUsseMemory", r);
        return NULL;
    }
    return p;
}

// --- Shader compiler and the GXP cache ---------------------------------------------------------
static int g_sharkUp = -1;

static int SharkUp(void) {
    if (g_sharkUp < 0) {
        shark_set_allocators(malloc, free);
        g_sharkUp = shark_init(NULL) >= 0;
        if (!g_sharkUp) {
            g_sharkUp = shark_init("ur0:data/external/libshacccg.suprx") >= 0;
        }
        port_log("[gfx] shader compiler %s", g_sharkUp ? "up" : "NOT found (libshacccg.suprx missing?)");
    }
    return g_sharkUp;
}

static uint64_t Fnv64(uint64_t h, const char* s, size_t n) {
    for (size_t i = 0; i < n; i++) {
        h ^= (uint8_t)s[i];
        h *= 0x100000001B3ull;
    }
    return h;
}

static void WriteFileRaw(const char* path, const void* data, unsigned size) {
    SceUID fd = sceIoOpen(path, SCE_O_WRONLY | SCE_O_CREAT | SCE_O_TRUNC, 0666);
    if (fd < 0) {
        port_log("[gfx] cannot write %s (0x%08X)", path, (unsigned)fd);
        return;
    }
    sceIoWrite(fd, data, size);
    sceIoClose(fd);
}

static SceGxmProgram* ReadGxp(const char* path) {
    SceUID fd = sceIoOpen(path, SCE_O_RDONLY, 0);
    if (fd < 0) {
        return NULL;
    }
    SceOff size = sceIoLseek(fd, 0, SCE_SEEK_END);
    sceIoLseek(fd, 0, SCE_SEEK_SET);
    SceGxmProgram* g = NULL;
    if (size > 0 && size < 4 * 1024 * 1024) {
        g = (SceGxmProgram*)malloc((size_t)size);
        if (g && sceIoRead(fd, g, (SceSize)size) != (int)size) {
            free(g);
            g = NULL;
        }
    }
    sceIoClose(fd);
    // The compiler pads its output, so the file may be a little larger than the program.
    if (g && (sceGxmProgramCheck(g) < 0 || sceGxmProgramGetSize(g) > (unsigned)size)) {
        port_log("[gfx] stale or broken shader cache file %s: recompiling", path);
        free(g);
        g = NULL;
    }
    return g;
}

// The program for a Cg source: from the cache, else compiled (and cached). malloc'd; NULL on
// failure (logged, the source dumped next to the cache).
static uint64_t ProgramHash(const char* src, int fragment) {
    uint64_t h = 0xCBF29CE484222325ull;
    h = Fnv64(h, SHADER_SALT, strlen(SHADER_SALT));
    h = Fnv64(h, fragment ? "F" : "V", 1);
    return Fnv64(h, src, strlen(src));
}

// Whether a program's compiled form is in the shader cache (a file of that name exists).
static int ProgramCached(const char* src, int fragment) {
    char path[128];
    snprintf(path, sizeof(path), VITA_DIR "/shaders/%016llX.gxp", (unsigned long long)ProgramHash(src, fragment));
    SceIoStat st;
    return sceIoGetstat(path, &st) >= 0;
}

static SceGxmProgram* LoadProgram(const char* src, int fragment, const char* what) {
    uint64_t h = ProgramHash(src, fragment);
    char path[128];
    snprintf(path, sizeof(path), VITA_DIR "/shaders/%016llX.gxp", (unsigned long long)h);
    SceGxmProgram* g = ReadGxp(path);
    if (g) {
        return g;
    }
    if (!SharkUp()) {
        port_log("[gfx] %s: not in the cache and no compiler", what);
        return NULL;
    }
    uint64_t t0 = port_time_us();
    uint32_t sz = (uint32_t)strlen(src); // vitashark reads *size as the source length
    SceGxmProgram* out = shark_compile_shader_extended(src, &sz, fragment ? SHARK_FRAGMENT_SHADER : SHARK_VERTEX_SHADER,
                                                       SHARK_OPT_DEFAULT, 0, 0, 0);
    if (!out || !sz) {
        const SceShaccCgCompileOutput* o = shark_get_internal_compile_output();
        if (o) {
            for (int i = 0; i < o->diagnosticCount && i < 8; i++) {
                port_log("[gfx] cg %s: %u %s line %d", what, (unsigned)o->diagnostics[i].code,
                         o->diagnostics[i].message ? o->diagnostics[i].message : "",
                         o->diagnostics[i].location ? (int)o->diagnostics[i].location->lineNumber : -1);
            }
        }
        shark_clear_output();
        char fail[128];
        snprintf(fail, sizeof(fail), VITA_DIR "/shaders/fail_%016llX.cg", (unsigned long long)h);
        WriteFileRaw(fail, src, (unsigned)strlen(src));
        port_log("[gfx] %s failed to compile; source in %s", what, fail);
        return NULL;
    }
    g = (SceGxmProgram*)malloc(sz);
    memcpy(g, out, sz);
    shark_clear_output();
    WriteFileRaw(path, g, sz);
    port_log("[gfx] compiled %s (%u bytes, %u ms) -> %s", what, (unsigned)sz, (unsigned)((port_time_us() - t0) / 1000),
             path);
    return g;
}

static int Register(SceGxmProgram* g, SceGxmShaderPatcherId* id, const char* what) {
    int r = sceGxmShaderPatcherRegisterProgram(g_patcher, g, id);
    if (r < 0) {
        port_log("[gfx] register %s: 0x%08X", what, (unsigned)r);
        return 0;
    }
    return 1;
}

// --- Uniform parameters ------------------------------------------------------------------------
// A float4-array uniform in a default uniform buffer. Written with memcpy at its offset when that
// gives the same bytes as sceGxmSetUniformDataF (checked once per parameter), else through it.
typedef struct UParam {
    const SceGxmProgramParameter* p;
    uint16_t off;
    uint8_t vec4s;
    uint8_t direct;
} UParam;

static void UInit(UParam* u, const SceGxmProgram* g, const char* name, int vec4s) {
    memset(u, 0, sizeof(*u));
    const SceGxmProgramParameter* p = sceGxmProgramFindParameterByName(g, name);
    if (!p) {
        return; // optimised out
    }
    if (sceGxmProgramParameterGetCategory(p) != SCE_GXM_PARAMETER_CATEGORY_UNIFORM) {
        port_log("[gfx] uniform %s: unexpected category %d", name, (int)sceGxmProgramParameterGetCategory(p));
        return;
    }
    u->p = p;
    u->off = (uint16_t)(sceGxmProgramParameterGetResourceIndex(p) * 4);
    u->vec4s = (uint8_t)vec4s;
    unsigned size = sceGxmProgramGetDefaultUniformBufferSize(g);
    unsigned bytes = (unsigned)vec4s * 16;
    if (u->off + bytes <= size) {
        uint8_t* a = (uint8_t*)calloc(1, size);
        uint8_t* b = (uint8_t*)calloc(1, size);
        float test[32 * 4];
        for (int i = 0; i < vec4s * 4; i++) {
            test[i] = (float)(i + 1);
        }
        sceGxmSetUniformDataF(a, p, 0, (unsigned)vec4s * 4, test);
        memcpy(b + u->off, test, bytes);
        u->direct = memcmp(a, b, size) == 0;
        free(a);
        free(b);
    }
    if (!u->direct) {
        port_log("[gfx] uniform %s: not a plain float4[%d] layout; written through sceGxmSetUniformDataF", name, vec4s);
    }
}

// One float4 of an array uniform.
static void UWriteAt(void* block, const UParam* u, int index, const float* data) {
    if (!u->p || index >= u->vec4s) {
        return;
    }
    if (u->direct) {
        memcpy((uint8_t*)block + u->off + index * 16, data, 16);
    } else {
        sceGxmSetUniformDataF(block, u->p, (unsigned)index * 4, 4, data);
    }
}

static void UWrite(void* block, const UParam* u, const float* data) {
    if (!u->p) {
        return;
    }
    if (u->direct) {
        memcpy((uint8_t*)block + u->off, data, (size_t)u->vec4s * 16);
    } else {
        sceGxmSetUniformDataF(block, u->p, 0, (unsigned)u->vec4s * 4, data);
    }
}

// --- The uber vertex program -------------------------------------------------------------------
enum {
    V_MV, V_PROJ, V_TEXMTX, V_CHANCFG, V_CHANMASK, V_CHANAMB, V_CHANMAT, V_LPOS, V_LDIR, V_LA, V_LK, V_LCOL,
    V_COUNT
};
static const char* s_vNames[V_COUNT] = {"uMV", "uProj", "uTexMtx", "uChanCfg", "uChanMask", "uChanAmb",
                                        "uChanMat", "uLightPos", "uLightDir", "uLightA", "uLightK", "uLightCol"};
static const int s_vVec4s[V_COUNT] = {3, 4, 4, 4, 8, 4, 4, 8, 8, 8, 8, 8};

// A vertex program: the uber program (any lighting state, uniform branches) or one specialised
// for one lighting setup (VKey). Each has its own uniform layout and its own copy of the inputs
// its default uniform block was last built from: only the parts whose inputs changed are
// rebuilt, and an unchanged block is not uploaded again within a frame.
typedef struct VChanKey {
    uint8_t en, amb, mat, fn, mask; // enable, ambSrc, matSrc, attnFn (0-2), lightMask; 0 when unused
} VChanKey;
typedef struct VKey {
    VChanKey c[4];
} VKey;

typedef struct VProg {
    SceGxmProgram* gxp;
    SceGxmShaderPatcherId id;
    SceGxmVertexProgram* vp[2]; // 16-bit, 32-bit indices
    // The same program with the position (and normal) from a second stream (gfx_mesh_stream):
    // [32-bit indices][normal from it too].
    SceGxmVertexProgram* vpSplit[2][2];
    UParam u[V_COUNT];
    unsigned ubSize;
    uint8_t* ub; // being built
    void* ubGpu;
    unsigned ubFrame;
    struct {
        float mv[12], proj[16], tex[2][8];
        GfxChannel chans[4];
        GfxLight lights[8];
    } in;
    int inValid;
} VProg;

static VProg g_uber;
#define MAX_VPROGS 48
static struct {
    VKey key;
    VProg* prog; // g_uber when the specialised one failed
} g_vprogs[MAX_VPROGS];
static int g_numVProgs, g_lastVProg = -1;
static int g_vspec = -1; // PORT_VSPEC=0: the uber program only

// GX lighting per vertex, as gfx_gl.c's Lit(): per channel (COLOR0, COLOR1, ALPHA0, ALPHA1)
// uChanCfg = (enable, ambSrc, matSrc, attnFn), uChanMask[2c], [2c+1] = the light mask as 0/1 for
// lights 0-3 / 4-7. The 8 light terms are written out (no loop or dynamic indexing for the Cg
// compiler to get wrong); each is skipped by a uniform branch when its mask bit is clear.
//
// This generic program draws any lighting state (PORT_VSPEC=0 uses it for everything); draws use
// the program specialised for their lighting state (BuildVertexSource, GetVProg) instead: the
// branches and the unused channels and lights cost the GPU a lot of vertex time.
static void BuildGenericVertexSource(char* out, size_t size) {
    size_t n = 0;
#define PUT(...) n += (size_t)snprintf(out + n, n < size ? size - n : 0, __VA_ARGS__)
    PUT("uniform float4 uMV[3];\n"
        "uniform float4 uProj[4];\n"
        "uniform float4 uTexMtx[4];\n"
        "uniform float4 uChanCfg[4];\n"
        "uniform float4 uChanMask[8];\n"
        "uniform float4 uChanAmb[4];\n"
        "uniform float4 uChanMat[4];\n"
        "uniform float4 uLightPos[8];\n"
        "uniform float4 uLightDir[8];\n"
        "uniform float4 uLightA[8];\n"
        "uniform float4 uLightK[8];\n"
        "uniform float4 uLightCol[8];\n"
        // attn * diffuse for one light (GX_DF_CLAMP; GX_AF_SPEC has no diffuse term)
        "float LightTerm(float fn, float3 lp, float3 ld, float3 la, float3 lk, float3 p, float3 n)\n"
        "{\n"
        "    float r;\n"
        "    if (fn == 0.0) {\n" // GX_AF_SPEC
        "        float3 l = normalize(lp);\n"
        "        float a = dot(n, l) >= 0.0 ? max(0.0, dot(n, ld)) : 0.0;\n"
        "        float3 aa = float3(1.0, a, a * a);\n"
        "        r = max(0.0, dot(la, aa)) / dot(lk, aa);\n"
        "    } else if (fn == 1.0) {\n" // GX_AF_SPOT
        "        float3 l = lp - p;\n"
        "        float d2 = dot(l, l);\n"
        "        float d = sqrt(d2);\n"
        "        l = l / d;\n"
        "        float a = max(0.0, dot(l, ld));\n"
        "        r = max(0.0, la.x + la.y * a + la.z * a * a) / dot(lk, float3(1.0, d, d2));\n"
        "        r = r * max(0.0, dot(l, n));\n"
        "    } else {\n" // GX_AF_NONE
        "        float3 l = normalize(lp - p);\n"
        "        r = max(0.0, dot(l, n));\n"
        "    }\n"
        "    return r;\n"
        "}\n"
        "float4 Lit(float4 cfg, float4 m0, float4 m1, float4 amb, float4 matc, float4 vcol, float3 p, float3 n)\n"
        "{\n"
        "    float4 mat = cfg.z != 0.0 ? vcol : matc;\n"
        "    float4 r = mat;\n"
        "    if (cfg.x != 0.0) {\n"
        "        float4 acc = cfg.y != 0.0 ? vcol : amb;\n"
        "        float fn = cfg.w;\n");
    static const char comp[4] = {'x', 'y', 'z', 'w'};
    for (int i = 0; i < 8; i++) {
        PUT("        if (m%d.%c != 0.0) acc += LightTerm(fn, uLightPos[%d].xyz, uLightDir[%d].xyz, uLightA[%d].xyz, "
            "uLightK[%d].xyz, p, n) * uLightCol[%d];\n",
            i >> 2, comp[i & 3], i, i, i, i, i);
    }
    PUT("        r = mat * saturate(acc);\n"
        "    }\n"
        "    return r;\n"
        "}\n"
        "void main(float3 aPos, float3 aNrm, float4 aCol, float2 aUV0, float2 aUV1,\n"
        "          out float4 oPos : POSITION, out float4 vTex : TEXCOORD0, out float4 vCol0 : TEXCOORD1,\n"
        "          out float4 vCol1 : TEXCOORD2, out float vEyeZ : TEXCOORD3, out float oPsize : PSIZE)\n"
        "{\n"
        "    float4 p4 = float4(aPos, 1.0);\n"
        "    float3 p = float3(dot(uMV[0], p4), dot(uMV[1], p4), dot(uMV[2], p4));\n"
        "    float3 n = normalize(float3(dot(uMV[0].xyz, aNrm), dot(uMV[1].xyz, aNrm), dot(uMV[2].xyz, aNrm)) + 1e-12);\n"
        "    float4 pe = float4(p, 1.0);\n"
        "    float4 clip = float4(dot(uProj[0], pe), dot(uProj[1], pe), dot(uProj[2], pe), dot(uProj[3], pe));\n"
        // GX clip depth [-w, 0] -> GXM [0, w]
        "    clip.z = clip.z + clip.w;\n"
        "    oPos = clip;\n"
        "    vEyeZ = -p.z;\n"
        "    float4 c0 = Lit(uChanCfg[0], uChanMask[0], uChanMask[1], uChanAmb[0], uChanMat[0], aCol, p, n);\n"
        "    float4 a0 = Lit(uChanCfg[2], uChanMask[4], uChanMask[5], uChanAmb[2], uChanMat[2], aCol, p, n);\n"
        "    float4 c1 = Lit(uChanCfg[1], uChanMask[2], uChanMask[3], uChanAmb[1], uChanMat[1], aCol, p, n);\n"
        "    float4 a1 = Lit(uChanCfg[3], uChanMask[6], uChanMask[7], uChanAmb[3], uChanMat[3], aCol, p, n);\n"
        "    vCol0 = float4(c0.rgb, a0.a);\n"
        "    vCol1 = float4(c1.rgb, a1.a);\n"
        "    float4 s0 = float4(aUV0, 1.0, 1.0);\n"
        "    float4 s1 = float4(aUV1, 1.0, 1.0);\n"
        "    vTex = float4(dot(uTexMtx[0], s0), dot(uTexMtx[1], s0), dot(uTexMtx[2], s1), dot(uTexMtx[3], s1));\n"
        "    oPsize = 1.0;\n"
        "}\n");
#undef PUT
    if (n >= size) {
        port_fatal("[gfx] vertex shader source buffer too small");
    }
}

// The specialised program for one lighting setup: the generic program's arithmetic with the
// lighting state as constants (no branches, only the lights in the masks, no normal when nothing
// is lit). Same uniforms (those it does not read are optimised out) and the same outputs, so the
// fragment programs patched against the generic one fit it too.
static void BuildVertexSource(char* out, size_t size, const VKey* key) {
    size_t n = 0;
#define PUT(...) n += (size_t)snprintf(out + n, n < size ? size - n : 0, __VA_ARGS__)
    PUT("uniform float4 uMV[3];\n"
        "uniform float4 uProj[4];\n"
        "uniform float4 uTexMtx[4];\n"
        "uniform float4 uChanAmb[4];\n"
        "uniform float4 uChanMat[4];\n"
        "uniform float4 uLightPos[8];\n"
        "uniform float4 uLightDir[8];\n"
        "uniform float4 uLightA[8];\n"
        "uniform float4 uLightK[8];\n"
        "uniform float4 uLightCol[8];\n"
        "float LightSpec(float3 lp, float3 ld, float3 la, float3 lk, float3 p, float3 n)\n"
        "{\n"
        "    float3 l = normalize(lp);\n"
        "    float a = dot(n, l) >= 0.0 ? max(0.0, dot(n, ld)) : 0.0;\n"
        "    float3 aa = float3(1.0, a, a * a);\n"
        "    return max(0.0, dot(la, aa)) / dot(lk, aa);\n"
        "}\n"
        "float LightSpot(float3 lp, float3 ld, float3 la, float3 lk, float3 p, float3 n)\n"
        "{\n"
        "    float3 l = lp - p;\n"
        "    float d2 = dot(l, l);\n"
        "    float d = sqrt(d2);\n"
        "    l = l / d;\n"
        "    float a = max(0.0, dot(l, ld));\n"
        "    float r = max(0.0, la.x + la.y * a + la.z * a * a) / dot(lk, float3(1.0, d, d2));\n"
        "    return r * max(0.0, dot(l, n));\n"
        "}\n"
        "float LightNone(float3 lp, float3 ld, float3 la, float3 lk, float3 p, float3 n)\n"
        "{\n"
        "    float3 l = normalize(lp - p);\n"
        "    return max(0.0, dot(l, n));\n"
        "}\n"
        "void main(float3 aPos, float3 aNrm, float4 aCol, float2 aUV0, float2 aUV1,\n"
        "          out float4 oPos : POSITION, out float4 vTex : TEXCOORD0, out float4 vCol0 : TEXCOORD1,\n"
        "          out float4 vCol1 : TEXCOORD2, out float vEyeZ : TEXCOORD3, out float oPsize : PSIZE)\n"
        "{\n"
        "    float4 p4 = float4(aPos, 1.0);\n"
        "    float3 p = float3(dot(uMV[0], p4), dot(uMV[1], p4), dot(uMV[2], p4));\n");
    int lit = 0;
    for (int c = 0; c < 4; c++) {
        lit |= key->c[c].en;
    }
    if (lit) {
        PUT("    float3 n = normalize(float3(dot(uMV[0].xyz, aNrm), dot(uMV[1].xyz, aNrm), dot(uMV[2].xyz, aNrm)) + "
            "1e-12);\n");
    }
    PUT("    float4 pe = float4(p, 1.0);\n"
        "    float4 clip = float4(dot(uProj[0], pe), dot(uProj[1], pe), dot(uProj[2], pe), dot(uProj[3], pe));\n"
        "    clip.z = clip.z + clip.w;\n"
        "    oPos = clip;\n"
        "    vEyeZ = -p.z;\n");
    static const char* fns[3] = {"LightSpec", "LightSpot", "LightNone"};
    for (int c = 0; c < 4; c++) {
        const VChanKey* k = &key->c[c];
        char mat[24];
        if (k->mat) {
            snprintf(mat, sizeof(mat), "aCol");
        } else {
            snprintf(mat, sizeof(mat), "uChanMat[%d]", c);
        }
        if (!k->en) {
            PUT("    float4 ch%d = %s;\n", c, mat);
            continue;
        }
        if (k->amb) {
            PUT("    float4 acc%d = aCol;\n", c);
        } else {
            PUT("    float4 acc%d = uChanAmb[%d];\n", c, c);
        }
        for (int i = 0; i < 8; i++) {
            if (k->mask >> i & 1) {
                PUT("    acc%d += %s(uLightPos[%d].xyz, uLightDir[%d].xyz, uLightA[%d].xyz, uLightK[%d].xyz, p, n) * "
                    "uLightCol[%d];\n",
                    c, fns[k->fn], i, i, i, i, i);
            }
        }
        PUT("    float4 ch%d = %s * saturate(acc%d);\n", c, mat, c);
    }
    PUT("    vCol0 = float4(ch0.rgb, ch2.a);\n"
        "    vCol1 = float4(ch1.rgb, ch3.a);\n"
        "    float4 s0 = float4(aUV0, 1.0, 1.0);\n"
        "    float4 s1 = float4(aUV1, 1.0, 1.0);\n"
        "    vTex = float4(dot(uTexMtx[0], s0), dot(uTexMtx[1], s0), dot(uTexMtx[2], s1), dot(uTexMtx[3], s1));\n"
        "    oPsize = 1.0;\n"
        "}\n");
#undef PUT
    if (n >= size) {
        port_fatal("[gfx] vertex shader source buffer too small");
    }
}

// split: 0 one stream of GfxVertex; 1 the position from stream 1 (3 floats per vertex); 2 the
// position and normal from stream 1 (6 floats).
static SceGxmVertexProgram* PatchVp(VProg* v, int idx32, int split) {
    static const struct {
        const char* name;
        unsigned offset;
        SceGxmAttributeFormat fmt;
        int comps;
    } attrs[5] = {
        {"aPos", offsetof(GfxVertex, pos), SCE_GXM_ATTRIBUTE_FORMAT_F32, 3},
        {"aNrm", offsetof(GfxVertex, nrm), SCE_GXM_ATTRIBUTE_FORMAT_F32, 3},
        {"aCol", offsetof(GfxVertex, colour), SCE_GXM_ATTRIBUTE_FORMAT_U8N, 4},
        {"aUV0", offsetof(GfxVertex, uv[0]), SCE_GXM_ATTRIBUTE_FORMAT_F32, 2},
        {"aUV1", offsetof(GfxVertex, uv[1]), SCE_GXM_ATTRIBUTE_FORMAT_F32, 2},
    };
    SceGxmVertexAttribute at[5];
    int na = 0;
    for (int i = 0; i < 5; i++) {
        const SceGxmProgramParameter* p = sceGxmProgramFindParameterByName(v->gxp, attrs[i].name);
        if (!p) {
            continue; // unused by the program
        }
        int fromSplit = split && (i == 0 || (i == 1 && split == 2));
        at[na].streamIndex = fromSplit ? 1 : 0;
        at[na].offset = (uint16_t)(fromSplit ? i * 12 : attrs[i].offset);
        at[na].format = (uint8_t)attrs[i].fmt;
        at[na].componentCount = (uint8_t)attrs[i].comps;
        at[na].regIndex = (uint16_t)sceGxmProgramParameterGetResourceIndex(p);
        na++;
    }
    SceGxmVertexStream st[2];
    st[0].stride = sizeof(GfxVertex);
    st[0].indexSource = idx32 ? SCE_GXM_INDEX_SOURCE_INDEX_32BIT : SCE_GXM_INDEX_SOURCE_INDEX_16BIT;
    st[1].stride = (uint16_t)(split == 2 ? 24 : 12);
    st[1].indexSource = st[0].indexSource;
    SceGxmVertexProgram* vp = NULL;
    int r = sceGxmShaderPatcherCreateVertexProgram(g_patcher, v->id, at, (unsigned)na, st, split ? 2 : 1, &vp);
    if (r < 0) {
        FatalInit("vertex program patch", r);
        return NULL;
    }
    return vp;
}

// Compiles (or loads), registers and patches a vertex program from its source. 0 on failure.
static int InitVProg(VProg* v, const char* src, const char* what) {
    memset(v, 0, sizeof(*v));
    v->gxp = LoadProgram(src, 0, what);
    if (!v->gxp || !Register(v->gxp, &v->id, what)) {
        return 0;
    }
    v->vp[0] = PatchVp(v, 0, 0);
    v->vp[1] = PatchVp(v, 1, 0);
    if (!v->vp[0] || !v->vp[1]) {
        return 0;
    }
    for (int i = 0; i < 4; i++) {
        v->vpSplit[i >> 1][i & 1] = PatchVp(v, i >> 1, 1 + (i & 1));
        if (!v->vpSplit[i >> 1][i & 1]) {
            return 0;
        }
    }
    for (int i = 0; i < V_COUNT; i++) {
        UInit(&v->u[i], v->gxp, s_vNames[i], s_vVec4s[i]);
    }
    v->ubSize = sceGxmProgramGetDefaultUniformBufferSize(v->gxp);
    v->ub = (uint8_t*)calloc(1, v->ubSize + 16);
    port_log("[gfx] %s: %u bytes, uniforms %u bytes", what, sceGxmProgramGetSize(v->gxp), v->ubSize);
    return 1;
}

static int InitUberProgram(void) {
    char* src = (char*)malloc(24 * 1024);
    BuildGenericVertexSource(src, 24 * 1024);
    // Not cached yet (the first start, or a new build): compiling it takes ~18 s with nothing on
    // screen, so say so. The notice goes into display buffer 0, cleared again afterwards.
    int notice = !ProgramCached(src, 0);
    if (notice) {
        vita_notice(g_dispMem[0], "Preparing graphics",
                    "Setting up the graphics for the first start.\n\n"
                    "This takes about 20 seconds and only happens once.");
    }
    int ok = InitVProg(&g_uber, src, "the GX vertex program");
    if (notice) {
        memset(g_dispMem[0], 0, 4u * DISP_STRIDE * DISP_H);
    }
    free(src);
    return ok;
}

// The vertex program for a draw's lighting state.
static VProg* GetVProg(const GfxState* s) {
    if (g_vspec < 0) {
        const char* e = getenv("PORT_VSPEC");
        g_vspec = !(e && *e == '0');
    }
    if (!g_vspec) {
        return &g_uber;
    }
    VKey key;
    memset(&key, 0, sizeof(key));
    for (int c = 0; c < 4; c++) {
        const GfxChannel* ch = &s->chans[c];
        key.c[c].mat = ch->matSrc != 0;
        if (ch->enable) {
            key.c[c].en = 1;
            key.c[c].amb = ch->ambSrc != 0;
            key.c[c].fn = ch->attnFn < 2 ? ch->attnFn : 2;
            key.c[c].mask = ch->lightMask;
        }
    }
    if (g_lastVProg >= 0 && memcmp(&g_vprogs[g_lastVProg].key, &key, sizeof(key)) == 0) {
        return g_vprogs[g_lastVProg].prog;
    }
    for (int i = 0; i < g_numVProgs; i++) {
        if (memcmp(&g_vprogs[i].key, &key, sizeof(key)) == 0) {
            g_lastVProg = i;
            return g_vprogs[i].prog;
        }
    }
    if (g_numVProgs == MAX_VPROGS) {
        return &g_uber;
    }
    char what[48];
    snprintf(what, sizeof(what), "vertex program %d", g_numVProgs);
    VProg* v = (VProg*)calloc(1, sizeof(VProg));
    char* src = (char*)malloc(16 * 1024);
    BuildVertexSource(src, 16 * 1024, &key);
    if (!InitVProg(v, src, what)) {
        port_log("[gfx] %s unusable: the generic program draws that lighting setup", what);
        free(v);
        v = &g_uber;
    }
    free(src);
    g_vprogs[g_numVProgs].key = key;
    g_vprogs[g_numVProgs].prog = v;
    g_lastVProg = g_numVProgs++;
    return v;
}

// --- Simple programs: clears, the scissor mask, the movie blit -------------------------------
// Vertex: aPos (clip x, y, z with w = 1), aCol (float4), aUV. No uniforms.
typedef struct SimpleVertex {
    float pos[3];
    float col[4];
    float uv[2];
} SimpleVertex;

static const char s_simpleVs[] =
    "void main(float3 aPos, float4 aCol, float2 aUV, out float4 oPos : POSITION, out float4 vCol : TEXCOORD0,\n"
    "          out float2 vUV : TEXCOORD1)\n"
    "{\n"
    "    oPos = float4(aPos, 1.0);\n"
    "    vCol = aCol;\n"
    "    vUV = aUV;\n"
    "}\n";
static const char s_colourFs[] = "float4 main(float4 vCol : TEXCOORD0) : COLOR\n{\n    return vCol;\n}\n";
static const char s_texFs[] =
    "uniform sampler2D uTex : TEXUNIT0;\n"
    "float4 main(float2 vUV : TEXCOORD1) : COLOR\n{\n    return tex2D(uTex, vUV);\n}\n";

static SceGxmProgram *g_simpleGxp, *g_colourGxp, *g_texGxp;
static SceGxmShaderPatcherId g_simpleId, g_colourId, g_texId;
static SceGxmVertexProgram* g_simpleVp;
static SceGxmFragmentProgram *g_colourFp, *g_texFp, *g_maskFp;
static int g_texFpSampler;

static int InitSimplePrograms(void) {
    g_simpleGxp = LoadProgram(s_simpleVs, 0, "the quad vertex program");
    g_colourGxp = LoadProgram(s_colourFs, 1, "the clear program");
    g_texGxp = LoadProgram(s_texFs, 1, "the blit program");
    if (!g_simpleGxp || !g_colourGxp || !g_texGxp) {
        return 0;
    }
    if (!Register(g_simpleGxp, &g_simpleId, "quad vp") || !Register(g_colourGxp, &g_colourId, "clear fp") ||
        !Register(g_texGxp, &g_texId, "blit fp")) {
        return 0;
    }
    static const struct {
        const char* name;
        unsigned offset;
        int comps;
    } attrs[3] = {
        {"aPos", offsetof(SimpleVertex, pos), 3},
        {"aCol", offsetof(SimpleVertex, col), 4},
        {"aUV", offsetof(SimpleVertex, uv), 2},
    };
    SceGxmVertexAttribute at[3];
    int na = 0;
    for (int i = 0; i < 3; i++) {
        const SceGxmProgramParameter* p = sceGxmProgramFindParameterByName(g_simpleGxp, attrs[i].name);
        if (!p) {
            continue;
        }
        at[na].streamIndex = 0;
        at[na].offset = (uint16_t)attrs[i].offset;
        at[na].format = SCE_GXM_ATTRIBUTE_FORMAT_F32;
        at[na].componentCount = (uint8_t)attrs[i].comps;
        at[na].regIndex = (uint16_t)sceGxmProgramParameterGetResourceIndex(p);
        na++;
    }
    SceGxmVertexStream st;
    st.stride = sizeof(SimpleVertex);
    st.indexSource = SCE_GXM_INDEX_SOURCE_INDEX_16BIT;
    int r = sceGxmShaderPatcherCreateVertexProgram(g_patcher, g_simpleId, at, (unsigned)na, &st, 1, &g_simpleVp);
    if (r < 0) {
        FatalInit("quad vertex program patch", r);
        return 0;
    }
    r = sceGxmShaderPatcherCreateFragmentProgram(g_patcher, g_colourId, SCE_GXM_OUTPUT_REGISTER_FORMAT_UCHAR4,
                                                 SCE_GXM_MULTISAMPLE_NONE, NULL, g_simpleGxp, &g_colourFp);
    if (r < 0) {
        FatalInit("clear fragment program patch", r);
        return 0;
    }
    r = sceGxmShaderPatcherCreateFragmentProgram(g_patcher, g_texId, SCE_GXM_OUTPUT_REGISTER_FORMAT_UCHAR4,
                                                 SCE_GXM_MULTISAMPLE_NONE, NULL, g_simpleGxp, &g_texFp);
    if (r < 0) {
        FatalInit("blit fragment program patch", r);
        return 0;
    }
    r = sceGxmShaderPatcherCreateMaskUpdateFragmentProgram(g_patcher, &g_maskFp);
    if (r < 0) {
        FatalInit("mask update fragment program", r);
        return 0;
    }
    const SceGxmProgramParameter* s = sceGxmProgramFindParameterByName(g_texGxp, "uTex");
    g_texFpSampler = s ? (int)sceGxmProgramParameterGetResourceIndex(s) : 0;
    return 1;
}

// --- TEV fragment programs ---------------------------------------------------------------------
enum { F_TEVREG, F_ALPHAREF, F_FOGCOL, F_FOGRANGE, F_COUNT };
static const char* s_fNames[F_COUNT] = {"uTevReg", "uAlphaRef", "uFogCol", "uFogRange"};
static const int s_fVec4s[F_COUNT] = {4, 1, 1, 1};

typedef struct FpVariant {
    uint32_t key; // bit 31: has blend info; low 32 bits: the SceGxmBlendInfo bytes (24 used + mask)
    uint32_t blend;
    SceGxmFragmentProgram* fp;
} FpVariant;

typedef struct TevProg {
    GfxTevKey key;
    SceGxmProgram* gxp;
    SceGxmShaderPatcherId id;
    UParam u[F_COUNT];
    unsigned ubSize;
    int sampler[2]; // resource index for GX tex map 0 / 1, -1 when unused
    FpVariant* var;
    int nVar, capVar;
    uint8_t* ub;     // being built
    uint8_t* ubLast; // what ubGpu holds
    void* ubGpu;
    unsigned ubFrame;
} TevProg;

#define MAX_PROGRAMS 256
static TevProg g_progs[MAX_PROGRAMS];
static int g_numProgs;
static TevProg* g_lastProg;

static const char* CgColorArg(int a) {
    static const char* names[16] = {
        "prev.rgb", "prev.aaa", "c0.rgb", "c0.aaa", "c1.rgb", "c1.aaa", "c2.rgb", "c2.aaa",
        "tex.rgb", "tex.aaa", "ras.rgb", "ras.aaa", "T3(1.0, 1.0, 1.0)", "T3(0.5, 0.5, 0.5)",
        "T3(1.0, 1.0, 1.0)", "T3(0.0, 0.0, 0.0)",
    };
    return names[a & 15];
}

static const char* CgAlphaArg(int a) {
    static const char* names[8] = {"prev.a", "c0.a", "c1.a", "c2.a", "tex.a", "ras.a", "T1(1.0)", "T1(0.0)"};
    return names[a & 7];
}

static const char* CgScale(int s) {
    static const char* names[4] = {"T1(1.0)", "T1(2.0)", "T1(4.0)", "T1(0.5)"};
    return names[s & 3];
}

// gfx_gl.c's AppendStage in Cg. The compares use a half-step tolerance (the values are 8-bit), the
// same results as GL's exact compares on x/255 values.
static void AppendStage(char* fs, size_t size, const GfxTevStage* st, int index) {
    char buf[1600];
    const char* tex = "T4(1.0, 1.0, 1.0, 1.0)";
    if (st->texMap != 0xFF) {
        tex = st->texMap == 0 ? (st->texCoord == 1 ? "tex2D(uTex0, vTex.zw)" : "tex2D(uTex0, vTex.xy)")
                              : (st->texCoord == 0 ? "tex2D(uTex1, vTex.xy)" : "tex2D(uTex1, vTex.zw)");
    }
    const char* ras = st->channel == 5 ? "vCol1" : st->channel == 4 ? "vCol0" : "T4(0.0, 0.0, 0.0, 0.0)";
    char colour[400], alpha[400];
    const char *a = CgColorArg(st->colorIn[0]), *b = CgColorArg(st->colorIn[1]), *c = CgColorArg(st->colorIn[2]),
               *d = CgColorArg(st->colorIn[3]);
    if (st->colorOp <= 1) {
        snprintf(colour, sizeof(colour), "saturate((%s %s lerp(%s, %s, %s)) * %s)", d, st->colorOp ? "-" : "+", a, b, c,
                 CgScale(st->colorScale));
    } else if (st->colorOp == 15) { // GX_TEV_COMP_RGB8_EQ
        snprintf(colour, sizeof(colour), "saturate(%s + %s * (T3(1.0, 1.0, 1.0) - step(T3(0.002, 0.002, 0.002), abs(%s - %s))))", d, c, a, b);
    } else { // the other compares, as GX_TEV_COMP_RGB8_GT
        snprintf(colour, sizeof(colour), "saturate(%s + %s * step(%s + T3(0.002, 0.002, 0.002), %s))", d, c, b, a);
    }
    const char *aa = CgAlphaArg(st->alphaIn[0]), *ab = CgAlphaArg(st->alphaIn[1]), *ac = CgAlphaArg(st->alphaIn[2]),
               *ad = CgAlphaArg(st->alphaIn[3]);
    if (st->alphaOp <= 1) {
        snprintf(alpha, sizeof(alpha), "saturate((%s %s lerp(%s, %s, %s)) * %s)", ad, st->alphaOp ? "-" : "+", aa, ab,
                 ac, CgScale(st->alphaScale));
    } else if (st->alphaOp == 15) { // GX_TEV_COMP_A8_EQ
        snprintf(alpha, sizeof(alpha), "saturate(%s + (abs(%s - %s) < T1(0.002) ? %s : T1(0.0)))", ad, aa, ab, ac);
    } else { // GX_TEV_COMP_A8_GT and the rest
        snprintf(alpha, sizeof(alpha), "saturate(%s + (%s > %s + T1(0.002) ? %s : T1(0.0)))", ad, aa, ab, ac);
    }
    snprintf(buf, sizeof(buf),
             "    // stage %d\n"
             "    tex = %s;\n"
             "    ras = %s;\n"
             "    prev = T4(%s, %s);\n",
             index, tex, ras, colour, alpha);
    strncat(fs, buf, size - strlen(fs) - 1);
}

// The Vita program key's pad byte (Apply sets it; the shared key leaves it 0): bit 0 the TEV in
// half precision (the values are 8-bit; texture coordinates and fog stay float), bits 1-3 the
// alpha compare when it is one of LESS/LEQUAL/GREATER/GEQUAL (one compare against a threshold
// in uAlphaRef.x, see AlphaThreshold), else 0 (the general three-way test).
#define KEY_HALF 1
#define KEY_AFUNC(pad) (((pad) >> 1) & 7)

static void BuildFragmentSource(const GfxTevKey* key, char* fs, size_t size) {
    int half = key->pad & KEY_HALF;
    snprintf(fs, size,
             "%s"
             "uniform sampler2D uTex0 : TEXUNIT0;\n"
             "uniform sampler2D uTex1 : TEXUNIT1;\n"
             "uniform float4 uTevReg[4];\n"
             "uniform float4 uAlphaRef;\n" // ref, pass if less, if equal, if greater
             "uniform float4 uFogCol;\n"
             "uniform float4 uFogRange;\n"
             "float4 main(float4 vTex : TEXCOORD0, T4 vCol0 : TEXCOORD1, T4 vCol1 : TEXCOORD2,\n"
             "            float vEyeZ : TEXCOORD3) : COLOR\n"
             "{\n"
             "    T4 prev = uTevReg[0];\n"
             "    T4 c0 = uTevReg[1];\n"
             "    T4 c1 = uTevReg[2];\n"
             "    T4 c2 = uTevReg[3];\n"
             "    T4 tex;\n"
             "    T4 ras;\n",
             half ? "#define T1 half\n#define T3 half3\n#define T4 half4\n" : "#define T1 float\n#define T3 float3\n#define T4 float4\n");
    for (int i = 0; i < key->numStages && i < 3; i++) {
        AppendStage(fs, size, &key->stages[i], i);
    }
    if (key->alphaTest) {
        int f = KEY_AFUNC(key->pad);
        if (f == 1 || f == 3) { // LESS / LEQUAL: pass below the threshold
            strncat(fs, "    if ((float)prev.a >= uAlphaRef.x) discard;\n", size - strlen(fs) - 1);
        } else if (f == 4 || f == 6) { // GREATER / GEQUAL: pass at or above it
            strncat(fs, "    if ((float)prev.a < uAlphaRef.x) discard;\n", size - strlen(fs) - 1);
        } else {
            strncat(fs,
                    "    float ta = floor((float)prev.a * 255.0 + 0.5);\n"
                    "    float tp = (ta < uAlphaRef.x ? uAlphaRef.y : 0.0) + (ta == uAlphaRef.x ? uAlphaRef.z : 0.0) +\n"
                    "               (ta > uAlphaRef.x ? uAlphaRef.w : 0.0);\n"
                    "    if (tp < 0.5) discard;\n",
                    size - strlen(fs) - 1);
        }
    }
    if (key->fog) {
        strncat(fs,
                "    float f = saturate((vEyeZ - uFogRange.x) / max(uFogRange.y - uFogRange.x, 1e-4));\n"
                "    prev.rgb = lerp((float3)prev.rgb, uFogCol.rgb, f);\n",
                size - strlen(fs) - 1);
    }
    strncat(fs, "    return prev;\n}\n", size - strlen(fs) - 1);
}

// The single-compare alpha tests' threshold on the 0-1 alpha: the 8-bit test "round(a * 255)
// <op> ref" is "a <op'> (ref +- 0.5) / 255" (8-bit alphas sit at least half a step from it).
static float AlphaThreshold(int func, int ref) {
    float r = (float)ref;
    switch (func) {
    case 1: return (r - 0.5f) / 255.0f; // LESS: pass a < this
    case 3: return (r + 0.5f) / 255.0f; // LEQUAL: pass a < this
    case 4: return (r + 0.5f) / 255.0f; // GREATER: pass a >= this
    default: return (r - 0.5f) / 255.0f; // GEQUAL: pass a >= this
    }
}

static TevProg* GetTevProg(const GfxTevKey* key) {
    if (g_lastProg && memcmp(&g_lastProg->key, key, sizeof(*key)) == 0) {
        return g_lastProg;
    }
    for (int i = 0; i < g_numProgs; i++) {
        if (memcmp(&g_progs[i].key, key, sizeof(*key)) == 0) {
            return g_lastProg = &g_progs[i];
        }
    }
    if (g_numProgs == MAX_PROGRAMS) {
        port_fatal("[gfx] more than %d TEV setups", MAX_PROGRAMS);
    }
    TevProg* p = &g_progs[g_numProgs];
    memset(p, 0, sizeof(*p));
    p->key = *key;
    char hex[sizeof(*key) * 2 + 1];
    for (size_t i = 0; i < sizeof(*key); i++) {
        snprintf(hex + i * 2, 3, "%02X", ((const uint8_t*)key)[i]);
    }
    port_log("[gfx] program %d: %s", g_numProgs, hex);
    char* fs = (char*)malloc(8192);
    BuildFragmentSource(key, fs, 8192);
    char what[48];
    snprintf(what, sizeof(what), "TEV program %d", g_numProgs);
    p->gxp = LoadProgram(fs, 1, what);
    free(fs);
    if (!p->gxp || !Register(p->gxp, &p->id, what)) {
        port_fatal("[gfx] %s (%s) unusable", what, hex);
    }
    for (int i = 0; i < F_COUNT; i++) {
        UInit(&p->u[i], p->gxp, s_fNames[i], s_fVec4s[i]);
    }
    for (int m = 0; m < 2; m++) {
        const SceGxmProgramParameter* s = sceGxmProgramFindParameterByName(p->gxp, m ? "uTex1" : "uTex0");
        p->sampler[m] = s && sceGxmProgramParameterGetCategory(s) == SCE_GXM_PARAMETER_CATEGORY_SAMPLER
                            ? (int)sceGxmProgramParameterGetResourceIndex(s)
                            : -1;
    }
    p->ubSize = sceGxmProgramGetDefaultUniformBufferSize(p->gxp);
    p->ub = (uint8_t*)calloc(1, p->ubSize + 16);
    p->ubLast = (uint8_t*)calloc(1, p->ubSize + 16);
    g_numProgs++;
    return g_lastProg = p;
}

static SceGxmFragmentProgram* GetVariant(TevProg* p, const SceGxmBlendInfo* blend) {
    uint32_t b = 0;
    if (blend) {
        memcpy(&b, blend, sizeof(*blend) < 4 ? sizeof(*blend) : 4);
    }
    uint32_t has = blend ? 1u : 0u;
    for (int i = 0; i < p->nVar; i++) {
        if (p->var[i].key == has && p->var[i].blend == b) {
            return p->var[i].fp;
        }
    }
    SceGxmFragmentProgram* fp = NULL;
    int r = sceGxmShaderPatcherCreateFragmentProgram(g_patcher, p->id, SCE_GXM_OUTPUT_REGISTER_FORMAT_UCHAR4,
                                                     SCE_GXM_MULTISAMPLE_NONE, blend, g_uber.gxp, &fp);
    if (r < 0) {
        port_log("[gfx] fragment program patch (blend %08X): 0x%08X", (unsigned)b, (unsigned)r);
        return NULL;
    }
    if (p->nVar == p->capVar) {
        p->capVar = p->capVar ? p->capVar * 2 : 8;
        p->var = (FpVariant*)realloc(p->var, sizeof(FpVariant) * p->capVar);
    }
    p->var[p->nVar].key = has;
    p->var[p->nVar].blend = b;
    p->var[p->nVar].fp = fp;
    p->nVar++;
    return fp;
}

// --- Textures ----------------------------------------------------------------------------------
// Linear layout: each level ALIGN(w, 8) texels per row, levels back to back (the layout the
// Journey backend and vitaGL use for uncompressed mip chains). Linear textures take mipmaps and
// repeat/mirror at power-of-two sizes; GameCube textures with mips or wrapping are powers of two
// anyway, so non-power-of-two textures get one level and clamp.
// TODO(perf): swizzle power-of-two textures once all levels are in (better texture cache use).
struct GfxTexture {
    SceGxmTexture gxm;
    void* data;
    uint32_t size;
    int width, height, levels, pot;
    int wrapS, wrapT, linear; // what gxm is set to (-1: not yet)
    int descOk;               // gxm is a valid descriptor (else sampled as the dummy)
    unsigned lastUse;         // the last frame that sampled it
    unsigned unset;           // levels never uploaded: zeroed when first sampled (TexZeroUnset)
    uint32_t levelOff[16];
};

static int IsPow2(int v) {
    return v > 0 && (v & (v - 1)) == 0;
}

static void TexInitDescriptor(GfxTexture* t) {
    int r = sceGxmTextureInitLinear(&t->gxm, t->data, SCE_GXM_TEXTURE_FORMAT_U8U8U8U8_ABGR, (unsigned)t->width,
                                    (unsigned)t->height, t->levels > 1 ? (unsigned)t->levels : 0);
    if (r < 0) {
        port_log("[gfx] texture %dx%d (%d levels): init 0x%08X", t->width, t->height, t->levels, (unsigned)r);
        // A failed init leaves the descriptor zeroed (calloc) or stale: sampling that would read
        // address 0 on the GPU. Retry with the base level only (its storage comes first), else
        // sample the dummy.
        if (t->levels > 1) {
            r = sceGxmTextureInitLinear(&t->gxm, t->data, SCE_GXM_TEXTURE_FORMAT_U8U8U8U8_ABGR, (unsigned)t->width,
                                        (unsigned)t->height, 0);
            if (r >= 0) {
                t->levels = 1;
            }
        }
    }
    t->descOk = r >= 0;
    t->wrapS = t->wrapT = t->linear = -1;
}

GfxTexture* gfx_texture_create(int width, int height, int levels, int format) {
    (void)format;
    if (width < 1 || height < 1 || width > 4096 || height > 4096) {
        port_log("[gfx] texture %dx%d: unsupported size", width, height);
        return NULL;
    }
    GfxTexture* t = (GfxTexture*)calloc(1, sizeof(GfxTexture));
    t->width = width;
    t->height = height;
    t->pot = IsPow2(width) && IsPow2(height);
    t->levels = levels < 1 ? 1 : levels > 13 ? 13 : levels;
    if (!t->pot && t->levels > 1) {
        port_log("[gfx] texture %dx%d: not a power of two, base level only (of %d)", width, height, t->levels);
        t->levels = 1;
    }
    uint32_t size = 0;
    for (int i = 0; i < t->levels; i++) {
        int w = width >> i, h = height >> i;
        w = w ? w : 1;
        h = h ? h : 1;
        t->levelOff[i] = size;
        size += (uint32_t)ALIGN(w, 8) * (uint32_t)h * 4;
    }
    t->size = size;
    if (!g_ok) {
        return t; // no GPU: an empty texture
    }
    t->data = GpuAllocAny(size, 256);
    if (!t->data) {
        return t; // sampled as the dummy
    }
    // Not zeroed here: the game uploads every level before the first draw, and the storage is
    // uncached GPU memory (zeroing a 1024x256 texture cost the main thread ~1.8 ms mid-race).
    t->unset = (1u << t->levels) - 1;
    TexInitDescriptor(t);
    return t;
}

// The GPU may still read the texture (an earlier frame in flight): new storage, the old one freed
// when that frame is done.
static void TexOrphan(GfxTexture* t) {
    void* d = GpuAllocAny(t->size, 256);
    if (!d) {
        return; // written in place: at worst a frame shows a half-updated texture
    }
    memcpy(d, t->data, t->size);
    GpuFreeLater(t->data);
    t->data = d;
    TexInitDescriptor(t);
    g_logOrphans++;
}

// Zeroes the levels of a sampled texture never uploaded (as the old create-time clear did).
static void TexZeroUnset(GfxTexture* t) {
    for (int i = 0; i < t->levels; i++) {
        if (t->unset >> i & 1) {
            uint32_t end = i + 1 < t->levels ? t->levelOff[i + 1] : t->size;
            memset((uint8_t*)t->data + t->levelOff[i], 0, end - t->levelOff[i]);
        }
    }
    t->unset = 0;
}

void gfx_texture_upload(GfxTexture* t, int level, const void* pixels) {
    if (!t || !t->data || !pixels) {
        return;
    }
    if (level < 0 || level >= t->levels) {
        static int warned;
        if (!warned++) {
            port_log("[gfx] texture %dx%d: upload of level %d (has %d)", t->width, t->height, level, t->levels);
        }
        return;
    }
    if (t->lastUse && (int)(FrameDone() - t->lastUse) < 0) {
        TexOrphan(t);
    }
    int w = t->width >> level, h = t->height >> level;
    w = w ? w : 1;
    h = h ? h : 1;
    t->unset &= ~(1u << level);
    uint8_t* dst = (uint8_t*)t->data + t->levelOff[level];
    const uint8_t* src = (const uint8_t*)pixels;
    size_t row = (size_t)w * 4, stride = (size_t)ALIGN(w, 8) * 4;
    for (int y = 0; y < h; y++) {
        memcpy(dst + y * stride, src + y * row, row);
    }
}

#if defined(__ARM_NEON) || defined(__ARM_NEON__)
#include <arm_neon.h>
#endif
// Copies to uncached GPU memory 64 bytes per store burst (n a multiple of 4).
static void CopyToGpu(void* dst, const void* src, size_t n) {
#if defined(__ARM_NEON) || defined(__ARM_NEON__)
    uint8_t* d = (uint8_t*)dst;
    const uint8_t* s = (const uint8_t*)src;
    for (; n >= 64; n -= 64, d += 64, s += 64) {
        uint8x16_t a = vld1q_u8(s), b = vld1q_u8(s + 16), c = vld1q_u8(s + 32), e = vld1q_u8(s + 48);
        vst1q_u8(d, a);
        vst1q_u8(d + 16, b);
        vst1q_u8(d + 32, c);
        vst1q_u8(d + 48, e);
    }
    memcpy(d, s, n);
#else
    memcpy(dst, src, n);
#endif
}

void gfx_texture_upload_rows(GfxTexture* t, int level, int y, int rows, const void* pixels) {
    if (!t || !t->data || !pixels || level < 0 || level >= t->levels) {
        return;
    }
    if (y == 0) {
        if (t->lastUse && (int)(FrameDone() - t->lastUse) < 0) {
            TexOrphan(t);
        }
        t->unset &= ~(1u << level);
    }
    int w = t->width >> level, h = t->height >> level;
    w = w ? w : 1;
    h = h ? h : 1;
    if (y < 0 || y + rows > h) {
        return;
    }
    uint8_t* dst = (uint8_t*)t->data + t->levelOff[level];
    const uint8_t* src = (const uint8_t*)pixels;
    size_t row = (size_t)w * 4, stride = (size_t)ALIGN(w, 8) * 4;
    if (row == stride) {
        CopyToGpu(dst + (size_t)y * stride, src, row * (size_t)rows);
        return;
    }
    for (int i = 0; i < rows; i++) {
        CopyToGpu(dst + (size_t)(y + i) * stride, src + (size_t)i * row, row);
    }
}

unsigned gfx_free_bytes(void) {
    return (unsigned)(g_heap[HEAP_VRAM].freeBytes + g_heap[HEAP_RAM].freeBytes + g_heap[HEAP_PHYCONT].freeBytes);
}

void gfx_texture_destroy(GfxTexture* t) {
    if (!t) {
        return;
    }
    GpuFreeLater(t->data);
    free(t);
}

static SceGxmTextureAddrMode AddrMode(int gx) {
    return gx == 1 ? SCE_GXM_TEXTURE_ADDR_REPEAT : gx == 2 ? SCE_GXM_TEXTURE_ADDR_MIRROR : SCE_GXM_TEXTURE_ADDR_CLAMP;
}

static void TexApplySampler(GfxTexture* t, int wrapS, int wrapT, int linear) {
    if (!t->pot && (wrapS != 0 || wrapT != 0)) {
        static int warned;
        if (!warned++) {
            port_log("[gfx] texture %dx%d: repeat/mirror on a non-power-of-two size; clamped", t->width, t->height);
        }
        wrapS = wrapT = 0;
    }
    if (t->wrapS != wrapS || t->wrapT != wrapT) {
        sceGxmTextureSetUAddrMode(&t->gxm, AddrMode(wrapS));
        sceGxmTextureSetVAddrMode(&t->gxm, AddrMode(wrapT));
        t->wrapS = wrapS;
        t->wrapT = wrapT;
    }
    if (t->linear != linear) {
        SceGxmTextureFilter f = linear ? SCE_GXM_TEXTURE_FILTER_LINEAR : SCE_GXM_TEXTURE_FILTER_POINT;
        sceGxmTextureSetMinFilter(&t->gxm, f);
        sceGxmTextureSetMagFilter(&t->gxm, f);
        // GL: LINEAR_MIPMAP_LINEAR / NEAREST_MIPMAP_NEAREST
        sceGxmTextureSetMipFilter(&t->gxm, linear && t->levels > 1 ? SCE_GXM_TEXTURE_MIP_FILTER_ENABLED
                                                                   : SCE_GXM_TEXTURE_MIP_FILTER_DISABLED);
        t->linear = linear;
    }
}

// --- Meshes ------------------------------------------------------------------------------------
struct GfxMesh {
    void* vb;
    void* ib; // NULL: a sequence (g_seq16 / g_seq32)
    int prim, count, idx32;
    int numVerts;
    // Dynamic (gfx_mesh_vertices): the vertices in CPU memory, copied to the frame ring when drawn
    // (ringVb, valid for ringFrame) instead of vb.
    GfxVertex* staging;
    int stagingDirty;
    void* ringVb;
    unsigned ringFrame;
    // gfx_mesh_stream: this frame's positions (and normals) in the ring, valid for streamFrame.
    void* stream;
    unsigned streamFrame;
    int streamNrm;
};

GfxMesh* gfx_mesh_create(int prim, const GfxVertex* verts, int numVerts, const uint16_t* indices, int numIndices) {
    GfxMesh* m = (GfxMesh*)calloc(1, sizeof(GfxMesh));
    m->prim = prim;
    if (!g_ok || numVerts <= 0) {
        return m;
    }
    m->numVerts = numVerts;
    m->vb = GpuAllocAny((uint32_t)numVerts * sizeof(GfxVertex), 16);
    if (!m->vb) {
        return m;
    }
    memcpy(m->vb, verts, (size_t)numVerts * sizeof(GfxVertex));
    if (indices && numIndices) {
        int maxIdx = 0;
        for (int i = 0; i < numIndices; i++) {
            if (indices[i] > maxIdx) {
                maxIdx = indices[i];
            }
        }
        m->idx32 = maxIdx >= SEQ16_COUNT;
        m->ib = GpuAllocAny((uint32_t)numIndices * (m->idx32 ? 4 : 2), 16);
        if (!m->ib) {
            GpuFree(m->vb);
            m->vb = NULL;
            return m;
        }
        if (m->idx32) {
            for (int i = 0; i < numIndices; i++) {
                ((uint32_t*)m->ib)[i] = indices[i];
            }
        } else {
            memcpy(m->ib, indices, (size_t)numIndices * 2);
        }
        m->count = numIndices;
    } else {
        m->count = numVerts > SEQ32_COUNT ? SEQ32_COUNT : numVerts;
        m->idx32 = numVerts > SEQ16_COUNT;
    }
    return m;
}

void gfx_mesh_destroy(GfxMesh* m) {
    if (!m) {
        return;
    }
    GpuFreeLater(m->vb);
    GpuFreeLater(m->ib);
    free(m->staging);
    free(m);
}

GfxVertex* gfx_mesh_vertices(GfxMesh* m) {
    if (!m || !m->vb) {
        return NULL;
    }
    if (!m->staging) {
        m->staging = (GfxVertex*)malloc((size_t)m->numVerts * sizeof(GfxVertex));
        if (!m->staging) {
            return NULL;
        }
        memcpy(m->staging, m->vb, (size_t)m->numVerts * sizeof(GfxVertex)); // once
    }
    m->stagingDirty = 1;
    return m->staging;
}

float* gfx_mesh_stream(GfxMesh* m, int withNormals) {
    if (!m || !m->vb || !g_ok) {
        return NULL;
    }
    void* p = RingAlloc((uint32_t)m->numVerts * (withNormals ? 24u : 12u), 16);
    if (!p) {
        return NULL;
    }
    m->stream = p;
    m->streamFrame = g_frame;
    m->streamNrm = withNormals ? 1 : 0;
    return (float*)p;
}

int gfx_mesh_vertex_count(const GfxMesh* m) {
    return m ? m->numVerts : 0;
}

// --- GXM state cache ---------------------------------------------------------------------------
static const SceGxmVertexProgram* c_vp;
static const SceGxmFragmentProgram* c_fp;
static int c_cull, c_depthFunc, c_depthWrite, c_poly;
static float c_view[4];
static int c_viewValid;
static uint32_t c_tex[2][4];
static int c_texValid[2];
static float c_mask[4]; // x0, y0, x1, y1 in display pixels
static int c_maskValid;

static void InvalidateState(void) {
    c_vp = NULL;
    c_fp = NULL;
    c_cull = c_depthFunc = c_depthWrite = c_poly = -1;
    c_viewValid = 0;
    c_texValid[0] = c_texValid[1] = 0;
}

static void SetVp(const SceGxmVertexProgram* vp) {
    if (vp != c_vp) {
        sceGxmSetVertexProgram(g_ctx, vp);
        c_vp = vp;
    }
}

static void SetFp(const SceGxmFragmentProgram* fp) {
    if (fp != c_fp) {
        sceGxmSetFragmentProgram(g_ctx, fp);
        c_fp = fp;
        c_texValid[0] = c_texValid[1] = 0;
    }
}

static void SetCull(int mode) {
    if (mode != c_cull) {
        sceGxmSetCullMode(g_ctx, (SceGxmCullMode)mode);
        c_cull = mode;
    }
}

static void SetDepth(int func, int write) {
    if (func != c_depthFunc) {
        sceGxmSetFrontDepthFunc(g_ctx, (SceGxmDepthFunc)func);
        sceGxmSetBackDepthFunc(g_ctx, (SceGxmDepthFunc)func);
        c_depthFunc = func;
    }
    if (write != c_depthWrite) {
        SceGxmDepthWriteMode w = write ? SCE_GXM_DEPTH_WRITE_ENABLED : SCE_GXM_DEPTH_WRITE_DISABLED;
        sceGxmSetFrontDepthWriteEnable(g_ctx, w);
        sceGxmSetBackDepthWriteEnable(g_ctx, w);
        c_depthWrite = write;
    }
}

static void SetPoly(int mode) {
    if (mode != c_poly) {
        sceGxmSetFrontPolygonMode(g_ctx, (SceGxmPolygonMode)mode);
        sceGxmSetBackPolygonMode(g_ctx, (SceGxmPolygonMode)mode);
        c_poly = mode;
    }
}

// x, y, w, h in display pixels, y down. NDC +y is the top row; window z = NDC z (clip [0, w]).
static void SetViewport(float x, float y, float w, float h) {
    if (c_viewValid && c_view[0] == x && c_view[1] == y && c_view[2] == w && c_view[3] == h) {
        return;
    }
    sceGxmSetViewport(g_ctx, x + w * 0.5f, w * 0.5f, y + h * 0.5f, -h * 0.5f, 0.0f, 1.0f);
    c_view[0] = x;
    c_view[1] = y;
    c_view[2] = w;
    c_view[3] = h;
    c_viewValid = 1;
}

static int c_stencil = -1; // the draw stencil state last set (GfxState fields packed); -1: unknown

// The clip mask's stencil setup (test only, no stencil writes). Leaves the draw stencil unknown.
static void SetStencil(SceGxmStencilFunc f) {
    sceGxmSetFrontStencilFunc(g_ctx, f, SCE_GXM_STENCIL_OP_KEEP, SCE_GXM_STENCIL_OP_KEEP, SCE_GXM_STENCIL_OP_KEEP, 0, 0);
    sceGxmSetBackStencilFunc(g_ctx, f, SCE_GXM_STENCIL_OP_KEEP, SCE_GXM_STENCIL_OP_KEEP, SCE_GXM_STENCIL_OP_KEEP, 0, 0);
    c_stencil = -1;
}

// A draw's stencil state (gfx.h: the GameCube's alpha plane, used by the car shadows). The
// stencil values live in the DF32M_S8 surface next to the clip-mask bit and start each scene at
// the background value 0 (one scene per frame).
static void SetDrawStencil(const GfxState* s) {
    int key = s->stencilFunc | s->stencilRef << 8 | s->stencilPass << 16 | s->stencilZFail << 24;
    if (key == c_stencil) {
        return;
    }
    static const SceGxmStencilOp ops[4] = {SCE_GXM_STENCIL_OP_KEEP, SCE_GXM_STENCIL_OP_REPLACE,
                                           SCE_GXM_STENCIL_OP_INCR, SCE_GXM_STENCIL_OP_DECR};
    // GX compare numbering = GXM's (NEVER 0 ... ALWAYS 7, shifted).
    SceGxmStencilFunc f = (SceGxmStencilFunc)((unsigned)(s->stencilFunc & 7) << 25);
    SceGxmStencilOp zfail = ops[s->stencilZFail & 3], pass = ops[s->stencilPass & 3];
    sceGxmSetFrontStencilFunc(g_ctx, f, SCE_GXM_STENCIL_OP_KEEP, zfail, pass, 0xFF, 0xFF);
    sceGxmSetBackStencilFunc(g_ctx, f, SCE_GXM_STENCIL_OP_KEEP, zfail, pass, 0xFF, 0xFF);
    sceGxmSetFrontStencilRef(g_ctx, s->stencilRef);
    sceGxmSetBackStencilRef(g_ctx, s->stencilRef);
    c_stencil = key;
}

// A quad covering display rect (x0, y0)-(x1, y1) with the simple vertex program and `fp`.
static void Quad(const SceGxmFragmentProgram* fp, float x0, float y0, float x1, float y1, float z, const float* rgba,
                 int depthWrite) {
    SetVp(g_simpleVp);
    SetFp(fp);
    SetCull(SCE_GXM_CULL_NONE);
    SetDepth(SCE_GXM_DEPTH_FUNC_ALWAYS, depthWrite);
    SetPoly(SCE_GXM_POLYGON_MODE_TRIANGLE_FILL);
    SetViewport(x0, y0, x1 - x0, y1 - y0);
    SimpleVertex* v = (SimpleVertex*)RRingAlloc(4 * sizeof(SimpleVertex), 16);
    if (!v) {
        return;
    }
    static const float k[4][4] = {{-1, -1, 0, 1}, {1, -1, 1, 1}, {-1, 1, 0, 0}, {1, 1, 1, 0}}; // x, y, u, v
    for (int i = 0; i < 4; i++) {
        v[i].pos[0] = k[i][0];
        v[i].pos[1] = k[i][1];
        v[i].pos[2] = z;
        for (int c = 0; c < 4; c++) {
            v[i].col[c] = rgba ? rgba[c] : 1.0f;
        }
        v[i].uv[0] = k[i][2];
        v[i].uv[1] = k[i][3];
    }
    sceGxmSetVertexStream(g_ctx, 0, v);
    sceGxmDraw(g_ctx, SCE_GXM_PRIMITIVE_TRIANGLE_STRIP, SCE_GXM_INDEX_FORMAT_U16, g_seq16, 4);
}

// The exact clip rectangle, in the depth buffer's mask bit (vitaGL's scissor technique: the
// mask-update program over everything with the stencil test failing, then over the rect with it
// passing; later draws only touch pixels inside). The region clip skips whole tiles outside.
static void SetMask(float x0, float y0, float x1, float y1) {
    if (c_maskValid && c_mask[0] == x0 && c_mask[1] == y0 && c_mask[2] == x1 && c_mask[3] == y1) {
        return;
    }
    int full = x0 <= 0 && y0 <= 0 && x1 >= DISP_W && y1 >= DISP_H;
    // The region clip still holds the previous rectangle's tiles, and it clips the mask quads
    // too: without this, a rect reaching outside the old one only gets its mask bits inside the
    // old tiles and everything drawn outside them is lost (vitaGL resets it the same way).
    sceGxmSetRegionClip(g_ctx, SCE_GXM_REGION_CLIP_OUTSIDE, 0, 0, DISP_W - 1, DISP_H - 1);
    if (!full) {
        SetStencil(SCE_GXM_STENCIL_FUNC_NEVER);
        Quad(g_maskFp, 0, 0, DISP_W, DISP_H, 1.0f, NULL, 0);
    }
    SetStencil(SCE_GXM_STENCIL_FUNC_ALWAYS);
    Quad(g_maskFp, x0, y0, x1, y1, 1.0f, NULL, 0);
    int rx0 = (int)x0, ry0 = (int)y0, rx1 = (int)(x1 + 0.999f) - 1, ry1 = (int)(y1 + 0.999f) - 1;
    rx0 = rx0 < 0 ? 0 : rx0;
    ry0 = ry0 < 0 ? 0 : ry0;
    rx1 = rx1 > DISP_W - 1 ? DISP_W - 1 : rx1;
    ry1 = ry1 > DISP_H - 1 ? DISP_H - 1 : ry1;
    sceGxmSetRegionClip(g_ctx, SCE_GXM_REGION_CLIP_OUTSIDE, (unsigned)rx0, (unsigned)ry0, (unsigned)rx1, (unsigned)ry1);
    c_mask[0] = x0;
    c_mask[1] = y0;
    c_mask[2] = x1;
    c_mask[3] = y1;
    c_maskValid = 1;
    g_logMasks++;
}

// --- Scenes ------------------------------------------------------------------------------------
static void SceneNeed(void) {
    if (g_open) {
        return;
    }
    int r = sceGxmBeginScene(g_ctx, 0, g_rt, NULL, NULL, g_dispSync[g_back], &g_dispCs[g_back], &g_ds);
    if (r < 0) {
        static int warned;
        if (warned++ < 8) {
            port_log("[gfx] sceGxmBeginScene: 0x%08X", (unsigned)r);
        }
        return;
    }
    g_open = 1;
    InvalidateState();
    SetStencil(SCE_GXM_STENCIL_FUNC_ALWAYS);
    sceGxmSetRegionClip(g_ctx, SCE_GXM_REGION_CLIP_OUTSIDE, 0, 0, DISP_W - 1, DISP_H - 1);
    // The mask starts all-writable each scene; depth starts at the background value (1.0).
    c_mask[0] = 0;
    c_mask[1] = 0;
    c_mask[2] = DISP_W;
    c_mask[3] = DISP_H;
    c_maskValid = 1;
    // The bars (nothing else ever writes them: the mask keeps draws inside the picture).
    static const float black[4] = {0, 0, 0, 1};
    Quad(g_colourFp, 0, 0, OUT_X, DISP_H, 1.0f, black, 0);
    Quad(g_colourFp, OUT_X + OUT_W, 0, DISP_W, DISP_H, 1.0f, black, 0);
}

static void PeriodicLog(void) {
    if (g_frame % LOG_FRAMES) {
        return;
    }
    port_log("[gfx] %u frames: %.1f draws/frame, %.2f clip-mask updates/frame, ring peak %u KB (submission %u KB), spills %u, "
             "texture orphans %u, programs %d, free vram %u KB ram %u KB phycont %u KB, failed allocations %u",
             LOG_FRAMES, g_logDraws / (double)LOG_FRAMES, g_logMasks / (double)LOG_FRAMES, g_logRingPeak / 1024, g_logRRingPeak / 1024,
             g_logSpills, g_logOrphans, g_numProgs, (unsigned)(g_heap[HEAP_VRAM].freeBytes / 1024),
             (unsigned)(g_heap[HEAP_RAM].freeBytes / 1024), (unsigned)(g_heap[HEAP_PHYCONT].freeBytes / 1024),
             g_gpuAllocFailures);
    g_logDraws = g_logMasks = g_logSpills = g_logRingPeak = g_logRRingPeak = g_logOrphans = 0;
}

typedef struct DispData {
    void* addr;
} DispData;

static volatile unsigned g_flips; // frames handed to the display (DisplayCallback)

static void DisplayCallback(const void* data) {
    const DispData* d = (const DispData*)data;
    SceDisplayFrameBuf fb;
    memset(&fb, 0, sizeof(fb));
    fb.size = sizeof(fb);
    fb.base = d->addr;
    fb.pitch = DISP_STRIDE;
    fb.pixelformat = SCE_DISPLAY_PIXELFORMAT_A8B8G8R8;
    fb.width = DISP_W;
    fb.height = DISP_H;
    sceDisplaySetFrameBuf(&fb, SCE_DISPLAY_SETBUF_NEXTFRAME);
    sceDisplayWaitVblankStart(); // vsync: the queue holds at most DISP_BUFS - 1 frames
    __atomic_add_fetch(&g_flips, 1, __ATOMIC_RELAXED); // the [time] line's "display" rate
}

// Development aid, as gfx_gl.c's PORT_SHOTS: when the variable is set (env.txt), a 24-bit BMP of
// the finished display buffer every 2 s, ux0:data/roadrage/shots/shotNNN.bmp (the variable's value
// is ignored: the folder is fixed). Submission thread, after sceGxmEndScene.
static int r_shotNamed = -1; // the replayed frame's forced screenshot (PORT_FMV_AB), -1 for none

static void MaybeScreenshot(const void* disp) {
    static int checked, on, count;
    static uint64_t next;
    if (!checked) {
        checked = 1;
        on = getenv("PORT_SHOTS") != NULL;
        if (on || getenv("PORT_FMV_AB")) {
            sceIoMkdir(VITA_DIR "/shots", 0777);
        }
        if (on) {
            port_log("[gfx] PORT_SHOTS: a screenshot every 2 s in " VITA_DIR "/shots");
        }
    }
    int named = r_shotNamed;
    r_shotNamed = -1;
    if (named < 0) {
        if (!on) {
            return;
        }
        uint64_t now = port_time_us();
        if (now < next) {
            return;
        }
        next = now + 2000000;
    }
    // The scene was just ended: wait for the GPU to finish it (once per 2 s, so a stall is fine).
    sceGxmFinish(g_ctx);
    const int w = DISP_W, h = DISP_H, row = w * 3; // 2880: already a multiple of 4
    uint32_t fileSize = 54 + (uint32_t)row * h;
    uint8_t* bmp = (uint8_t*)malloc(fileSize);
    if (!bmp) {
        return;
    }
    memset(bmp, 0, 54);
    bmp[0] = 'B';
    bmp[1] = 'M';
    memcpy(bmp + 2, &fileSize, 4);
    bmp[10] = 54;
    bmp[14] = 40;
    memcpy(bmp + 18, &w, 4);
    memcpy(bmp + 22, &h, 4); // positive: bottom-up rows
    bmp[26] = 1;
    bmp[28] = 24;
    const uint32_t* src = (const uint32_t*)disp; // ABGR8888: bytes R, G, B, A
    for (int y = 0; y < h; y++) {
        const uint32_t* in = src + (size_t)(h - 1 - y) * DISP_STRIDE;
        uint8_t* out = bmp + 54 + (size_t)y * row;
        for (int x = 0; x < w; x++) {
            uint32_t c = in[x]; // one word read per pixel (the buffer is uncached CDRAM)
            out[0] = (uint8_t)(c >> 16); // B
            out[1] = (uint8_t)(c >> 8);  // G
            out[2] = (uint8_t)c;         // R
            out += 3;
        }
    }
    char path[96];
    if (named >= 0) {
        snprintf(path, sizeof(path), VITA_DIR "/shots/fmv%03d_%s.bmp", named >> 1, (named & 1) ? "gpu" : "cpu");
    } else {
        snprintf(path, sizeof(path), VITA_DIR "/shots/shot%03d.bmp", count++);
    }
    WriteFileRaw(path, bmp, fileSize);
    free(bmp);
}

// --- Init --------------------------------------------------------------------------------------
static void* HostAlloc(void* user, unsigned size) {
    (void)user;
    return malloc(size);
}

static void HostFree(void* user, void* p) {
    (void)user;
    free(p);
}

int gfx_init(void) {
    if (g_ok) {
        return 1;
    }
    for (int i = 0; i < 256; i++) {
        g_u8f[i] = i / 255.0f;
    }
    sceIoMkdir(VITA_DIR, 0777);
    sceIoMkdir(VITA_DIR "/shaders", 0777);
    SharkUp(); // up before GXM, as vitaGL does

    SceGxmInitializeParams ip;
    memset(&ip, 0, sizeof(ip));
    ip.flags = 0;
    ip.displayQueueMaxPendingCount = DISP_BUFS - 1;
    ip.displayQueueCallback = DisplayCallback;
    ip.displayQueueCallbackDataSize = sizeof(DispData);
    ip.parameterBufferSize = SCE_GXM_DEFAULT_PARAMETER_BUFFER_SIZE;
    int r = sceGxmInitialize(&ip);
    if (r < 0) {
        FatalInit("sceGxmInitialize", r);
        return 0;
    }

    // Heaps: all the CDRAM left, and a share of the user RAM (the rest stays for the game/compiler).
    SceKernelFreeMemorySizeInfo fm;
    memset(&fm, 0, sizeof(fm));
    fm.size = sizeof(fm);
    sceKernelGetFreeMemorySize(&fm);
    port_log("[gfx] free before heaps: user %d KB, cdram %d KB, phycont %d KB", fm.size_user / 1024,
             fm.size_cdram / 1024, fm.size_phycont / 1024);
    int ram = fm.size_user - 24 * 1024 * 1024;
    if (ram > 64 * 1024 * 1024) {
        ram = 64 * 1024 * 1024;
    }
    if (ram < 32 * 1024 * 1024) {
        ram = 32 * 1024 * 1024; // the ring alone is 24 MB
    }
    if (!HeapInit(&g_heap[HEAP_VRAM], "gfx_vram", SCE_KERNEL_MEMBLOCK_TYPE_USER_CDRAM_RW, (uint32_t)fm.size_cdram,
                  256 * 1024)) {
        port_log("[gfx] CDRAM heap failed; textures go to LPDDR");
    }
    if (!HeapInit(&g_heap[HEAP_RAM], "gfx_ram", SCE_KERNEL_MEMBLOCK_TYPE_USER_RW_UNCACHE, (uint32_t)ram, 4096)) {
        port_log("[gfx] LPDDR heap failed");
        return 0;
    }
    // The physically contiguous pool is otherwise unused (the combined world needs it).
    if (fm.size_phycont >= 2 * 1024 * 1024) {
        HeapInit(&g_heap[HEAP_PHYCONT], "gfx_phycont", SCE_KERNEL_MEMBLOCK_TYPE_USER_MAIN_PHYCONT_NC_RW,
                 (uint32_t)fm.size_phycont - 1024 * 1024, 1024 * 1024);
    }
    g_ringBase = (uint8_t*)GpuAlloc(HEAP_RAM, RING_SEGS * RING_SEG, 4096);
    if (!g_ringBase) {
        port_log("[gfx] no memory for the frame ring");
        return 0;
    }
    port_log("[gfx] heaps: vram %u KB, ram %u KB (ring %u KB), phycont %u KB", (unsigned)(g_heap[HEAP_VRAM].size / 1024),
             (unsigned)(g_heap[HEAP_RAM].size / 1024), RING_SEGS * RING_SEG / 1024,
             (unsigned)(g_heap[HEAP_PHYCONT].size / 1024));

    // Context
    SceGxmContextParams cp;
    memset(&cp, 0, sizeof(cp));
    cp.hostMem = malloc(SCE_GXM_MINIMUM_CONTEXT_HOST_MEM_SIZE);
    cp.hostMemSize = SCE_GXM_MINIMUM_CONTEXT_HOST_MEM_SIZE;
    cp.vdmRingBufferMem = GpuAlloc(HEAP_RAM, SCE_GXM_DEFAULT_VDM_RING_BUFFER_SIZE, 4096);
    cp.vdmRingBufferMemSize = SCE_GXM_DEFAULT_VDM_RING_BUFFER_SIZE;
    cp.vertexRingBufferMem = GpuAlloc(HEAP_RAM, SCE_GXM_DEFAULT_VERTEX_RING_BUFFER_SIZE, 4096);
    cp.vertexRingBufferMemSize = SCE_GXM_DEFAULT_VERTEX_RING_BUFFER_SIZE;
    cp.fragmentRingBufferMem = GpuAlloc(HEAP_RAM, SCE_GXM_DEFAULT_FRAGMENT_RING_BUFFER_SIZE, 4096);
    cp.fragmentRingBufferMemSize = SCE_GXM_DEFAULT_FRAGMENT_RING_BUFFER_SIZE;
    unsigned uoff = 0;
    cp.fragmentUsseRingBufferMem = UsseAlloc(1, SCE_GXM_DEFAULT_FRAGMENT_USSE_RING_BUFFER_SIZE, &uoff);
    cp.fragmentUsseRingBufferMemSize = SCE_GXM_DEFAULT_FRAGMENT_USSE_RING_BUFFER_SIZE;
    cp.fragmentUsseRingBufferOffset = uoff;
    if (!cp.vdmRingBufferMem || !cp.vertexRingBufferMem || !cp.fragmentRingBufferMem || !cp.fragmentUsseRingBufferMem) {
        port_log("[gfx] no memory for the context ring buffers");
        return 0;
    }
    r = sceGxmCreateContext(&cp, &g_ctx);
    if (r < 0) {
        FatalInit("sceGxmCreateContext", r);
        return 0;
    }

    // Shader patcher
    SceGxmShaderPatcherParams pp;
    memset(&pp, 0, sizeof(pp));
    pp.hostAllocCallback = HostAlloc;
    pp.hostFreeCallback = HostFree;
    pp.bufferMemSize = 1024 * 1024;
    pp.bufferMem = GpuAlloc(HEAP_RAM, pp.bufferMemSize, 4096);
    unsigned vo = 0, fo = 0;
    pp.vertexUsseMemSize = 1024 * 1024;
    pp.vertexUsseMem = UsseAlloc(0, pp.vertexUsseMemSize, &vo);
    pp.vertexUsseOffset = vo;
    pp.fragmentUsseMemSize = 1024 * 1024;
    pp.fragmentUsseMem = UsseAlloc(1, pp.fragmentUsseMemSize, &fo);
    pp.fragmentUsseOffset = fo;
    if (!pp.bufferMem || !pp.vertexUsseMem || !pp.fragmentUsseMem) {
        port_log("[gfx] no memory for the shader patcher");
        return 0;
    }
    r = sceGxmShaderPatcherCreate(&pp, &g_patcher);
    if (r < 0) {
        FatalInit("sceGxmShaderPatcherCreate", r);
        return 0;
    }

    // Display buffers, depth (DF32M: the mask bit lives there; S8 as vitaGL), render target
    for (int i = 0; i < DISP_BUFS; i++) {
        uint32_t bytes = 4u * DISP_STRIDE * DISP_H;
        g_dispMem[i] = GpuAlloc(HEAP_VRAM, bytes, 256 * 1024);
        if (!g_dispMem[i]) {
            g_dispMem[i] = GpuAlloc(HEAP_RAM, bytes, 256 * 1024);
        }
        if (!g_dispMem[i]) {
            port_log("[gfx] no memory for display buffer %d", i);
            return 0;
        }
        memset(g_dispMem[i], 0, bytes);
        r = sceGxmColorSurfaceInit(&g_dispCs[i], SCE_GXM_COLOR_FORMAT_U8U8U8U8_ABGR, SCE_GXM_COLOR_SURFACE_LINEAR,
                                   SCE_GXM_COLOR_SURFACE_SCALE_NONE, SCE_GXM_OUTPUT_REGISTER_SIZE_32BIT, DISP_W, DISP_H,
                                   DISP_STRIDE, g_dispMem[i]);
        if (r < 0) {
            FatalInit("sceGxmColorSurfaceInit", r);
            return 0;
        }
        r = sceGxmSyncObjectCreate(&g_dispSync[i]);
        if (r < 0) {
            FatalInit("sceGxmSyncObjectCreate", r);
            return 0;
        }
    }
    {
        unsigned sw = ALIGN(DISP_W, 32), sh = ALIGN(DISP_H, 32);
        void* dmem = GpuAllocAny(4 * sw * sh, 4096);
        void* smem = GpuAllocAny(sw * sh, 4096);
        if (!dmem || !smem) {
            port_log("[gfx] no memory for the depth buffer");
            return 0;
        }
        r = sceGxmDepthStencilSurfaceInit(&g_ds, SCE_GXM_DEPTH_STENCIL_FORMAT_DF32M_S8, SCE_GXM_DEPTH_STENCIL_SURFACE_LINEAR,
                                          sw, dmem, smem);
        if (r < 0) {
            FatalInit("sceGxmDepthStencilSurfaceInit", r);
            return 0;
        }
        sceGxmDepthStencilSurfaceSetBackgroundDepth(&g_ds, 1.0f);
        sceGxmDepthStencilSurfaceSetBackgroundStencil(&g_ds, 0);
    }
    {
        SceGxmRenderTargetParams rp;
        memset(&rp, 0, sizeof(rp));
        rp.width = DISP_W;
        rp.height = DISP_H;
        rp.scenesPerFrame = 1;
        rp.multisampleMode = SCE_GXM_MULTISAMPLE_NONE;
        rp.driverMemBlock = -1;
        r = sceGxmCreateRenderTarget(&rp, &g_rt);
        if (r < 0) {
            FatalInit("sceGxmCreateRenderTarget", r);
            return 0;
        }
    }
    g_back = 1;
    g_front = 0;
    g_notif = sceGxmGetNotificationRegion();
    g_notif[0] = 0;
    sceDisplayWaitVblankStart();
    {
        DispData d;
        d.addr = g_dispMem[g_front];
        DisplayCallback(&d);
    }

    // Constant data
    g_seq16 = (uint16_t*)GpuAlloc(HEAP_RAM, 2 * SEQ16_COUNT, 16);
    g_seq32 = (uint32_t*)GpuAlloc(HEAP_RAM, 4 * SEQ32_COUNT, 16);
    uint32_t* black = (uint32_t*)GpuAlloc(HEAP_RAM, 8 * 8 * 4, 256);
    if (!g_seq16 || !g_seq32 || !black) {
        port_log("[gfx] no memory for the constant buffers");
        return 0;
    }
    for (int i = 0; i < SEQ16_COUNT; i++) {
        g_seq16[i] = (uint16_t)i;
    }
    for (int i = 0; i < SEQ32_COUNT; i++) {
        g_seq32[i] = (uint32_t)i;
    }
    // GL samples an unbound (incomplete) texture as (0, 0, 0, 1).
    for (int i = 0; i < 64; i++) {
        black[i] = 0xFF000000u;
    }
    r = sceGxmTextureInitLinear(&g_dummyTex, black, SCE_GXM_TEXTURE_FORMAT_U8U8U8U8_ABGR, 8, 8, 0);
    if (r < 0) {
        FatalInit("dummy texture", r);
        return 0;
    }

    // Programs
    if (!InitSimplePrograms() || !InitUberProgram()) {
        port_log("[gfx] program setup failed");
        return 0;
    }

    RingFrame();
    sceKernelGetFreeMemorySize(&fm);
    port_log("[gfx] up: display %dx%d x%d, picture %dx%d at %d, vram free %u KB, user free %d KB", DISP_W, DISP_H,
             DISP_BUFS, OUT_W, OUT_H, OUT_X, (unsigned)(g_heap[HEAP_VRAM].freeBytes / 1024), fm.size_user / 1024);
    g_ok = 1;
    return 1;
}

// --- Drawing -----------------------------------------------------------------------------------
static SceGxmBlendFactor BlendFactor(int gx, int isDst) {
    switch (gx) {
    case 0: return SCE_GXM_BLEND_FACTOR_ZERO;
    case 1: return SCE_GXM_BLEND_FACTOR_ONE;
    case 2: return isDst ? SCE_GXM_BLEND_FACTOR_SRC_COLOR : SCE_GXM_BLEND_FACTOR_DST_COLOR;
    case 3: return isDst ? SCE_GXM_BLEND_FACTOR_ONE_MINUS_SRC_COLOR : SCE_GXM_BLEND_FACTOR_ONE_MINUS_DST_COLOR;
    case 4: return SCE_GXM_BLEND_FACTOR_SRC_ALPHA;
    case 5: return SCE_GXM_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
    case 6: return SCE_GXM_BLEND_FACTOR_DST_ALPHA;
    default: return SCE_GXM_BLEND_FACTOR_ONE_MINUS_DST_ALPHA;
    }
}

// The blend info for the state; 0 when none is needed (no blending, every channel written).
// GX_BM_LOGIC draws unblended, as on PC.
static int g_alphaMask = -1; // PORT_ALPHAMASK=1: keep the frame's alpha channel unwritten
static int g_bisectCur = -1;  // PORT_GPUBISECT: this frame's mode (-1 none)
static int g_fsHalf = -1;     // PORT_FSHALF=0: the TEV programs in float precision

static int BuildBlend(const GfxState* s, SceGxmBlendInfo* b) {
    int mask = (s->colourWrite ? SCE_GXM_COLOR_MASK_R | SCE_GXM_COLOR_MASK_G | SCE_GXM_COLOR_MASK_B : 0) |
               (s->alphaWrite ? SCE_GXM_COLOR_MASK_A : 0);
    int blending = s->blendType == 1 || s->blendType == 3;
    if (g_alphaMask < 0) {
        const char* e = getenv("PORT_ALPHAMASK");
        g_alphaMask = e && *e == '1';
    }
    // The game turns alpha writes off for nearly every draw (gx_state.cpp keeps the GameCube's
    // destination-alpha plane in the stencil buffer instead), but a colour mask is a read of the
    // tile per fragment on this GPU: the draw is no longer opaque to its hidden-surface removal
    // (every opaque layer gets shaded). Nothing reads the frame's alpha channel (the display
    // ignores it) unless a blend uses a destination-alpha factor, so colour draws write it too.
    if (!g_alphaMask && s->colourWrite) {
        int dstA = blending && s->blendType == 1 && (s->blendSrc >= 6 || s->blendDst >= 6);
        if (dstA) {
            static int warned;
            if (!warned++) {
                port_log("[gfx] blend with a destination-alpha factor (%d/%d): frame alpha is not the EFB's",
                         s->blendSrc, s->blendDst);
            }
        }
        mask = SCE_GXM_COLOR_MASK_ALL;
    }
    if (!blending && mask == SCE_GXM_COLOR_MASK_ALL) {
        return 0;
    }
    memset(b, 0, sizeof(*b));
    b->colorMask = (uint8_t)mask;
    if (s->blendType == 3) { // GX_BM_SUBTRACT: dst - src
        b->colorFunc = b->alphaFunc = SCE_GXM_BLEND_FUNC_REVERSE_SUBTRACT;
        b->colorSrc = b->alphaSrc = SCE_GXM_BLEND_FACTOR_ONE;
        b->colorDst = b->alphaDst = SCE_GXM_BLEND_FACTOR_ONE;
    } else if (s->blendType == 1) {
        b->colorFunc = b->alphaFunc = SCE_GXM_BLEND_FUNC_ADD;
        b->colorSrc = b->alphaSrc = BlendFactor(s->blendSrc, 0);
        b->colorDst = b->alphaDst = BlendFactor(s->blendDst, 1);
    } else {
        b->colorFunc = b->alphaFunc = SCE_GXM_BLEND_FUNC_NONE;
        b->colorSrc = b->alphaSrc = SCE_GXM_BLEND_FACTOR_ONE;
        b->colorDst = b->alphaDst = SCE_GXM_BLEND_FACTOR_ZERO;
    }
    return 1;
}

static void Colour4(float* out, const uint8_t* c) {
    out[0] = g_u8f[c[0]];
    out[1] = g_u8f[c[1]];
    out[2] = g_u8f[c[2]];
    out[3] = g_u8f[c[3]];
}

// The lights any channel's mask selects (the program skips the others: their slots may be stale).
static unsigned UsedLights(const GfxState* s) {
    return s->chans[0].lightMask | s->chans[1].lightMask | s->chans[2].lightMask | s->chans[3].lightMask;
}

static int g_gpuTest = -1; // PORT_GPUTEST (measurements only): 1 lighting off, 2 a quarter of the pixels

// Light i of a draw: the state's, with the position and direction from lgeo (8 x pos[3], dir[3])
// when the draw brings them apart (gfx_draw_mesh_shared).
static inline const GfxLight* LightOf(const GfxState* s, const float* lgeo, int i, GfxLight* tmp) {
    if (!lgeo) {
        return &s->lights[i];
    }
    *tmp = s->lights[i];
    memcpy(tmp->pos, lgeo + i * 6, 6 * sizeof(float));
    return tmp;
}

static void BuildVertexLighting(VProg* vp, const GfxState* s, const float* lgeo, unsigned used) {
    float v[4];
    uint8_t* ub = vp->ub;
    float cfg[16], amb[16], mat[16], mask[32];
    for (int c = 0; c < 4; c++) {
        const GfxChannel* ch = &s->chans[c];
        cfg[c * 4 + 0] = g_gpuTest == 1 ? 0 : ch->enable;
        cfg[c * 4 + 1] = ch->ambSrc;
        cfg[c * 4 + 2] = ch->matSrc;
        cfg[c * 4 + 3] = ch->attnFn;
        for (int i = 0; i < 8; i++) {
            mask[c * 8 + i] = (ch->lightMask >> i) & 1 ? 1.0f : 0.0f;
        }
        Colour4(&amb[c * 4], ch->amb);
        Colour4(&mat[c * 4], ch->mat);
    }
    UWrite(ub, &vp->u[V_CHANCFG], cfg);
    UWrite(ub, &vp->u[V_CHANMASK], mask);
    UWrite(ub, &vp->u[V_CHANAMB], amb);
    UWrite(ub, &vp->u[V_CHANMAT], mat);
    for (int i = 0; i < 8; i++) {
        if (!(used >> i & 1)) {
            continue;
        }
        GfxLight tmp;
        const GfxLight* l = LightOf(s, lgeo, i, &tmp);
        const float* src[4] = {l->pos, l->dir, l->a, l->k};
        static const int ids[4] = {V_LPOS, V_LDIR, V_LA, V_LK};
        v[3] = 0.0f;
        for (int k = 0; k < 4; k++) {
            v[0] = src[k][0];
            v[1] = src[k][1];
            v[2] = src[k][2];
            UWriteAt(ub, &vp->u[ids[k]], i, v);
        }
        Colour4(v, l->colour);
        UWriteAt(ub, &vp->u[V_LCOL], i, v);
        vp->in.lights[i] = *l; // what slot i now holds
    }
}

static int LightsDiffer(VProg* vp, const GfxState* s, const float* lgeo, unsigned used) {
    for (int i = 0; i < 8; i++) {
        GfxLight tmp;
        if ((used >> i & 1) && memcmp(&vp->in.lights[i], LightOf(s, lgeo, i, &tmp), sizeof(GfxLight)) != 0) {
            return 1;
        }
    }
    return 0;
}

static int SendVertexUniforms(VProg* vp, const GfxState* s, const float* mv, const float* lgeo) {
    int changed = 0;
    if (!vp->inValid || memcmp(vp->in.mv, mv, sizeof(vp->in.mv)) != 0) {
        memcpy(vp->in.mv, mv, sizeof(vp->in.mv));
        UWrite(vp->ub, &vp->u[V_MV], mv);
        changed = 1;
    }
    if (!vp->inValid || memcmp(vp->in.proj, s->projection, sizeof(vp->in.proj)) != 0) {
        memcpy(vp->in.proj, s->projection, sizeof(vp->in.proj));
        UWrite(vp->ub, &vp->u[V_PROJ], s->projection);
        changed = 1;
    }
    if (!vp->inValid || memcmp(vp->in.tex, s->texMtx, sizeof(vp->in.tex)) != 0) {
        memcpy(vp->in.tex, s->texMtx, sizeof(vp->in.tex));
        UWrite(vp->ub, &vp->u[V_TEXMTX], &s->texMtx[0][0]);
        changed = 1;
    }
    unsigned used = UsedLights(s);
    if (!vp->inValid) {
        used = 0xFF; // every slot defined once
    }
    if (!vp->inValid || memcmp(vp->in.chans, s->chans, sizeof(vp->in.chans)) != 0 ||
        LightsDiffer(vp, s, lgeo, used)) {
        memcpy(vp->in.chans, s->chans, sizeof(vp->in.chans));
        BuildVertexLighting(vp, s, lgeo, used);
        changed = 1;
    }
    vp->inValid = 1;
    if (changed || !vp->ubGpu || vp->ubFrame != r_frame) {
        vp->ubGpu = RRingAlloc(vp->ubSize, 16);
        if (!vp->ubGpu) {
            return 0; // out of GPU memory: skip the draw
        }
        memcpy(vp->ubGpu, vp->ub, vp->ubSize);
        vp->ubFrame = r_frame;
    }
    sceGxmSetVertexDefaultUniformBuffer(g_ctx, vp->ubGpu);
    return 1;
}

static int SendFragmentUniforms(TevProg* p, const GfxState* s) {
    if (!p->ubSize) {
        return 1;
    }
    float reg[16], v[4];
    for (int i = 0; i < 4; i++) {
        Colour4(&reg[i * 4], s->tevColour[i]);
    }
    UWrite(p->ub, &p->u[F_TEVREG], reg);
    // pass if less / equal / greater: GX_NEVER 0 ... GX_ALWAYS 7 are those three bits
    v[0] = KEY_AFUNC(p->key.pad) ? AlphaThreshold(KEY_AFUNC(p->key.pad), s->alphaRef) : (float)s->alphaRef;
    v[1] = (s->alphaFunc & 1) ? 1.0f : 0.0f;
    v[2] = (s->alphaFunc & 2) ? 1.0f : 0.0f;
    v[3] = (s->alphaFunc & 4) ? 1.0f : 0.0f;
    UWrite(p->ub, &p->u[F_ALPHAREF], v);
    Colour4(v, s->fogColour);
    UWrite(p->ub, &p->u[F_FOGCOL], v);
    v[0] = s->fogStart;
    v[1] = s->fogEnd;
    v[2] = s->fogNear;
    v[3] = s->fogFar;
    UWrite(p->ub, &p->u[F_FOGRANGE], v);
    if (!p->ubGpu || p->ubFrame != r_frame || memcmp(p->ub, p->ubLast, p->ubSize) != 0) {
        p->ubGpu = RRingAlloc(p->ubSize, 16);
        if (!p->ubGpu) {
            return 0; // out of GPU memory: skip the draw
        }
        memcpy(p->ubGpu, p->ub, p->ubSize);
        memcpy(p->ubLast, p->ub, p->ubSize);
        p->ubFrame = r_frame;
    }
    sceGxmSetFragmentDefaultUniformBuffer(g_ctx, p->ubGpu);
    return 1;
}

static void SendTextures(TevProg* p, const SceGxmTexture* tex) {
    for (int m = 0; m < 2; m++) {
        if (p->sampler[m] < 0) {
            continue;
        }
        const SceGxmTexture* desc = &tex[m];
        if (!c_texValid[m] || memcmp(c_tex[m], desc, 16) != 0) {
            sceGxmSetFragmentTexture(g_ctx, (unsigned)p->sampler[m], desc);
            memcpy(c_tex[m], desc, 16);
            c_texValid[m] = 1;
        }
    }
}

// Everything a draw needs. 0: nothing to draw (empty clip rect, or every triangle culled).
// mv, cull: the draw's model-view matrix and cull mode (s's own are not read: a shared state's
// belong to no draw). lgeo: NULL, or the lights' positions and directions (LightOf).
static int Apply(const GfxState* s, const float* mv, const float* lgeo, int cull, const SceGxmTexture* tex, int prim,
                 VProg* v, const SceGxmVertexProgram* vp) {
    if (!g_open) {
        return 0;
    }
    if (prim == GFX_PRIM_TRIANGLES && cull == 3) {
        return 0; // GX_CULL_ALL
    }
    // The clip rect: scissor ∩ viewport ∩ frame (GL clips triangles to the viewport exactly).
    float fx0 = (float)s->scissor[0], fy0 = (float)s->scissor[1];
    float fx1 = fx0 + (float)s->scissor[2], fy1 = fy0 + (float)s->scissor[3];
    float vx0 = s->viewport[0], vy0 = s->viewport[1], vx1 = vx0 + s->viewport[2], vy1 = vy0 + s->viewport[3];
    if (vx1 < vx0) {
        float t = vx0;
        vx0 = vx1;
        vx1 = t;
    }
    if (vy1 < vy0) {
        float t = vy0;
        vy0 = vy1;
        vy1 = t;
    }
    fx0 = fx0 > vx0 ? fx0 : vx0;
    fy0 = fy0 > vy0 ? fy0 : vy0;
    fx1 = fx1 < vx1 ? fx1 : vx1;
    fy1 = fy1 < vy1 ? fy1 : vy1;
    // The display's edges (the scissor keeps 4:3 frames inside the picture, see gfx_set_frame_extent).
    fx0 = fx0 > FRAME_MIN_X ? fx0 : FRAME_MIN_X;
    fy0 = fy0 > 0 ? fy0 : 0;
    fx1 = fx1 < FRAME_MAX_X ? fx1 : FRAME_MAX_X;
    fy1 = fy1 < GFX_FRAME_HEIGHT ? fy1 : GFX_FRAME_HEIGHT;
    if (fx1 <= fx0 || fy1 <= fy0) {
        return 0;
    }
    if (g_gpuTest < 0) {
        const char* e = getenv("PORT_GPUTEST");
        g_gpuTest = e ? atoi(e) : 0;
    }
    float ts = g_gpuTest == 2 ? 0.5f : 1.0f;
    SetMask(OUT_X + fx0 * FRAME_SX * ts, OUT_Y + fy0 * FRAME_SY * ts, OUT_X + fx1 * FRAME_SX * ts, OUT_Y + fy1 * FRAME_SY * ts);
    SetDrawStencil(s); // after SetMask, whose quads use their own stencil setup
    PHASE(0);

    GfxTevKey key = s->tev;
    if (g_fsHalf < 0) {
        const char* e = getenv("PORT_FSHALF");
        g_fsHalf = e ? atoi(e) : 1;
    }
    key.pad = (uint8_t)(g_fsHalf && g_bisectCur != 2 ? KEY_HALF : 0);
    if (key.alphaTest && g_bisectCur != 3) {
        int f = s->alphaFunc & 7;
        if (f == 1 || f == 3 || f == 4 || f == 6) {
            key.pad |= (uint8_t)(f << 1);
        }
    }
    TevProg* p = GetTevProg(&key);
    SceGxmBlendInfo bi;
    SceGxmFragmentProgram* fp = GetVariant(p, BuildBlend(s, &bi) ? &bi : NULL);
    if (!fp) {
        return 0;
    }
    SetVp(vp);
    SetFp(fp);
    PHASE(1);
    if (!SendVertexUniforms(v, s, mv, lgeo)) {
        return 0;
    }
    PHASE(2);
    if (!SendFragmentUniforms(p, s)) {
        return 0;
    }
    PHASE(3);
    SendTextures(p, tex);

    SetDepth(s->zEnable ? (int)((unsigned)(s->zFunc & 7) << 22) : (int)SCE_GXM_DEPTH_FUNC_ALWAYS,
             s->zEnable && s->zWrite);
    if (prim == GFX_PRIM_TRIANGLES) {
        int mode = SCE_GXM_CULL_NONE;
        if (cull == 1 || cull == 2) {
            int cullCw = (cull == 1) ^ (g_flip_cull != 0); // GX_CULL_FRONT: the visually clockwise ones
            mode = cullCw ? SCE_GXM_CULL_CW : SCE_GXM_CULL_CCW;
        }
        SetCull(mode);
        SetPoly(SCE_GXM_POLYGON_MODE_TRIANGLE_FILL);
    } else {
        SetCull(SCE_GXM_CULL_NONE);
        SetPoly(prim == GFX_PRIM_LINES ? SCE_GXM_POLYGON_MODE_LINE : SCE_GXM_POLYGON_MODE_POINT_01UV);
    }
    SetViewport(OUT_X + s->viewport[0] * FRAME_SX * ts, OUT_Y + s->viewport[1] * FRAME_SY * ts,
                s->viewport[2] * FRAME_SX * ts, s->viewport[3] * FRAME_SY * ts);
    PHASE(4);
    return 1;
}

static void Submit(int prim, const void* vb, const void* idx, int idx32, int count) {
    SceGxmPrimitiveType p = prim == GFX_PRIM_LINES ? SCE_GXM_PRIMITIVE_LINES
                            : prim == GFX_PRIM_POINTS ? SCE_GXM_PRIMITIVE_POINTS
                                                      : SCE_GXM_PRIMITIVE_TRIANGLES;
    if (prim == GFX_PRIM_TRIANGLES) {
        count -= count % 3;
    } else if (prim == GFX_PRIM_LINES) {
        count -= count % 2;
    }
    if (count <= 0) {
        return;
    }
    sceGxmSetVertexStream(g_ctx, 0, vb);
    int r = sceGxmDraw(g_ctx, p, idx32 ? SCE_GXM_INDEX_FORMAT_U32 : SCE_GXM_INDEX_FORMAT_U16, idx, (unsigned)count);
    if (r < 0) {
        static int warned;
        if (warned++ < 8) {
            port_log("[gfx] sceGxmDraw: 0x%08X", (unsigned)r);
        }
    }
    g_logDraws++;
}

// --- Deferred submission -----------------------------------------------------------------------
// The game thread only records a frame's draws (state, GPU-side vertex/index pointers, texture
// descriptors) and the work they depend on (gfx_defer: the CPU skinning) into a command list.
// At gfx_present the list goes to the submission thread, which runs the jobs and replays the
// draws through GXM (programs, uniforms, state, sceGxmDraw) and ends and queues the scene, while
// the game thread goes on with the next frame. Two lists: one recorded, one replayed; the game
// thread waits at gfx_present while the previous frame is still being replayed.
//
// Ownership: the GXM context, the shader patcher, the programs, the GXM state cache and the
// submission part of each ring segment (RRingAlloc) belong to the submission thread; the heaps,
// textures, meshes, deferred frees and the game part of the ring (RingAlloc) to the game
// thread. Frame numbers are the recorded frame's, so the deferred frees and texture orphaning
// (both keyed by the GPU's finished-frame notification) work as before. PORT_GXM_THREAD=0 replays
// on the game thread at gfx_present instead (same code, no second thread).
enum { CMD_NOP, CMD_DRAW, CMD_CLEAR, CMD_XFB, CMD_JOB, CMD_DRAWS, CMD_DATA };

typedef struct CmdHdr {
    uint32_t type, size; // size: of the whole command, header included (8-byte multiple)
} CmdHdr;

typedef struct CmdDraw {
    GfxState s;
    SceGxmTexture tex[2]; // what tex maps 0 / 1 sample (the dummy when none)
    const void* vb;
    const void* stream; // second stream (gfx_mesh_stream), NULL for none
    const void* idx;
    int prim, count;
    uint8_t idx32, streamNrm;
    // vbCopy > 0: the submission thread copies the vertices (vbCopy bytes at vbData in the list's
    // data buffer) to vb first. The ring is uncached memory: writing it costs the game thread
    // ~0.15 ms per 1000 vertices (the shadow volumes are ~4000 a frame).
    uint32_t vbCopy, vbData;
} CmdDraw;

// A draw with a state the caller keeps (gfx_draw_mesh_shared): ~120 bytes recorded instead of
// the ~800 of a CmdDraw.
typedef struct CmdDrawS {
    const GfxState* s;
    float mv[12];
    SceGxmTexture tex[2];
    const void* vb;
    const void* stream;
    const void* idx;
    int prim, count;
    uint8_t idx32, streamNrm, cull;
    uint32_t lightsAt; // in the list: the lights' positions and directions (a CMD_DATA body)
} CmdDrawS;

typedef struct CmdClear {
    int colour, depth;
    uint8_t rgba[4];
    float z;
    float ext; // gfx_set_frame_extent: frame pixels cleared beside the 4:3 picture
} CmdClear;

typedef struct CmdXfb {
    void* tex; // in the game part of the ring: RGBA, or planar YUV 4:2:0 when yuv
    int width, height;
    int yuv;
    int shot; // >= 0: take a screenshot of this frame with that number (PORT_FMV_AB)
} CmdXfb;

typedef struct CmdJob {
    void (*fn)(void* data); // NULL once run early (gfx_deferred_flush)
    uint32_t pad;
    // the data follows (8-aligned)
} CmdJob;

typedef struct CmdList {
    uint8_t* buf;
    uint32_t n, cap;
    unsigned frame;
    uint8_t* data; // vertex data for CmdDraw.vbCopy
    uint32_t dn, dcap;
} CmdList;

#define CMD_SLACK (16 * 1024) // readable bytes past the end (jobs may over-read a little)
static CmdList g_lists[2];
static int g_rec; // the list being recorded
static int g_threaded = -1;
static SceUID g_goSema = -1, g_doneSema = -1;
static CmdList* volatile g_pending;
static uint64_t t_replay, t_rwait; // submission thread busy, game thread waiting for it
static CmdDraw* g_slot;            // gfx_state_slot's draw, NULL when taken
static uint32_t g_sharedLightsAt = UINT32_MAX; // this frame's last CMD_DATA with light geometry
static unsigned g_sharedLightsSerial;

static void* CmdPush(int type, uint32_t size) {
    CmdList* l = &g_lists[g_rec];
    uint32_t total = (uint32_t)ALIGN(sizeof(CmdHdr) + size, 8);
    if (l->n + total + CMD_SLACK > l->cap) {
        uint32_t cap = l->cap ? l->cap : 1024 * 1024;
        while (l->n + total + CMD_SLACK > cap) {
            cap *= 2;
        }
        uint8_t* b = (uint8_t*)realloc(l->buf, cap);
        if (!b) {
            return NULL;
        }
        l->buf = b;
        l->cap = cap;
    }
    CmdHdr* h = (CmdHdr*)(l->buf + l->n);
    h->type = (uint32_t)type;
    h->size = total;
    l->n += total;
    return h + 1;
}

static CmdList* r_list; // the list being replayed

// Copies `size` bytes into the recorded list's data buffer; its offset, UINT32_MAX on failure.
static uint32_t DataPush(const void* src, uint32_t size) {
    CmdList* l = &g_lists[g_rec];
    uint32_t at = (uint32_t)ALIGN(l->dn, 16);
    if (at + size > l->dcap) {
        uint32_t cap = l->dcap ? l->dcap : 256 * 1024;
        while (at + size > cap) {
            cap *= 2;
        }
        uint8_t* b = (uint8_t*)realloc(l->data, cap);
        if (!b) {
            return UINT32_MAX;
        }
        l->data = b;
        l->dcap = cap;
    }
    memcpy(l->data + at, src, size);
    l->dn = at + size;
    return at;
}

// PORT_GPUBISECT=<seconds> (measurements only, needs PORT_GPUSYNC): from that many seconds after
// the first frame, cycles through draw-category modes (BISECT_SECS each) and logs the GPU time
// per mode: which kind of draw costs the GPU its time.
#define BISECT_SECS 3
#define BISECT_MODES 6
static const char* const s_bisectNames[BISECT_MODES] = {
    "normal", "skip alpha-tested", "float TEV", "general alpha test", "game order", "no alpha test (no discard)"};
static int g_bisect = -2;     // -2 unread, -1 off, else the current mode
static uint64_t g_bisectAt;   // when mode 0 starts (us)
static uint64_t g_bisectGpu[BISECT_MODES], g_bisectFrames[BISECT_MODES];
static unsigned g_bisectDraws[4], g_bisectTexLogged;

static int BisectMode(void) {
    if (g_bisect == -2) {
        const char* e = getenv("PORT_GPUBISECT");
        g_bisect = e ? 0 : -1;
        g_bisectAt = e ? port_time_us() + (uint64_t)atoi(e) * 1000000ull : 0;
    }
    if (g_bisect < 0) {
        return -1;
    }
    uint64_t now = port_time_us();
    if (now < g_bisectAt) {
        return -1;
    }
    return (int)(((now - g_bisectAt) / (BISECT_SECS * 1000000ull)) % BISECT_MODES);
}

static void BisectTexLog(const CmdDraw* d, int cat) {
    for (int m = 0; m < 2; m++) {
        const GfxTexture* t = d->s.textures[m];
        if (t) {
            port_log("[bisect] tex cat %d map %d: %dx%d levels %d linear %d wrap %d,%d, %d indices", cat, m, t->width,
                     t->height, t->levels, d->s.linear[m], d->s.wrapS[m], d->s.wrapT[m], d->count);
        }
    }
}

static void ReplayDraw(CmdDraw* d) {
    if (r_timeOn) {
        t_phAt = port_time_us();
    }
    int bm = BisectMode();
    if (bm >= 0) {
        int alpha = d->s.tev.alphaTest != 0;
        int blended = d->s.blendType == 1 || d->s.blendType == 3;
        int cat = alpha ? 1 : blended ? 2 : 3;
        g_bisectDraws[cat]++;
        if (g_bisectTexLogged == 1) {
            BisectTexLog(d, cat);
        }
        if (bm == 1 && alpha) {
            return;
        }
        if (bm == 5) {
            d->s.tev.alphaTest = 0;
        }
    }
    if (d->vbCopy) {
        memcpy((void*)d->vb, r_list->data + d->vbData, d->vbCopy);
    }
    VProg* v = GetVProg(&d->s);
    const SceGxmVertexProgram* vp = d->stream ? v->vpSplit[d->idx32 ? 1 : 0][d->streamNrm] : v->vp[d->idx32 ? 1 : 0];
    if (!Apply(&d->s, d->s.modelview, NULL, d->s.cull, d->tex, d->prim, v, vp)) {
        return;
    }
    if (d->stream) {
        sceGxmSetVertexStream(g_ctx, 1, d->stream);
    }
    PHASE(5);
    Submit(d->prim, d->vb, d->idx, d->idx32, d->count);
    PHASE(6);
}

static void ReplayDrawS(const CmdDrawS* d) {
    if (r_timeOn) {
        t_phAt = port_time_us();
    }
    const GfxState* s = d->s;
    int bm = BisectMode();
    if (bm >= 0) {
        int alpha = s->tev.alphaTest != 0;
        int blended = s->blendType == 1 || s->blendType == 3;
        g_bisectDraws[alpha ? 1 : blended ? 2 : 3]++;
        if (bm == 1 && alpha) {
            return;
        }
    }
    VProg* v = GetVProg(s);
    const SceGxmVertexProgram* vp = d->stream ? v->vpSplit[d->idx32 ? 1 : 0][d->streamNrm] : v->vp[d->idx32 ? 1 : 0];
    if (!Apply(s, d->mv, (const float*)(r_list->buf + d->lightsAt), d->cull, d->tex, d->prim, v, vp)) {
        return;
    }
    if (d->stream) {
        sceGxmSetVertexStream(g_ctx, 1, d->stream);
    }
    PHASE(5);
    Submit(d->prim, d->vb, d->idx, d->idx32, d->count);
    PHASE(6);
}

// As gfx_gl.c: the whole window to black / depth 1, then the picture to rgba / z when asked. The
// bars are black already, so one quad over the picture does both.
static void ReplayClear(const CmdClear* c) {
    if (!g_open) {
        return;
    }
    // Widescreen frames clear the sides too (the bars stay black otherwise).
    float ex = c->ext * FRAME_SX;
    float cx0 = OUT_X - ex < 0 ? 0 : OUT_X - ex, cx1 = OUT_X + OUT_W + ex > DISP_W ? DISP_W : OUT_X + OUT_W + ex;
    SetMask(cx0, OUT_Y, cx1, OUT_Y + OUT_H);
    float col[4] = {0, 0, 0, 1};
    if (c->colour) {
        Colour4(col, c->rgba);
    }
    float d = c->depth ? c->z : 1.0f;
    d = d < 0 ? 0 : d > 1 ? 1 : d;
    // No stencil test, and the stencil back to 0 under the picture, as gfx_gl.c's glClear does
    // (the depth test is ALWAYS here, so the depth-pass op applies everywhere).
    sceGxmSetFrontStencilFunc(g_ctx, SCE_GXM_STENCIL_FUNC_ALWAYS, SCE_GXM_STENCIL_OP_KEEP, SCE_GXM_STENCIL_OP_ZERO,
                              SCE_GXM_STENCIL_OP_ZERO, 0xFF, 0xFF);
    sceGxmSetBackStencilFunc(g_ctx, SCE_GXM_STENCIL_FUNC_ALWAYS, SCE_GXM_STENCIL_OP_KEEP, SCE_GXM_STENCIL_OP_ZERO,
                             SCE_GXM_STENCIL_OP_ZERO, 0xFF, 0xFF);
    c_stencil = -1;
    Quad(g_colourFp, cx0, OUT_Y, cx1, OUT_Y + OUT_H, d, col, 1);
}

static void ReplayXfb(const CmdXfb* x) {
    if (!g_open) {
        return;
    }
    if (x->shot >= 0) {
        r_shotNamed = x->shot;
    }
    SceGxmTexture t;
    // YUV420P3_CSC0: three planes (Y, U, V), converted by the texture unit with BT.601 video range,
    // as gfx_present_xfb's CPU conversion did.
    int r = sceGxmTextureInitLinear(&t, x->tex,
                                    x->yuv ? SCE_GXM_TEXTURE_FORMAT_YUV420P3_CSC0 : SCE_GXM_TEXTURE_FORMAT_U8U8U8U8_ABGR,
                                    (unsigned)x->width, (unsigned)x->height, 0);
    if (r >= 0) {
        sceGxmTextureSetUAddrMode(&t, SCE_GXM_TEXTURE_ADDR_CLAMP);
        sceGxmTextureSetVAddrMode(&t, SCE_GXM_TEXTURE_ADDR_CLAMP);
        sceGxmTextureSetMinFilter(&t, SCE_GXM_TEXTURE_FILTER_LINEAR);
        sceGxmTextureSetMagFilter(&t, SCE_GXM_TEXTURE_FILTER_LINEAR);
        SetMask(OUT_X, OUT_Y, OUT_X + OUT_W, OUT_Y + OUT_H);
        SetStencil(SCE_GXM_STENCIL_FUNC_ALWAYS);
        SetFp(g_texFp);
        sceGxmSetFragmentTexture(g_ctx, (unsigned)g_texFpSampler, &t);
        c_texValid[0] = c_texValid[1] = 0;
        Quad(g_texFp, OUT_X, OUT_Y, OUT_X + OUT_W, OUT_Y + OUT_H, 1.0f, NULL, 0);
    } else {
        static int warned;
        if (!warned++) {
            port_log("[gfx] movie texture %dx%d: init 0x%08X", x->width, x->height, (unsigned)r);
        }
    }
}

// The GPU half of the old EndFrame: end the scene, queue it for display.
static void ReplayEnd(void) {
    if (!g_open) {
        return;
    }
    SceGxmNotification n;
    n.address = g_notif;
    n.value = r_frame;
    uint64_t t0 = port_time_us();
    int r = sceGxmEndScene(g_ctx, NULL, &n);
    uint64_t t1 = port_time_us();
    t_end += t1 - t0;
    g_open = 0;
    if (g_gpuSync < 0) {
        g_gpuSync = getenv("PORT_GPUSYNC") != NULL;
    }
    if (g_gpuSync && r >= 0) {
        sceGxmFinish(g_ctx);
        uint64_t dt = port_time_us() - t1;
        t_gpu += dt;
        int bm = BisectMode();
        if (bm >= 0) {
            // the first and last frames of a mode may straddle the switch: skip the mode's first 10
            static int lastMode = -1, inMode;
            if (bm != lastMode) {
                if (lastMode >= 0 && g_bisectFrames[lastMode]) {
                    port_log("[bisect] mode %d (%s): gpu %.2f ms over %llu frames | draws alpha %u blended %u opaque %u",
                             lastMode, s_bisectNames[lastMode],
                             g_bisectGpu[lastMode] / 1000.0 / (double)g_bisectFrames[lastMode],
                             (unsigned long long)g_bisectFrames[lastMode], g_bisectDraws[1] / (unsigned)inMode,
                             g_bisectDraws[2] / (unsigned)inMode, g_bisectDraws[3] / (unsigned)inMode);
                    g_bisectGpu[lastMode] = g_bisectFrames[lastMode] = 0;
                }
                lastMode = bm;
                inMode = 0;
                memset(g_bisectDraws, 0, sizeof(g_bisectDraws));
            }
            inMode++;
            if (inMode > 10) {
                g_bisectGpu[bm] += dt;
                g_bisectFrames[bm]++;
            }
            if (g_bisectTexLogged < 2) {
                g_bisectTexLogged++; // 1: the next frame logs its textures
            }
        }
    }
    if (r < 0) {
        static int warned;
        if (warned++ < 8) {
            port_log("[gfx] sceGxmEndScene: 0x%08X", (unsigned)r);
        }
    }
    if (r >= 0) {
        uint64_t ts = port_time_us();
        MaybeScreenshot(g_dispMem[g_back]); // before it is queued for display
        t_shot += port_time_us() - ts;
    }
    sceGxmPadHeartbeat(&g_dispCs[g_back], g_dispSync[g_back]);
    DispData d;
    d.addr = g_dispMem[g_back];
    uint64_t tq = port_time_us();
    sceGxmDisplayQueueAddEntry(g_dispSync[g_front], g_dispSync[g_back], &d); // blocks while the queue is full
    t_queue += port_time_us() - tq;
    vita_present_count++;
    // A game keeps the system from dimming and suspending while it runs (no one may be pressing
    // buttons: unattended runs, movies). Without it the system suspends the app a few seconds
    // after launch once the auto-standby time has passed.
    sceKernelPowerTick(SCE_KERNEL_POWER_TICK_DEFAULT);
    g_front = g_back;
    g_back = (g_back + 1) % DISP_BUFS;
}

// Draw order for the tile-based GPU. An alpha-tested draw (a fragment program with `discard`) in
// the middle of opaque ones stops the GPU's hidden-surface removal: everything in the tile before
// it is shaded, then it, then hidden-surface removal starts again. The levels draw in grid order,
// opaque and alpha-tested (foliage, fences) mixed, so a foliage-heavy view shaded nearly all its
// layers (Springfield Dam: GPU 25 ms a frame, 9 without the alpha-tested draws). Replay holds the
// alpha-tested draws of a run of plain opaque/alpha-tested draws back and draws them, in their
// order, after the run's opaque ones: before the next draw of any other kind (blended, stencil,
// colour/alpha-write masked, no z), clear, movie frame or the end of the frame. Opaque draws
// first only changes pixels where a blended alpha-tested edge lies over an opaque draw the game
// drew after it: that edge now blends over the opaque surface (as a depth-sorted draw would)
// instead of hiding it with the colour behind. PORT_ZORDER=0: the game's order.
static int g_zorder = -1;
static CmdHdr** g_held;
static int g_nHeld, g_capHeld;

// 1: a plain opaque draw (moves nothing), 2: an alpha-tested draw that may wait for the run's
// end, 0: anything else (ends a run).
static int DrawOrderClass(const CmdHdr* h) {
    const GfxState* s;
    int prim;
    if (h->type == CMD_DRAW) {
        const CmdDraw* d = (const CmdDraw*)(h + 1);
        s = &d->s;
        prim = d->prim;
    } else {
        const CmdDrawS* d = (const CmdDrawS*)(h + 1);
        s = d->s;
        prim = d->prim;
    }
    if (prim != GFX_PRIM_TRIANGLES || !s->zEnable || !s->colourWrite || s->stencilFunc != 7 ||
        s->stencilPass != GFX_STENCIL_KEEP || s->stencilZFail != GFX_STENCIL_KEEP) {
        return 0;
    }
    if (s->tev.alphaTest) {
        return 2;
    }
    return s->blendType == 1 || s->blendType == 3 ? 0 : 1;
}

static void FlushHeld(void) {
    for (int i = 0; i < g_nHeld; i++) {
        if (g_held[i]->type == CMD_DRAW) {
            ReplayDraw((CmdDraw*)(g_held[i] + 1));
        } else {
            ReplayDrawS((const CmdDrawS*)(g_held[i] + 1));
        }
    }
    g_nHeld = 0;
}

static void Replay(CmdList* l) {
    uint64_t t0 = port_time_us();
    r_frame = l->frame;
    r_ringOff = 0;
    r_list = l;
    r_timeOn = g_drawTime > 0 && r_frame % TIME_EVERY == 0;
    SceneNeed();
    if (g_zorder < 0) {
        const char* e = getenv("PORT_ZORDER");
        g_zorder = e ? atoi(e) : 1;
    }
    g_nHeld = 0;
    g_bisectCur = BisectMode();
    for (uint32_t at = 0; at < l->n;) {
        CmdHdr* h = (CmdHdr*)(l->buf + at);
        void* body = h + 1;
        int isDraw = h->type == CMD_DRAW || h->type == CMD_DRAWS;
        int cls = isDraw ? DrawOrderClass(h) : 0;
        if (g_nHeld && h->type != CMD_JOB && h->type != CMD_NOP && h->type != CMD_DATA && cls == 0) {
            FlushHeld();
        }
        switch (h->type) {
        case CMD_DRAW:
        case CMD_DRAWS:
            if (g_zorder > 0 && g_bisectCur != 4 && cls == 2) {
                if (g_nHeld == g_capHeld) {
                    g_capHeld = g_capHeld ? g_capHeld * 2 : 256;
                    g_held = (CmdHdr**)realloc(g_held, sizeof(CmdHdr*) * (size_t)g_capHeld);
                }
                g_held[g_nHeld++] = h;
                break;
            }
            if (h->type == CMD_DRAW) {
                ReplayDraw((CmdDraw*)body);
            } else {
                ReplayDrawS((const CmdDrawS*)body);
            }
            break;
        case CMD_CLEAR:
            ReplayClear((const CmdClear*)body);
            break;
        case CMD_XFB:
            ReplayXfb((const CmdXfb*)body);
            break;
        case CMD_JOB: {
            CmdJob* j = (CmdJob*)body;
            if (j->fn) {
                j->fn(j + 1);
            }
            break;
        }
        }
        at += h->size;
    }
    FlushHeld();
    ReplayEnd();
    if (r_ringOff > g_logRRingPeak) {
        g_logRRingPeak = r_ringOff;
    }
    t_replay += port_time_us() - t0;
}

static int SubmitThread(SceSize args, void* argp) {
    (void)args;
    (void)argp;
    vita_watch_thread("gxm");
    for (;;) {
        if (sceKernelWaitSema(g_goSema, 1, NULL) < 0) {
            return 0;
        }
        Replay(g_pending);
        sceKernelSignalSema(g_doneSema, 1);
    }
}

static int Threaded(void) {
    if (g_threaded < 0) {
        const char* e = getenv("PORT_GXM_THREAD");
        g_threaded = 0;
        if (!(e && *e == '0')) {
            g_goSema = sceKernelCreateSema("gxm_go", 0, 0, 1, NULL);
            g_doneSema = sceKernelCreateSema("gxm_done", 0, 1, 1, NULL);
            // Above the game thread's priority (it waits for this one at the swap), on cores 1-2
            // (core 0 has the skinning helper this thread splits with). A big stack: the shader
            // compiler runs on it.
            SceUID t = g_goSema >= 0 && g_doneSema >= 0
                           ? sceKernelCreateThread("gxm", SubmitThread, 0x10000100 - 10, 1024 * 1024, 0,
                                                   vita_aux_cores() ? SCE_KERNEL_CPU_MASK_USER_1
                                                                    : SCE_KERNEL_CPU_MASK_USER_1 | SCE_KERNEL_CPU_MASK_USER_2,
                                                   NULL)
                           : -1;
            if (t >= 0 && sceKernelStartThread(t, 0, NULL) >= 0) {
                g_threaded = 1;
            }
        }
        port_log("[gfx] submission thread %s", g_threaded ? "up" : "off (replayed at the swap)");
    }
    return g_threaded;
}

void vita_gfx_stop(void) {
    if (g_threaded > 0) {
        SceUInt timeout = 2000000; // the done token is never given back: the game thread's next
        if (sceKernelWaitSema(g_doneSema, 1, &timeout) >= 0 && g_ok) { // hand-off waits until the process ends
            sceGxmFinish(g_ctx);
        }
    }
}

// Waits until the submission thread has nothing in flight.
static void WaitIdle(void) {
    if (g_threaded > 0) {
        uint64_t t0 = port_time_us();
        sceKernelWaitSema(g_doneSema, 1, NULL);
        sceKernelSignalSema(g_doneSema, 1);
        t_rwait += port_time_us() - t0;
    }
}

// The game thread's half of the old EndFrame: hand the recorded frame over, start the next one.
static void Handoff(void) {
    CmdList* l = &g_lists[g_rec];
    l->frame = g_frame;
    if (Threaded()) {
        uint64_t t0 = port_time_us();
        sceKernelWaitSema(g_doneSema, 1, NULL); // the previous frame is replayed
        t_rwait += port_time_us() - t0;
        g_pending = l;
        g_rec ^= 1;
        sceKernelSignalSema(g_goSema, 1);
    } else {
        Replay(l);
    }
    g_lists[g_rec].n = 0;
    g_lists[g_rec].dn = 0;
    g_slot = NULL;
    g_sharedLightsAt = UINT32_MAX;
    g_frame++;
    RingFrame();
    ProcessFrees();
    PeriodicLog();
}

void* gfx_defer(void (*fn)(void* data), int size) {
    if (!g_ok) {
        return NULL;
    }
    CmdJob* j = (CmdJob*)CmdPush(CMD_JOB, sizeof(CmdJob) + (uint32_t)size);
    if (!j) {
        return NULL;
    }
    j->fn = fn;
    return j + 1;
}

void gfx_deferred_flush(const void* key) {
    if (!g_ok) {
        return;
    }
    WaitIdle();
    CmdList* l = &g_lists[g_rec];
    for (uint32_t at = 0; at < l->n;) {
        CmdHdr* h = (CmdHdr*)(l->buf + at);
        if (h->type == CMD_JOB) {
            CmdJob* j = (CmdJob*)(h + 1);
            if (j->fn && *(const void* const*)(j + 1) == key) {
                j->fn(j + 1);
                j->fn = NULL;
            }
        }
        at += h->size;
    }
}

void gfx_take_stats(int* draws, int* verts) {
    *draws = s_statDraws;
    *verts = s_statVerts;
    s_statDraws = s_statVerts = 0;
}

const char* gfx_take_timing(int frames) {
    static char text[1024];
    double k = frames > 0 ? 1.0 / (1000.0 * frames) : 0;
    // Frames shown per second (the display's view: with run-ahead the game thread's own rate
    // swings while the display holds 60).
    static uint64_t s_flipAt;
    static unsigned s_flipsAt;
    uint64_t now = port_time_us();
    unsigned flips = __atomic_load_n(&g_flips, __ATOMIC_RELAXED);
    double shown = s_flipAt && now > s_flipAt ? (flips - s_flipsAt) * 1e6 / (double)(now - s_flipAt) : 0.0;
    s_flipAt = now;
    s_flipsAt = flips;
    snprintf(text, sizeof(text),
             " | display %.1f fps | gfx: record %.2f, wait for submission %.2f | submission thread %.2f (endscene %.2f, queue %.2f), "
             "ring wait %.2f, shot %.2f",
             shown, t_submit * k * TIME_EVERY, t_rwait * k, t_replay * k, t_end * k, t_queue * k, t_ring * k,
             t_shot * k);
    if (g_drawTime > 0) {
        size_t n = strlen(text);
        double kp = k * TIME_EVERY;
        snprintf(text + n, sizeof(text) - n,
                 " | in submission: clip %.2f, programs %.2f, vertex uniforms %.2f, fragment uniforms %.2f, "
                 "textures+state %.2f, copies %.2f, draw %.2f",
                 t_ph[0] * kp, t_ph[1] * kp, t_ph[2] * kp, t_ph[3] * kp, t_ph[4] * kp, t_ph[5] * kp, t_ph[6] * kp);
        memset(t_ph, 0, sizeof(t_ph));
    }
    if (g_gpuSync > 0) {
        size_t n = strlen(text);
        snprintf(text + n, sizeof(text) - n, ", gpu %.2f", t_gpu * k);
    }
    t_submit = t_end = t_queue = t_ring = t_shot = t_gpu = t_replay = t_rwait = 0;
    {
        char threads[512];
        vita_thread_cpu_report(threads, sizeof(threads));
        extern uint64_t vita_log_us, vita_log_max_us;
        uint64_t logUs = vita_log_us, logMax = vita_log_max_us;
        vita_log_us = vita_log_max_us = 0;
        extern unsigned long long port_dvd_us, port_dvd_max_us, port_dvd_bytes, port_dvd_reads, port_dvd_wait_us;
        port_log("[threads] CPU ms since the last line, @core/affinity:%s | log writes %.1f ms (max %.1f) | "
                 "disc reads %.1f ms (max %.1f) %llu KB, %llu reads, callers waited %.1f ms",
                 threads, logUs / 1000.0, logMax / 1000.0, port_dvd_us / 1000.0, port_dvd_max_us / 1000.0,
                 port_dvd_bytes / 1024, port_dvd_reads, port_dvd_wait_us / 1000.0);
        port_dvd_us = port_dvd_max_us = port_dvd_bytes = port_dvd_reads = port_dvd_wait_us = 0;
    }
    return text;
}

static int DrawTiming(void) {
    if (g_drawTime < 0) {
        const char* e = getenv("PORT_GFXTIME");
        g_drawTime = e && *e == '1';
    }
    return g_drawTime > 0 && g_frame % TIME_EVERY == 0;
}

// The texture descriptors of a draw (sampler state applied), for the TEV stages' tex maps only:
// a map no stage samples may hold a stale pointer.
static void RecordTex(const GfxState* s, SceGxmTexture* tex);
static void RecordTextures(CmdDraw* d) { RecordTex(&d->s, d->tex); }

static void RecordTex(const GfxState* s, SceGxmTexture* tex) {
    int used[2] = {0, 0};
    for (int i = 0; i < s->tev.numStages && i < 3; i++) {
        uint8_t m = s->tev.stages[i].texMap;
        if (m == 0) {
            used[0] = 1;
        } else if (m != 0xFF) {
            used[1] = 1;
        }
    }
    for (int m = 0; m < 2; m++) {
        GfxTexture* t = used[m] ? s->textures[m] : NULL;
        if (t && t->data && t->descOk) {
            if (t->unset) {
                TexZeroUnset(t);
            }
            TexApplySampler(t, s->wrapS[m], s->wrapT[m], s->linear[m] ? 1 : 0);
            t->lastUse = g_frame;
            tex[m] = t->gxm;
        } else {
            tex[m] = g_dummyTex;
        }
    }
}

// The game builds each draw's state in place in the command list (no copy), see gx_state.cpp. A
// slot whose draw is dropped stays a NOP.
GfxState* gfx_state_slot(void) {
    static GfxState scratch;
    g_slot = g_ok ? (CmdDraw*)CmdPush(CMD_NOP, sizeof(CmdDraw)) : NULL;
    return g_slot ? &g_slot->s : &scratch;
}

// The command for a draw of `state`: its slot, else a new one with a copy of it.
static CmdDraw* TakeDraw(const GfxState* state) {
    CmdDraw* d = g_slot;
    g_slot = NULL;
    if (d && state == &d->s) {
        ((CmdHdr*)d - 1)->type = CMD_DRAW;
        d->vbCopy = 0;
        return d;
    }
    d = (CmdDraw*)CmdPush(CMD_DRAW, sizeof(CmdDraw));
    if (d) {
        memcpy(&d->s, state, sizeof(GfxState));
        d->vbCopy = 0;
    }
    return d;
}

static void DrawImpl(const GfxState* state, int prim, const GfxVertex* verts, int numVerts, const uint16_t* indices,
                     int numIndices) {
    if (numVerts <= 0) {
        return;
    }
    s_statDraws++;
    s_statVerts += numVerts;
    if (!g_ok) {
        return;
    }
    if (prim == GFX_PRIM_TRIANGLES && state->cull == 3) {
        return; // GX_CULL_ALL
    }
    int idx32;
    const void* idx;
    int count;
    if (indices && numIndices) {
        // Indices below numVerts; 16-bit ones must stay below 64000 on GXM.
        idx32 = numVerts > SEQ16_COUNT;
        count = numIndices;
        if (idx32) {
            uint32_t* d = (uint32_t*)RingAlloc((uint32_t)numIndices * 4, 16);
            if (!d) {
                return;
            }
            for (int i = 0; i < numIndices; i++) {
                d[i] = indices[i];
            }
            idx = d;
        } else {
            void* d = RingAlloc((uint32_t)numIndices * 2, 16);
            if (!d) {
                return;
            }
            memcpy(d, indices, (size_t)numIndices * 2);
            idx = d;
        }
    } else {
        count = numVerts > SEQ32_COUNT ? SEQ32_COUNT : numVerts;
        idx32 = count > SEQ16_COUNT;
        idx = idx32 ? (const void*)g_seq32 : (const void*)g_seq16;
    }
    uint32_t vbSize = (uint32_t)numVerts * sizeof(GfxVertex);
    void* vb = RingAlloc(vbSize, 16);
    if (!vb) {
        return;
    }
    // Large vertex sets go to the ring on the submission thread (CmdDraw.vbCopy).
    uint32_t data = vbSize >= 1024 ? DataPush(verts, vbSize) : UINT32_MAX;
    if (data == UINT32_MAX) {
        memcpy(vb, verts, vbSize);
    }
    CmdDraw* d = TakeDraw(state);
    if (!d) {
        return;
    }
    if (data != UINT32_MAX) {
        d->vbCopy = vbSize;
        d->vbData = data;
    }
    RecordTextures(d);
    d->vb = vb;
    d->stream = NULL;
    d->idx = idx;
    d->prim = prim;
    d->count = count;
    d->idx32 = (uint8_t)idx32;
    d->streamNrm = 0;
}

static void DrawMeshImpl(const GfxState* state, GfxMesh* mesh) {
    if (!mesh || mesh->count == 0) {
        return;
    }
    s_statDraws++;
    s_statVerts += mesh->count;
    if (!g_ok || !mesh->vb) {
        return;
    }
    if (mesh->prim == GFX_PRIM_TRIANGLES && state->cull == 3) {
        return; // GX_CULL_ALL
    }
    const void* vb = mesh->vb;
    if (mesh->staging) {
        // A ring copy lasts for its frame; a rewrite after a draw needs a new one (the GPU reads
        // the old one later in the frame).
        if (mesh->stagingDirty || mesh->ringFrame != g_frame || !mesh->ringVb) {
            void* r = RingAlloc((uint32_t)mesh->numVerts * sizeof(GfxVertex), 16);
            if (!r) {
                return;
            }
            memcpy(r, mesh->staging, (size_t)mesh->numVerts * sizeof(GfxVertex));
            mesh->ringVb = r;
            mesh->ringFrame = g_frame;
            mesh->stagingDirty = 0;
        }
        vb = mesh->ringVb;
    }
    CmdDraw* d = TakeDraw(state);
    if (!d) {
        return;
    }
    RecordTextures(d);
    int split = mesh->stream && mesh->streamFrame == g_frame;
    d->vb = vb;
    d->stream = split ? mesh->stream : NULL;
    d->idx = mesh->ib ? mesh->ib : mesh->idx32 ? (const void*)g_seq32 : (const void*)g_seq16;
    d->prim = mesh->prim;
    d->count = mesh->count;
    d->idx32 = (uint8_t)mesh->idx32;
    d->streamNrm = (uint8_t)mesh->streamNrm;
}


void gfx_draw_mesh_shared(const GfxState* shared, const float* lights, unsigned lightsSerial,
                          const float* modelview, int cull, GfxMesh* mesh) {
    if (!mesh || mesh->count == 0) {
        return;
    }
    s_statDraws++;
    s_statVerts += mesh->count;
    if (!g_ok || !mesh->vb) {
        return;
    }
    if (mesh->prim == GFX_PRIM_TRIANGLES && cull == 3) {
        return; // GX_CULL_ALL
    }
    const void* vb = mesh->vb;
    if (mesh->staging) { // as DrawMeshImpl
        if (mesh->stagingDirty || mesh->ringFrame != g_frame || !mesh->ringVb) {
            void* r = RingAlloc((uint32_t)mesh->numVerts * sizeof(GfxVertex), 16);
            if (!r) {
                return;
            }
            memcpy(r, mesh->staging, (size_t)mesh->numVerts * sizeof(GfxVertex));
            mesh->ringVb = r;
            mesh->ringFrame = g_frame;
            mesh->stagingDirty = 0;
        }
        vb = mesh->ringVb;
    }
    g_slot = NULL;
    if (g_sharedLightsAt == UINT32_MAX || g_sharedLightsSerial != lightsSerial) {
        float* g = (float*)CmdPush(CMD_DATA, 48 * sizeof(float));
        if (!g) {
            return;
        }
        memcpy(g, lights, 48 * sizeof(float));
        g_sharedLightsAt = (uint32_t)((uint8_t*)g - g_lists[g_rec].buf);
        g_sharedLightsSerial = lightsSerial;
    }
    CmdDrawS* d = (CmdDrawS*)CmdPush(CMD_DRAWS, sizeof(CmdDrawS));
    if (!d) {
        return;
    }
    d->lightsAt = g_sharedLightsAt;
    d->s = shared;
    memcpy(d->mv, modelview, sizeof(d->mv));
    RecordTex(shared, d->tex);
    int split = mesh->stream && mesh->streamFrame == g_frame;
    d->vb = vb;
    d->stream = split ? mesh->stream : NULL;
    d->idx = mesh->ib ? mesh->ib : mesh->idx32 ? (const void*)g_seq32 : (const void*)g_seq16;
    d->prim = mesh->prim;
    d->count = mesh->count;
    d->idx32 = (uint8_t)mesh->idx32;
    d->streamNrm = (uint8_t)mesh->streamNrm;
    d->cull = (uint8_t)cull;
}

void gfx_draw(const GfxState* state, int prim, const GfxVertex* verts, int numVerts, const uint16_t* indices,
              int numIndices) {
    if (!DrawTiming()) {
        DrawImpl(state, prim, verts, numVerts, indices, numIndices);
        return;
    }
    uint64_t t0 = port_time_us();
    DrawImpl(state, prim, verts, numVerts, indices, numIndices);
    t_submit += port_time_us() - t0;
}

// Vertices a deferred job writes on the submission thread (the shadow volumes): frame ring
// memory, drawn in place.
GfxVertex* gfx_frame_vertices(int numVerts) {
    if (!g_ok || numVerts <= 0 || !Threaded()) {
        return NULL;
    }
    return (GfxVertex*)RingAlloc((uint32_t)numVerts * sizeof(GfxVertex), 16);
}

void gfx_draw_frame_vertices(const GfxState* state, const GfxVertex* verts, int numVerts) {
    if (numVerts <= 0) {
        return;
    }
    s_statDraws++;
    s_statVerts += numVerts;
    if (!g_ok || state->cull == 3) {
        return;
    }
    int count = numVerts > SEQ32_COUNT ? SEQ32_COUNT : numVerts;
    int idx32 = count > SEQ16_COUNT;
    CmdDraw* d = TakeDraw(state);
    if (!d) {
        return;
    }
    RecordTextures(d);
    d->vb = verts;
    d->stream = NULL;
    d->idx = idx32 ? (const void*)g_seq32 : (const void*)g_seq16;
    d->prim = GFX_PRIM_TRIANGLES;
    d->count = count;
    d->idx32 = (uint8_t)idx32;
    d->streamNrm = 0;
}

void gfx_draw_mesh(const GfxState* state, GfxMesh* mesh) {
    if (!DrawTiming()) {
        DrawMeshImpl(state, mesh);
        return;
    }
    uint64_t t0 = port_time_us();
    DrawMeshImpl(state, mesh);
    t_submit += port_time_us() - t0;
}

// --- Frames ------------------------------------------------------------------------------------
void gfx_begin_frame(void) {}

// Widescreen: the 960x544 display holds 117 frame-scaled pixels beside the 726-wide picture.
static float g_frameExt; // main thread; copied into the frame's clear

float gfx_wide_extent(void) {
    return (float)OUT_X / FRAME_SX;
}

void gfx_set_frame_extent(float extent) {
    g_frameExt = extent;
}

void gfx_clear(int colour, int depth, const uint8_t rgba[4], float z) {
    if (!g_ok) {
        return;
    }
    CmdClear* c = (CmdClear*)CmdPush(CMD_CLEAR, sizeof(CmdClear));
    if (!c) {
        return;
    }
    c->colour = colour;
    c->depth = depth;
    memcpy(c->rgba, rgba, 4);
    c->z = z;
    c->ext = g_frameExt;
}

void gfx_present(void) {
    if (!g_ok) {
        return;
    }
    Handoff();
}

// An external framebuffer the game wrote itself (the movie player): 32-bit words, each two pixels
// as Y0 << 24 | U << 16 | Y1 << 8 | V. Converted (BT.601 video range) into a texture in this
// frame's ring memory, drawn over the picture, presented.
void gfx_present_xfb(const uint32_t* xfb, int width, int height, int strideWords) {
    if (!g_ok || width <= 0 || height <= 0) {
        return;
    }
    int stride = ALIGN(width, 8);
    uint64_t tc = port_time_us();
    uint32_t* tex = (uint32_t*)RingAlloc((uint32_t)stride * (uint32_t)height * 4, 256);
    if (!tex) {
        Handoff();
        return;
    }
    for (int y = 0; y < height; y++) {
        const uint32_t* in = xfb + (size_t)y * strideWords;
        uint32_t* out = tex + (size_t)y * stride;
        for (int x = 0; x < width; x += 2) {
            uint32_t w = *in++;
            int ys[2] = {(int)(w >> 24), (int)((w >> 8) & 0xFF)};
            int u = (int)((w >> 16) & 0xFF) - 128, v = (int)(w & 0xFF) - 128;
            for (int k = 0; k < 2 && x + k < width; k++) {
                int c = (ys[k] - 16) * 298;
                int r = (c + 409 * v + 128) >> 8;
                int g = (c - 100 * u - 208 * v + 128) >> 8;
                int b = (c + 516 * u + 128) >> 8;
                r = r < 0 ? 0 : r > 255 ? 255 : r;
                g = g < 0 ? 0 : g > 255 ? 255 : g;
                b = b < 0 ? 0 : b > 255 ? 255 : b;
                *out++ = 0xFF000000u | (uint32_t)b << 16 | (uint32_t)g << 8 | (uint32_t)r;
            }
        }
    }
    if (port_fmvtime_on()) {
        port_fmvtime_add(FMV_CONVERT, port_time_us() - tc);
    }
    CmdXfb* x = (CmdXfb*)CmdPush(CMD_XFB, sizeof(CmdXfb));
    if (x) {
        x->tex = tex;
        x->width = width;
        x->height = height;
        x->yuv = 0;
        x->shot = -1;
    }
    Handoff();
}

// A planar YUV 4:2:0 movie frame: copied as it is into this frame's ring memory and drawn as a
// YUV420P3 texture (the texture unit converts it), so the CPU neither packs YUY2 nor converts.
// PORT_FMV_CPU=1 keeps the old route (YUY2 framebuffer, CPU conversion) for comparisons.
int gfx_present_yuv420(const uint8_t* yuv, int width, int height) {
    static int cpu = -1;
    if (cpu < 0) {
        const char* e = getenv("PORT_FMV_CPU");
        cpu = e && *e == '1';
    }
    if (cpu || !g_ok || width <= 0 || height <= 0 || (width & 15) || (height & 1)) {
        return 0;
    }
    // PORT_FMV_AB=<n>: every n-th frame is also shown converted on the CPU first (as the YUY2
    // route did: each 2x2 pixels share one U, V; BT.601 video range), and both get a screenshot
    // (shots/fmvNNN_cpu.bmp, fmvNNN_gpu.bmp).
    static int ab = -1, frames;
    if (ab < 0) {
        const char* e = getenv("PORT_FMV_AB");
        ab = e ? atoi(e) : 0;
    }
    int shot = -1;
    if (ab > 0 && frames++ % ab == ab - 1) {
        shot = (frames / ab) * 2;
        uint32_t* rgba = (uint32_t*)RingAlloc((uint32_t)width * (uint32_t)height * 4, 256);
        CmdXfb* x = rgba ? (CmdXfb*)CmdPush(CMD_XFB, sizeof(CmdXfb)) : NULL;
        if (x) {
            const uint8_t* up = yuv + width * height;
            const uint8_t* vp = up + (width / 2) * (height / 2);
            for (int y = 0; y < height; y++) {
                for (int i = 0; i < width; i++) {
                    int u = up[(y / 2) * (width / 2) + i / 2] - 128, v = vp[(y / 2) * (width / 2) + i / 2] - 128;
                    int c = (yuv[y * width + i] - 16) * 298;
                    int r = (c + 409 * v + 128) >> 8;
                    int g = (c - 100 * u - 208 * v + 128) >> 8;
                    int b = (c + 516 * u + 128) >> 8;
                    r = r < 0 ? 0 : r > 255 ? 255 : r;
                    g = g < 0 ? 0 : g > 255 ? 255 : g;
                    b = b < 0 ? 0 : b > 255 ? 255 : b;
                    rgba[y * width + i] = 0xFF000000u | (uint32_t)b << 16 | (uint32_t)g << 8 | (uint32_t)r;
                }
            }
            x->tex = rgba;
            x->width = width;
            x->height = height;
            x->yuv = 0;
            x->shot = shot;
            Handoff();
        }
    }
    uint32_t size = (uint32_t)width * (uint32_t)height * 3 / 2;
    uint64_t tc = port_time_us();
    void* tex = RingAlloc(size, 256);
    if (!tex) {
        return 0;
    }
    memcpy(tex, yuv, size);
    if (port_fmvtime_on()) {
        port_fmvtime_add(FMV_CONVERT, port_time_us() - tc);
    }
    CmdXfb* x = (CmdXfb*)CmdPush(CMD_XFB, sizeof(CmdXfb));
    if (x) {
        x->tex = tex;
        x->width = width;
        x->height = height;
        x->yuv = 1;
        x->shot = shot >= 0 ? shot + 1 : -1;
    }
    Handoff();
    return 1;
}
