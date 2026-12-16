// UNIT-NOTE: the pure3d image handler TU (tImageHandler, ImageBuilder, TextureBuilder,
// tImageFactory, then the weak TextureBuilder / tImageHandler::Builder inlines 0x8014F854-
// 0x8014F88C): .text 0x8014DF40-0x8014F88C, .data 0x8024EC10-0x8024EEE8.
#include "pure3d/tImageHandler.h"
#include "pure3d/tPNGHandler.h"
#include "pure3d/tBMPHandler.h"
#include "pure3d/tTargaHandler.h"
#include "pure3d/tRawImageHandler.h"
#include "pure3d/tEntityStore.h"
#include "pure3d/tSprite.h"

extern "C" void* memcpy(void* dst, const void* src, unsigned long n);
extern "C" unsigned long strlen(const char* s);
extern "C" char* strcpy(char* dst, const char* src);
extern "C" int fn_800653D8(const char* a, const char* b); // stricmp

// TODO(header): DebugStream (game/DebugStream.cpp)
void fn_8013FCD0(int disabled, const char* s0, const char* s1, const char* s2, const char* s3,
                 const char* s4);
// end TODO(header)

// TODO(header): file loading (pure3d tFileFTT / load manager): open a file by name
#include "pure3d/utility.h"
// end TODO(header)

// TODO(header): tDXTNHandler (pure3d/tDXTNHandler.cpp; no header yet)
class tDXTNHandler : public tImageHandler {
public:
    virtual ~tDXTNHandler();
    virtual int vf14();
    virtual int vf18();
    virtual const char* GetExtension();
    virtual bool CheckFormat(int format);
    virtual void LoadImage(tFile* file, Builder* builder);
};
// end TODO(header)


// Load callbacks (.sbss), called with the entity name.
extern "C" void (*lbl_802A9928)(const char* name);
extern "C" void (*lbl_802A992C)(const char* name);


inline tContext* xContext() {
    tPlatform* p = tPlatform::Get();
    tContext* c = p->m_context;
    return c;
}
inline pddiDisplay* p3dDisplay() {
    tContext* c = xContext();
    return c->m_display;
}

inline tInventory* p3dInventory() { tContext* c = xContext(); tInventory* i = c->m_inventory; return i; }

// 0x8014DF40
void ImageBuilder::BeginImage(int width, int height, int bpp, int flip, unsigned int* palette) {
    int n;
    int bytes = 1;
    if (m_depth > 8 || bpp > 8) {
        m_image = new tImage32;
        bytes = 4;
    } else {
        m_image = new tImage8;
        n = 1 << bpp;
        ((tImage8*)m_image)->SetPalette(palette, n);
        ((tImage8*)m_image)->SetNumColours(n);
    }
    m_image->Create(width, height);
    m_image->m_unk2C = true;
    tImage* img = m_image;
    img->m_unk24 = bpp == 32 ? 8 : 1;
    int pitch = width * bytes;
    m_cursor = (char*)m_image->GetData();
    m_row = 0;
    m_pitch = pitch;
    if (flip == 1) {
        m_cursor += (height - 1) * pitch;
        m_pitch = -m_pitch;
    }
    m_palette = palette;
}

// 0x8014E09C
void ImageBuilder::AddRow32(void* row) {
    memcpy(m_cursor, row, m_image->GetWidth() * 4);
    m_cursor += m_pitch;
    m_row++;
}

// 0x8014E0F4
void ImageBuilder::AddRow8(void* row) {
    unsigned char* src = (unsigned char*)row;
    if (m_image->GetBpp() == 8) {
        memcpy(m_cursor, src, m_image->GetWidth());
    } else {
        int width = m_image->GetWidth();
        for (int i = 0; i < width; i++) {
            ((unsigned int*)m_cursor)[i] = m_palette[src[i]];
        }
    }
    m_cursor += m_pitch;
    m_row++;
}

// 0x8014E2D8
void ImageBuilder::EndImage() {}

// 0x8014E2DC
TextureBuilder::TextureBuilder()
    : m_texture(0), m_palette(0), m_lock(0), m_pitch(0), m_cursor(0), m_row(0), m_mip(0),
      m_alphaDepth(8), m_mips(0), m_type(0), m_usage(0), m_depth(0), m_size(-1) {}

// pddiTexture::Create through an inline: reverses the member-argument load order (usage, mips,
// alpha) as in the original.
static inline void CreateTex(tTexture* t, int w, int h, int bpp, int alpha, int mips, int type, int usage) {
    pddiTexture* p = t->m_pddi;
    p->Create(w, h, bpp, alpha, mips, type, usage);
}

// 0x8014E338
// NONMATCHING: frame 0x58 vs 0x60 (8-byte slot missing); the 0xCA and default error strings are
// pooled in the opposite order in the original .data (unknown-error string at +0x78).
void TextureBuilder::BeginImage(int width, int height, int bpp, int flip, unsigned int* palette) {
    if (!m_texture) {
        m_texture = new tTexture;
        if (m_type == 0) {
            if (m_depth == 16) {
                CreateTex(m_texture, width, height, 16, m_alphaDepth, m_mips, 0, m_usage);
            } else if (m_depth > 8 || bpp > 8) {
                CreateTex(m_texture, width, height, 32, m_alphaDepth, m_mips, 0, m_usage);
            } else if (bpp == 8) {
                CreateTex(m_texture, width, height, 8, m_alphaDepth, m_mips, 1, m_usage);
                m_texture->m_pddi->SetPalette(256, palette);
            } else if (bpp == 4) {
                CreateTex(m_texture, width, height, 4, m_alphaDepth, m_mips, 1, m_usage);
                m_texture->m_pddi->SetPalette(16, palette);
            }
        } else if ((unsigned)(m_type - 4) <= 4) {
            CreateTex(m_texture, width, height, 2, 0, m_mips, m_type, m_usage);
        } else if (m_type == 9) {
        } else if ((unsigned)(m_type - 13) <= 3) {
            CreateTex(m_texture, width, height, bpp, 8, m_mips, m_type, m_usage);
        }
    }
    switch (m_texture->m_pddi->GetLastError()) {
    case 1:
        break;
    case 0xC8:
        fn_8013FCD0(0, "Texture error: texture width and height are not powers of two, ", 0, 0,
                    0, 0);
        m_texture->Release();
        m_texture = 0;
        break;
    case 0xC9:
        fn_8013FCD0(0, "Texture error: texture width or height is too large, ", 0, 0, 0, 0);
        m_texture->Release();
        m_texture = 0;
        break;
    case 0xCA:
        fn_8013FCD0(0, "Texture error: no suitible texture formats availible, ", 0, 0, 0, 0);
        m_texture->Release();
        m_texture = 0;
        break;
    default:
        fn_8013FCD0(0, "PDDI can't create texture: unknown error, ", 0, 0, 0, 0);
        m_texture->Release();
        m_texture = 0;
        break;
    }
    if (m_texture) {
        m_lock = m_texture->m_pddi->Lock(m_mip, 0);
        m_cursor = (char*)m_lock->bits;
        m_row = 0;
        m_pitch = m_lock->pitch;
        if (flip == 1) {
            m_cursor += m_pitch * (height - 1);
            m_pitch = -m_pitch;
        }
        m_palette = palette;
    }
}

// 0x8014E6F4
void TextureBuilder::AddRow32(void* row) {
    if (m_texture) {
        unsigned int* src = (unsigned int*)row;
        if (m_lock->depth == 16) {
            unsigned short* dst = (unsigned short*)m_cursor;
            for (int i = 0; i < m_lock->width; i++) {
                *dst++ = m_lock->MakePixel(*src++);
            }
        } else if (m_lock->depth == 32) {
            if (m_lock->native) {
                memcpy(m_cursor, src, m_lock->width * 4);
            } else {
                unsigned int* dst = (unsigned int*)m_cursor;
                for (int i = 0; i < m_lock->width; i++) {
                    *dst++ = m_lock->MakePixel(*src++);
                }
            }
        }
        m_cursor += m_pitch;
        m_row++;
    }
}

// 0x8014E8A8
void TextureBuilder::AddRow8(void* row) {
    if (m_texture) {
        unsigned char* src = (unsigned char*)row;
        if (m_lock->depth == 16) {
            unsigned short* dst = (unsigned short*)m_cursor;
            for (int i = 0; i < m_lock->width; i++) {
                *dst++ = m_lock->MakePixel(m_palette[*src++]);
            }
        } else if (m_lock->depth == 32) {
            unsigned int* dst = (unsigned int*)m_cursor;
            for (int i = 0; i < m_lock->width; i++) {
                *dst++ = m_lock->MakePixel(m_palette[*src++]);
            }
        } else if (m_lock->depth == 8) {
            memcpy(m_cursor, src, m_lock->width);
        } else if (m_lock->depth == 4) {
            unsigned char* dst = (unsigned char*)m_cursor;
            for (int i = 0; i < m_lock->width; i += 2) {
                *dst++ = (src[0] & 0xF) | (src[1] << 4);
                src += 2;
            }
        }
        m_cursor += m_pitch;
        m_row++;
    }
}

// 0x8014EAB4
void TextureBuilder::EndImage() {
    if (m_texture) {
        int mip = m_mip;
        m_texture->m_pddi->Unlock(mip);
    }
}

// 0x8014EAF4
void TextureBuilder::SetData(void* data, int size) {
    if (m_texture) {
        if (m_type == 9) {
            m_cursor = new char[size];
        }
        memcpy(m_cursor, data, size);
    }
}

// 0x8014EB68
void TextureBuilder::vf20(int unk, void* data, int size) {}

// 0x8014EB6C
void* TextureBuilder::GetData() {
    return m_cursor;
}

// 0x8014EB74
void* TextureBuilder::GetPalette() {
    return m_lock->palette;
}

// 0x8014EB80
bool tImageHandler::CheckExtension(const char* filename) {
    const char* ext = GetExtension();
    int len = strlen(filename);
    int extLen = strlen(ext);
    if (len < extLen) {
        return false;
    }
    if (fn_800653D8(ext, filename + (len - extLen)) == 0) {
        return true;
    }
    return false;
}

// 0x8014EC14
// NONMATCHING: load type 2 loads builder.m_image into r0 then mr r29 (original loads straight into r29).
int tImageHandler::Load(tFile* file, tEntityStore* store) {
    char name[256];
    if (m_fullPath) {
        strcpy(name, file->GetFilename());
    } else {
        strcpy(name, file->GetName());
        int len = strlen(name);
        for (int i = len - 1; i > 0; i--) {
            if (name[i] == '.') {
                name[i] = 0;
                break;
            }
        }
    }
    if (lbl_802A9928) {
        lbl_802A9928(name);
    }
    int result = 1;
    if (m_loadType == 1) {
        TextureBuilder builder;
        LoadImage(file, &builder);
        tTexture* texture = builder.m_texture;
        if (texture) {
            texture->SetName(name);
            store->Store(texture);
            result = 0;
        }
    } else if (m_loadType == 0) {
        ImageBuilder builder;
        LoadImage(file, &builder);
        tImage* image = builder.m_image;
        if (image) {
            image->SetName(name);
            store->Store(image);
            result = 0;
        }
    } else if (m_loadType == 2) {
        ImageBuilder builder;
        LoadImage(file, &builder);
        tImage* image = builder.m_image;
        if (image) {
            tSprite* sprite = new tSprite(image, 0, 1, m_width, m_height, 0);
            sprite->SetName(name);
            store->Store(sprite);
            image->Release();
            result = 0;
        }
    }
    return result;
}

// 0x8014EEB0
tImageFactory::tImageFactory()
    : m_count(0), m_unk88(false), m_addToInventory(false), m_unk8A(false), m_bpp(32),
      m_alphaDepth(8), m_mips(0), m_type(0), m_usage(0) {
    m_converter = new tImageConverter;
    AddHandler(new tPNGHandler);
    AddHandler(new tBMPHandler);
    AddHandler(new tTargaHandler);
    AddHandler(new tRawImageHandler);
    AddHandler(new tDXTNHandler);
}

// 0x8014F020
tImageFactory::~tImageFactory() {
    delete m_converter;
    for (int i = 0; i < m_count; i++) {
        // tRefCounted::Release(m_handlers[i]) (out of line; the inline wrapper changes codegen)
        fn_8015A4C0(m_handlers[i]);
    }
}

// 0x8014F0C8
void tImageFactory::fn_8014F0C8(int alphaDepth, int mips, int type, int usage) {
    m_alphaDepth = alphaDepth;
    m_mips = mips;
    m_type = type;
    m_usage = usage;
}

// 0x8014F0DC
tImage* tImageFactory::fn_8014F0DC(const char* filename, const char* name) {
    tImageHandler* handler = FindHandler(filename);
    tFile* file = fn_80163438(filename, 1);
    if (!handler) {
        return 0;
    }
    ImageBuilder builder;
    builder.m_depth = m_bpp;
    handler->LoadImage(file, &builder);
    tImage* image = builder.GetImage();
    if (image) {
        if (name) {
            image->SetName(name);
        } else {
            image->SetName(file->GetName());
        }
        if (m_addToInventory) {
            p3dInventory()->Store(image);
        }
    }
    return image;
}

// 0x8014F204
tImage* tImageFactory::fn_8014F204(tFile* file, const char* name, int format) {
    tImageHandler* handler = FindHandler(format);
    if (!handler) {
        return 0;
    }
    ImageBuilder builder;
    builder.m_depth = m_bpp;
    handler->LoadImage(file, &builder);
    tImage* image = builder.GetImage();
    if (image) {
        if (name) {
            image->SetName(name);
        } else {
            image->SetName(file->GetName());
        }
        if (m_addToInventory) {
            p3dInventory()->Store(image);
        }
    }
    return image;
}

// 0x8014F318
tTexture* tImageFactory::fn_8014F318(const char* filename, const char* name) {
    tFile* file = fn_80163438(filename, 1);
    tImageHandler* handler = FindHandler(filename);
    if (!handler) {
        return 0;
    }
    TextureBuilder builder;
    builder.SetDepth(m_bpp);
    builder.SetAlphaDepth(m_alphaDepth);
    builder.SetMips(m_mips);
    builder.SetType(m_type);
    builder.m_usage = m_usage;
    builder.SetSize(file->GetSize());
    handler->LoadImage(file, &builder);
    tTexture* texture = builder.GetTexture();
    if (texture) {
        if (name) {
            texture->SetName(name);
        } else {
            texture->SetName(file->GetName());
        }
        if (m_addToInventory) {
            p3dInventory()->Store(texture);
        }
    }
    return texture;
}

// 0x8014F450
tTexture* tImageFactory::fn_8014F450(tFile* file, const char* name, int size, int format) {
    tImageHandler* handler = FindHandler(format);
    if (!handler) {
        return 0;
    }
    if (lbl_802A992C) {
        lbl_802A992C(name);
    }
    TextureBuilder builder;
    builder.SetDepth(m_bpp);
    builder.SetAlphaDepth(m_alphaDepth);
    builder.SetMips(m_mips);
    builder.SetType(m_type);
    builder.m_usage = m_usage;
    builder.SetSize(size);
    handler->LoadImage(file, &builder);
    tTexture* texture = builder.GetTexture();
    if (texture) {
        if (name) {
            texture->SetName(name);
        } else {
            texture->SetName(file->GetName());
        }
        if (m_addToInventory) {
            p3dInventory()->Store(texture);
        }
    }
    return texture;
}

// 0x8014F564
void tImageFactory::fn_8014F564(const char* filename, tTexture* texture, int mip) {
    tFile* file = fn_80163438(filename, 1);
    if (file) {
        file->m_swap = true;
        tImageHandler* handler = FindHandler(filename);
        if (handler) {
            TextureBuilder builder;
            builder.m_texture = texture;
            builder.m_mip = mip;
            handler->LoadImage(file, &builder);
            file->Release();
        }
    }
}

// 0x8014F5FC
void tImageFactory::fn_8014F5FC(tFile* file, tTexture* texture, int format, int mip) {
    tImageHandler* handler = FindHandler(format);
    if (handler) {
        TextureBuilder builder;
        builder.m_texture = texture;
        builder.m_mip = mip;
        handler->LoadImage(file, &builder);
    }
}

// 0x8014F680
int tImageHandler::vf28() {
    return 0;
}

// 0x8014F688
tImageHandler* tImageFactory::FindHandler(const char* filename) {
    tImageHandler* handler = 0;
    for (int i = 0; i < m_count; i++) {
        if (m_handlers[i]->CheckExtension(filename)) {
            handler = m_handlers[i];
            break;
        }
    }
    return handler;
}

// 0x8014F710
tImageHandler* tImageFactory::FindHandler(int format) {
    tImageHandler* handler = 0;
    for (int i = 0; i < m_count; i++) {
        if (m_handlers[i]->CheckFormat(format)) {
            handler = m_handlers[i];
            break;
        }
    }
    return handler;
}

// 0x8014F798
void tImageFactory::AddHandler(tImageHandler* handler) {
    m_handlers[m_count] = handler;
    m_count++;
}

// 0x8014F7B8
tImageHandler::tImageHandler() {
    m_loadType = 0;
    m_fullPath = false;
    m_width = p3dDisplay()->GetWidth();
    m_height = p3dDisplay()->GetHeight();
}

// @rename 0x8014EEB0 __ct__13tImageFactoryFv
// @rename 0x8014F020 __dt__13tImageFactoryFv
// @rename 0x8014F0C8 fn_8014F0C8__13tImageFactoryFiiii
// @rename 0x8014F0DC fn_8014F0DC__13tImageFactoryFPCcPCc
// @rename 0x8014F204 fn_8014F204__13tImageFactoryFP5tFilePCci
// @rename 0x8014F318 fn_8014F318__13tImageFactoryFPCcPCc
// @rename 0x8014F450 fn_8014F450__13tImageFactoryFP5tFilePCcii
// @rename 0x8014F564 fn_8014F564__13tImageFactoryFPCcP8tTexturei
// @rename 0x8014F5FC fn_8014F5FC__13tImageFactoryFP5tFileP8tTextureii
// @rename 0x8014F680 vf28__13tImageHandlerFv
// @rename 0x8014F688 FindHandler__13tImageFactoryFPCc
// @rename 0x8014F710 FindHandler__13tImageFactoryFi
// @rename 0x8014F798 AddHandler__13tImageFactoryFP13tImageHandler
// @rename 0x8014F7B8 __ct__13tImageHandlerFv
// @rename 0x8014E2DC __ct__14TextureBuilderFv
// @rename 0x8014E338 BeginImage__14TextureBuilderFiiiiPUi
// @rename 0x8014E6F4 AddRow32__14TextureBuilderFPv
// @rename 0x8014E8A8 AddRow8__14TextureBuilderFPv
// @rename 0x8014EAB4 EndImage__14TextureBuilderFv
// @rename 0x8014EAF4 SetData__14TextureBuilderFPvi
// @rename 0x8014EB68 vf20__14TextureBuilderFiPvi
// @rename 0x8014EB6C GetData__14TextureBuilderFv
// @rename 0x8014EB74 GetPalette__14TextureBuilderFv
// @rename 0x8014EB80 CheckExtension__13tImageHandlerFPCc
// @rename 0x8014EC14 Load__13tImageHandlerFP5tFileP12tEntityStore
// @rename 0x8014F854 SetType__14TextureBuilderFi
// @rename 0x8014F85C GetSize__14TextureBuilderFv
// @rename 0x8014F864 SetSize__14TextureBuilderFi
// @rename 0x8014F86C GetData__Q213tImageHandler7BuilderFv
// @rename 0x8014F874 GetPalette__Q213tImageHandler7BuilderFv
// @rename 0x8014F87C vf20__Q213tImageHandler7BuilderFiPvi
// @rename 0x8014F880 SetSize__Q213tImageHandler7BuilderFi
// @rename 0x8014F884 GetSize__Q213tImageHandler7BuilderFv
