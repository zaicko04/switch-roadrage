// UNIT-NOTE: this provisional unit (0x800C78C4-0x800C8264) spans two TUs.
//  * 0x800C78C4 (the IRadDriveErrorCallback MI thunk of GCNManager::OnDriveError) is the tail of
//    the GCNManager TU (src/game/GCNManager.cpp, 0x800C6E3C-0x800C78CC), which names it.
//  * 0x800C78CC-0x800C8298 is the GameCube full-screen message TU (this file): fn_800C78CC, the
//    weak inline at 0x800C8258 and the weak tSafeEntityCaster<tTexture>::Cast at 0x800C8264
//    (provisional unit pure3d/tSafeEntityCaster_tTexture_.cpp, which includes this file).
//    .data 0x80217F20-0x8023A578 (the embedded licence-screen PNGs, one per language, the
//    disc-error background PNG, a TrueType font and its names, then the tSafeEntityCaster RTTI and
//    vtable at 0x8023A530), .sdata 0x802A3C28-0x802A3C68 (image name pointers, "simple", RTTI
//    records), .sdata2 0x802AB0A8-0x802AB0CC, .sbss 0x802A93C8 (the shader).
//    The embedded assets are game data and are NOT reproduced here: the code addresses them as
//    offsets from the start of the TU's .data (lbl_80217F20), exactly as the compiler does.
//    Suggested re-split: GCNManager.cpp 0x800C6E3C-0x800C78CC (with the __sinit and the thunk),
//    this TU 0x800C78CC-0x800C8298.
#include "game/CGameSettings.h"

// TODO(header): pure3d / pddi (only what is used here)
class tRefCounted;
extern "C" void fn_8015A4C0(void* object); // tRefCounted::Release

class pddiShader {
public:
    virtual void vf08();
    virtual void vf0C();
    virtual void vf10();
    virtual void vf14();
#ifdef PORT
    virtual void port_dtor_slot_vf14(); // GCC's second destructor slot
#endif
    virtual void vf18();
    virtual void SetTexture(int param, void* texture); // 0x1C
    virtual void SetInt(int param, int value);         // 0x20
};

class tTexture;
class tShader {
public:
    tShader(const char* type, int);
    void AddRef() { m_refCount++; }
    void SetInt(int param, int value) { m_shader->SetInt(param, value); }
    void SetTexture(int param, tTexture* texture);
    void* m_vptr;          // 0x0
    int m_refCount;        // 0x4
    unsigned char m_pad8[0x8];
    pddiShader* m_shader;  // 0x10
    unsigned char m_pad14[0x4];
};

class tFile {
public:
    tFile(void* data, int size, int);
    void AddRef() { m_refCount++; }
    void* m_vptr;   // 0x0
    int m_refCount; // 0x4
    unsigned char m_pad8[0x24];
};
extern "C" void fn_80147BD0(tFile* file, const char* name); // set file name

class tEntity {
public:
    virtual ~tEntity();
};
class tTexture : public tEntity {
public:
    unsigned char m_pad4[0xC];
    void* m_texture; // 0x10 (pddiTexture)
};

class tSafeEntityCasterBase {
public:
    tSafeEntityCasterBase();
    virtual tEntity* Cast(tEntity* entity) = 0;
};
template <class T>
class tSafeEntityCaster : public tSafeEntityCasterBase {
public:
    virtual tEntity* Cast(tEntity* entity) { return dynamic_cast<T*>(entity); }
};

extern "C" unsigned long long fn_80146F38(const char* name); // tName::MakeUID
class tInventory {
public:
    virtual void vf08();
#ifdef PORT
    virtual void port_dtor_slot_vf08(); // GCC's second destructor slot
#endif
    virtual tEntity* Find(tSafeEntityCasterBase* caster, unsigned long long uid); // 0xC
    virtual void vf10();
    virtual void Remove(tEntity* entity);                                        // 0x14
    template <class T>
    T* Find(const char* name) {
        unsigned long long uid = fn_80146F38(name);
        tSafeEntityCaster<T> caster;
        return (T*)Find(&caster, uid);
    }
};

class tColour {
public:
    tColour() {}
    tColour(unsigned int v) : c(v) {}
    tColour(int r, int g, int b) : c(b | (g << 8) | (r << 16) | 0xFF000000) {}
    int Alpha() const { return c >> 24; }
    int Red() const { return (c >> 16) & 0xFF; }
    int Green() const { return (c >> 8) & 0xFF; }
    int Blue() const { return c & 0xFF; }
    unsigned int c;
};

class pddiPrimStream;
extern "C" void fn_800527D0(pddiPrimStream* stream); // next vertex (weak, another unit)
class pddiPrimStream {
public:
    struct Vert {
        float position[3]; // 0x0
        unsigned char m_padC[0xC];
        float uv[2];       // 0x18
        unsigned char m_pad20[0x18];
        unsigned int colour; // 0x38 (RGBA)
    };
    void Colour(tColour c) {
        m_verts[m_count].colour = (c.Red() << 24) | (c.Green() << 16) | (c.Blue() << 8) | c.Alpha();
    }
    void UV(float u, float v) {
        m_verts[m_count].uv[0] = u;
        m_verts[m_count].uv[1] = v;
    }
    void Coord(float x, float y, float z) {
        m_verts[m_count].position[0] = x;
        m_verts[m_count].position[1] = y;
        m_verts[m_count].position[2] = z;
    }
    void Next() { fn_800527D0(this); }
    unsigned char m_pad0[0x14];
    int m_count;     // 0x14
    Vert m_verts[1]; // 0x18
};

class pddiRenderContext {
public:
    virtual void vf08();
    virtual void vf0C();
    virtual void vf10();
    virtual void vf14();
#ifdef PORT
    virtual void port_dtor_slot_vf14(); // GCC's second destructor slot
#endif
    virtual void BeginFrame();          // 0x18
    virtual void EndFrame();            // 0x1C
    virtual void vf20();
    virtual void vf24();
    virtual void vf28();
    virtual void vf2C();
    virtual void vf30();
    virtual void vf34();
    virtual void vf38();
    virtual void vf3C(int);             // 0x3C
    virtual void vf40();
    virtual void vf44(int);             // 0x44
    virtual void vf48(int);             // 0x48
    virtual void vf4C();
    virtual void vf50();
    virtual void SetProjectionMode(int mode); // 0x54
    virtual int GetProjectionMode();          // 0x58
    virtual void vf5C();
    virtual void vf60();
    virtual void vf64();
    virtual void vf68();
    virtual void vf6C();
    virtual void vf70();
    virtual pddiPrimStream* BeginPrims(pddiShader* shader, int type, int format, int count); // 0x74
    virtual void EndPrims(pddiPrimStream* stream); // 0x78
    virtual void vf7C();
    virtual void vf80();
    virtual void vf84();
    virtual void vf88();
    virtual void vf8C();
    virtual void vf90();
    virtual void vf94();
    virtual void vf98();
    virtual void vf9C();
    virtual void vfA0();
    virtual void vfA4();
    virtual void vfA8();
    virtual void vfAC();
    virtual void vfB0();
    virtual void vfB4();
    virtual void vfB8();
    virtual void vfBC();
    virtual void vfC0();
    virtual void vfC4();
    virtual void vfC8();
    virtual void vfCC();
    virtual void SetZCompare(int mode); // 0xD0
    virtual int GetZCompare();          // 0xD4
};

class tMatrixStack {
public:
    virtual void vf08();
#ifdef PORT
    virtual void port_dtor_slot_vf08(); // GCC's second destructor slot
#endif
    virtual void vf0C();
    virtual void LoadIdentity();                       // 0x10
    virtual void Push();                               // 0x14
    virtual void Pop();                                // 0x18
    virtual void vf1C();
    virtual void vf20();
    virtual void vf24();
    virtual void vf28();
    virtual void vf2C();
    virtual void vf30();
    virtual void vf34();
    virtual void Translate(float x, float y, float z); // 0x38
    virtual void vf3C();
    virtual void vf40();
    virtual void Scale(float s);                       // 0x44
};

inline void tShader::SetTexture(int param, tTexture* texture) {
    m_shader->SetTexture(param, texture ? texture->m_texture : 0);
}

class tLoadManager;
extern "C" void fn_80152624(tLoadManager* manager, tFile* file, int); // synchronous load

struct tContextData {
    tInventory* m_inventory;     // 0x0
    tLoadManager* m_loadManager; // 0x4
    unsigned char m_pad8[0xE4];
    pddiRenderContext* m_pddi;   // 0xEC
};
struct tContext {
    tContextData* m_data; // 0x0
};
extern "C" tContext* fn_801402F0();                             // p3d context accessor
extern "C" tMatrixStack* fn_80143198(tContextData* ctx, int i); // matrix stack accessor
extern "C" void fn_80143164(tContextData* ctx);                 // swap buffers

// The text drawable made from the embedded font.
class tTextString {
public:
    void AddRef() { m_refCount++; }
    virtual void vf08();
#ifdef PORT
    virtual void port_dtor_slot_vf08(); // GCC's second destructor slot
#endif
    virtual void vf0C();
    virtual void vf10();
    virtual void vf14();
    virtual void vf18();
    virtual void vf1C();
    virtual void vf20();
    virtual void vf24();
    virtual void SetString(const char* text); // 0x28
    virtual void vf2C();
    virtual void vf30();
    virtual void vf34();
    virtual void vf38();
    virtual void vf3C();
#ifdef PORT
    // (the real one, pure3d/tTextString.cpp: an inline copy here clashes with it in optimised
    // GCC builds). Only called virtually: the object is really a tTextureFont (from
    // tTypeFace::CreateTextureFont), whose slots 0x28 Print and 0x40 SetColour (m_colour 0x2C)
    // these are; GCC's tTextureFont vtable has them at 0x2C / 0x44 like this stand-in.
    virtual void SetColour(tColour c); // 0x40
#else
    virtual void SetColour(tColour c) { m_colour = c; } // 0x40 (weak 0x800C8258)
#endif
    int m_refCount; // 0x4
    unsigned char m_pad8[0x24];
    tColour m_colour; // 0x2C
};
extern "C" void fn_80146EEC(tTextString* object, const char* name); // tEntity::SetName
extern "C" void fn_8015FF40(tTextString* object, int);

class tFont {
public:
    tFont(tFile* file, int size, float scale);
    void AddRef() { m_refCount++; }
    void* m_vptr;   // 0x0
    int m_refCount; // 0x4
    unsigned char m_pad8[0x28];
};
extern "C" void fn_801628FC(tFont* font, const char* name);
extern "C" tTextString* fn_801629E8(tFont* font, const char* name, int, int, int, int, int);
// end TODO(header)

// TODO(header): Dolphin GX / VI
extern "C" void fn_800EBFD8(int, int);
extern "C" void fn_800EBF28(int x, int y, int w, int h);
extern "C" void fn_800DA808(void); // VIWaitForRetrace
// end TODO(header)

// The TU's .data (embedded assets, not in the repo) and the image-name pointers in .sdata.
extern "C" char lbl_80217F20[];
extern "C" const char* lbl_802A3C28;
extern "C" const char* lbl_802A3C2C;
extern "C" const char* lbl_802A3C30;
extern "C" const char* lbl_802A3C34;

// @data 0x802A93C8 s_shader
static tShader* s_shader;

#define P3D_DATA (fn_801402F0()->m_data)
#define P3D_PDDI (fn_801402F0()->m_data->m_pddi)
#define P3D_STACK (fn_80143198(fn_801402F0()->m_data, 0))

// 0x800C78CC
// Draws a full-screen image (mode 0: the licence screen for the current language, otherwise the
// error background) fading in over `steps` frames, with `text` printed over it.
// NONMATCHING: the embedded assets cannot be defined here, so the .data base is a local (r23)
// instead of the compiler-made base register (r28), shifting the register allocation; the target
// frame is also 0x1D0 bytes larger (unidentified dead locals below the tSafeEntityCaster).
#ifdef PORT
// The port: extra frames to hold the finished picture (GCNManager::OnEnter shows the licence
// screen for 45 more frames by calling this once per frame; each call loads the PNG and the font
// again, ~65 ms on the Vita, so the boot spent ~3 s on it instead of 0.8 s).
extern "C" int g_portErrorScreenHold;
int g_portErrorScreenHold;
#endif
extern "C" void fn_800C78CC(int mode, const char* text, int steps, float unused) {
    char* data = lbl_80217F20;
    s_shader = new tShader("simple", 0);
    s_shader->SetInt(0x444D4946, 0);
    s_shader->AddRef();

    char* image;
    const char* name;
    int size;
    switch (mode) {
    case 0:
        if (lbl_80269DA4.GetLanguage() == 2) {
            image = data + 0x8068;
            name = lbl_802A3C30;
        } else if (lbl_80269DA4.GetLanguage() == 3) {
            name = lbl_802A3C2C;
            image = data + 0x4008;
        } else {
            image = data + 0x10;
            name = lbl_802A3C28;
        }
        size = 0x45580;
        break;
    case 1:
    default:
        image = data + 0xC074;
        name = lbl_802A3C34;
        size = 0x9D33;
        break;
    }

    tFile* file = new tFile(image, size, 0);
    file->AddRef();
    fn_80152624(P3D_DATA->m_loadManager, file, 0);
    fn_8015A4C0(file);
    tTexture* texture = P3D_DATA->m_inventory->Find<tTexture>(name);
    s_shader->SetTexture(0x584554, texture);

    int projection = P3D_PDDI->GetProjectionMode();
    P3D_PDDI->SetProjectionMode(2);
    int zcompare = P3D_PDDI->GetZCompare();
    P3D_PDDI->SetZCompare(0);

    tFile* fontFile = new tFile(data + 0x15DB4, 0x348B3, 0);
    fontFile->AddRef();
    fn_80147BD0(fontFile, data + 0x225B8);
    tFont* font = new tFont(fontFile, 0x23, 1.0f);
    font->AddRef();
#ifdef PORT
    {
        // The character table (UCS-2, zero-terminated) is in the data blob copied from main.dol,
        // so big-endian.
        static unsigned short chars[(0x225B8 - 0x224D4) / 2];
        const unsigned char* src = (const unsigned char*)(data + 0x224D4);
        for (int i = 0; i < (int)(sizeof(chars) / 2); i++) {
            chars[i] = (unsigned short)((src[i * 2] << 8) | src[i * 2 + 1]);
        }
        chars[sizeof(chars) / 2 - 1] = 0;
        fn_801628FC(font, (const char*)chars);
    }
#else
    fn_801628FC(font, data + 0x224D4);
#endif
    tTextString* string = fn_801629E8(font, data + 0x225B8, 0, 0x23, 1, 1, 1);
    string->AddRef();
    fn_80146EEC(string, data + 0x225B8);
    fn_8015FF40(string, 0x6A);
    fn_8015A4C0(font);
    fn_8015A4C0(fontFile);

    int i = 0;
    do {
        P3D_PDDI->BeginFrame();
        P3D_PDDI->SetProjectionMode(2);
        fn_800EBFD8(0, 0);
        fn_800EBF28(0, 0, 640, 528);
        fn_800DA808();
        P3D_PDDI->vf44(0);
        P3D_PDDI->vf3C(0);

        int alpha = 255;
        if (i < steps) {
            alpha = (i * 255) / steps;
        }
        if (alpha > 255) {
            alpha = 255;
        }
        tColour colour(alpha, alpha, alpha);

        P3D_STACK->Push();
        P3D_STACK->LoadIdentity();
        pddiShader* shader = s_shader->m_shader;
        pddiPrimStream* stream = P3D_PDDI->BeginPrims(shader, 1, 0x21, 4);
        stream->Colour(colour);
        stream->UV(0.0f, 0.0f);
        stream->Coord(0.0f, 528.0f, 2.01f);
        stream->Next();
        stream->Colour(colour);
        stream->UV(1.0f, 0.0f);
        stream->Coord(640.0f, 528.0f, 2.01f);
        stream->Next();
        stream->Colour(colour);
        stream->UV(0.0f, 1.0f);
        stream->Coord(0.0f, 0.0f, 2.01f);
        stream->Next();
        stream->Colour(colour);
        stream->UV(1.0f, 1.0f);
        stream->Coord(640.0f, 0.0f, 2.01f);
        stream->Next();
        P3D_PDDI->EndPrims(stream);
        P3D_STACK->Pop();
        P3D_PDDI->vf48(0);

        if (text) {
            if (mode == 0) {
                string->SetColour(tColour((alpha << 24) | 0x39BDEF));
            } else {
                string->SetColour(tColour((alpha << 24) | 0xFFFFFF));
            }
            P3D_PDDI->SetProjectionMode(1);
            P3D_STACK->Push();
            P3D_STACK->LoadIdentity();
            P3D_STACK->Translate(-0.25f, 0.1f, 1.5f);
            P3D_STACK->Scale(0.75f);
            string->SetString(text);
            P3D_STACK->Pop();
        }
        P3D_PDDI->EndFrame();
        fn_80143164(P3D_DATA);
        i++;
#ifdef PORT
    } while (i <= steps + g_portErrorScreenHold);
#else
    } while (i <= steps);
#endif

    s_shader->SetTexture(0x584554, 0);
    fn_8015A4C0(s_shader);
    P3D_DATA->m_inventory->Remove(texture);
    P3D_PDDI->SetZCompare(zcompare);
    P3D_PDDI->SetProjectionMode(projection);
    fn_800DA808();
    fn_8015A4C0(string);
}

// @rename 0x800C8258 SetColour__11tTextStringF7tColour
// @data 0x8023A530 __vt__28tSafeEntityCaster<8tTexture>

// (merged from pure3d/tSafeEntityCaster_tTexture_.cpp)
// @rename 0x800C8264 Cast__28tSafeEntityCaster<8tTexture>FP7tEntity
