// UNIT-NOTE: radcore/movieplayerutil.cpp (radMovie GameCube helper): .text 0x801FA34C-0x801FA684,
// .ctors 0x801FC5C8-0x801FC5CC, .data 0x802695E0-0x80269600, .bss 0x802A01B8,
// .sbss 0x802A9B90-0x802A9B9A, .sdata2 0x802AC020-0x802AC028.
#include "radcore/movieplayerutil.h"

// Clamps (value - 128) to 0..255, indexed by value + 0..511.
static unsigned char s_clamp[512];

// 0x801FA34C
short fn_801FA34C(float value) {
    return 0.5f + value * 64.0f;
}

// 0x801FA374
MoviePlayerUtil::MoviePlayerUtil() {
    int c;
    int i;
    int value;
    for (i = 0, value = -128; i < 512; i++, value++) {
        if (value < 0) {
            c = 0;
        } else if (value > 255) {
            c = 255;
        } else {
            c = value;
        }
        s_clamp[i] = c;
    }
}

// Packs pixel pair k of both rows (Y0 U Y1 V).
#define MOVIE_PACK(k)                                                                             {                                                                                                 unsigned int cu = u[k] << 16;                                                                 unsigned int cv = v[k];                                                                       if (col < copyWidth) {                                                                            out[k] = ((y0[k * 2] << 24) | cu) | ((y0[k * 2 + 1] << 8) | cv);                          }                                                                                             if (col < copyWidth) {                                                                            out[k + MOVIE_XFB_STRIDE / 4] = ((y1[k * 2] << 24) | cu) | ((y1[k * 2 + 1] << 8) | cv);         }                                                                                         }

// NONMATCHING: GC backend, regalloc/scheduling only (u/v pointers in r31/r30 vs r6/r7; target frame
// 8 bytes larger with no stack use; an inner k-loop is not unrolled by CW)
// 0x801FA3D4
void MoviePlayerUtil::CopyFrame(const unsigned char* src, unsigned char* dst, int y, int x,
                                int copyWidth, int copyHeight, int width, int height) {
    if (copyWidth > width) {
        copyWidth = width;
    }
    if (copyHeight > height) {
        copyHeight = height;
    }
    const unsigned char* u = src + width * height;
    const unsigned char* v = u + (width >> 1) * (height >> 1);
    const unsigned char* y0 = src;
    const unsigned char* y1 = src + width;
    unsigned int* out = (unsigned int*)(dst + y * MOVIE_XFB_STRIDE + (x / 2) * 4);
    int skip = MOVIE_XFB_STRIDE / 2 - width / 2;
    for (unsigned short row = 0; row < copyHeight; row += 2) {
        for (unsigned short col = 0; col < width; col += 8) {
            MOVIE_PACK(0);
            MOVIE_PACK(1);
            MOVIE_PACK(2);
            MOVIE_PACK(3);
            u += 4;
            v += 4;
            y0 += 8;
            y1 += 8;
            out += 4;
        }
        y0 = y1;
        y1 += width;
        out += skip;
    }
}

// @rename 0x801FA60C __dt__15MoviePlayerUtilFv
// @rename 0x801FA658 __sinit_movieplayerutil_cpp
// @data 0x802A01B8 s_clamp
// @data 0x802A9B90 s_crv
// @data 0x802A9B92 s_cgu
// @data 0x802A9B94 s_cgv
// @data 0x802A9B96 s_cbu
// @data 0x802A9B98 s_cy
