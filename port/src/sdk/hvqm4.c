// HVQM4 video decoder (the GameCube SDK's HVQM4 1.3 library, 0x800EEA5C-0x800F4500), rewritten in
// C from the game's code. Original implementation, no third-party decoder code.
//
// Frames are planar 8-bit Y, then U, then V (each plane width*height >> sampling shifts), as the
// GameCube library writes them. Record payloads are big-endian and read bytewise. The workspace
// from HVQM4BuffSize holds all decoder state; the only globals are constant tables.
//
// A picture is coded per 4x4 block. Each block has a DC value and a type: 0 = DC interpolated from
// the four neighbours' DCs, 8 = flat DC, 6 = 16 raw bytes, else the number of basis vectors
// (4x4 windows, picked from a 4-bit "nest" image, scaled and summed). I pictures code every block
// that way. P/B pictures code 8x8 macroblocks: intra, or a half-pel motion copy from one of the two
// references plus, per block, an optional residual built from basis windows of the reference.
#include "sdk/hvqm4.h"
#include "port/platform.h"

#include <stdlib.h>
#include <string.h>

// --- Constant tables (the library builds them in HVQM4InitDecoder) ---------------------------
// Basis scale by the window's value range (max - min, 0..15): (0x1000 / (16 * range)) << 4.
static const int s_rangeScale[16] = {0,   4096, 2048, 1360, 1024, 816, 672, 576,
                                     512, 448,  400,  368,  336,  304, 288, 272};
// Residual scale by the prediction's value range: 0x1000 / range.
static const int s_divTable[512] = {
    0, 4096, 2048, 1365, 1024, 819, 682, 585, 512, 455, 409, 372, 341, 315, 292, 273,
    256, 240, 227, 215, 204, 195, 186, 178, 170, 163, 157, 151, 146, 141, 136, 132,
    128, 124, 120, 117, 113, 110, 107, 105, 102, 99, 97, 95, 93, 91, 89, 87,
    85, 83, 81, 80, 78, 77, 75, 74, 73, 71, 70, 69, 68, 67, 66, 65,
    64, 63, 62, 61, 60, 59, 58, 57, 56, 56, 55, 54, 53, 53, 52, 51,
    51, 50, 49, 49, 48, 48, 47, 47, 46, 46, 45, 45, 44, 44, 43, 43,
    42, 42, 41, 41, 40, 40, 40, 39, 39, 39, 38, 38, 37, 37, 37, 36,
    36, 36, 35, 35, 35, 35, 34, 34, 34, 33, 33, 33, 33, 32, 32, 32,
    32, 31, 31, 31, 31, 30, 30, 30, 30, 29, 29, 29, 29, 29, 28, 28,
    28, 28, 28, 27, 27, 27, 27, 27, 26, 26, 26, 26, 26, 26, 25, 25,
    25, 25, 25, 25, 24, 24, 24, 24, 24, 24, 24, 23, 23, 23, 23, 23,
    23, 23, 23, 22, 22, 22, 22, 22, 22, 22, 22, 21, 21, 21, 21, 21,
    21, 21, 21, 21, 20, 20, 20, 20, 20, 20, 20, 20, 20, 19, 19, 19,
    19, 19, 19, 19, 19, 19, 19, 19, 18, 18, 18, 18, 18, 18, 18, 18,
    18, 18, 18, 18, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17,
    17, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16,
    16, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15,
    15, 15, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14,
    14, 14, 14, 14, 14, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13,
    13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 12, 12, 12, 12,
    12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12,
    12, 12, 12, 12, 12, 12, 11, 11, 11, 11, 11, 11, 11, 11, 11, 11,
    11, 11, 11, 11, 11, 11, 11, 11, 11, 11, 11, 11, 11, 11, 11, 11,
    11, 11, 11, 11, 11, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10,
    10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10,
    10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 9, 9, 9, 9, 9, 9,
    9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9,
    9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9,
    9, 9, 9, 9, 9, 9, 9, 9, 8, 8, 8, 8, 8, 8, 8, 8,
    8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8,
    8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8,
    8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8,};

// Motion half-pel mode: bit 1 = x odd, bit 0 = y odd.
enum { MC_COPY, MC_VERT, MC_HORZ, MC_BOTH };

// P/B macroblock mode after a mode change: [change bit * 3 + current mode].
static const int s_nextMode[6] = {1, 2, 0, 2, 0, 1};

// --- State ------------------------------------------------------------------------------------
typedef struct Block {
    u8 value; // DC
    u8 type;  // bits 0-3: block type; P/B: bit 4 = no residual, bits 5-6 = reference + 1 (0 = intra)
} Block;

typedef struct Tree {
    int pos; // next free node (leaves are 0..0xFF, nodes from 0x100)
    int root;
    int left[0x200]; // leaf value, or the node's 0 child
    int right[0x200];
} Tree;

typedef struct BitReader {
    const u8* ptr; // next 32-bit big-endian word; 0 if the stream is absent
    u32 size;
    u32 cur;
    int pos; // bit of cur to read next; < 0 = load a word
    Tree* tree;
} BitReader;

typedef struct ByteStream {
    const u8* ptr;
    u32 size;
} ByteStream;

typedef struct Plane {
    Block* base;    // (bw + 2) x (bh + 2) blocks: a border around the picture's
    Block* payload; // the first real block
    int bw, bh;     // blocks
    int stride;     // blocks per row (bw + 2)
    int boff[4];    // the blocks of an 8x8 luma macroblock, relative to its first
    int poff[4];    // their pixel offsets
    int pw, ph;     // pixels
    int size;       // pw * ph
    int hshift, vshift;
    int mbw, mbh; // blocks per macroblock side
    int mbBlocks;
} Plane;

typedef struct State {
    Plane plane[3];
    Tree tree[6];
    BitReader dc[3];    // DC values (tree 0)
    BitReader dcRun[3]; // I: zero-DC runs (tree 1)
    BitReader scale[3]; // basis scale deltas (tree 2)
    BitReader typeY;    // block types (tree 3)
    BitReader typeC;
    BitReader runY; // block type zero runs (tree 1)
    BitReader runC;
    ByteStream bytes[3]; // basis window codes and raw blocks
    BitReader mvX;       // P/B: motion vectors (tree 4)
    BitReader mvY;
    BitReader noResidual; // P/B: no-residual flag runs (tree 5)
    BitReader mbMode;     // P/B: macroblock mode runs (tree 5)
    int nestW, nestH;
    int landscape; // width >= height: the nest (and basis window codes) are wide
    u8 nest[70 * 38];
    int dcMax, dcMin;
    int shift;      // basis fixed-point shift
    int dcShift;    // P/B: residual DC shift
    int mvBitsX[2]; // P/B: per reference
    int mvBitsY[2];
    struct MBMotion* motion; // P/B: per macroblock, for the pixel pass (after the block arrays)
} State;

// A P/B macroblock as the pixel pass needs it, read ahead so that luma and chroma (separate
// streams otherwise) can be reconstructed in parallel.
typedef struct MBMotion {
    s16 x, y; // half-pel luma position
    u8 kind;  // MB_INTRA, MB_COPY, MB_RESIDUAL
    u8 ref;   // 0: ref1, 1: ref2
} MBMotion;
enum { MB_INTRA, MB_COPY, MB_RESIDUAL };

// Per-plane macroblock walk (P/B).
typedef struct MCPlane {
    int run;       // block type zero run
    int dc;        // intra DC predictor
    Block* blk;    // current macroblock's first block
    Block* blkRow; // the row's first
    u8* row;       // output row
    u8* dst;       // current macroblock's output
    const u8* src; // reference in use
    const u8* ref1;
    const u8* ref2;
    int dx;      // pixels per macroblock
    int rowStep; // pixels per macroblock row
    int blkStep; // blocks per macroblock
    int blkRowStep;
} MCPlane;

// --- Bitstream --------------------------------------------------------------------------------
static u32 ReadBE32(const u8* p) {
    return (u32)p[0] << 24 | (u32)p[1] << 16 | (u32)p[2] << 8 | (u32)p[3];
}

static int GetBit(BitReader* br) {
    int pos = br->pos;
    if (pos < 0) {
        br->cur = ReadBE32(br->ptr);
        br->ptr += 4;
        pos = 31;
    }
    br->pos = pos - 1;
    return (int)((br->cur >> pos) & 1);
}

static int GetByte(BitReader* br) {
    int pos = br->pos;
    u32 v;
    if (pos >= 7) {
        v = br->cur >> (pos - 7);
        pos -= 8;
    } else {
        v = br->cur << (7 - pos);
        br->cur = ReadBE32(br->ptr);
        br->ptr += 4;
        v |= br->cur >> (pos + 25);
        pos += 24;
    }
    br->pos = pos;
    return (int)(v & 0xFF);
}

static int Decode(BitReader* br) {
    const Tree* t = br->tree;
    int n = t->root;
    while (n >= 0x100) {
        n = GetBit(br) ? t->right[n & 0x1FF] : t->left[n & 0x1FF];
    }
    return t->left[n & 0xFF];
}

static int ReadNode(Tree* t, BitReader* br, int sign, int shift) {
    if (GetBit(br)) {
        int idx = t->pos++;
        if (idx > 0x1FF) {
            idx = 0x1FF; // only on a corrupt stream
        }
        t->left[idx] = (s16)ReadNode(t, br, sign, shift);
        t->right[idx] = (s16)ReadNode(t, br, sign, shift);
        return idx;
    }
    int v = GetByte(br);
    int value = (sign && v > 0x7F) ? v - 0x100 : v;
    t->left[v] = (s16)(value * (1 << shift));
    return v;
}

// The tree a stream's decoding uses is stored at that stream's start.
static void ReadTree(BitReader* br, int sign, int shift) {
    Tree* t = br->tree;
    t->pos = 0x100;
    t->root = br->ptr ? (s16)ReadNode(t, br, sign, shift) : 0;
}

// Stream `entry` of a picture: u32 offset at data + 8 + entry * 4, from data + base, to
// { u32 size, bytes }.
static const u8* StreamAt(const u8* data, int entry, int base, u32* size) {
    const u8* p = data + base + ReadBE32(data + 8 + entry * 4);
    *size = ReadBE32(p);
    return *size ? p + 4 : 0;
}

static void OpenReader(BitReader* br, const u8* data, int entry, int base) {
    br->ptr = StreamAt(data, entry, base, &br->size);
    br->pos = -1;
}

static void OpenBytes(ByteStream* bs, const u8* data, int entry, int base) {
    bs->ptr = StreamAt(data, entry, base, &bs->size);
}

// A DC value: codes at or beyond the limits continue it.
static int ReadDC(State* s, int plane) {
    int sum = 0, v;
    do {
        v = Decode(&s->dc[plane]);
        sum += v;
    } while (v <= s->dcMin || v >= s->dcMax);
    return sum;
}

static int ReadRun(BitReader* br) {
    int run = 0, v;
    do {
        v = Decode(br);
        run += v;
    } while (v >= 0xFF);
    return run;
}

static u8 Clip(int v) {
    return (u8)(v < 0 ? 0 : v > 255 ? 255 : v);
}

// --- Blocks -----------------------------------------------------------------------------------
// A flat DC block bent towards the neighbours' DCs.
static void InterpolateDC(u8* dst, int stride, int c, int up, int down, int left, int right) {
    int base = c * 8 + 4;
    int ud = up - down, lr = left - right;
    int top = base + ud, bottom = base - ud;
    int tl = top + lr, tr = top - lr, bl = bottom + lr, br = bottom - lr;
    int sUL = up + left - 2 * c, sUR = up + right - 2 * c;
    int sDL = down + left - 2 * c, sDR = down + right - 2 * c;
    int dUL = up - left, dUR = up - right, dDL = down - left, dDR = down - right;
    dst[0] = Clip((tl + sUL) >> 3);
    dst[1] = Clip((tl + dUL) >> 3);
    dst[2] = Clip((tr + dUR) >> 3);
    dst[3] = Clip((tr + sUR) >> 3);
    dst += stride;
    dst[0] = Clip((tl - dUL) >> 3);
    dst[1] = Clip((base - sDR) >> 3);
    dst[2] = Clip((base - sDL) >> 3);
    dst[3] = Clip((tr - dUR) >> 3);
    dst += stride;
    dst[0] = Clip((bl - dDL) >> 3);
    dst[1] = Clip((base - sUR) >> 3);
    dst[2] = Clip((base - sUL) >> 3);
    dst[3] = Clip((br - dDR) >> 3);
    dst += stride;
    dst[0] = Clip((bl + sDL) >> 3);
    dst[1] = Clip((bl + dDL) >> 3);
    dst[2] = Clip((br + dDR) >> 3);
    dst[3] = Clip((br + sDR) >> 3);
}

static void CopyRaw(State* s, u8* dst, int stride, int plane) {
    ByteStream* bs = &s->bytes[plane];
    for (int i = 0; i < 4; i++) {
        memcpy(dst + i * stride, bs->ptr + i * 4, 4);
    }
    bs->ptr += 16;
}

// One basis window: a 4x4 sample of `src` (the nest, or the high nibbles of a reference picture
// when `nibble`) stepping 1 or 2 each way. Returns its scale.
static int ReadBasis(State* s, u8 out[16], int* accum, const u8* src, int stride, int plane,
                     int nibble) {
    ByteStream* bs = &s->bytes[plane];
    int code = bs->ptr[0] << 8 | bs->ptr[1];
    bs->ptr += 2;
    int row, col, xs, ys;
    if (s->landscape) {
        row = (code >> 6) & 0x1F;
        col = code & 0x3F;
        xs = (code >> 11) & 1;
        ys = (code >> 12) & 1;
    } else {
        row = code & 0x3F;
        col = (code >> 6) & 0x1F;
        xs = (code >> 12) & 1;
        ys = (code >> 11) & 1;
    }
    const u8* p = src + row * stride + col;
    int xstep = 1 << xs, ystep = stride << ys;
    int lo = 255, hi = 0;
    for (int y = 0; y < 4; y++) {
        for (int x = 0; x < 4; x++) {
            int v = p[y * ystep + x * xstep];
            if (nibble) {
                v = (v >> 4) & 0xF;
            }
            out[y * 4 + x] = (u8)v;
            if (v > hi) {
                hi = v;
            }
            if (v < lo) {
                lo = v;
            }
        }
    }
    *accum += Decode(&s->scale[plane]);
    int scale = (*accum + ((code >> 13) & 3)) * s_rangeScale[(hi - lo) & 0xF];
    return (code & 0x8000) ? -scale : scale;
}

// Intra block: `type` basis windows from the nest around the DC (6: raw bytes).
static void BasisBlock(State* s, u8* dst, int stride, int dc, int type, int plane) {
    if (type == 6) {
        CopyRaw(s, dst, stride, plane);
        return;
    }
    int acc[16] = {0};
    int accum = 0;
    u8 b[16];
    for (int n = type; n > 0; n--) {
        int scale = ReadBasis(s, b, &accum, s->nest, s->nestW, plane, 0);
        for (int i = 0; i < 16; i++) {
            acc[i] += scale * b[i];
        }
    }
    int sum = 0;
    for (int i = 0; i < 16; i++) {
        sum += acc[i];
    }
    int offset = dc * (1 << s->shift) - (sum >> 4);
    for (int y = 0; y < 4; y++) {
        for (int x = 0; x < 4; x++) {
            dst[y * stride + x] = Clip((acc[y * 4 + x] + offset) >> s->shift);
        }
    }
}

// 4x4 half-pel motion copy (the mode switch outside the loops: one loop per mode).
static void Predict(u8* dst, int dstride, const u8* src, int sstride, int mode) {
    int y, x;
    switch (mode) {
    case MC_COPY:
        for (y = 0; y < 4; y++, dst += dstride, src += sstride) {
            memcpy(dst, src, 4);
        }
        break;
    case MC_VERT:
        for (y = 0; y < 4; y++, dst += dstride, src += sstride) {
            for (x = 0; x < 4; x++) {
                dst[x] = (u8)((src[x] + src[x + sstride] + 1) >> 1);
            }
        }
        break;
    case MC_HORZ:
        for (y = 0; y < 4; y++, dst += dstride, src += sstride) {
            for (x = 0; x < 4; x++) {
                dst[x] = (u8)((src[x] + src[x + 1] + 1) >> 1);
            }
        }
        break;
    default:
        for (y = 0; y < 4; y++, dst += dstride, src += sstride) {
            for (x = 0; x < 4; x++) {
                dst[x] = (u8)((src[x] + src[x + 1] + src[x + sstride] + src[x + sstride + 1] + 2) >> 2);
            }
        }
        break;
    }
}

// Motion copy plus `count - 1` basis windows taken from the reference luma around the macroblock
// (`nest`, `nstride` apart), and a DC and contrast correction.
static void ResidualBlock(State* s, u8* dst, const u8* src, int stride, int count, const u8* nest,
                          int nstride, int plane, int mode) {
    int acc[16] = {0};
    int accum = 0;
    u8 b[16];
    for (int n = count - 1; (n & 0xFF) != 0; n--) {
        int scale = ReadBasis(s, b, &accum, nest, nstride, plane, 1);
        for (int i = 0; i < 16; i++) {
            acc[i] += scale * b[i];
        }
    }
    int sum = 0;
    for (int i = 0; i < 16; i++) {
        sum += acc[i];
    }
    int accMean = sum >> 4;

    u8 pred[16];
    Predict(pred, 4, src, stride, mode);
    sum = 0;
    for (int i = 0; i < 16; i++) {
        sum += pred[i];
    }
    int predMean = (sum + 8) >> 4;
    int d[16];
    int lo = pred[0] - predMean, hi = lo;
    for (int i = 0; i < 16; i++) {
        d[i] = pred[i] - predMean;
        if (d[i] < lo) {
            lo = d[i];
        } else if (d[i] > hi) {
            hi = d[i];
        }
    }
    int base = (ReadDC(s, plane) >> s->dcShift) * (1 << s->shift) - accMean;
    int k = s_divTable[(hi - lo) & 0x1FF] * (ReadDC(s, plane) >> s->dcShift);
    for (int y = 0; y < 4; y++) {
        for (int x = 0; x < 4; x++) {
            int i = y * 4 + x;
            int v = k * d[i] + acc[i] + base;
            dst[y * stride + x] = Clip(pred[i] + (v >> s->shift));
        }
    }
}

// --- I pictures -------------------------------------------------------------------------------
// Luma and chroma types come from separate streams: the two halves can run in parallel.
static void DecodeIntraTypesY(State* s) {
    const Plane* pl = &s->plane[0];
    Block* b = pl->payload;
    int run = 0;
    for (int y = 0; y < pl->bh; y++, b += 2) {
        for (int x = 0; x < pl->bw; x++, b++) {
            if (run == 0) {
                int v = (s16)Decode(&s->typeY);
                if (v == 0) {
                    run = Decode(&s->runY);
                }
                b->type = (u8)v;
            } else {
                b->type = 0;
                run--;
            }
        }
    }
}

static void DecodeIntraTypesC(State* s) {
    const Plane* pl = &s->plane[1];
    Block* u = pl->payload;
    Block* v = s->plane[2].payload;
    int run = 0;
    for (int y = 0; y < pl->bh; y++, u += 2, v += 2) {
        for (int x = 0; x < pl->bw; x++, u++, v++) {
            if (run == 0) {
                int t = (s16)Decode(&s->typeC);
                if (t == 0) {
                    run = Decode(&s->runC);
                }
                u->type = (u8)(t & 0xF);
                v->type = (u8)((t >> 4) & 0xF);
            } else {
                u->type = 0;
                v->type = 0;
                run--;
            }
        }
    }
}

// DCs predicted from the previous DC and the one above the next block.
static void DecodeIntraDC(State* s, int p0, int p1) {
    for (int p = p0; p < p1; p++) {
        const Plane* pl = &s->plane[p];
        Block* cur = pl->payload;
        int run = 0;
        for (int y = 0; y < pl->bh; y++, cur += 2) {
            const Block* above = cur - pl->stride;
            int pred = above->value;
            for (int x = 0; x < pl->bw; x++, cur++) {
                int sum = 0;
                if (run == 0) {
                    sum = ReadDC(s, p);
                    if (sum == 0) {
                        run = Decode(&s->dcRun[p]);
                    }
                } else {
                    run--;
                }
                int value = pred + sum;
                cur->value = (u8)value;
                above++;
                pred = ((value & 0xFF) + 1 + above->value) >> 1;
            }
        }
    }
}

// The nest: the high nibbles of the luma DCs from block (x, y), mirrored, then zero-filled, out to
// nestW x nestH.
static void MakeNest(State* s, int x, int y) {
    const Plane* pl = &s->plane[0];
    const Block* src = pl->payload + y * pl->stride + x;
    int copyW, mirrorW, zeroW, copyH, mirrorH, zeroH;
    if (pl->bw < s->nestW) {
        copyW = pl->bw;
        mirrorW = s->nestW - pl->bw;
        if (mirrorW > pl->bw) {
            mirrorW = pl->bw;
        }
        zeroW = s->nestW - (pl->bw + mirrorW);
    } else {
        copyW = s->nestW;
        mirrorW = zeroW = 0;
    }
    if (pl->bh < s->nestH) {
        copyH = pl->bh;
        mirrorH = s->nestH - pl->bh;
        if (mirrorH > pl->bh) {
            mirrorH = pl->bh;
        }
        zeroH = s->nestH - (pl->bh + mirrorH);
    } else {
        copyH = s->nestH;
        mirrorH = zeroH = 0;
    }
    u8* out = s->nest;
    for (int r = 0; r < copyH; r++, src += pl->stride) {
        const Block* q = src;
        for (int i = 0; i < copyW; i++) {
            *out++ = (u8)(((q++)->value >> 4) & 0xF);
        }
        for (int i = 0; i < mirrorW; i++) {
            *out++ = (u8)(((--q)->value >> 4) & 0xF);
        }
        for (int i = 0; i < zeroW; i++) {
            *out++ = 0;
        }
    }
    const u8* row = out - s->nestW;
    for (int r = 0; r < mirrorH; r++, row -= s->nestW) {
        memcpy(out, row, (size_t)s->nestW);
        out += s->nestW;
    }
    memset(out, 0, (size_t)(zeroH * s->nestW));
}

typedef struct IntraWalk {
    int plane;
    const Block* above;
    const Block* cur;
    const Block* below;
    Block right;
    Block block;
    int left;
} IntraWalk;

static void IntraBlock(State* s, u8* dst, int stride, IntraWalk* w) {
    int type = w->block.type, c = w->block.value;
    if (type == 0) {
        int up = (w->above->type & 0x77) ? c : w->above->value;
        int down = (w->below->type & 0x77) ? c : w->below->value;
        int right = (w->right.type & 0x77) ? c : w->right.value;
        InterpolateDC(dst, stride, c, up, down, w->left, right);
        w->left = c;
    } else if (type == 8) {
        for (int y = 0; y < 4; y++) {
            memset(dst + y * stride, c, 4);
        }
        w->left = c;
    } else {
        BasisBlock(s, dst, stride, c, type, w->plane);
        w->left = w->right.value;
    }
    w->above++;
    w->below++;
}

static void IntraRow(State* s, u8* dst, int stride, IntraWalk* w, int bw) {
    w->right = *w->cur;
    w->left = w->cur->value;
    for (int n = bw - 1; n > 0; n--, dst += 4) {
        w->block = w->right;
        w->cur++;
        w->right = *w->cur;
        IntraBlock(s, dst, stride, w);
    }
    w->block = w->right; // the last block is its own right neighbour
    w->cur += 3;
    IntraBlock(s, dst, stride, w);
    w->above += 2;
    w->below += 2;
}

// The top and bottom rows stand in for their missing neighbour rows.
static void IntraPlane(State* s, int p, u8* dst) {
    const Plane* pl = &s->plane[p];
    IntraWalk w;
    w.plane = p;
    w.above = pl->payload;
    w.cur = pl->payload;
    w.below = pl->payload + pl->stride;
    IntraRow(s, dst, pl->pw, &w, pl->bw);
    dst += pl->pw * 4;
    w.above = pl->payload;
    for (int n = pl->bh - 2; n > 0; n--, dst += pl->pw * 4) {
        IntraRow(s, dst, pl->pw, &w, pl->bw);
    }
    w.below = w.cur;
    IntraRow(s, dst, pl->pw, &w, pl->bw);
}

// --- P/B pictures -----------------------------------------------------------------------------
static void InitWalk(State* s, MCPlane* mc, u8* out, const u8* ref1, const u8* ref2) {
    for (int p = 0; p < 3; p++, mc++) {
        const Plane* pl = &s->plane[p];
        mc->run = 0;
        mc->dc = 0x7F;
        mc->row = out;
        mc->dst = out;
        mc->src = ref1;
        mc->ref1 = ref1;
        mc->ref2 = ref2;
        mc->blk = mc->blkRow = pl->payload;
        mc->dx = 8 >> pl->hshift;
        mc->rowStep = (8 >> pl->vshift) * pl->pw;
        mc->blkStep = pl->mbw;
        mc->blkRowStep = pl->stride * pl->mbh;
        out += pl->size;
        ref1 += pl->size;
        ref2 += pl->size;
    }
}

static void StartMBRow(MCPlane* mc) {
    for (int p = 0; p < 3; p++) {
        mc[p].dst = mc[p].row;
    }
}

static void NextMB(MCPlane* mc) {
    for (int p = 0; p < 3; p++) {
        mc[p].dst += mc[p].dx;
        mc[p].blk += mc[p].blkStep;
    }
}

static void NextMBRow(MCPlane* mc) {
    for (int p = 0; p < 3; p++) {
        mc[p].row += mc[p].rowStep;
        mc[p].blkRow += mc[p].blkRowStep;
        mc[p].blk = mc[p].blkRow;
    }
}

// Block types of a macroblock, with `flags` (no-residual bit, reference) on every block.
static void ReadMBTypes(State* s, MCPlane* mc, int noResidual, int mode) {
    int flags = (mode << 5) | (noResidual << 4);
    if (noResidual == 1) {
        for (int p = 0; p < 3; p++) {
            const Plane* pl = &s->plane[p];
            for (int i = 0; i < pl->mbBlocks; i++) {
                mc[p].blk[pl->boff[i]].type = (u8)flags;
            }
        }
        return;
    }
    const Plane* pl = &s->plane[0];
    for (int i = 0; i < pl->mbBlocks; i++) {
        Block* b = &mc[0].blk[pl->boff[i]];
        if (mc[0].run == 0) {
            int v = (s16)Decode(&s->typeY);
            if (v == 0) {
                b->type = (u8)flags;
                mc[0].run = Decode(&s->runY);
            } else {
                b->type = (u8)(flags | v);
            }
        } else {
            b->type = (u8)flags;
            mc[0].run--;
        }
    }
    pl = &s->plane[1];
    for (int i = 0; i < pl->mbBlocks; i++) {
        Block* u = &mc[1].blk[pl->boff[i]];
        Block* v = &mc[2].blk[pl->boff[i]];
        if (mc[1].run == 0) {
            int t = (s16)Decode(&s->typeC);
            if (t == 0) {
                u->type = (u8)flags;
                v->type = (u8)flags;
                mc[1].run = Decode(&s->runC);
            } else {
                u->type = (u8)(flags | (t & 0xF));
                v->type = (u8)(flags | ((t >> 4) & 0xF));
            }
        } else {
            u->type = (u8)flags;
            v->type = (u8)flags;
            mc[1].run--;
        }
    }
}

// First pass: every macroblock's mode (0 = intra, else reference + 1), block types and intra DCs.
static void ReadMBModes(HVQM4SeqObj* obj, MCPlane* mc) {
    State* s = (State*)obj->state;
    int noResidual = 0, noResidualRun = 0, mode = 0, modeRun = 0;
    if (s->noResidual.ptr) {
        noResidual = GetBit(&s->noResidual);
        noResidualRun = ReadRun(&s->noResidual);
    }
    if (s->mbMode.ptr) {
        mode = GetBit(&s->mbMode) << 1;
        mode |= GetBit(&s->mbMode);
        modeRun = ReadRun(&s->mbMode);
    }
    for (int y = 0; y < obj->frame_height; y += 8) {
        StartMBRow(mc);
        for (int x = 0; x < obj->frame_width; x += 8) {
            if (modeRun == 0) {
                int idx = GetBit(&s->mbMode) * 3 + mode;
                mode = idx < 6 ? s_nextMode[idx] : 0;
                modeRun = ReadRun(&s->mbMode);
            }
            modeRun--;
            if (mode == 0) {
                for (int p = 0; p < 3; p++) {
                    const Plane* pl = &s->plane[p];
                    for (int i = 0; i < pl->mbBlocks; i++) {
                        mc[p].dc += ReadDC(s, p);
                        mc[p].blk[pl->boff[i]].value = (u8)mc[p].dc;
                    }
                }
                ReadMBTypes(s, mc, 0, 0);
            } else {
                mc[0].dc = mc[1].dc = mc[2].dc = 0x7F;
                if (noResidualRun == 0) {
                    noResidual ^= 1;
                    noResidualRun = ReadRun(&s->noResidual);
                }
                ReadMBTypes(s, mc, noResidual, mode);
                noResidualRun--;
            }
            NextMB(mc);
        }
        NextMBRow(mc);
    }
}

static void IntraMB(State* s, MCPlane* mc, int p0, int p1) {
    for (int p = p0; p < p1; p++) {
        const Plane* pl = &s->plane[p];
        for (int i = 0; i < pl->mbBlocks; i++) {
            const Block* b = &mc[p].blk[pl->boff[i]];
            u8* dst = mc[p].dst + pl->poff[i];
            int type = b->type & 0xF, c = b->value;
            if (type == 0) {
                const Block* up = b - pl->stride;
                const Block* down = b + pl->stride;
                InterpolateDC(dst, pl->pw, c, (up->type & 0x77) ? c : up->value,
                              (down->type & 0x77) ? c : down->value,
                              (b[-1].type & 0x77) ? c : b[-1].value,
                              (b[1].type & 0x77) ? c : b[1].value);
            } else {
                BasisBlock(s, dst, pl->pw, c, type, p);
            }
        }
    }
}

// Motion copy only. (x, y): half-pel luma position.
static void CopyMB(State* s, MCPlane* mc, int x, int y, int p0, int p1) {
    int mode = ((x & 1) << 1) | (y & 1);
    for (int p = p0; p < p1; p++) {
        const Plane* pl = &s->plane[p];
        const u8* src = mc[p].src + (x >> (pl->hshift + 1)) + (y >> (pl->vshift + 1)) * pl->pw;
        for (int i = 0; i < pl->mbBlocks; i++) {
            Predict(mc[p].dst + pl->poff[i], pl->pw, src + pl->poff[i], pl->pw, mode);
        }
    }
}

// Motion copy with per-block residuals.
static void ResidualMB(State* s, MCPlane* mc, int x, int y, int p0, int p1) {
    int mode = ((x & 1) << 1) | (y & 1);
    const Plane* luma = &s->plane[0];
    const u8* nest = mc[0].src + (x >> 1) + ((y >> 1) - 16) * luma->pw - 32;
    for (int p = p0; p < p1; p++) {
        const Plane* pl = &s->plane[p];
        const u8* src = mc[p].src + (x >> (pl->hshift + 1)) + (y >> (pl->vshift + 1)) * pl->pw;
        for (int i = 0; i < pl->mbBlocks; i++) {
            int type = mc[p].blk[pl->boff[i]].type & 0xF;
            u8* dst = mc[p].dst + pl->poff[i];
            if (type == 6) {
                CopyRaw(s, dst, pl->pw, p);
            } else if (type == 0) {
                Predict(dst, pl->pw, src + pl->poff[i], pl->pw, mode);
            } else {
                ResidualBlock(s, dst, src + pl->poff[i], pl->pw, type, nest, luma->pw, p, mode);
            }
        }
    }
}

static int ReadMV(BitReader* br, int bits) {
    int v = Decode(br) * (1 << bits);
    for (int k = bits - 1; k >= 0; k--) {
        v += GetBit(br) << k;
    }
    return v;
}

static int WrapMV(int v, int range) {
    if (v >= range) {
        v -= range * 2;
    } else if (v < -range) {
        v += range * 2;
    }
    return v;
}

// Motion vectors are coded as deltas, reset when the reference changes. Read for every
// macroblock ahead of the pixel pass (the luma block types are known after ReadMBModes).
static void ReadMotion(HVQM4SeqObj* obj) {
    State* s = (State*)obj->state;
    const Plane* pl = &s->plane[0];
    MBMotion* m = s->motion;
    int ref = -1, mvx = 0, mvy = 0;
    for (int y = 0; y < obj->frame_height; y += 8) {
        const Block* b = pl->payload + (y >> 2) * pl->stride;
        for (int x = 0; x < obj->frame_width; x += 8, b += 2, m++) {
            int type = b->type;
            int r = (type >> 5) & 3;
            if (r == 0) {
                m->kind = MB_INTRA;
                continue;
            }
            if (r - 1 != ref) {
                ref = r - 1;
                mvx = mvy = 0;
            }
            int bits = s->mvBitsX[ref & 1];
            mvx = WrapMV(mvx + ReadMV(&s->mvX, bits), 1 << (bits + 5));
            bits = s->mvBitsY[ref & 1];
            mvy = WrapMV(mvy + ReadMV(&s->mvY, bits), 1 << (bits + 5));
            m->kind = ((type >> 4) & 1) == 0 ? MB_RESIDUAL : MB_COPY;
            m->ref = (u8)ref;
            m->x = (s16)(x * 2 + mvx);
            m->y = (s16)(y * 2 + mvy);
        }
    }
}

typedef struct InterJob {
    State* s;
    HVQM4SeqObj* obj;
    u8* out;
    const u8* ref1;
    const u8* ref2;
} InterJob;

// The pixel pass of planes p0..p1-1: each plane reads only its own streams (and the reference
// pictures and the nest, read-only), so planes can be reconstructed on different cores.
static void InterPlanes(InterJob* j, int p0, int p1) {
    State* s = j->s;
    MCPlane mc[3];
    InitWalk(s, mc, j->out, j->ref1, j->ref2);
    const MBMotion* m = s->motion;
    int ref = -1;
    for (int y = 0; y < j->obj->frame_height; y += 8) {
        StartMBRow(mc);
        for (int x = 0; x < j->obj->frame_width; x += 8, m++) {
            if (m->kind == MB_INTRA) {
                IntraMB(s, mc, p0, p1);
            } else {
                if (m->ref != ref) {
                    ref = m->ref;
                    for (int p = 0; p < 3; p++) {
                        mc[p].src = ref == 0 ? mc[p].ref1 : mc[p].ref2;
                    }
                }
                if (m->kind == MB_RESIDUAL) {
                    ResidualMB(s, mc, m->x, m->y, p0, p1);
                } else {
                    CopyMB(s, mc, m->x, m->y, p0, p1);
                }
            }
            NextMB(mc);
        }
        NextMBRow(mc);
    }
}

static void InterPart(void* arg, int part) {
    InterJob* j = (InterJob*)arg;
    if (part == 0) {
        InterPlanes(j, 0, 1);
    } else {
        InterPlanes(j, 1, 3);
    }
}

// PORT_FMV_SPLIT=0: decode on one core only.
static int SplitOn(void) {
    static int on = -1;
    if (on < 0) {
        const char* e = getenv("PORT_FMV_SPLIT");
        on = !(e && *e == '0');
    }
    return on;
}

static void DecodeInter(HVQM4SeqObj* obj, u8* out, const u8* ref1, const u8* ref2) {
    State* s = (State*)obj->state;
    MCPlane mc[3];
    InitWalk(s, mc, out, ref1, ref2);
    int isB = ref2 != out; // P pictures pass out as ref2
    uint64_t t0 = port_fmvtime_on() ? port_time_us() : 0;
    ReadMBModes(obj, mc);
    uint64_t t1 = t0 ? port_time_us() : 0;
    ReadMotion(obj);
    InterJob job = {s, obj, out, ref1, ref2};
    // P pictures have `out` as their second reference, and many of their macroblocks use it: what
    // they read of the picture itself depends on the macroblock order, so they stay on one core.
    if (isB && SplitOn()) {
        port_split2(InterPart, &job); // luma here, chroma on the helper
    } else {
        InterPlanes(&job, 0, 3);
    }
    if (t0) {
        int b = isB;
        port_fmvtime_add(b ? FMV_B_BITS : FMV_P_BITS, t1 - t0);
        port_fmvtime_add(b ? FMV_B_PIX : FMV_P_PIX, port_time_us() - t1);
    }
}

// PORT_FMV_HASH=1: logs a hash of every decoded picture (checks that decoder changes keep the
// output bit-exact).
static void LogHash(HVQM4SeqObj* obj, const void* out, char kind) {
    static int on = -1;
    if (on < 0) {
        const char* e = getenv("PORT_FMV_HASH");
        on = e && *e == '1';
    }
    if (!on) {
        return;
    }
    const u8* p = (const u8*)out;
    u32 n = (u32)obj->frame_width * obj->frame_height * 3 / 2, h = 2166136261u;
    for (u32 i = 0; i < n; i++) {
        h = (h ^ p[i]) * 16777619u;
    }
    port_log("[fmvhash] %c %08x", kind, (unsigned)h);
}

// --- Entry points -----------------------------------------------------------------------------
// HVQM4InitDecoder (the library builds its tables here; they are constant in this version)
void fn_800F350C(void) {
}

// HVQM4InitSeqObj
void fn_800F352C(HVQM4SeqObj* obj, HVQM4VideoInfo* info) {
    obj->frame_width = info->width;
    obj->frame_height = info->height;
    obj->h_sampling = info->h_sampling;
    obj->v_sampling = info->v_sampling;
}

// HVQM4BuffSize
u32 fn_800F3550(HVQM4SeqObj* obj) {
    int bw = obj->frame_width / 4, bh = obj->frame_height / 4;
    int cbw = obj->h_sampling == 2 ? bw >> 1 : bw;
    int cbh = obj->v_sampling == 2 ? bh >> 1 : bh;
    int blocks = (bw + 2) * (bh + 2) + 2 * (cbw + 2) * (cbh + 2);
    int mbs = (obj->frame_width / 8) * (obj->frame_height / 8);
    return (u32)(sizeof(State) + blocks * sizeof(Block) + 4 + mbs * sizeof(MBMotion));
}

static void SetupPlane(HVQM4SeqObj* obj, Plane* pl, int hs, int vs) {
    pl->hshift = hs == 2;
    pl->vshift = vs == 2;
    pl->pw = obj->frame_width >> pl->hshift;
    pl->ph = obj->frame_height >> pl->vshift;
    pl->size = pl->pw * pl->ph;
    pl->mbw = 2 >> pl->hshift;
    pl->mbh = 2 >> pl->vshift;
    pl->mbBlocks = pl->mbw * pl->mbh;
    pl->bw = obj->frame_width / (hs * 4);
    pl->bh = obj->frame_height / (vs * 4);
    pl->stride = pl->bw + 2;
    pl->boff[0] = 0;
    pl->boff[1] = pl->stride;
    pl->boff[2] = pl->stride + 1;
    pl->boff[3] = 1;
    pl->poff[0] = 0;
    pl->poff[1] = pl->pw * 4;
    pl->poff[2] = pl->pw * 4 + 4;
    pl->poff[3] = 4;
}

// HVQM4SetBuffer (the caller zeroes the buffer)
void fn_800F35C4(HVQM4SeqObj* obj, void* buffer) {
    State* s = (State*)buffer;
    obj->state = s;
    SetupPlane(obj, &s->plane[0], 1, 1);
    SetupPlane(obj, &s->plane[1], obj->h_sampling, obj->v_sampling);
    SetupPlane(obj, &s->plane[2], obj->h_sampling, obj->v_sampling);
    s->landscape = obj->frame_width >= obj->frame_height;
    s->nestW = s->landscape ? 70 : 38;
    s->nestH = s->landscape ? 38 : 70;

    for (int p = 0; p < 3; p++) {
        s->dc[p].tree = &s->tree[0];
        s->dcRun[p].tree = &s->tree[1];
        s->scale[p].tree = &s->tree[2];
    }
    s->typeY.tree = s->typeC.tree = &s->tree[3];
    s->runY.tree = s->runC.tree = &s->tree[1];
    s->mvX.tree = s->mvY.tree = &s->tree[4];
    s->noResidual.tree = s->mbMode.tree = &s->tree[5];

    // Block arrays, bordered with DC 0x7F and type 0xFF (never used as a neighbour).
    Block* blocks = (Block*)(s + 1);
    for (int p = 0; p < 3; p++) {
        Plane* pl = &s->plane[p];
        int rows = pl->bh + 2;
        pl->base = blocks;
        pl->payload = blocks + pl->stride + 1;
        blocks += pl->stride * rows;
        for (int y = 0; y < rows; y++) {
            for (int x = 0; x < pl->stride; x++) {
                if (y == 0 || y == rows - 1 || x == 0 || x == pl->stride - 1) {
                    pl->base[y * pl->stride + x].value = 0x7F;
                    pl->base[y * pl->stride + x].type = 0xFF;
                }
            }
        }
    }
    s->motion = (MBMotion*)(((uintptr_t)blocks + 3) & ~(uintptr_t)3);
}

// The stream table entries I and P/B pictures share.
static void OpenCommon(State* s, const u8* data, int base) {
    OpenReader(&s->typeY, data, 0, base);
    OpenReader(&s->runY, data, 1, base);
    OpenReader(&s->typeC, data, 2, base);
    OpenReader(&s->runC, data, 3, base);
    for (int p = 0; p < 3; p++) {
        OpenReader(&s->dc[p], data, 4 + p * 3, base);
        OpenReader(&s->scale[p], data, 5 + p * 3, base);
        OpenBytes(&s->bytes[p], data, 6 + p * 3, base);
    }
}

static void ReadCommonTrees(State* s, int dcShift) {
    ReadTree(&s->typeY, 0, 0);
    ReadTree(&s->runY, 0, 0);
    ReadTree(&s->dc[0], 1, dcShift);
    ReadTree(&s->scale[0], 0, 2);
    s->dcMax = 0x7F << dcShift;
    s->dcMin = -0x80 * (1 << dcShift);
}

// I pictures in two parallel halves: luma (types, DCs, the nest, pixels) and chroma (types, DCs,
// pixels; its basis windows come from the nest, so its pixels wait for the luma's bits).
typedef struct IntraJob {
    State* s;
    int pad;
    int nestX, nestY;
    u8* out;
} IntraJob;

static void IntraBitsPart(void* arg, int part) {
    IntraJob* j = (IntraJob*)arg;
    if (part == 0) {
        DecodeIntraTypesY(j->s);
        DecodeIntraDC(j->s, 0, 1);
        MakeNest(j->s, j->nestX, j->nestY);
    } else {
        DecodeIntraTypesC(j->s);
        DecodeIntraDC(j->s, 1, 3);
    }
}

static void IntraPixPart(void* arg, int part) {
    IntraJob* j = (IntraJob*)arg;
    State* s = j->s;
    if (part == 0) {
        IntraPlane(s, 0, j->out);
    } else {
        IntraPlane(s, 1, j->out + s->plane[0].size);
        IntraPlane(s, 2, j->out + s->plane[0].size + s->plane[1].size);
    }
}

// HVQM4DecodeIpic. Payload: u8 dcShift, u8 shift, u8[2], u16 nestX, u16 nestY, u32 streams[16],
// then the streams (offsets from data + 0x48).
void fn_800F3A28(HVQM4SeqObj* obj, void* data, void* out) {
    State* s = (State*)obj->state;
    const u8* d = (const u8*)data;
    s->shift = d[1];
    OpenCommon(s, d, 0x48);
    for (int p = 0; p < 3; p++) {
        OpenReader(&s->dcRun[p], d, 13 + p, 0x48);
    }
    uint64_t t0 = port_fmvtime_on() ? port_time_us() : 0;
    ReadCommonTrees(s, d[0]);
    IntraJob job = {s, 0, d[4] << 8 | d[5], d[6] << 8 | d[7], (u8*)out};
    if (SplitOn()) {
        port_split2(IntraBitsPart, &job); // luma here, chroma on the helper
    } else {
        IntraBitsPart(&job, 0);
        IntraBitsPart(&job, 1);
    }
    uint64_t t1 = t0 ? port_time_us() : 0;
    if (SplitOn()) {
        port_split2(IntraPixPart, &job); // the chroma needs the nest: after the first split
    } else {
        IntraPixPart(&job, 0);
        IntraPixPart(&job, 1);
    }
    if (t0) {
        port_fmvtime_add(FMV_I_BITS, t1 - t0);
        port_fmvtime_add(FMV_I_PIX, port_time_us() - t1);
    }
    LogHash(obj, out, 'I');
}

// HVQM4DecodeBpic. Payload: u8 dcShift, u8 shift, u8 mvBitsX[0], mvBitsY[0], mvBitsX[1],
// mvBitsY[1], u8[2], u32 streams[17], then the streams (offsets from data + 0x4C).
void fn_800F3F5C(HVQM4SeqObj* obj, void* data, void* out, void* ref1, void* ref2) {
    State* s = (State*)obj->state;
    const u8* d = (const u8*)data;
    s->shift = d[1];
    s->dcShift = d[0];
    s->mvBitsX[0] = d[2];
    s->mvBitsY[0] = d[3];
    s->mvBitsX[1] = d[4];
    s->mvBitsY[1] = d[5];
    OpenCommon(s, d, 0x4C);
    OpenReader(&s->mvX, d, 13, 0x4C);
    OpenReader(&s->mvY, d, 14, 0x4C);
    OpenReader(&s->mbMode, d, 15, 0x4C);
    OpenReader(&s->noResidual, d, 16, 0x4C);
    ReadCommonTrees(s, d[0]);
    ReadTree(&s->mvX, 1, 0);
    ReadTree(&s->mbMode, 0, 0);
    DecodeInter(obj, (u8*)out, (const u8*)ref1, (const u8*)ref2);
    LogHash(obj, out, ref2 == out ? 'P' : 'B');
}

// HVQM4DecodePpic: a B picture that only uses its first reference (the library passes `out` as
// the second).
void fn_800F3F38(HVQM4SeqObj* obj, void* data, void* out, void* ref) {
    fn_800F3F5C(obj, data, out, ref, out);
}

// --- Audio ------------------------------------------------------------------------------------
// HVQM4 audio is IMA ADPCM, channels interleaved per nibble, high nibble first. A key record
// (format 1) starts with each channel's predictor and step index; the decoder keeps both across
// records in `state` (per channel, 0x18 bytes: the 0x30 the caller zeroes holds two).
typedef struct AdpcmChannel {
    u8 pad0[0x8];  // 0x0 the library also leaves its input and output positions here (unread)
    s16 predictor; // 0x8
    u8 highNibble; // 0xA (written, never read: every record starts on a high nibble)
    u8 index;      // 0xB
    u8 pad[0x18 - 0xC];
} AdpcmChannel;

static const int s_adpcmIndex[16] = {-1, -1, -1, -1, 2, 4, 6, 8, -1, -1, -1, -1, 2, 4, 6, 8};

static const int s_adpcmStep[89] = {
    7,     8,     9,     10,    11,    12,    13,    14,    16,    17,    19,    21,    23,
    25,    28,    31,    34,    37,    41,    45,    50,    55,    60,    66,    73,    80,
    88,    97,    107,   118,   130,   143,   157,   173,   190,   209,   230,   253,   279,
    307,   337,   371,   408,   449,   494,   544,   598,   658,   724,   796,   876,   963,
    1060,  1166,  1282,  1411,  1552,  1707,  1878,  2066,  2272,  2499,  2749,  3024,  3327,
    3660,  4026,  4428,  4871,  5358,  5894,  6484,  7132,  7845,  8630,  9493,  10442, 11487,
    12635, 13899, 15289, 16818, 18500, 20350, 22385, 24623, 27086, 29794, 32767};

// HVQM4 audio record decoder. `samples` frames out, as 16-bit stereo: mono is written twice.
// Channels are stored last channel first. (A key record's first frame, from its header, is written
// once per channel even for mono, as the library does.)
// Samples are stored big-endian, as the GameCube CPU writes them: the stream player hands the
// buffer to AX as PCM16 in ARAM, which the DSP (and the port's ax.c) reads big-endian.
static void PutSample(u8* dst, int v) {
    dst[0] = (u8)((unsigned)v >> 8);
    dst[1] = (u8)v;
}

void fn_800EE3A8(void* data, void* out, u32 channels, u32 format, u32 samples, void* state) {
    const u8* in = (const u8*)data;
    u8* dst = (u8*)out;
    AdpcmChannel* ch = (AdpcmChannel*)state;
    int pred[2], index[2];
    if (in == 0 || channels == 0 || channels > 2) {
        return;
    }
    if (format == 1) {
        for (u32 c = 0; c < channels; c++, in += 2) {
            ch[c].predictor = (s16)(in[0] << 8 | (in[1] & 0x80));
            ch[c].index = (u8)(in[1] & 0x7F);
        }
        for (int c = (int)channels - 1; c >= 0; c--) {
            PutSample(dst, ch[c].predictor);
            dst += 2;
        }
        if (samples == 0) {
            return;
        }
        samples--;
    }
    for (u32 c = 0; c < channels; c++) {
        pred[c] = ch[c].predictor;
        index[c] = ch[c].index;
    }
    int high = 1;
    for (; samples != 0; samples--) {
        for (u32 c = 0; c < channels; c++) {
            int nib;
            if (high) {
                nib = *in >> 4;
            } else {
                nib = *in++ & 0xF;
            }
            int step = s_adpcmStep[index[c] > 88 ? 88 : index[c]];
            int diff = step >> 3;
            if (nib & 1) {
                diff += step >> 2;
            }
            if (nib & 2) {
                diff += step >> 1;
            }
            if (nib & 4) {
                diff += step;
            }
            if (nib & 8) {
                diff = -diff;
            }
            pred[c] += diff;
            pred[c] = pred[c] > 0x7FFF ? 0x7FFF : pred[c] < -0x8000 ? -0x8000 : pred[c];
            index[c] += s_adpcmIndex[nib];
            index[c] = index[c] < 0 ? 0 : index[c] > 88 ? 88 : index[c];
            high ^= 1;
        }
        for (int c = (int)channels - 1; c >= 0; c--) {
            PutSample(dst, pred[c]);
            dst += 2;
            if (channels != 2) {
                PutSample(dst, pred[c]);
                dst += 2;
            }
        }
    }
    for (u32 c = 0; c < channels; c++) {
        ch[c].predictor = (s16)pred[c];
        ch[c].highNibble = (u8)high;
        ch[c].index = (u8)index[c];
    }
}
