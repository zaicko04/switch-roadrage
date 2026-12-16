// The port's gcTexture (replaces src/game/gcTexture.cpp, see port/excluded_units.txt).
//
// Create / Lock follow the decompiled code, so the loaders see the same pixel formats and lock
// layouts. The buffer stays in the game's linear layout (rows bottom-up when the texture
// converts, as on the GameCube, which keeps pure3d's texture coordinates right). Unlock and
// SetPalette only mark levels dirty; Select decodes them to RGBA8 and uploads them the first time
// the texture is used afterwards (pure3d sets the palette after unlocking).
//
// Port state lives in the GameCube object members: m_texObj holds a PortTexState, m_tlut the
// palette (ARGB words) and its size.
#include "pddi/gc/gcTexture.h"
#include "pddi/gc/gcShader.h"
#include "sdk/os.h"

#include "PortGX.h"
#include "port/platform.h"

#include <stdlib.h>
#include <string.h>

struct PortTexState {
    GfxTexture* gfx;
    unsigned int dirty; // bit per mip level
    int alphaPlane;     // holds a GXCopyTex of the EFB alpha plane (nothing to upload)
    int prewarmQueued;  // on the prewarm lists (gcDisplay.cpp)
    unsigned lastUse;   // s_frame of the last Select (eviction)
    int resident;       // index in s_resident + 1 while there is a GPU copy
};

static inline PortTexState* State(GXTexObj* obj) { return (PortTexState*)obj; }
static inline unsigned int* Palette(GXTlutObj* tlut) { return (unsigned int*)tlut->dummy[0]; }
typedef char PortTexStateFits[sizeof(PortTexState) <= sizeof(GXTexObj) ? 1 : -1];

// --- Eviction ----------------------------------------------------------------------------------
// The GPU copy of a texture is a cache of m_bits (the disc's texels stay on the CPU side). The
// combined world (PORT_WORLD=1) holds six levels' textures, more than the Vita's GPU memory: when
// it runs low, the textures not drawn for longest lose their GPU copy and are decoded again at
// their next Select.
static gcTexture** s_resident;
static int s_residentCount, s_residentCap;
static unsigned s_frame = 1;

static void ResidentAdd(gcTexture* t, PortTexState* st) {
    if (s_residentCount == s_residentCap) {
        int cap = s_residentCap ? s_residentCap * 2 : 1024;
        gcTexture** p = new gcTexture*[cap];
        if (s_residentCount) {
            memcpy(p, s_resident, s_residentCount * sizeof(gcTexture*));
        }
        delete[] s_resident;
        s_resident = p;
        s_residentCap = cap;
    }
    s_resident[s_residentCount++] = t;
    st->resident = s_residentCount;
}

static void ResidentRemove(PortTexState* st) {
    if (!st->resident) {
        return;
    }
    int i = st->resident - 1;
    gcTexture* last = s_resident[--s_residentCount];
    s_resident[i] = last;
    ((PortTexState*)&last->m_texObj)->resident = i + 1;
    st->resident = 0;
}

static int CompareLastUse(const void* a, const void* b) {
    unsigned x = ((PortTexState*)&(*(gcTexture* const*)a)->m_texObj)->lastUse;
    unsigned y = ((PortTexState*)&(*(gcTexture* const*)b)->m_texObj)->lastUse;
    return x < y ? -1 : x > y;
}

void PortTextureEvict(void) {
    s_frame++;
    if (!port_world() || (s_frame & 31) != 0) {
        return;
    }
    const unsigned low = 16u << 20, target = 32u << 20;
    unsigned freeBytes = gfx_free_bytes();
    static int s_test = -1; // PORT_EVICT_TEST=1: act as if always low (tests the rebuild on PC)
    if (s_test < 0) {
        const char* e = getenv("PORT_EVICT_TEST");
        s_test = e && e[0] == '1';
    }
    if (s_test) {
        freeBytes = 0;
    }
    if (freeBytes >= low) {
        return;
    }
    // Candidates: not drawn for 3 s, oldest first.
    gcTexture** list = new gcTexture*[s_residentCount + 1];
    int n = 0;
    for (int i = 0; i < s_residentCount; i++) {
        PortTexState* st = (PortTexState*)&s_resident[i]->m_texObj;
        if (!st->alphaPlane && s_frame - st->lastUse > 180) {
            list[n++] = s_resident[i];
        }
    }
    qsort(list, n, sizeof(gcTexture*), CompareLastUse);
    unsigned freed = 0;
    int evicted = 0;
    for (int i = 0; i < n && freeBytes + freed < target; i++) {
        gcTexture* t = list[i];
        freed += t->PortEvict();
        evicted++;
    }
    delete[] list;
    port_log("[texture] GPU memory low (%u KB free): released %d textures not drawn for 3 s (%u KB)\n",
             freeBytes / 1024, evicted, freed / 1024);
}

unsigned gcTexture::PortEvict() {
    PortTexState* st = State(&m_texObj);
    for (int i = 0; i < 2; i++) {
        if (g_portGX.textures[i] == st->gfx) {
            g_portGX.textures[i] = 0;
        }
    }
    unsigned bytes = 0;
    for (int level = 0; level <= m_nMip; level++) {
        int w = m_width >> level, h = m_height >> level;
        bytes += (unsigned)((w < 8 ? 8 : (w + 7) & ~7) * (h < 1 ? 1 : h) * 4);
    }
    gfx_texture_destroy(st->gfx);
    st->gfx = 0;
    st->dirty = (2u << m_nMip) - 1;
    ResidentRemove(st);
    return bytes;
}

// A texture never drawn changed: queued to be decoded before its first draw (PortGX.h, prewarm).
static inline void Fresh(PortTexState* st, gcTexture* t) {
    if (!st->gfx && !st->prewarmQueued) {
        st->prewarmQueued = 1;
        PortPrewarmAdd(0, t);
    }
}

// The three lock slots a texture can hold at once.
struct gcTextureLockPool {
    gcTextureLockPool() {
        owner[0] = 0;
        owner[1] = 0;
        owner[2] = 0;
    }
    pddiLockInfo info[3];
    gcTexture* owner[3];
};
static gcTextureLockPool s_locks;

// 0x80199864
extern "C" void fn_80199864(gcTevStage* tev, int stage) {
    fn_800EB180(stage, tev->texCoord, tev->texMap, tev->channel);
    fn_800EACE8(stage, tev->combiner->color->op, 0, tev->combiner->color->scale, 1, 0);
    fn_800EABE4(stage, tev->combiner->color->in[0], tev->combiner->color->in[1],
                tev->combiner->color->in[2], tev->combiner->color->in[3]);
    fn_800EADA8(stage, tev->combiner->alpha->op, 0, tev->combiner->alpha->scale, 1, 0);
    fn_800EAC64(stage, tev->combiner->alpha->in[0], tev->combiner->alpha->in[1],
                tev->combiner->alpha->in[2], tev->combiner->alpha->in[3]);
}

// The 32-bit lock layout (every format's lock info starts out with it).
static inline void SetLockLayout(pddiLockInfo* info) {
    info->rPos = 0;
    info->rShift = 8;
    info->gPos = 8;
    info->gShift = 0;
    info->bPos = 24;
    info->bShift = 0;
    info->aPos = 0;
    info->aShift = 24;
    info->rMask = 0xFF00;
    info->gMask = 0xFF0000;
    info->bMask = 0xFF000000;
    info->aMask = 0xFF;
}

// 0x80199934
// Picks the pddi pixel format for type / bpp / alphaDepth, fills the lock info and
// the GX texture format; 0 = unsupported.
static int PickFormat(int type, int bpp, int alphaDepth, pddiLockInfo* info, int* gxFormat) {
    info->depth = bpp;
    info->format = 0;
    info->native = false;
    SetLockLayout(info);
    switch (type) {
    case 0:
        switch (alphaDepth) {
        case 0:
            if (bpp <= 16) {
                return 1;
            }
            info->native = true;
            SetLockLayout(info);
            *gxFormat = 6;
            return 6;
        case 1:
            if (bpp <= 16) {
                return 2;
            }
            info->native = true;
            SetLockLayout(info);
            *gxFormat = 6;
            return 6;
        default:
            if (bpp <= 16) {
                return 0;
            }
            info->native = true;
            SetLockLayout(info);
            *gxFormat = 6;
            return 6;
        }
    case 1:
        if (bpp == 4) {
            info->native = true;
            *gxFormat = 8;
            return 8;
        }
        if (bpp == 8) {
            info->native = true;
            *gxFormat = 9;
            return 7;
        }
        break;
    case 2:
        if (bpp == 8 && alphaDepth == 8) {
            info->native = true;
            *gxFormat = 1;
            return 9;
        }
        if (bpp == 8 && alphaDepth == 4) {
            info->native = true;
            *gxFormat = 2;
            return 9;
        }
        if (bpp == 8 && alphaDepth == 0) {
            info->native = true;
            *gxFormat = 1;
            return 9;
        }
        if (bpp == 4 && alphaDepth == 0) {
            info->native = true;
            *gxFormat = 0;
            return 9;
        }
        if (bpp == 4 && alphaDepth == 4) {
            info->native = true;
            *gxFormat = 0;
            return 9;
        }
        return 0;
    case 3:
        return 0;
    case 4:
        info->native = true;
        *gxFormat = 14;
        return 11;
    case 5:
    case 6:
    case 7:
    case 8:
        return 0;
    case 10:
        if (bpp == 24) {
            *gxFormat = 6;
            return 17;
        }
        if (bpp == 16) {
            *gxFormat = 3;
            return 18;
        }
        if (bpp == 8) {
            *gxFormat = 1;
            return 19;
        }
        break;
    }
    return 0;
}

static int LevelSize(int width, int height, int level) {
    int w = width >> level, h = height >> level;
    if (w < 8) {
        w = 8;
    }
    if (h < 8) {
        h = 8;
    }
    return w * h * 4;
}

// 0x80199C8C
bool gcTexture::Create(int width, int height, int bpp, int alphaDepth, int nMip, int type,
                       int usage) {
    m_width = width;
    m_height = height;
    m_bpp = bpp;
    m_alphaDepth = alphaDepth;
    m_wrap = 1;
    m_nMip = nMip;
    m_type = type;
    pddiLockInfo info;
    m_format = PickFormat(m_type, m_bpp, m_alphaDepth, &info, &m_gxFormat);
    info.format = m_format;
    if (m_format == 11) {
        m_bpp = 4;
    }
    if (m_format == 0) {
        m_lastError = 0xCA;
        return false;
    }
    if (nMip >= 6) {
        m_lastError = 0xC9;
        return false;
    }
    if ((m_width & (m_width - 1)) || (m_height & (m_height - 1))) {
        if (m_nMip) {
            m_lastError = 0xC8;
            return false;
        }
        m_wrap = 0;
    }
    if (m_width > 1024 || m_height > 1024) {
        m_lastError = 0xC9;
        return false;
    }
    // Room for every level at 32 bits per pixel (at least 8x8), whatever the format.
    int total = 0;
    for (int i = 0; i < m_nMip + 1; i++) {
        total += LevelSize(m_width, m_height, i);
    }
    m_bits[0] = new unsigned char[total];
    memset(m_bits[0], 0, total);
    int offset = 0;
    for (int i = 1; i < m_nMip + 1; i++) {
        offset += LevelSize(m_width, m_height, i - 1);
        m_bits[i] = m_bits[0] + offset;
    }
    m_convert = true;
    if (m_type == 10) {
        m_convert = false;
    }
    return true;
}

// 0x80199ED8
gcTexture::gcTexture(gcContext* context) {
    m_context = context;
    m_nMip = 0;
    m_bits[0] = 0;
    memset(&m_texObj, 0, sizeof(m_texObj));
    m_tlut.dummy[0] = 0;
    m_tlut.dummy[1] = 0;
    m_tlut.dummy[2] = 0;
}

// 0x80199FAC
gcTexture::~gcTexture() {
    if (State(&m_texObj)->prewarmQueued) {
        PortPrewarmRemove(0, this);
    }
    PortGXMarkAlphaPlane(State(&m_texObj)->gfx, 0);
    for (int i = 0; i < 2; i++) {
        if (g_portGX.textures[i] == State(&m_texObj)->gfx) {
            g_portGX.textures[i] = 0;
        }
    }
    gfx_texture_destroy(State(&m_texObj)->gfx);
    ResidentRemove(State(&m_texObj));
    delete[] m_bits[0];
    delete[] Palette(&m_tlut);
}

int gcTexture::GetPixelFormat() { return m_format; }
int gcTexture::GetWidth() { return m_width; }
int gcTexture::GetHeight() { return m_height; }
int gcTexture::GetDepth() { return m_bpp; }
int gcTexture::GetNumMipMaps() { return m_nMip; }
int gcTexture::GetAlphaDepth() { return m_alphaDepth; }

// 0x8019A084
pddiLockInfo* gcTexture::Lock(int mip, void* rect) {
    pddiLockInfo* info = 0;
    for (int i = 0; i < 3; i++) {
        if (!s_locks.owner[i]) {
            s_locks.owner[i] = this;
            info = &s_locks.info[i];
            break;
        }
    }
    if (!info) {
        port_fatal("[pddi] more than three textures locked");
    }
    if (!m_bits[0]) {
        return 0;
    }
    m_format = PickFormat(m_type, m_bpp, m_alphaDepth, info, &m_gxFormat);
    info->format = m_format;
    info->width = m_width >> mip;
    int pitch = (info->width * m_bpp) / 8;
    info->height = m_height >> mip;
    info->depth = m_bpp;
    switch (m_format) {
    case 11:
    case 17:
    case 18:
    case 19:
        info->pitch = pitch;
        info->bits = m_bits[mip];
        break;
    default:
        if (m_convert) {
            info->pitch = -pitch;
            info->bits = m_bits[mip] + (info->height - 1) * pitch;
        } else {
            info->pitch = pitch;
            info->bits = m_bits[mip];
        }
        break;
    }
    return info;
}

// 0x8019A200
void gcTexture::Unlock(int mip) {
    PortTexState* st = State(&m_texObj);
    bool copied = false;
    for (int i = 0; i < 3; i++) {
        if (s_locks.owner[i] == this) {
            // An EFB alpha copy lives in the stencil buffer (gx_state.cpp); the pixels stay as
            // they are. Anything else written through the lock is uploaded at the next Select.
            copied = PortGXTakeAlphaCopy(s_locks.info[i].bits) != 0;
            s_locks.owner[i] = 0;
            break;
        }
    }
    if (copied) {
        st->alphaPlane = 1;
    } else {
        st->dirty |= 1u << mip;
        Fresh(st, this);
    }
}

// 0x8019A3B0
void gcTexture::InitTexObj() {}

void gcTexture::SetPriority(int priority) {}
int gcTexture::vf5C() { return 0; }
void gcTexture::vf50() {}
void gcTexture::vf54() {}

// 0x8019A548
void gcTexture::SetWrapMode(int mode) {
    m_wrap = mode;
}

// --- Decoding to RGBA8 -----------------------------------------------------------------------------
static inline void PutARGB(unsigned char* out, unsigned int c) {
    out[0] = (unsigned char)(c >> 16);
    out[1] = (unsigned char)(c >> 8);
    out[2] = (unsigned char)c;
    out[3] = (unsigned char)(c >> 24);
}

static inline void PutI(unsigned char* out, int i, int a) {
    out[0] = out[1] = out[2] = (unsigned char)i;
    out[3] = (unsigned char)a;
}

static void DecodeDXT1(const unsigned char* src, int w, int h, unsigned char* out) {
    int bw = (w + 3) / 4, bh = (h + 3) / 4;
    for (int by = 0; by < bh; by++) {
        for (int bx = 0; bx < bw; bx++, src += 8) {
            unsigned int c0 = src[0] | (src[1] << 8), c1 = src[2] | (src[3] << 8);
            unsigned char pal[4][4];
            for (int k = 0; k < 2; k++) {
                unsigned int c = k ? c1 : c0;
                pal[k][0] = (unsigned char)(((c >> 11) & 0x1F) * 255 / 31);
                pal[k][1] = (unsigned char)(((c >> 5) & 0x3F) * 255 / 63);
                pal[k][2] = (unsigned char)((c & 0x1F) * 255 / 31);
                pal[k][3] = 255;
            }
            for (int ch = 0; ch < 3; ch++) {
                if (c0 > c1) {
                    pal[2][ch] = (unsigned char)((2 * pal[0][ch] + pal[1][ch]) / 3);
                    pal[3][ch] = (unsigned char)((pal[0][ch] + 2 * pal[1][ch]) / 3);
                } else {
                    pal[2][ch] = (unsigned char)((pal[0][ch] + pal[1][ch]) / 2);
                    pal[3][ch] = 0;
                }
            }
            pal[2][3] = 255;
            pal[3][3] = c0 > c1 ? 255 : 0;
            for (int y = 0; y < 4; y++) {
                unsigned int bits = src[4 + y];
                for (int x = 0; x < 4; x++) {
                    int px = bx * 4 + x, py = by * 4 + y;
                    if (px < w && py < h) {
                        memcpy(out + (py * w + px) * 4, pal[(bits >> (x * 2)) & 3], 4);
                    }
                }
            }
        }
    }
}

// GX tiled formats (type 10, already in GameCube texture layout).
static void DecodeTiled(const unsigned char* src, int w, int h, int gxFormat, unsigned char* out) {
    int tw = gxFormat == 1 ? 8 : 4; // I8 tiles are 8x4, IA8 / RGBA8 4x4
    int th = 4;
    for (int ty = 0; ty < h; ty += th) {
        for (int tx = 0; tx < w; tx += tw) {
            if (gxFormat == 6) { // RGBA8: 32 bytes AR, then 32 bytes GB
                for (int i = 0; i < 16; i++) {
                    int x = tx + (i & 3), y = ty + (i >> 2);
                    if (x < w && y < h) {
                        unsigned char* o = out + (y * w + x) * 4;
                        o[3] = src[i * 2];
                        o[0] = src[i * 2 + 1];
                        o[1] = src[32 + i * 2];
                        o[2] = src[32 + i * 2 + 1];
                    }
                }
                src += 64;
            } else if (gxFormat == 3) { // IA8: alpha, intensity
                for (int i = 0; i < 16; i++) {
                    int x = tx + (i & 3), y = ty + (i >> 2);
                    if (x < w && y < h) {
                        PutI(out + (y * w + x) * 4, src[i * 2 + 1], src[i * 2]);
                    }
                }
                src += 32;
            } else { // I8
                for (int i = 0; i < 32; i++) {
                    int x = tx + (i & 7), y = ty + (i >> 3);
                    if (x < w && y < h) {
                        PutI(out + (y * w + x) * 4, src[i], src[i]);
                    }
                }
                src += 32;
            }
        }
    }
}

static unsigned char* s_decode;
static int s_decodeSize;

// Decodes a texture queued as fresh (PortGX.h, prewarm) as its first Select would.
int PortTexturePrewarm(void* texture) {
    gcTexture* t = (gcTexture*)texture;
    PortTexState* st = State(&t->m_texObj);
    st->prewarmQueued = 0;
    if (st->gfx || !st->dirty || st->alphaPlane) {
        return 0;
    }
    t->Decode();
    extern long long g_portPrewarmTextures; // gcDisplay.cpp
    g_portPrewarmTextures++;
    return 1;
}

void gcTexture::Select(int texMap) {
    PortTexState* st = State(&m_texObj);
    Decode();
    st->lastUse = s_frame;
    if (st->alphaPlane) {
        PortGXMarkAlphaPlane(st->gfx, 1);
    }
    if (texMap >= 0 && texMap < 2) {
        g_portGX.textures[texMap] = st->gfx;
        g_portGX.wrapS[texMap] = g_portGX.wrapT[texMap] = (unsigned char)(m_type == 10 ? 0 : m_wrap);
        g_portGX.linear[texMap] = 1;
    }
}

GfxTexture* PortTextureTouch(pddiTexture* texture, int* wrap) {
    gcTexture* t = (gcTexture*)texture;
    PortTexState* st = State(&t->m_texObj);
    if (st->dirty || !st->gfx) {
        t->Decode();
    }
    st->lastUse = s_frame;
    if (st->alphaPlane) {
        PortGXMarkAlphaPlane(st->gfx, 1);
    }
    *wrap = t->m_type == 10 ? 0 : t->m_wrap;
    return st->gfx;
}

// Creates the GPU texture and uploads the dirty levels (Select's first part).
void gcTexture::Decode() {
    PortTexState* st = State(&m_texObj);
    if (st->dirty) {
        PortPrewarmDrainBig(); // first decode of a level's textures (gcDisplay.cpp)
    }
    if (!st->gfx) {
        st->gfx = gfx_texture_create(m_width, m_height, m_nMip + 1, GFX_FORMAT_RGBA8);
        if (st->gfx && !st->resident) {
            ResidentAdd(this, st);
            st->lastUse = s_frame;
        }
    }
    if (st->dirty) {
        extern long long g_portTexDecodeUs, g_portTexDecodes; // gcDisplay.cpp (hitch log)
        long long t0 = port_time_us();
        g_portTexDecodes++;
        for (int level = 0; level <= m_nMip; level++) {
            if (!(st->dirty & (1u << level))) {
                continue;
            }
            int w = m_width >> level, h = m_height >> level;
            if (w < 1) {
                w = 1;
            }
            if (h < 1) {
                h = 1;
            }
            const unsigned char* src = m_bits[level];
            const unsigned int* pal = Palette(&m_tlut);
            int palSize = (int)m_tlut.dummy[1];
            int n = w * h;
            if (m_format == 6 || m_format == 7 || m_format == 8 || m_format == 9) {
                // The per-pixel formats: through a table of whole RGBA8 pixels (the same bytes
                // PutARGB / PutI write), a few rows at a time into a buffer that stays in the
                // cache, each chunk then copied to the texture. Byte by byte into one big buffer,
                // a 1024x256 palette texture first drawn mid-race took ~12 ms of a frame.
                unsigned int lut[256];
                if (m_format == 7 || m_format == 8) {
                    for (int k = 0; k < 256; k++) {
                        unsigned char px[4];
                        PutARGB(px, pal && k < palSize ? pal[k] : 0xFFFF00FF);
                        memcpy(&lut[k], px, 4);
                    }
                } else if (m_format == 9) {
                    for (int v = 0; v < 256; v++) {
                        unsigned char px[4];
                        if (m_gxFormat == 2) { // IA4
                            PutI(px, (v & 0xF) * 17, (v >> 4) * 17);
                        } else if (m_gxFormat == 0) { // I4 (v is the nibble)
                            PutI(px, (v & 0xF) * 17, (v & 0xF) * 17);
                        } else { // I8
                            PutI(px, v, v);
                        }
                        memcpy(&lut[v], px, 4);
                    }
                }
                // 4-bit: first pixel in the high nibble (GX order)
                bool nibbles = m_format == 8 || (m_format == 9 && m_gxFormat == 0);
                bool rgba = m_format == 6;
                static unsigned int s_rows[4096]; // 16 KB
                int rowsPer = 4096 / w > 0 ? 4096 / w : 1;
                unsigned int* out32 = w <= 4096 ? s_rows : 0;
                if (!out32) { // wider than the chunk buffer: one row in the big buffer
                    if (w * 4 > s_decodeSize) {
                        delete[] s_decode;
                        s_decodeSize = w * 4;
                        s_decode = new unsigned char[s_decodeSize];
                    }
                    out32 = (unsigned int*)s_decode;
                    rowsPer = 1;
                }
                for (int y0 = 0; y0 < h; y0 += rowsPer) {
                    int rows = h - y0 < rowsPer ? h - y0 : rowsPer;
                    int i0 = y0 * w, i1 = (y0 + rows) * w;
                    unsigned int* o = out32 - i0;
                    if (rgba) {
                        for (int i = i0; i < i1; i++) {
                            unsigned int c;
                            unsigned char px[4];
                            memcpy(&c, src + i * 4, 4);
                            PutARGB(px, c);
                            memcpy(&o[i], px, 4);
                        }
                    } else if (nibbles) {
                        for (int i = i0; i < i1; i++) {
                            o[i] = lut[i & 1 ? src[i >> 1] & 0xF : src[i >> 1] >> 4];
                        }
                    } else {
                        for (int i = i0; i < i1; i++) {
                            o[i] = lut[src[i]];
                        }
                    }
                    gfx_texture_upload_rows(st->gfx, level, y0, rows, out32);
                }
                continue;
            }
            if (w * h * 4 > s_decodeSize) {
                delete[] s_decode;
                s_decodeSize = w * h * 4;
                s_decode = new unsigned char[s_decodeSize];
            }
            unsigned char* out = s_decode;
            switch (m_format) {
            case 11:
                DecodeDXT1(src, w, h, out);
                break;
            case 17:
            case 18:
            case 19:
                DecodeTiled(src, w, h, m_gxFormat, out);
                break;
            default:
                memset(out, 0xFF, n * 4);
                break;
            }
            gfx_texture_upload(st->gfx, level, out);
        }
        st->dirty = 0;
        g_portTexDecodeUs += port_time_us() - t0;
    }
}

// 0x8019A5C8
int gcTexture::GetGXFormat() { return m_gxFormat; }

// 0x8019A5D0
void gcTexture::SetConvert(bool convert) { m_convert = convert; }

// 0x8019A5D8
int gcTexture::GetPaletteSize() { return (int)m_tlut.dummy[1]; }

// 0x8019A600
void gcTexture::SetPalette(int count, unsigned int* palette) {
    delete[] Palette(&m_tlut);
    unsigned int* copy = new unsigned int[count];
    memcpy(copy, palette, count * 4);
    m_tlut.dummy[0] = (u32)copy;
    m_tlut.dummy[1] = (u32)count;
    State(&m_texObj)->dirty |= (2u << m_nMip) - 1;
    Fresh(State(&m_texObj), this);
}

// 0x8019A704
unsigned int* gcTexture::GetPalette() { return 0; }

// The GameCube re-tiling helpers are not used by the port.
void gcTexture::Swizzle32(unsigned char* bits, int width, int height) {}
void gcTexture::Swizzle16(unsigned char* bits, int width, int height) {}
void gcTexture::Swizzle8(unsigned char* bits, int width, int height) {}
void gcTexture::Swizzle4(unsigned char* bits, int width, int height) {}
void gcTexture::SwizzleCMPR(unsigned char* bits, int width, int height) {}
