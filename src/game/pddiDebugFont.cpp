// UNIT-NOTE: pddi debug stroke font TU (pddiBaseContext +0xFC): .text 0x801A18F4-0x801A1D94.
// .data 0x8025BAC0-0x8025C670 (stroke data 0xA30, glyph table 0x180), .sdata 0x802A70C0-0x802A70D0,
// .sdata2 0x802ABD08-0x802ABD20. No .bss / .ctors.
#include "pddi/gc/gcShader.h"
#include "pddi/pddiRenderContext.h"
#include "pddi/pddiDevice.h"
#include "pddi/pddiPrimStream.h"
#include "radmath/matrix.hpp"

extern "C" int fn_800FCC18(int x); // abs

// ---------------------------------------------------------------------------------------------
// pddi debug stroke font (Hershey-style strokes; -50 = pen up)

#include "pddi/pddiDebugFont.h"

struct pddiFontGlyph {
    short offset; // 0x0 into the stroke data, in points
    short count;  // 0x2 points, the first is the left/right bearing
};
struct pddiFontPoint {
    signed char x, y;
};
extern "C" pddiFontPoint lbl_8025BAC0[];      // stroke points
extern "C" pddiFontGlyph lbl_8025C4F0[96];    // glyphs ' '..0x7F

static float s_fontScale = 1.0f; // .sdata 0x802A70C8

// 0x801A18F4
pddiDebugFont::pddiDebugFont(pddiDevice* device, pddiRenderContext* context) {
    m_context = context;
    m_shader = device->NewShader(m_context, "simple", 0);
}

// 0x801A1948
pddiDebugFont::~pddiDebugFont() {
    Release();
}

// 0x801A199C
void pddiDebugFont::Release() {
    if (m_shader) {
        m_shader->Release();
    }
    m_shader = 0;
}

// 0x801A19E8
void pddiDebugFont::Draw(const char* text, int x, int y, float z, tColour colour) {
    const unsigned char* s = (const unsigned char*)text;
    float lineHeight;
    float scale = 0.5f * s_fontScale;
    float fx = (float)x;
    float fy = (float)(y + 10);
    gcPrimStream* stream = m_context->BeginPrims(m_shader, 2, 0x20, 0);
    lineHeight = 2.0f * (15.0f * scale);
    while (*s != 0) {
        unsigned char c = *s;
        if (c == '\n') {
            fy += lineHeight;
            s++;
            fx = (float)x;
        } else if (c == '\t') {
            s++;
            fx = (float)(((int)fx / 40 + 1) * 40);
        } else if (c < 32 || c > 127) {
            s++;
        } else {
            pddiFontGlyph* glyph = &lbl_8025C4F0[c - 32];
            pddiFontPoint* points = &lbl_8025BAC0[glyph->offset];
            float half = 0.5f + scale * fn_800FCC18(points[0].x);
            fx += half;
            for (int i = 1; i < glyph->count - 1; i++) {
                pddiFontPoint* a = &points[i];
                pddiFontPoint* b = a + 1;
                if (b->x != -50) {
                    rmt::Vector v;
                    v.x = fx + scale * a->x;
                    v.y = fy + scale * a->y;
                    v.z = z;
                    stream->Vertex(v, colour);
                    v.x = fx + scale * b->x;
                    v.y = fy + scale * a[1].y;
                    stream->Vertex(v, colour);
                } else {
                    i++;
                }
            }
            fx += half;
            s++;
        }
    }
    m_context->EndPrims(stream);
}
