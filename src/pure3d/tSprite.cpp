// UNIT-NOTE: the tSprite TU: .text 0x8015BCD8-0x8015E2F0 (tSprite, tSpriteLoader, tSpriteLoaderV13,
// then the weak loader accessors and tSprite::GetBoundingSphere), .data 0x80250E08-0x80251010,
// .sbss 0x802A9938-0x802A9940 (s_noTiling, the static converter's guard and object), .bss
// 0x8029B9E0 (its destructor-chain link).
#define PURE3D_TCHUNKFILE_IMPL
#include "pure3d/tTexture.h"
#include "pure3d/tSprite.h"
#include "pure3d/tShader.h"
#include "pure3d/tImageHandler.h"
#include "pure3d/tChunkFile.h"
#include "pure3d/tEntityStore.h"

// TODO(header): msl
extern "C" float sqrtf(float x);
// end TODO(header)

// TODO(header): tColour. Its default ctor is out of line (weak 0x8010C29C).
#ifndef P3D_TCOLOUR_TODO
#define P3D_TCOLOUR_TODO
class tColour {
public:
    tColour();
    tColour(int r, int g, int b, int a = 255) { c = b | (g << 8) | (r << 16) | (a << 24); }
    void Set(int r, int g, int b, int a = 255) { c = b | (g << 8) | (r << 16) | (a << 24); }
    int Red() const { return (c >> 16) & 0xFF; }
    int Green() const { return (c >> 8) & 0xFF; }
    int Blue() const { return c & 0xFF; }
    int Alpha() const { return c >> 24; }
    unsigned int c;
};
#endif
// end TODO(header)

#include "pddi/pddiRenderContext.h"
#include "pddi/pddiShader.h"
#include "pddi/pddiPrimStream.h"
// TODO(header): pddiTexture. pure3d/tImageConverter.h (included through tImageHandler.h) has its own
// pddiTexture copy with slots 0x24/0x28 unnamed, so pddi/pddiTexture.h can't be included here; they
// are GetWidth/GetHeight, called through this view.
class pddiTextureS {
public:
    virtual void vf08();
    virtual void vf0C();
    virtual void vf10();
    virtual void vf14();
#ifdef PORT
    virtual void port_dtor_slot_vf14(); // GCC's second destructor slot
#endif
    virtual void vf18();
    virtual void vf1C();
    virtual void vf20();
    virtual int GetWidth();  // 0x24
    virtual int GetHeight(); // 0x28
};
inline pddiTextureS* PddiTexture(tTexture* texture) {
    return (pddiTextureS*)texture->m_pddi;
}
// tEntityStore::Find<T>(const char*) with the named MakeUID (tEntityStore.h calls fn_80146F38)
template <class T>
inline T* FindNamed(tEntityStore* store, const char* name) {
    return store->FindUID<T>(tName::MakeUID(name));
}
inline pddiShader* PddiShader(tShader* shader) {
    return (pddiShader*)shader->m_shader;
}
// p3d::context / p3d::pddi stand-ins (their inline nesting sets the frame sizes)
inline tContext* CtxL() {
    tContext* c = p3dContext();
    return c;
}
inline pddiRenderContext* p3dPddi() {
    return CtxL()->GetRenderContext();
}
// end TODO(header)

// TODO(header): tChunkFile::fn_80142CA4 takes the tFile GetFile returned (r4); tChunkFile.h
// declares it without parameters. Called through this stand-in (reloc name differs only).
extern "C" void fn_80142CA4_tChunkFile(tChunkFile* file, tFile* stream);
// end TODO(header)

// TODO(header): pure3d temp allocator
#include "pure3d/utility.h"
// end TODO(header)

#define PDDI_TEX(t) ((pddiTextureS*)(t)->m_pddi)
static const unsigned int kTIL = 0x54494C;   // shader param 'TIL'
static const unsigned int kBLMD = 0x444D4C42; // shader param 'BLMD'
static const unsigned int kTEX = 0x584554;   // shader param 'TEX'

bool tSprite::s_noTiling;

inline void Set3(float* v, float x, float y, float z) {
    v[0] = x;
    v[1] = y;
    v[2] = z;
}

// 0x8015BCD8
tSprite::tSprite(tImage* image, tShader* shader, int border, int displayWidth, int displayHeight,
                 tImageConverter* converter) {
    m_noTiling = s_noTiling;
    if (m_noTiling) {
        SetBorder(0);
    } else {
        SetBorder(border);
    }
    m_displayWidth = displayWidth;
    m_displayHeight = displayHeight;
    m_scaleX = 1.0f / m_displayWidth;
    m_scaleY = 1.0f / m_displayWidth;
    m_box.m_high[2] = 0.0f;
    m_box.m_low[2] = 0.0f;
    m_box.m_low[1] = 0.0f;
    m_box.m_low[0] = 0.0f;
    m_box.m_high[0] = m_scaleX * image->m_width;
    m_box.m_high[1] = m_scaleY * image->m_height;
    float half = 0.5f;
    Set3(m_sphere.m_centre, m_box.m_high[0] * half, m_box.m_high[1] * half, 0.0f);
    m_sphere.m_radius = sqrtf(m_box.m_high[0] * m_box.m_high[0] + m_box.m_high[1] * m_box.m_high[1]);
    m_shader = shader ? shader : new tShader;
    m_shader->AddRef();
    if (!shader) {
        PddiShader(m_shader)->SetInt(kTIL, 0);
        PddiShader(m_shader)->SetInt(kBLMD, image->m_unk2C);
    }
    m_height = image->m_height;
    m_width = image->m_width;
    BuildTextures(image, converter);
    SetColour(tColour(tColour(255, 255, 255, 255)));
}

// 0x8015BF30
// NONMATCHING: register allocation in the tile loop (width/height params and counters numbered differently), code otherwise identical
tSprite::tSprite(tTexture** textures, int width, int height, int numTiles, tShader* shader,
                 int border, int displayWidth, int displayHeight, tImageConverter* converter) {
    m_noTiling = false;
    SetBorder(border);
    m_displayWidth = displayWidth;
    m_displayHeight = displayHeight;
    m_scaleX = 1.0f / m_displayWidth;
    m_scaleY = 1.0f / m_displayWidth;
    m_box.m_high[2] = 0.0f;
    m_box.m_low[2] = 0.0f;
    m_box.m_low[1] = 0.0f;
    m_box.m_low[0] = 0.0f;
    m_box.m_high[0] = m_scaleX * width;
    m_box.m_high[1] = m_scaleY * height;
    float half = 0.5f;
    Set3(m_sphere.m_centre, m_box.m_high[0] * half, m_box.m_high[1] * half, 0.0f);
    m_sphere.m_radius = sqrtf(m_box.m_high[0] * m_box.m_high[0] + m_box.m_high[1] * m_box.m_high[1]);
    m_shader = shader ? shader : new tShader;
    m_shader->AddRef();
    if (!shader) {
        PddiShader(m_shader)->SetInt(kTIL, 0);
        PddiShader(m_shader)->SetInt(kBLMD, 1);
    }
    m_height = height;
    m_width = width;
    m_textures = textures;
    m_verts = new tSpriteVertex[numTiles * 4];
    m_numTiles = numTiles;

    int index = 0;
    for (int y = 0; y < height;) {
        int x = -m_border;
        while (x < width) {
            int texWidth = PddiTexture(m_textures[index])->GetWidth();
            int texHeight = PDDI_TEX(m_textures[index])->GetHeight();
            tSpriteTile tile;
            tile.left = x + m_border;
            tile.top = y + m_border;
            tile.width = PDDI_TEX(m_textures[index])->GetWidth() > width ? width
                                                                       : PDDI_TEX(m_textures[index])->GetWidth();
            tile.height = PDDI_TEX(m_textures[index])->GetHeight() > height
                              ? height
                              : PDDI_TEX(m_textures[index])->GetHeight();
            tile.right = tile.left + tile.width + m_border;
            tile.bottom = tile.top + tile.height + m_border;
            x += PDDI_TEX(m_textures[index])->GetWidth() - m_border;
            SetupTile(index, &tile, texWidth, texHeight);
            index++;
        }
        y += PDDI_TEX(m_textures[index - 1])->GetHeight() - m_border;
    }
    SetColour(tColour(tColour(255, 255, 255, 255)));
}

// @rename 0x8015C364 __ct__13tSpriteVertexFv

// 0x8015C368
// NONMATCHING: the texture loop counter starts as i*4 (slwi) in the original instead of li 0
tSprite::~tSprite() {
    m_shader->Release();
    for (int i = 0; i < m_numTiles; i++) {
        m_textures[i]->Release();
    }
    delete[] m_textures;
    delete[] m_verts;
}

// 0x8015C438
void tSprite::SetBorder(int border) {
    m_border = border >= 0 ? border : m_border;
    m_maxTileSize = p3dPddi()->GetMaxTextureDimension() - m_border * 2;
    m_minTileSize = 32 - m_border * 2;
}

// the tile size for what is left of a row or column: the largest texture, or all of it when it
// is small, or else the largest power of two that fits (minus the border on both sides)
inline int TileSize(tSprite* sprite, int remaining) {
    if (remaining >= sprite->m_maxTileSize) {
        return sprite->m_maxTileSize;
    }
    if (remaining <= sprite->m_minTileSize) {
        return remaining;
    }
    int bits = 0;
    while (remaining != 1) {
        remaining >>= 1;
        bits++;
    }
    return (1 << bits) - sprite->m_border * 2;
}

// 0x8015C4B0
// NONMATCHING: register numbering of the pass counters and the second pass's size; frame 0x38 vs 0x30
int tSprite::ComputeTiles(tSpriteTile** tiles, int* numColumns, int* numRows) {
    if (m_noTiling) {
        if (!tiles) {
            *numColumns = 1;
            *numRows = 1;
            return 1;
        }
        tiles[0]->left = 0;
        tiles[0]->right = m_width;
        tiles[0]->width = m_width;
        tiles[0]->top = 0;
        tiles[0]->bottom = m_height;
        tiles[0]->height = m_height;
        return 1;
    }

    int x = 0;
    int y = 0;
    int i = 0;
    while (x < m_width) {
        int size = TileSize(this, m_width - x);
        int end = x + size;
        if (tiles) {
            for (int k = 0; k < *numRows; k++) {
                tiles[i][k].left = x;
                tiles[i][k].right = end;
                tiles[i][k].width = size;
            }
        }
        x = end;
        i++;
    }
    int j = 0;
    while (y < m_height) {
        int size = TileSize(this, m_height - y);
        int end = y + size;
        if (tiles) {
            for (i = 0; i < *numColumns; i++) {
                tiles[i][j].top = y;
                tiles[i][j].bottom = end;
                tiles[i][j].height = size;
            }
        }
        y = end;
        j++;
    }
    if (!tiles) {
        *numColumns = i;
        *numRows = j;
    }
    return i * j;
}

// 0x8015C6F8
// NONMATCHING: frame 0x70 vs 0x60 and one more saved register: the new tImage results live in their own register in the original
void tSprite::BuildTextures(tImage* image, tImageConverter* converter) {
    int numColumns;
    int numRows;
    int index = 0;
    m_numTiles = ComputeTiles(0, &numColumns, &numRows);
    tSpriteTile** tiles = (tSpriteTile**)fn_801634D8(numColumns * sizeof(tSpriteTile*));
    for (int i = 0; i < numColumns; i++) {
        tiles[i] = (tSpriteTile*)fn_801634D8(numRows * sizeof(tSpriteTile));
    }
    ComputeTiles(tiles, &numColumns, &numRows);
    m_textures = new tTexture*[m_numTiles];
    m_verts = new tSpriteVertex[m_numTiles * 4];

    if (!converter) {
        static tImageConverter s_converter;
        converter = &s_converter;
    }

    tImage* scratch = 0;
    if (m_noTiling) {
        scratch = new (0) tImage32;
        scratch->m_useColourKey = image->m_useColourKey;
    } else {
        switch (image->m_bpp) {
        case 8:
            scratch = new (0) tImage8;
            ((tImage8*)scratch)->SetPalette(((tImage8*)image)->GetPalette(), 256);
            break;
        case 32:
            scratch = new (0) tImage32;
            scratch->m_useColourKey = image->m_useColourKey;
            break;
        }
    }
    scratch->m_unk2C = image->m_unk2C;
    scratch->m_unk24 = image->m_unk24;
    scratch->AddRef();

    int border2 = m_border * 2;
    for (int i = 0; i < numColumns; i++) {
        for (int j = 0; j < numRows; j++) {
            tSpriteTile* tile = &tiles[i][j];
            int width = tile->width > m_minTileSize ? border2 + tile->width : 32;
            int height = tile->height > m_minTileSize ? border2 + tile->height : 32;
            BuildTile(index, tile, width, height, image, scratch, converter);
            SetupTile(index, tile, width, height);
            index++;
        }
    }
    scratch->Release();
    for (int i = 0; i < numColumns; i++) {
        fn_80163500(tiles[i]);
    }
    fn_80163500(tiles);
}


// 0x8015CA08
// NONMATCHING: frame 0x88 vs 0x78 and register allocation (this r16 vs r24, tile/border/edge counters) (98.3%)
void tSprite::BuildTile(int index, tSpriteTile* tile, int width, int height, tImage* image,
                        tImage* scratch, tImageConverter* converter) {
    scratch->Create(width, height);
    scratch->Fill(0);
    int border = m_border;
    int srcX = tile->left > border ? tile->left - border : 0;
    int srcRight = m_width;
    if (m_width - tile->right > border) {
        srcRight = tile->right + border;
    }
    int srcY = tile->top > border ? tile->top - border : 0;
    int srcBottom = m_height;
    if (m_height - tile->bottom > border) {
        srcBottom = tile->bottom + border;
    }
    int copyWidth = srcRight - srcX;
    int copyHeight = srcBottom - srcY;
    int dstX = tile->left > border ? 0 : border - tile->left;
    int dstRight = dstX + copyWidth;
    int dstY = tile->top > border ? 0 : border - tile->top;
    int dstBottom = dstY + copyHeight;
    scratch->Blit(image, srcX, srcY, copyWidth, copyHeight, dstX, dstY);

    // extend the edges into the padding
    if (copyWidth < width) {
        if (dstX > 0) {
            for (int x = dstX - 1; x >= 0; x--) {
                scratch->Blit(image, srcX, srcY, 1, copyHeight, x, dstY);
            }
        }
        if (dstRight < width) {
            for (int x = dstRight; x < width; x++) {
                scratch->Blit(image, srcRight - 1, srcY, 1, copyHeight, x, dstY);
            }
        }
    }
    if (copyHeight < height) {
        if (dstY > 0) {
            for (int y = dstY - 1; y >= 0; y--) {
                scratch->Blit(image, srcX, srcY, copyWidth, 1, dstX, y);
            }
        }
        if (dstBottom < height) {
            for (int y = dstBottom; y < height; y++) {
                scratch->Blit(image, srcX, srcBottom - 1, copyWidth, 1, dstX, y);
            }
        }
    }

    // and the corners
    if (dstX > 0) {
        if (dstY > 0) {
            unsigned int c;
            if (scratch->m_bpp == 8) {
                c = ((tImage8*)scratch)->GetIndex(dstX, dstY);
            } else {
                c = scratch->GetPixel(dstX, dstY);
            }
            for (int x = dstX - 1; x >= 0; x--) {
                for (int y = dstY - 1; y >= 0; y--) {
                    scratch->SetPixel(x, y, c);
                }
            }
        }
        if (dstBottom < height) {
            unsigned int c;
            if (scratch->m_bpp == 8) {
                c = ((tImage8*)scratch)->GetIndex(dstX, dstBottom - 1);
            } else {
                c = scratch->GetPixel(dstX, dstBottom - 1);
            }
            for (int x = dstX - 1; x >= 0; x--) {
                for (int y = dstBottom; y < height; y++) {
                    scratch->SetPixel(x, y, c);
                }
            }
        }
    }
    if (dstRight < width) {
        if (dstY > 0) {
            unsigned int c;
            if (scratch->m_bpp == 8) {
                c = ((tImage8*)scratch)->GetIndex(dstRight - 1, dstY);
            } else {
                c = scratch->GetPixel(dstRight - 1, dstY);
            }
            for (int x = dstRight; x < width; x++) {
                for (int y = dstY - 1; y >= 0; y--) {
                    scratch->SetPixel(x, y, c);
                }
            }
        }
        if (dstBottom < height) {
            unsigned int c;
            if (scratch->m_bpp == 8) {
                c = ((tImage8*)scratch)->GetIndex(dstRight - 1, dstBottom - 1);
            } else {
                c = scratch->GetPixel(dstRight - 1, dstBottom - 1);
            }
            for (int x = dstRight; x < width; x++) {
                for (int y = dstBottom; y < height; y++) {
                    scratch->SetPixel(x, y, c);
                }
            }
        }
    }

    m_textures[index] = converter->ImageToTexture(scratch, m_noTiling);
    m_textures[index]->AddRef();
}

// 0x8015CF60
// NONMATCHING: frame 0x98 vs 0x88; the original keeps -1 in r31 and reloads m_verts before each colour stwx (offsets precomputed); uv float registers numbered differently (92%)
void tSprite::SetupTile(int index, tSpriteTile* tile, int width, int height) {
    float u0, v0, u1, v1;
    if (m_noTiling) {
        u0 = 0.0f;
        v1 = u0;
        u1 = tile->width;
        v0 = tile->height;
    } else {
        int border = m_border;
        float halfU = 1.0f / (2.0f * width);
        float halfV = 1.0f / (4.0f * height);
        u0 = halfU + (float)border / width;
        u1 = halfU + (float)(border + tile->width) / width;
        v0 = 1.0f - (float)border / height - halfV;
        v1 = 1.0f - (float)(border + tile->height) / height - halfV;
    }
    int n0 = index * 4;
    int n1 = n0 + 1;
    int n2 = n0 + 2;
    int n3 = n0 + 3;
    unsigned int* c0 = &m_verts[n0].colour;
    unsigned int* c1 = &m_verts[n1].colour;
    unsigned int* c2 = &m_verts[n2].colour;
    unsigned int* c3 = &m_verts[n3].colour;
    *c0 = 0xFFFFFFFF;
    *c1 = 0xFFFFFFFF;
    *c2 = 0xFFFFFFFF;
    *c3 = 0xFFFFFFFF;

    m_verts[index * 4].position.Set(tile->right * m_scaleX, m_scaleY * (m_height - tile->bottom), 0.0f);
    m_verts[index * 4 + 0].uv.u = u1;
    m_verts[index * 4 + 0].uv.v = v1;
    m_verts[n1].position.Set(tile->left * m_scaleX, m_scaleY * (m_height - tile->bottom), 0.0f);
    m_verts[index * 4 + 1].uv.u = u0;
    m_verts[index * 4 + 1].uv.v = v1;
    m_verts[n2].position.Set(tile->right * m_scaleX, m_scaleY * (m_height - tile->top), 0.0f);
    m_verts[index * 4 + 2].uv.u = u1;
    m_verts[index * 4 + 2].uv.v = v0;
    m_verts[n3].position.Set(tile->left * m_scaleX, m_scaleY * (m_height - tile->top), 0.0f);
    m_verts[index * 4 + 3].uv.u = u0;
    m_verts[index * 4 + 3].uv.v = v0;
}

// 0x8015D30C
tShader* tSprite::GetShader() {
    return m_shader;
}

// 0x8015D314
void tSprite::SetColour(tColour colour) {
    m_colour = colour.c;
    for (int i = 0; i < m_numTiles * 4; i++) {
        *(tColour*)&m_verts[i].colour = *(tColour*)&m_colour;
    }
}

// 0x8015D354
void tSprite::Display() {
    for (int i = 0; i < m_numTiles; i++) {
        tTexture* tex = m_textures[i];
        PddiShader(m_shader)->SetTexture(kTEX, tex->m_pddi);
        gcPrimStream* stream = p3dPddi()->BeginPrims(PddiShader(m_shader), 1, 0x21, 4);
        stream->Vertex(m_verts[i * 4].position, *(tColour*)&m_verts[i * 4].colour,
                       m_verts[i * 4].uv);
        // The original reads vertices 1-3's colours as one folded offset from m_verts
        // (i * 0x60 + 0x24 ...), not from the vertex's own address; indexing m_verts as a
        // tColour array (0x18-byte vertices, colour at +0xC) reproduces that.
        stream->Vertex(m_verts[i * 4 + 1].position, ((tColour*)m_verts)[i * 24 + 9],
                       m_verts[i * 4 + 1].uv);
        stream->Vertex(m_verts[i * 4 + 2].position, ((tColour*)m_verts)[i * 24 + 15],
                       m_verts[i * 4 + 2].uv);
        stream->Vertex(m_verts[i * 4 + 3].position, ((tColour*)m_verts)[i * 24 + 21],
                       m_verts[i * 4 + 3].uv);
        p3dPddi()->EndPrims(stream);
    }
}

// ---- tSpriteLoader --------------------------------------------------------------------------

// 0x8015D668
tSpriteLoader::tSpriteLoader() : tSimpleChunkHandler(0x19005) {
    m_unk24 = false;
    m_unk25 = false;
    m_converter = new tImageConverter;
    m_imageLoader = new tImageLoader;
    m_imageLoader->AddRef();
    m_factory = new tImageFactory;
}

// 0x8015D748
tSpriteLoader::~tSpriteLoader() {
    m_imageLoader->Release();
    delete m_converter;
    delete m_factory;
}

// 0x8015D804
tEntity* tSpriteLoader::LoadObject(tChunkFile* file, tEntityStore* store) {
    tImage* image = 0;
    tTexture** textures = 0;
    char name[256];
    file->GetPString(name);
    int displayWidth = file->GetLong();
    int displayHeight = file->GetLong();
    char shaderName[256];
    file->GetPString(shaderName);
    int width = file->GetLong();
    int height = file->GetLong();
    int numTiles = file->GetLong();
    int hasTextures = file->GetLong();
    if (numTiles > 1 || hasTextures != 0) {
        textures = new tTexture*[numTiles];
    }
    tTexture** next = textures;
    while (file->ChunksRemaining()) {
        switch (file->BeginChunk()) {
        case 0x3510:
            image = m_imageLoader->LoadImage(file, 32);
            break;
        case 0x19001:
            if (textures) {
                *next = LoadTexture(file, 32);
                (*next)->AddRef();
                next++;
            } else {
                image = LoadImage(file, 32);
            }
            break;
        }
        file->EndChunk();
    }
    if (image) {
        tShader* shader = FindNamed<tShader>(store, shaderName);
        tSprite* sprite = new tSprite(image, shader, 1, displayWidth, displayHeight, m_converter);
        sprite->SetName(name);
        image->Release();
        return sprite;
    }
    if (textures) {
        tShader* shader = FindNamed<tShader>(store, shaderName);
        tSprite* sprite = new tSprite(textures, width, height, numTiles, shader, 1, displayWidth,
                                      displayHeight, m_converter);
        sprite->SetName(name);
        return sprite;
    }
    return 0;
}

// 0x8015DB78
// NONMATCHING: stack layout only (frame 0x1f0 vs 0x1c8); also calls tChunkFile::fn_80142CA4 through a stand-in (reloc name)
tImage* tSpriteLoader::LoadImage(tChunkFile* file, int bpp) {
    tImage* image = 0;
    char name[128];
    file->GetPString(name);
    file->GetLong();
    file->GetLong();
    file->GetLong();
    int depth = file->GetLong();
    file->GetLong();
    bool hasAlpha = file->GetLong() == 1;
    int format = file->GetLong();
    m_factory->m_bpp = depth;
    while (file->ChunksRemaining()) {
        switch (file->BeginChunk()) {
        case 0x19002: {
            file->GetLong();
            tFile* stream = file->GetFile();
            image = m_factory->fn_8014F204(stream, name, format);
            fn_80142CA4_tChunkFile(file, stream);
            break;
        }
        case 0x19003: {
            char filename[256];
            file->GetPString(filename);
            image = m_factory->fn_8014F0DC(filename, name);
            break;
        }
        }
        file->EndChunk();
    }
    if (image) {
        image->m_unk2C = hasAlpha;
    }
    return image;
}

// 0x8015DD90
// NONMATCHING: stack layout only (frame 0x1e0 vs 0x1c0); also calls tChunkFile::fn_80142CA4 through a stand-in (reloc name)
tTexture* tSpriteLoader::LoadTexture(tChunkFile* file, int bpp) {
    tTexture* texture = 0;
    char name[128];
    file->GetPString(name);
    file->GetLong();
    file->GetLong();
    file->GetLong();
    int depth = file->GetLong();
    file->GetLong();
    file->GetLong();
    int format = file->GetLong();
    m_factory->m_bpp = depth;
    switch (format) {
    case 11:
        m_factory->fn_8014F0C8(8, 0, 13, 0);
        break;
    case 12:
        m_factory->fn_8014F0C8(8, 0, 14, 0);
        break;
    case 13:
        m_factory->fn_8014F0C8(8, 0, 15, 0);
        break;
    case 14:
        m_factory->fn_8014F0C8(8, 0, 16, 0);
        break;
    }
    while (file->ChunksRemaining()) {
        switch (file->BeginChunk()) {
        case 0x19002: {
            int size = file->GetLong();
            tFile* stream = file->GetFile();
            texture = m_factory->fn_8014F450(stream, name, size, format);
            fn_80142CA4_tChunkFile(file, stream);
            break;
        }
        case 0x19003: {
            char filename[256];
            file->GetPString(filename);
            texture = m_factory->fn_8014F318(filename, name);
            break;
        }
        }
        file->EndChunk();
    }
    return texture;
}

// ---- tSpriteLoaderV13 -----------------------------------------------------------------------

// 0x8015E02C
tSpriteLoaderV13::~tSpriteLoaderV13() {
    m_imageLoader->Release();
    delete m_converter;
}

// 0x8015E0DC
// NONMATCHING: register allocation (image/displayWidth/displayHeight) and caster temp at 0x24 vs 0x20
tEntity* tSpriteLoaderV13::LoadObject(tChunkFile* file, tEntityStore* store) {
    tImage* image = 0;
    char name[256];
    file->GetPString(name);
    int displayWidth = file->GetLong();
    int displayHeight = file->GetLong();
    char shaderName[256];
    file->GetPString(shaderName);
    while (file->ChunksRemaining()) {
        switch (file->BeginChunk()) {
        case 0x3510:
            image = m_imageLoader->LoadImage(file, 32);
            break;
        }
        file->EndChunk();
    }
    if (image) {
        tShader* shader = store->FindUID<tShader>(tName::MakeUID(shaderName));
        tSprite* sprite = new tSprite(image, shader, 1, displayWidth, displayHeight, m_converter);
        sprite->SetName(name);
        image->Release();
        return sprite;
    }
    return 0;
}

// @rename 0x8015E2AC SetUnk21__16tSpriteLoaderV13Fb
// @rename 0x8015E2B4 GetUnk21__16tSpriteLoaderV13Fv
// @rename 0x8015E2BC SetUnk25__13tSpriteLoaderFb
// @rename 0x8015E2C4 GetUnk25__13tSpriteLoaderFv
// @rename 0x8015E2CC GetBoundingSphere__7tSpriteFP7tSphere
