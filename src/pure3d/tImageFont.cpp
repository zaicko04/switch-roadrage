// UNIT-NOTE: the tImageFont TU: .text 0x8014F88C-0x8014FD2C, .data 0x8024EEE8-0x8024F008 (strings
// of the dead-stripped tImageFont::DisplayText, tImageFontLoader vtable 0x8024EFA8, tImageFont
// vtable 0x8024EFF8).
#include "pure3d/tImageFont.h"

// 0x8014F88C
tImageFont::~tImageFont() {
    if (m_image) {
        m_image->Release();
        m_image = 0;
    }
    if (m_glyphs) {
        m_glyphs->Release();
        m_glyphs = 0;
    }
}

// 0x8014F920
tImageFontLoader::tImageFontLoader() : tSimpleChunkHandler(0x3066) {
    m_imageLoader = new tImageLoader;
    m_imageLoader->AddRef();
}

// 0x8014F9B0
tImageFontLoader::~tImageFontLoader() {
    m_imageLoader->Release();
}

// 0x8014FA40
tEntity* tImageFontLoader::LoadObject(tChunkFile* file, tEntityStore* store) {
    char name[256];
    file->GetPString(name);
    int version = file->GetLong(); // unused, but it keeps its stack slot
    int height = file->GetLong();
    int count = file->GetLong();
    tImageGlyphArray* glyphs = new tImageGlyphArray;
    glyphs->AddRef();
    glyphs->SetSize(count);
    if (height > 0) {
        glyphs->m_unk10 = height;
    }
    tImage* image = 0;
    while (file->ChunksRemaining()) {
        switch (file->BeginChunk()) {
        case 0x3510:
            image = m_imageLoader->LoadImage(file, 0x20);
            break;
        case 0x3067: {
            int n = file->GetLong();
            for (int i = 0; i < n; i++) {
                tImageGlyph* g = glyphs->GetGlyph(i);
                g->m_unk4 = file->GetLong();
                g->m_unk8 = file->GetLong();
                g->m_unkC = file->GetLong();
                g->m_unk10 = file->GetLong();
                g->m_unk14 = file->GetLong();
                g->m_unk18 = file->GetLong();
                g->m_unk0 = file->GetLong();
            }
            break;
        }
        }
        file->EndChunk();
    }
    tImageFont* font = 0;
    if (image) {
        font = new tImageFont(image, glyphs);
        fn_80146EEC(font, name);
    }
    glyphs->Release();
    return font;
}

// @rename 0x8014F9B0 __dt__16tImageFontLoaderFv
// @rename 0x8014FA40 LoadObject__16tImageFontLoaderFP10tChunkFileP12tEntityStore
