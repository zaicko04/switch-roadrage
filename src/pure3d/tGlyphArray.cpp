// UNIT-NOTE: the glypharray TU: .text 0x80149D48-0x8014A474, .data 0x8024E4F8-0x8024E5D0, .sdata2
// 0x802AB888.
#include "pure3d/tGlyphArray.h"

// 0x80149D48
tGlyphArray::~tGlyphArray() {
}

// 0x80149DAC
tGlyph* tGlyphArray::FindGlyph(unsigned short code) {
    int lo = 0;
    int hi = m_numGlyphs - 1;
    int mid = hi / 2;
    tGlyph* loGlyph = GetGlyph(0);
    tGlyph* hiGlyph = GetGlyph(hi);
    tGlyph* glyph = GetGlyph(mid);
    if (loGlyph->m_code == code) {
        return loGlyph;
    }
    if (hiGlyph->m_code == code) {
        return hiGlyph;
    }
    while (hi - lo > 1 && loGlyph->m_code < code && hiGlyph->m_code > code) {
        if (glyph->m_code == code) {
            return glyph;
        }
        if (glyph->m_code < code) {
            lo = mid;
            loGlyph = glyph;
        } else {
            hi = mid;
            hiGlyph = glyph;
        }
        mid = lo + (hi - lo) / 2;
        glyph = GetGlyph(mid);
    }
    if (glyph->m_code == code) {
        return glyph;
    }
    return 0;
}

// 0x80149EFC
tImageGlyphArray::tImageGlyphArray() {
    m_glyphs = 0;
    m_type = TYPE_IMAGE;
}

// 0x80149F5C
tImageGlyphArray::~tImageGlyphArray() {
    if (m_glyphs) {
        delete[] m_glyphs;
    }
}

// 0x80149FE4
void tImageGlyphArray::SetNumGlyphs(int count) {
    if (m_glyphs) {
        delete[] m_glyphs;
    }
    m_numGlyphs = count;
    m_glyphs = new tImageGlyph[count];
}

// 0x8014A038
void tImageGlyphArray::Init(unsigned short* codes, int count) {
    SetNumGlyphs(count);
    for (int i = 0; i < m_numGlyphs; i++) {
        m_glyphs[i].m_unk0 = codes[i];
        m_glyphs[i].m_unk4 = 0;
        m_glyphs[i].m_unk8 = 0;
        m_glyphs[i].m_unkC = 0;
        m_glyphs[i].m_unk10 = 0;
        m_glyphs[i].m_unk14 = 0;
        m_glyphs[i].m_unk18 = 0;
    }
}

// 0x8014A100
bool tImageGlyphArray::SetGlyph(int i, tGlyph* glyph) {
    if (i >= m_numGlyphs) {
        return false;
    }
    m_glyphs[i] = *(tImageGlyph*)glyph;
    return true;
}

// 0x8014A160
tGlyph* tImageGlyphArray::GetGlyph(int i) {
    if (i >= m_numGlyphs) {
        return 0;
    }
    return (tGlyph*)&m_glyphs[i];
}

// 0x8014A184
int tImageGlyphArray::GetWidth(int i) {
    if (i >= m_numGlyphs) {
        return 0;
    }
    return m_glyphs[i].m_unkC;
}

// 0x8014A1AC
tTextureGlyphArray::tTextureGlyphArray() {
    m_glyphs = 0;
    m_type = TYPE_TEXTURE;
}

// 0x8014A20C
tTextureGlyphArray::~tTextureGlyphArray() {
    if (m_glyphs) {
        delete[] m_glyphs;
    }
}

// 0x8014A294
void tTextureGlyphArray::SetNumGlyphs(int count) {
    if (m_glyphs) {
        delete[] m_glyphs;
    }
    m_numGlyphs = count;
    m_glyphs = new tTextureGlyph[count];
}

// 0x8014A2E8
void tTextureGlyphArray::Init(unsigned short* codes, int count) {
    SetNumGlyphs(count);
    for (int i = 0; i < m_numGlyphs; i++) {
        m_glyphs[i].m_code = codes[i];
        m_glyphs[i].m_x = 0;
        m_glyphs[i].m_y = 0;
        m_glyphs[i].m_width = 0.0f;
        m_glyphs[i].m_unk10 = 0.0f;
        m_glyphs[i].m_unk14 = 0.0f;
        m_glyphs[i].m_unk18 = 0.0f;
        m_glyphs[i].m_texture = 0;
    }
}

// 0x8014A3C0
bool tTextureGlyphArray::SetGlyph(int i, tGlyph* glyph) {
    if (i >= m_numGlyphs) {
        return false;
    }
    m_glyphs[i] = *(tTextureGlyph*)glyph;
    return true;
}

// 0x8014A428
tGlyph* tTextureGlyphArray::GetGlyph(int i) {
    if (i >= m_numGlyphs) {
        return 0;
    }
    return (tGlyph*)&m_glyphs[i];
}

// 0x8014A44C
float tTextureGlyphArray::GetWidth(int i) {
    if (i >= m_numGlyphs) {
        return 0.0f;
    }
    return m_glyphs[i].m_width;
}
