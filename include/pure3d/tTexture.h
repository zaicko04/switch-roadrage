#ifndef PURE3D_TTEXTURE_H
#define PURE3D_TTEXTURE_H

// pure3d tTexture (an entity wrapping a pddiTexture) and its chunk loaders.
// The texture TU is .text 0x8015EDAC-0x8015FC48 (src/pure3d/tTexture.cpp),
// .data 0x802511B8-0x802513B8 (vtables tTextureLoaderV13 0x8025125C, tTextureLoader 0x80251304,
// tTexture 0x80251354, the tSafeEntityCaster<tTexture>/<tShader> RTTI names).
//
// pure3d/tImageConverter.h carries an older TODO(header) copy of tTexture under the guard
// PURE3D_TTEXTURE_IMG_TODO (same layout, no dtor); include this header first.
#include "pure3d/tChunkHandler.h"

class pddiTexture;
class tImageFactory;
class tImageConverter;
class tChunkFile;

#ifndef PURE3D_TTEXTURE_IMG_TODO
#define PURE3D_TTEXTURE_IMG_TODO
// vtable 0x80251354, size 0x18
class tTexture : public tEntity {
public:
    tTexture();          // 0x8015EDAC
    virtual ~tTexture(); // 0x8015EE3C

    pddiTexture* m_pddi; // 0x10
    int m_unk14;         // 0x14
};
extern "C" void fn_80146F24(tEntity* dst, tEntity* src); // tEntity: copy the UID
#endif

// Loader for texture chunks (0x19000). vtable 0x80251304, size 0x20
class tTextureLoader : public tSimpleChunkHandler {
public:
    tTextureLoader();          // 0x8015EEB4
    virtual ~tTextureLoader(); // 0x8015EF58
    virtual tEntity* LoadObject(tChunkFile* file, tEntityStore* store); // 0x8015F00C

    // One image chunk (0x19001): a new texture, or one more mip level of tex.
    tTexture* LoadImage(tChunkFile* file, tImageFactory* factory, tTexture* tex, int mip); // 0x8015F2D0
    // A volume image chunk (0x19004): only its first image is used.
    tTexture* LoadVolumeImage(tChunkFile* file, tImageFactory* factory, tTexture* tex, int mip,
                              int maxMip); // 0x8015F534

    tImageFactory* m_factory;     // 0x18
    tImageConverter* m_converter; // 0x1C
};

// Loader for the older (version 13) texture chunks (0x3500). vtable 0x8025125C, size 0x1C
class tTextureLoaderV13 : public tSimpleChunkHandler {
public:
    tTextureLoaderV13();          // 0x8015F6B4
    virtual ~tTextureLoaderV13(); // 0x8015F734
    virtual tEntity* LoadObject(tChunkFile* file, tEntityStore* store); // 0x8015F7C8

    tTexture* LoadImage(tChunkFile* file, tImageFactory* factory, tTexture* tex, int mip); // 0x8015FA08

    tImageFactory* m_factory; // 0x18
};

#endif
