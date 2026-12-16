#ifndef RADCORE_MOVIEPLAYERUTIL_H
#define RADCORE_MOVIEPLAYERUTIL_H

// radMovie GameCube helper: packs a decoded HVQM4 frame (planar Y, U, V) into the YUY2 external
// frame buffer, plus the YUV -> RGB coefficient table.
// TU radcore/moviePlayerUtil (src/radcore/moviePlayerUtil.cpp): .text 0x801FA34C-0x801FA684
// (static init 0x801FA658), .data 0x802695E0-0x80269600, .bss 0x802A01B8 (clamp table).

// Float -> 10.6 fixed point, rounded (0x801FA34C).
short fn_801FA34C(float value);

// YUV -> RGB coefficients in 10.6 fixed point. Every TU that includes this header gets its own
// copy, set up by its static initializer (radMovie 0x802A9B80, moviePlayerUtil 0x802A9B90,
// moviePlayer 0x802A9BA0).
static short s_crv = fn_801FA34C(1.596f);
static short s_cgu = fn_801FA34C(0.391f);
static short s_cgv = fn_801FA34C(0.813f);
static short s_cbu = fn_801FA34C(2.018f);
static short s_cy = fn_801FA34C(1.164f);

// The external frame buffer is 640 pixels (0x500 bytes) wide.
#define MOVIE_XFB_STRIDE 0x500

class MoviePlayerUtil {
public:
    MoviePlayerUtil(); // 0x801FA374 (fills the clamp table)
    virtual ~MoviePlayerUtil() {}

    // Copies a w x h frame (Y plane, then the U and V planes at half resolution) into the frame
    // buffer at (x, y), clipped to copyWidth x copyHeight.
    void CopyFrame(const unsigned char* src, unsigned char* dst, int y, int x, int copyWidth,
                   int copyHeight, int width, int height); // 0x801FA3D4
};

#endif
