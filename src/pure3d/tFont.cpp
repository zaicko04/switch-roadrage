// UNIT-NOTE: the tFont TU: .text 0x8014910C-0x80149D48 (tFont::Print x2, ~tFont, then
// tBitmapGlyphRetriever ctor/dtor and a glyph packer with no vtable); .data 0x8024E450-0x8024E4F8
// (tFont vtable 0x8024E47C, ending with the tBitmapGlyphRetriever vtable 0x8024E4E8), .sdata2
// 0x802AB880-0x802AB888.
#include "pure3d/tFont.h"
#include "pure3d/tGlyphArray.h"
#include "pure3d/tImage.h"
#include "pure3d/tContext.h"
#include "pure3d/tMatrixStack.h"
#include "pure3d/tPlatform.h"

inline tMatrixStack* p3dStack() {
    tMatrixStack* stack = tPlatform::Get()->m_context->GetMatrixStack(0);
    return stack;
}

// TODO(header): pure3d string helpers
#include "pure3d/utility.h"
// end TODO(header)

// 0x8014910C
void tFont::Print(const char* text, int flags) {
    unsigned short buf[0x200];
    fn_801633F0(text, buf, 0x200);
    Print(buf, flags);
}

// 0x8014916C
void tFont::Print(const unsigned short* text, int flags) {
    float height = GetHeight();
    p3dStack()->Push();
    float offset;
    if (flags & 2) {
        offset = GetTextHeight(text) / 2.0f;
    } else {
        offset = 0.0f;
    }
    p3dStack()->Translate(0.0f, offset, 0.0f);
    float step = -height;
    while (*text != 0) {
        p3dStack()->Push();
        if (flags & 1) {
            offset = -GetTextWidth(text) / 2.0f;
        } else {
            offset = 0.0f;
        }
        p3dStack()->Translate(offset, 0.0f, 0.0f);
        PrintLine(text);
        p3dStack()->Pop();
        while (*text != 0 && *text != '\n') {
            text++;
        }
        if (*text == '\n') {
            text++;
        }
        p3dStack()->Translate(0.0f, step, 0.0f);
    }
    p3dStack()->Pop();
}


// 0x80149398
tFont::~tFont() {
}

// ---------------------------------------------------------------------------------------------
// TODO(header): pure3d tFont's helpers (the glyph-rendering object's vtable
// slot 0x0C draws one glyph into an image). Names of the packer and its members are guesses.
class tFontGlyphRenderer : public tEntity {
public:
    virtual void RenderGlyph(int index, tImage* image, int x, int y); // 0x0C

    int m_minWidth;      // 0x4 (overlaps tEntity: stand-in only)
};

struct tFontInfo {
    void* m_vtable;           // 0x0
    int m_minWidth;           // 0x4
    int m_maxWidth;           // 0x8
    int m_height;             // 0xC
    int* m_widths;            // 0x10
    tGlyphArray* m_glyphs;    // 0x14

    int GetNumGlyphs() {
        int n = m_glyphs->m_numGlyphs;
        return n;
    }
};

// vtable 0x8024E4E8, size 0x18
class tBitmapGlyphRetriever {
public:
    tBitmapGlyphRetriever(); // 0x801493FC
    virtual ~tBitmapGlyphRetriever(); // 0x80149424

    int m_unk4;  // 0x4
    int m_unk8;  // 0x8
    int m_unkC;  // 0xC
    int m_unk10; // 0x10
    int m_unk14; // 0x14
};

// Packs a font's glyphs into images, row by row. size 0x10
class tGlyphPacker {
public:
    tGlyphPacker(tFontInfo* font, int spacing); // at 0x80149470
    ~tGlyphPacker();                            // 0x80149584
    bool IsDone();                                                       // 0x801495D8
    void Pack(tImage* image, void* texture, int x, bool pow2);           // at 0x801495F8
    void Shrink(tImage* image, int height, bool pow2);                   // 0x80149800
    void GetSize(int* width, int* height, int reqWidth, int reqHeight, bool pow2); // at 0x8014987C

    int m_next;         // 0x0 first glyph not yet placed
    int m_spacing;      // 0x4
    bool* m_placed;     // 0x8
    tFontInfo* m_font;  // 0xC

    int GetCount() {
        return m_font->GetNumGlyphs();
    }
};

inline void RenderGlyph(tFontInfo* font, int index, tImage* image, int x, int y) {
    ((tFontGlyphRenderer*)font)->RenderGlyph(index, image, x, y);
}
// end TODO(header)

inline bool IsPow2(int x) {
    return (x & (x - 1)) == 0;
}

inline int NextPow2(int x) {
    if (IsPow2(x)) {
        return x;
    }
    int r = 1;
    while (x > 0) {
        r <<= 1;
        x >>= 1;
    }
    return r;
}

inline int PrevPow2(int x) {
    int n = 0;
    while (x != 1) {
        x >>= 1;
        n++;
    }
    return 1 << n;
}

// 0x801493FC
tBitmapGlyphRetriever::tBitmapGlyphRetriever() {
    m_unk4 = 0;
    m_unk8 = 0;
    m_unkC = 0;
    m_unk10 = 0;
    m_unk14 = 0;
}

// 0x80149424
tBitmapGlyphRetriever::~tBitmapGlyphRetriever() {
}

// 0x80149470
tGlyphPacker::tGlyphPacker(tFontInfo* font, int spacing) {
    m_next = 0;
    m_spacing = spacing;
    m_font = font;
    int count = GetCount();
    m_placed = (bool*)fn_801634D8(count);
    for (int i = 0; i < count; i++) {
        m_placed[i] = false;
    }
}

// 0x80149584
tGlyphPacker::~tGlyphPacker() {
    fn_80163500(m_placed);
}

// 0x801495D8
bool tGlyphPacker::IsDone() {
    return m_next == m_font->m_glyphs->m_numGlyphs;
}

// NONMATCHING: regalloc only: image width r26 / strength-reduced widths[j] pointer r30, target
// r30 / r26 (99.5%)
// 0x801495F8
void tGlyphPacker::Pack(tImage* image, void* texture, int startX, bool pow2) {
    char unused[0x50]; // frame filler
    tFontInfo* font = m_font;
    int spacing = m_spacing;
    int height = font->m_height;
    int* widths = font->m_widths;
    int count = font->m_glyphs->m_numGlyphs;
    int width = image->m_width;
    int minWidth = spacing + font->m_minWidth;
    int rows = (image->m_height - spacing) / (height + spacing);
    int x = spacing;
    int y = spacing;
    if (!texture) {
        x = startX;
    }
    for (int row = 0; row < rows; row++) {
        while (m_next < count) {
            int i = m_next;
            if (m_placed[i]) {
                m_next++;
                continue;
            }
            if (width - x < minWidth) {
                break;
            }
            int j;
            for (j = i; j < count; j++) {
                if (!m_placed[j] && x + widths[j] + m_spacing < width) {
                    tTextureGlyph* glyph = (tTextureGlyph*)m_font->m_glyphs->GetGlyph(j);
                    if (glyph) {
                        RenderGlyph(m_font, j, image, x, y);
                        switch (m_font->m_glyphs->m_type) {
                        case tGlyphArray::TYPE_IMAGE:
                            glyph->m_x = x;
                            glyph->m_y = y;
                            break;
                        case tGlyphArray::TYPE_TEXTURE:
                            glyph->m_x = x;
                            glyph->m_y = y;
                            glyph->m_texture = texture;
                            break;
                        }
                        m_placed[j] = true;
                        x += widths[j] + m_spacing;
                        break;
                    }
                }
            }
            if (j == m_next) {
                m_next++;
            }
            if (j == count) {
                break;
            }
        }
        y += height + m_spacing;
        x = m_spacing;
        if (m_next == count) {
            Shrink(image, y, pow2);
            return;
        }
    }
}

// 0x80149800
void tGlyphPacker::Shrink(tImage* image, int height, bool pow2) {
    if (pow2 && !IsPow2(height)) {
        height = NextPow2(height);
    }
    if (height < image->m_height) {
        image->Resize(image->m_width, height);
    }
}

// 0x8014987C
void tGlyphPacker::GetSize(int* width, int* height, int reqWidth, int reqHeight, bool pow2) {
    char unused[0x38]; // frame filler
    int cellHeight = m_spacing + m_font->m_height;
    int cellWidth = m_spacing + m_font->m_maxWidth;
    int remaining = GetCount();
    for (int i = 0, n = remaining; i < n; i++) {
        if (m_placed[i]) {
            remaining--;
        }
    }
    if (remaining == 0) {
        *width = 0;
        *height = 0;
        return;
    }

    if (reqWidth > 0 && reqHeight > 0) {
        *width = reqWidth;
        *height = reqHeight;
        int cols = (*width - m_spacing) / cellWidth;
        int rows = (*height - m_spacing) / cellHeight;
        if (cols * rows < remaining) {
            if (pow2) {
                if (!IsPow2(*width)) {
                    *width = PrevPow2(*width);
                }
                if (!IsPow2(*height)) {
                    *height = PrevPow2(*height);
                }
            }
            return;
        }
        int step = cellHeight / cellWidth + 1;
        int c = 1;
        int r = 1;
        while (r < rows || c < cols) {
            if (c * r >= remaining) {
                break;
            }
            c += step;
            r++;
        }
        if (c * r < remaining) {
            if (r < rows) {
                r += (remaining - c * r) / c + 1;
            } else if (c < cols) {
                c += (remaining - c * r) / r + 1;
            }
        }
        int w = m_spacing + c * cellWidth;
        int h = m_spacing + r * cellHeight;
        if (pow2) {
            if (!IsPow2(w)) {
                w = NextPow2(w);
            }
            if (!IsPow2(h)) {
                h = NextPow2(h);
            }
        }
        *width = w > *width ? *width : w;
        *height = h > *height ? *height : h;
    } else if (reqWidth <= 0 && reqHeight > 0) {
        *height = reqHeight;
        if (pow2 && !IsPow2(*height)) {
            *height = PrevPow2(*height);
        }
        int cols = remaining / ((*height - m_spacing) / cellHeight) + 1;
        *width = m_spacing + cols * cellWidth;
        if (pow2 && !IsPow2(*width)) {
            *width = NextPow2(*width);
        }
    } else if (reqWidth > 0 && reqHeight <= 0) {
        *width = reqWidth;
        if (pow2 && !IsPow2(*width)) {
            *width = PrevPow2(*width);
        }
        int rows = remaining / ((*width - m_spacing) / cellWidth) + 1;
        *height = m_spacing + rows * cellHeight;
        if (pow2 && !IsPow2(*height)) {
            *height = NextPow2(*height);
        }
    } else if (reqWidth <= 0 && reqHeight <= 0) {
        *width = m_spacing + remaining * cellWidth;
        *height = cellHeight + m_spacing;
        int w = *width;
        int h = *height;
        do {
            *height = h;
            *width = w;
            w >>= 1;
            if (w < cellWidth) {
                break;
            }
            int rows = remaining / (w / cellWidth) + 1;
            h = m_spacing + rows * cellHeight;
        } while (h <= w);
        if (pow2) {
            if (!IsPow2(*width)) {
                *width = NextPow2(*width);
            }
            if (!IsPow2(*height)) {
                *height = NextPow2(*height);
            }
        }
    }
}

