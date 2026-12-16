#ifndef PURE3D_TSPRITE_H
#define PURE3D_TSPRITE_H

// pure3d tSprite: a 2D image drawn as textured quads. A large image is cut into tiles that fit
// the hardware's texture size (each tile padded by a border copied from its neighbours and
// rounded up to a power of two); each tile is one texture and one quad.
// tSpriteLoader (chunk 0x19005) and tSpriteLoaderV13 (chunk 0x19000 of old files) build them.
// TU .text 0x8015BCD8-0x8015E2F0 (src/pure3d/tSprite.cpp), .data 0x80250E08-0x80251010 (vtables tSpriteLoaderV13 0x80250EAC,
// tSpriteLoader 0x80250F04, tSprite 0x80250FD8), .sbss 0x802A9938-0x802A9940.
#include "pure3d/tDrawable.h"
#include "pure3d/tChunkHandler.h"
#include "pddi/pddiTypes.h"
#include "radmath/vector.hpp"

class tImage;
class tShader;
class tTexture;
class tImageConverter;
class tImageLoader;
class tImageFactory;
class tChunkFile;
class tEntityStore;

// One quad corner. size 0x18
struct tSpriteVertex {
    tSpriteVertex() {} // weak 0x8015C364 (new[] runs it)
    typedef rmt::Vector Position; // pddi vertex position
    typedef pddiVector2 UV;
    Position position;   // 0x0
    unsigned int colour; // 0xC (tColour)
    UV uv;               // 0x10
};

// A tile's rectangle in the source image. size 0x18
struct tSpriteTile {
    int top;    // 0x0
    int left;   // 0x4
    int bottom; // 0x8
    int right;  // 0xC
    int height; // 0x10
    int width;  // 0x14
};

// vtable 0x80250FD8, size 0x78
class tSprite : public tDrawable {
public:
    // From an image (cut into tiles here). 0x8015BCD8
    tSprite(tImage* image, tShader* shader, int border, int displayWidth, int displayHeight,
            tImageConverter* converter);
    // From textures already cut into tiles. 0x8015BF30
    tSprite(tTexture** textures, int width, int height, int numTiles, tShader* shader, int border,
            int displayWidth, int displayHeight, tImageConverter* converter);
    virtual ~tSprite();                                             // 0x8015C368
    virtual void Display();                                         // 0x8015D354
    virtual void GetBoundingBox(tBox3D* box) {                  // weak (first copy 0x80050E00)
        box->m_low[0] = m_box.m_low[0];
        box->m_low[1] = m_box.m_low[1];
        box->m_low[2] = m_box.m_low[2];
        box->m_high[0] = m_box.m_high[0];
        box->m_high[1] = m_box.m_high[1];
        box->m_high[2] = m_box.m_high[2];
    }
    virtual void GetBoundingSphere(tSphere* sphere) {           // weak 0x8015E2CC
        sphere->m_centre[0] = m_sphere.m_centre[0];
        sphere->m_centre[1] = m_sphere.m_centre[1];
        sphere->m_centre[2] = m_sphere.m_centre[2];
        sphere->m_radius = m_sphere.m_radius;
    }

    void SetBorder(int border);                                              // 0x8015C438
    int ComputeTiles(tSpriteTile** tiles, int* numColumns, int* numRows);    // 0x8015C4B0
    void BuildTextures(tImage* image, tImageConverter* converter);           // 0x8015C6F8
    void BuildTile(int index, tSpriteTile* tile, int width, int height, tImage* image,
                   tImage* scratch, tImageConverter* converter);             // 0x8015CA08
    void SetupTile(int index, tSpriteTile* tile, int width, int height);     // 0x8015CF60
    tShader* GetShader();                                                    // 0x8015D30C
    void SetColour(tColour colour);                                          // 0x8015D314

    // When set, sprites are not tiled: one texture of the image's own size, texel UVs.
    static bool s_noTiling; // 0x802A9938

    int m_numTiles;           // 0x10
    tSpriteVertex* m_verts;   // 0x14 four per tile
    tTexture** m_textures;    // 0x18
    tShader* m_shader;        // 0x1C
    unsigned int m_colour;    // 0x20 (tColour)
    int m_height;             // 0x24
    int m_width;              // 0x28
    int m_border;             // 0x2C
    int m_displayWidth;       // 0x30
    int m_displayHeight;      // 0x34
    int m_maxTileSize;        // 0x38
    int m_minTileSize;        // 0x3C
    float m_scaleX;           // 0x40
    float m_scaleY;           // 0x44
    tBox3D m_box;             // 0x48
    tSphere m_sphere;         // 0x60
    bool m_noTiling;          // 0x70
    int m_unk74;              // 0x74
};

// Sprite chunks (0x19005). vtable 0x80250F04, size 0x28
class tSpriteLoader : public tSimpleChunkHandler {
public:
    tSpriteLoader();          // 0x8015D668
    virtual ~tSpriteLoader(); // 0x8015D748
    virtual tEntity* LoadObject(tChunkFile* file, tEntityStore* store); // 0x8015D804
    virtual void SetUnk25(bool value) { m_unk25 = value; } // weak 0x8015E2BC
    virtual bool GetUnk25() { return m_unk25; }             // weak 0x8015E2C4
    virtual tImage* LoadImage(tChunkFile* file, int bpp);     // 0x8015DB78
    virtual tTexture* LoadTexture(tChunkFile* file, int bpp); // 0x8015DD90

    tImageConverter* m_converter; // 0x18
    tImageLoader* m_imageLoader;  // 0x1C
    tImageFactory* m_factory;     // 0x20
    bool m_unk24;                 // 0x24
    bool m_unk25;                 // 0x25
};

// Old (version 13) sprite chunks. vtable 0x80250EAC, size 0x24. Its ctor is not in this TU.
class tSpriteLoaderV13 : public tSimpleChunkHandler {
public:
    tSpriteLoaderV13();
    virtual ~tSpriteLoaderV13(); // 0x8015E02C
    virtual tEntity* LoadObject(tChunkFile* file, tEntityStore* store); // 0x8015E0DC
    virtual void SetUnk21(bool value) { m_unk21 = value; } // weak 0x8015E2AC
    virtual bool GetUnk21() { return m_unk21; }             // weak 0x8015E2B4

    tImageConverter* m_converter; // 0x18
    tImageLoader* m_imageLoader;  // 0x1C
    bool m_unk20;                 // 0x20
    bool m_unk21;                 // 0x21
};

#endif
