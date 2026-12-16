// The Pure2D::Core TU: .text 0x80115628-0x80117114, .data 0x8024A348-0x8024A628 (the font's
// character table, tTextString/tDrawable RTTI, "FeDivider"/"FeDivide", tSafeEntityCaster vtables,
// __vt__Q26Pure2D4Core 0x8024A56C, the Pure2D::Interface vtable 0x8024A5B8, Pure2D::Effect RTTI),
// .sdata 0x802A4A10-0x802A4A60. Pure2D::Core is the Scrooby 2D renderer (fn_80104900 returns it):
// a table of 0x100 entries pairing a pure3d drawable with the FeDrawable that owns it.

// @rename 0x8011DEE0 __nw__17FeAllocatesMemoryFUli

#include "scrooby/FeDrawable.h"

extern "C" void* fn_80104A3C(); // the Scrooby app
#ifdef PORT
extern "C" void port_ws_page(const void* page); // widescreen HUD grouping (port/src/pddi/gx_state.cpp)
#endif

// TODO(header): pure3d tEntity / tDrawable / tSprite / tTextString / tFont / tShader
class tEntity : public tRefCounted {
public:
    tEntity();
    virtual ~tEntity();
};
class tDrawable : public tEntity {
public:
    virtual void Display(); // +0xC
};
class tSprite : public tDrawable {};
class tFont;
class tTextString : public tDrawable {
public:
#ifdef PORT
    // The real parameter order (the GameCube passes the float in f1 wherever it is declared).
    tTextString(tFont* font, const char* string, float scale, bool ownsText); // 0x8015E958
#else
    tTextString(tFont* font, const char* string, int unk, float scale); // 0x8015E958
#endif
    unsigned char m_pad8[0x14];
    float m_scale; // 0x1C
    unsigned char m_pad20[0x8];
};
class tFont : public tRefCounted {
public:
    unsigned char m_pad8[0x14];
    float GetSize() const { return m_size; }
    float m_size; // 0x1C
};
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
    virtual void vf1C();
    virtual void SetInt(unsigned int param, int value); // +0x20
};
class tShader {
public:
    unsigned char m_pad0[0x10];
    pddiShader* m_pddiShader; // 0x10
};
extern "C" tShader* fn_8015D30C(tSprite* sprite);                    // tSprite::GetShader
extern "C" void fn_8015D314(tSprite* sprite, tColour colour);        // tSprite::SetColour
extern "C" void fn_8015ECF4(tTextString* text, tFont* font);         // tTextString::SetFont
extern "C" void fn_8015ED44(tTextString* text, const char* string, int unk); // tTextString::SetString
extern "C" void fn_8015EDA0(tTextString* text, tColour colour);      // tTextString::SetColour
// The font's texture (ctor 0x80147D18) and font builder (ctor 0x801624E8); names unknown.
class tFontTexture : public tRefCounted {
public:
    tFontTexture(void* a, void* b, int unk);
    unsigned char m_pad8[0x24];
};
#ifdef PORT
// The builder is tTypeFace (pure3d/tTypeFace.h), constructed as tTypeFace(tFile*, int, float):
// declared under its real name and parameter order so the call links to it and passes the
// arguments where x86 expects them (PowerPC passes the float in f1 whatever its position).
class tFile;
class tTypeFace : public tRefCounted {
public:
    tTypeFace(tFile* file, int size, float scale);
    unsigned char m_pad8[0x28];
};
typedef tTypeFace tFontBuilder;
#else
class tFontBuilder : public tRefCounted {
public:
    tFontBuilder(float scale, tFontTexture* texture, int unk);
    unsigned char m_pad8[0x28];
};
#endif
extern "C" void fn_80147BD0(tRefCounted* texture, const char* name);
extern "C" void fn_801628FC(tRefCounted* font, const unsigned short* chars);
extern "C" tFont* fn_801629E8(tRefCounted* font, const char* name, int, int, int, int, int);
extern "C" void fn_80146EEC(tFont* entity, const char* name);        // tEntity::SetName
extern "C" void fn_8015FF40(tFont* font, int unk);
extern "C" unsigned long long fn_80146F38(const char* name);         // tName::MakeUID
extern "C" const unsigned short lbl_8024A348[];                      // the font's character table
// end TODO(header)

// TODO(header): pure3d tSafeEntityCaster / tInventory / tContext / matrix stack / pddi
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
class tInventory {
public:
    virtual void vf08();
#ifdef PORT
    virtual void port_dtor_slot_vf08(); // GCC's second destructor slot
#endif
    virtual tEntity* Find(tSafeEntityCasterBase* caster, unsigned long long uid); // +0xC

    template <class T>
    T* Find(const char* name) {
        return FindUID<T>(fn_80146F38(name));
    }
    template <class T>
    T* FindUID(unsigned long long uid) {
        tSafeEntityCaster<T> caster;
        return (T*)Find(&caster, uid);
    }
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
    virtual void vf18();
    virtual void vf1C();
    virtual void vf20();
    virtual void vf24();
    virtual void vf28();
    virtual void vf2C();
    virtual void vf30();
    virtual void vf34();
    virtual void vf38();
    virtual void vf3C();
    virtual void vf40();
    virtual void vf44();
    virtual void vf48();
    virtual void vf4C();
    virtual void vf50();
    virtual void SetProjectionMode(int mode); // +0x54
    virtual void vf58();
    virtual void vf5C();
    virtual void vf60();
    virtual void SetProjection(float n, float f, float fov, float aspect); // +0x64
    virtual void GetProjection(float* n, float* f, float* fov, float* aspect); // +0x68
    virtual void SetScissor(int* rect); // +0x6C
    virtual void GetScissor(int* rect); // +0x70
    virtual void vf74();
    virtual void vf78();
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
    virtual void SetZWrite(int enable); // +0xD0
    virtual void vfD4();
    virtual void vfD8();
    virtual void vfDC();
    virtual void SetCullMode(int mode); // +0xE0
    virtual void vfE4();
    virtual void vfE8();
    virtual void vfEC();
    virtual void vfF0();
    virtual void vfF4();
    virtual void vfF8();
    virtual void vfFC();
    virtual void vf100();
    virtual void vf104();
    virtual void vf108();
    virtual void vf10C();
    virtual void vf110();
    virtual void vf114();
    virtual void vf118();
    virtual void vf11C();
    virtual void vf120();
    virtual void vf124();
    virtual void vf128();
    virtual void vf12C();
    virtual void vf130();
    virtual void vf134();
    virtual void SetAlphaRef(float ref); // +0x138
    virtual void vf13C();
    virtual void vf140();
    virtual void vf144();
    virtual void vf148();
    virtual void vf14C();
    virtual void vf150();
    virtual void vf154();
    virtual void vf158();
    virtual void vf15C();
    virtual void vf160();
    virtual void vf164();
    virtual void vf168();
    virtual void PushState(int state); // +0x16C
    virtual void PopState(int state); // +0x170
};
class pddiDisplay {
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
    virtual int GetWidth();  // +0x20
    virtual int GetHeight(); // +0x24
};
class tMatrixStack {
public:
    virtual void vf08();
#ifdef PORT
    virtual void port_dtor_slot_vf08(); // GCC's second destructor slot
#endif
    virtual void Load(const rmt::Matrix* matrix); // +0x0C
    virtual void LoadIdentity();                  // +0x10
    virtual void Push();                          // +0x14
    virtual void Pop();                           // +0x18
    virtual void vf1C();
    virtual void vf20();
    virtual void vf24();
    virtual void vf28();
    virtual void vf2C();
    virtual void vf30();
    virtual void vf34();
    virtual void Translate(float x, float y, float z); // +0x38
    virtual void vf3C();
    virtual void vf40();
    virtual void vf44();
    virtual rmt::Matrix* Top();                   // +0x48
};
class tContext {
public:
    tInventory* m_inventory; // 0x0
    unsigned char m_pad4[0xE8];
    pddiRenderContext* m_pddi; // 0xEC
    pddiDisplay* m_display;    // 0xF0
};
extern "C" tContext** fn_801402F0();                             // p3d::context
extern "C" tMatrixStack* fn_80143198(tContext* context, int i);  // tContext::GetMatrixStack
// Each wrapper keeps its result in a local: the target's frames have the matching inline slots.
inline tContext* p3dContext() {
    tContext* context = *fn_801402F0();
    return context;
}
inline unsigned long long MakeUIDLocal(const char* name) {
    unsigned long long uid = fn_80146F38(name);
    return uid;
}
inline tInventory* p3dInventory() {
    tContext* context = p3dContext();
    return context->m_inventory;
}
inline pddiRenderContext* p3dPddi() {
    tContext* context = p3dContext();
    return context->m_pddi;
}
inline tMatrixStack* p3dStack() {
    tContext* context = p3dContext();
    tMatrixStack* stack = fn_80143198(context, 0);
    return stack;
}
// end TODO(header)

// TODO(header): Scrooby app (screen resolution) and the drawables drawn here.
// FeDrawable::fn_80107BE0 (+0x80) returns bool (the callers test the low byte); scrooby/FeDrawable.h
// declares it int, hence the (unsigned char) casts below.
extern "C" int fn_80104AC0(void* app);
extern "C" int fn_80104ACC(void* app);
extern "C" void fn_80110BD4(FeDrawable* object); // FePure3dObject: draw
// FeSprite (scrooby/FeSprite.h is not included: its FeParent.h declares another tLinearTable);
// its FeDrawable part is at +0x10.
#ifdef PORT
class FeSprite;
FeDrawable* port_FeSpriteAsDrawable(FeSprite* sprite); // scrooby/FeSprite.cpp
#else
class FeSpriteParentPart {
    unsigned char m_pad0[0x10]; // FeParent
};
class FeSprite : public FeSpriteParentPart, public FeDrawable {
public:
    FeSprite(const char* name, int x, int y);
};
#endif
extern "C" void* fn_8011DF1C(size_t size, int heap); // FeAllocatesMemory::operator new[](heap)
// end TODO(header)

// TODO(header): Pure2D::Poly (pure3d/tDrawable.cpp; ctor 0x80117114, size 0x28)
namespace Pure2D {
class Poly : public tDrawable, public FeAllocatesMemory {
public:
    Poly(int count, const rmt::Vector* points, const tColour* colours);
    // FeAllocatesMemory::operator new(size, heap) out of line (fn_8011DEE0)
    static void* operator new(size_t size, int heap);
#ifdef PORT
    void SetColour(const tColour& colour); // 0x8011751C (by reference, as in pure3d/tDrawable.cpp)
#else
    void SetColour(tColour colour); // 0x8011751C
#endif
    unsigned char m_pad8[0x20];
};
} // namespace Pure2D
// end TODO(header)

namespace Pure2D {

class Effect : public tEntity {
public:
#ifdef PORT
    // Nothing defines these (no Effect class is linked in); pure, so no unit is expected to own
    // the vtable and RTTI the casts below use (ARM's key-function rule).
    virtual Effect* Clone() = 0;
    virtual void Apply(tDrawable* target) = 0;
    virtual void Update() = 0;
#else
    virtual Effect* Clone();               // +0xC
    virtual void Apply(tDrawable* target); // +0x10
    virtual void Update();                 // +0x14
#endif
};

// vtable 0x8024A5B8 (all slots pure)
class Interface {
public:
    virtual tFont* LoadFont(const char* name, void* a, void* b) = 0;                  // +0x08
    virtual void ReleaseFont(tFont* font) = 0;                                       // +0x0C
    virtual int AddDrawable(FeDrawable* owner) = 0;                                  // +0x10
    virtual int AddPure3d(FeDrawable* owner, const char* name) = 0;                  // +0x14
    virtual int AddSprite(FeSprite* sprite, tSprite* image) = 0;                     // +0x18
    virtual int AddText(float scale, FeDrawable* text, tFont* font, const char* string) = 0; // +0x1C
    virtual int AddPoly(FeDrawable* polygon, int count, const rmt::Vector* points,
                        const tColour* colours) = 0;                                 // +0x20
    virtual void Remove(int index) = 0;                                              // +0x24
    virtual void RemoveAll() = 0;                                                    // +0x28
    virtual void Link(int parent, int child) = 0;                                    // +0x2C
    virtual int LoadEffect(const char* name) = 0;                                    // +0x30
    virtual void ApplyEffect(int effect, int index) = 0;                             // +0x34
    virtual void RemoveEffect(int effect) = 0;                                       // +0x38
    virtual void RemoveAllEffects() = 0;                                             // +0x3C
    virtual void UpdateEffect(int effect) = 0;                                       // +0x40
    virtual void EnableEffect(int effect, bool enable) = 0;                          // +0x44
};

// The colour a tree of entries is drawn with (its out-of-line default ctor 0x801170D4 sets white).
struct DrawColour : public tColour {
    DrawColour();
};

// vtable 0x8024A56C, size 0x420
class Core : public Interface {
public:
    // 0x1C bytes; 0x100 of them in m_entries (entry 0 is never used).
    struct Entry {
        Entry();                                      // 0x80115628
        void Init();                                  // 0x80115658
        void Display(const tColour& colour);          // 0x80115680
        tColour GetColour(const tColour& colour);     // 0x8011579C (owner colour * colour)

        void SetDrawable(tDrawable* drawable) {
            if (m_drawable != 0) {
                fn_8015A4C0(m_drawable);
            }
            m_drawable = drawable;
            if (m_drawable != 0) {
                m_drawable->AddRef();
            }
        }
        void SetOwner(FeDrawable* owner) {
            if (owner != 0) {
                owner->AddRef();
            }
            if (m_owner != 0) {
                fn_8015A4C0(m_owner);
            }
            m_owner = owner;
        }
        void SetType(int type) { m_type = type; }
        bool IsUsed() { return m_used; }
        void Release() {
            if (m_drawable != 0) {
                fn_8015A4C0(m_drawable);
                m_drawable = 0;
            }
            if (m_owner != 0) {
                fn_8015A4C0(m_owner);
                m_owner = 0;
            }
        }

        static void* operator new[](size_t size, int heap) { return fn_8011DF1C(size, heap); }
        static void operator delete[](void* p) { fn_8011DE4C(p); }

        bool m_used;            // 0x0
        tDrawable* m_drawable;  // 0x4
        FeDrawable* m_owner;    // 0x8
        int m_type;             // 0xC (1 sprite, 2 text, 3 pure3d object, 4 polygon)
        bool m_root;            // 0x10 (not linked under another entry)
        Entry* m_child;         // 0x14
        Entry* m_sibling;       // 0x18
    };

    Core(); // 0x80115854

    virtual tFont* LoadFont(const char* name, void* a, void* b);                     // 0x80115968
    virtual void ReleaseFont(tFont* font);                                          // 0x80115A64
    virtual int AddDrawable(FeDrawable* owner);                                     // 0x80115A88
    void SetOwner(FeDrawable* owner, int index);                                    // 0x80115AB0
    virtual int AddPure3d(FeDrawable* owner, const char* name);                     // 0x80115B44
    virtual int AddSprite(FeSprite* sprite, tSprite* image);                        // 0x80115BD4
    int AddPure3dObject(FeDrawable* owner, tDrawable* drawable);                    // 0x80115C9C
    void SetEntry(FeDrawable* owner, int index, tDrawable* drawable);               // 0x80115CE8
    void SetSprite(FeSprite* sprite, int index, tSprite* image);                    // 0x80115D7C
    virtual int AddText(float scale, FeDrawable* text, tFont* font, const char* string); // 0x80115E8C
    void SetText(float scale, FeDrawable* text, tFont* font, const char* string, int index); // 0x80115F2C
    virtual int AddPoly(FeDrawable* polygon, int count, const rmt::Vector* points,
                        const tColour* colours);                                    // 0x8011606C
    virtual void Remove(int index);                                                 // 0x801160EC
    void SetPoly(FeDrawable* polygon, int index, int count, const rmt::Vector* points,
                 const tColour* colours);                                           // 0x801161A4
    virtual void RemoveAll();                                                       // 0x80116274
    virtual void Link(int parent, int child);                                       // 0x80116314
    void Unlink(int parent, int child);                                             // 0x80116394
    int GetWidth();                                                                 // 0x80116420
    int GetHeight();                                                                // 0x80116458
    virtual int LoadEffect(const char* name);                                       // 0x80116490
    virtual void ApplyEffect(int effect, int index);                                // 0x80116560
    virtual void RemoveEffect(int effect);                                          // 0x801165C8
    virtual void RemoveAllEffects();                                                // 0x80116620
    virtual void UpdateEffect(int effect);                                          // 0x80116668
    virtual void EnableEffect(int effect, bool enable);                             // 0x801166A8
    void Draw(float minZ, float maxZ);                                              // 0x801166C8
    void DrawRange(tUID from, tUID to);                                             // 0x80116778
    void DrawToDivider();                                                           // 0x80116840
    void DrawFromDivider();                                                         // 0x801168E4
    void Begin();                                                                   // 0x801169B0
    void End();                                                                     // 0x80116BE4
    int AddEntry(tDrawable* drawable, FeDrawable* owner);                           // 0x80116C60
    void DrawEntry(Entry* entry, const tColour& colour);                            // 0x80116D78
    void Collect();                                                                 // 0x8011701C
    virtual ~Core();                                                                // 0x801158E0 (last slot)

    unsigned int m_count;       // 0x4 (one past the last used entry)
    Entry* m_entries;           // 0x8
    float m_minZ;               // 0xC
    float m_maxZ;               // 0x10
    bool m_unk14;               // 0x14
    Entry* m_drawList[0x100];   // 0x18 (root entries, null-terminated)
    Effect* m_effects[1];       // 0x418
    bool m_effectEnabled[1];    // 0x41C
};

// 0x80115628
Core::Entry::Entry() {
    Init();
}

// 0x80115658
void Core::Entry::Init() {
    m_used = false;
    m_root = true;
    m_drawable = 0;
    m_owner = 0;
    m_child = 0;
    m_sibling = 0;
    m_type = 0;
}

// 0x80115680
void Core::Entry::Display(const tColour& colour) {
    if (m_drawable != 0) {
        tColour c = GetColour(colour);
        if (m_type == 1) {
            tSprite* sprite = (tSprite*)m_drawable;
            fn_8015D314(sprite, c);
            sprite->Display();
        } else if (m_type == 2) {
            tTextString* text = (tTextString*)m_drawable;
            fn_8015EDA0(text, c);
            text->Display();
        } else if (m_type == 3) {
            fn_80110BD4(m_owner);
        } else if (m_type == 4) {
            Poly* poly = (Poly*)m_drawable;
            poly->SetColour(c);
            m_drawable->Display();
        } else {
            m_drawable->Display();
        }
    }
}

static inline tColour Modulate(const tColour& a, const tColour& b) {
    int red = a.Red() * b.Red() / 255;
    int green = a.Green() * b.Green() / 255;
    int blue = a.Blue() * b.Blue() / 255;
    int alpha = a.Alpha() * b.Alpha() / 255;
    tColour result;
    *(unsigned int*)&result = blue | (green << 8) | (red << 16) | (alpha << 24);
    return result;
}

// 0x8011579C
// NONMATCHING: no return-value copy: the target builds the colour in a temp, copies it twice and keeps the return pointer in r31 (this build spills it); arithmetic identical
tColour Core::Entry::GetColour(const tColour& colour) {
    return Modulate(m_owner->GetColour(), colour);
}

// 0x80115854
Core::Core() {
    char unused[0x8]; // TODO: frame space of the original (inline slots, source unknown)
    m_entries = new (lbl_802A4D4C) Entry[0x100];
    m_entries[0].m_used = true;
    m_count = 0;
    m_effects[0] = 0;
    m_effectEnabled[0] = false;
    m_unk14 = false;
}

// 0x801158E0
Core::~Core() {
    RemoveAll();
    RemoveAllEffects();
    delete[] m_entries;
}

// 0x80115968
// NONMATCHING: register allocation (the target copies the texture pointer, not the font pointer) and frame 0x30 vs 0x28
tFont* Core::LoadFont(const char* name, void* a, void* b) {
    tFontTexture* texture = new tFontTexture(a, b, 0);
    texture->AddRef();
    fn_80147BD0(texture, name);
#ifdef PORT
    tFontBuilder* font = new tFontBuilder((tFile*)texture, 0x23, 1.0f);
#else
    tFontBuilder* font = new tFontBuilder(1.0f, texture, 0x23);
#endif
    font->AddRef();
    fn_801628FC(font, lbl_8024A348);
    tFont* result = fn_801629E8(font, name, 0, 0x23, 1, 1, 1);
    fn_80146EEC(result, name);
    fn_8015FF40(result, 0x7F);
    fn_8015A4C0(font);
    fn_8015A4C0(texture);
    return result;
}

// 0x80115A64
void Core::ReleaseFont(tFont* font) {
    fn_8015A4C0(font);
}

// 0x80115A88
int Core::AddDrawable(FeDrawable* owner) {
    return AddEntry(0, owner);
}

// 0x80115AB0
void Core::SetOwner(FeDrawable* owner, int index) {
    m_entries[index].SetOwner(owner);
    m_entries[index].SetDrawable(0);
}

// 0x80115B44
int Core::AddPure3d(FeDrawable* owner, const char* name) {
    tDrawable* drawable = p3dInventory()->Find<tDrawable>(name);
    return AddEntry(drawable, owner);
}

static inline void SetSpriteShader(tShader* shader) {
    shader->m_pddiShader->SetInt(0x444D4C42, 1);
    shader->m_pddiShader->SetInt(0x444D4946, 0);
    shader->m_pddiShader->SetInt(0x444D5655, 1);
}

// 0x80115BD4
int Core::AddSprite(FeSprite* sprite, tSprite* image) {
    tShader* shader = fn_8015D30C(image);
    if (shader != 0) {
        SetSpriteShader(shader);
    }
#ifdef PORT
    int index = AddEntry(image, port_FeSpriteAsDrawable(sprite));
#else
    int index = AddEntry(image, sprite);
#endif
    m_entries[index].SetType(1);
    return index;
}

// 0x80115C9C
int Core::AddPure3dObject(FeDrawable* owner, tDrawable* drawable) {
    int index = AddEntry(drawable, owner);
    m_entries[index].SetType(3);
    return index;
}

// 0x80115CE8
void Core::SetEntry(FeDrawable* owner, int index, tDrawable* drawable) {
    m_entries[index].SetOwner(owner);
    m_entries[index].SetDrawable(drawable);
}

// 0x80115D7C
void Core::SetSprite(FeSprite* sprite, int index, tSprite* image) {
    SetSpriteShader(fn_8015D30C(image));
#ifdef PORT
    SetEntry(port_FeSpriteAsDrawable(sprite), index, image);
#else
    SetEntry(sprite, index, image);
#endif
}

// 0x80115E8C
int Core::AddText(float scale, FeDrawable* text, tFont* font, const char* string) {
    float size = font->GetSize();
#ifdef PORT
    tTextString* textString = new tTextString(font, string, 1.25f * scale / size, false);
#else
    tTextString* textString = new tTextString(font, string, 0, 1.25f * scale / size);
#endif
    int index = AddEntry(textString, text);
    m_entries[index].SetType(2);
    return index;
}

// 0x80115F2C
void Core::SetText(float scale, FeDrawable* text, tFont* font, const char* string, int index) {
    char unused[0x18]; // TODO: frame space of the original (inline slots, source unknown)
    float size = font->GetSize();
    if (m_entries[index].m_owner == 0) {
#ifdef PORT
        SetEntry(text, index, new tTextString(font, string, 1.25f * scale / size, false));
#else
        SetEntry(text, index, new tTextString(font, string, 0, 1.25f * scale / size));
#endif
    } else {
        tTextString* textString = dynamic_cast<tTextString*>(m_entries[index].m_drawable);
        fn_8015ECF4(textString, font);
        textString->m_scale = 1.25f * scale / size;
        fn_8015ED44(textString, string, 0);
    }
}

// 0x8011606C
int Core::AddPoly(FeDrawable* polygon, int count, const rmt::Vector* points, const tColour* colours) {
    Poly* poly = new (lbl_802A4D4C) Poly(count, points, colours);
    int index = AddEntry(poly, polygon);
    m_entries[index].SetType(4);
    return index;
}

// 0x801160EC
void Core::Remove(int index) {
    char unused[0x20]; // TODO: frame space of the original (inline slots, source unknown)
    if (m_entries[index].m_used) {
        m_entries[index].m_used = false;
        m_entries[index].Release();
        if (index + 1 == m_count) {
            while (!m_entries[m_count].m_used) {
                m_count--;
            }
        }
    }
}

// 0x801161A4
void Core::SetPoly(FeDrawable* polygon, int index, int count, const rmt::Vector* points,
                   const tColour* colours) {
    Poly* poly = new (lbl_802A4D4C) Poly(count, points, colours);
    m_entries[index].SetDrawable(poly);
    m_entries[index].SetOwner(polygon);
}

// 0x80116274
void Core::RemoveAll() {
    char unused[0x10]; // TODO: frame space of the original (inline slots, source unknown)
    for (unsigned int i = 1; i < m_count; i++) {
        if (m_entries[i].m_used) {
            m_entries[i].m_used = false;
            m_entries[i].Release();
        }
    }
    m_count = 0;
}

// 0x80116314
// NONMATCHING: the parent check loads through add+lbz (target) vs lbzx, and the child check ends in bne+blr vs beqlr
void Core::Link(int parent, int child) {
    if (m_entries == 0) {
        return;
    }
    Entry* entry = &m_entries[parent];
    if (!entry->m_used) {
        return;
    }
    entry = &m_entries[child];
    if (!entry->m_used) {
        return;
    }
    entry->m_root = false;
    if (m_entries[parent].m_child == 0) {
        m_entries[parent].m_child = &m_entries[child];
    } else {
        Entry* entry = m_entries[parent].m_child;
        while (entry->m_sibling != 0) {
            entry = entry->m_sibling;
        }
        entry->m_sibling = &m_entries[child];
    }
}

// 0x80116394
// NONMATCHING: the same parent/child check differences as Link
void Core::Unlink(int parent, int child) {
    Entry* p = &m_entries[parent];
    if (!p->m_used) {
        return;
    }
    Entry* c = &m_entries[child];
    if (c->m_used) {
        c->m_root = true;
        Entry* prev = 0;
        Entry* entry = m_entries[parent].m_child;
        Entry* target = &m_entries[child];
        while (entry != 0) {
            if (entry == target) {
                if (prev == 0) {
                    m_entries[parent].m_child = entry->m_sibling;
                } else {
                    prev->m_sibling = entry->m_sibling;
                }
                return;
            }
            prev = entry;
            entry = entry->m_sibling;
        }
    }
}

// 0x80116420
int Core::GetWidth() {
    return p3dContext()->m_display->GetWidth();
}

// 0x80116458
int Core::GetHeight() {
    return p3dContext()->m_display->GetHeight();
}

// 0x80116490
// NONMATCHING: the caster sits at sp+0x38 in the target, 0x34 here (frame equal with the filler); code otherwise identical
int Core::LoadEffect(const char* name) {
    Effect* effect = p3dInventory()->Find<Effect>(name);
    char unused[0x8]; // TODO: frame space of the original (inline slots, source unknown)
    if (effect != 0) {
        int index = 0;
        if (m_effects[0] != 0) {
            index = 1;
        }
        m_effects[index] = effect->Clone();
        m_effects[index]->AddRef();
        return index;
    }
    return 0;
}

// 0x80116560
void Core::ApplyEffect(int effect, int index) {
    if (m_effects[effect] != 0) {
        Entry* entry = &m_entries[index];
        if (entry->m_used && entry->m_drawable != 0) {
            m_effects[effect]->Apply(entry->m_drawable);
        }
    }
}

template <class T>
inline void ReleaseAndClear(T*& object) {
    if (object != 0) {
        fn_8015A4C0(object);
    }
    object = 0;
}

// 0x801165C8
void Core::RemoveEffect(int effect) {
    ReleaseAndClear(m_effects[effect]);
    m_effectEnabled[effect] = true;
}

// 0x80116620
void Core::RemoveAllEffects() {
    for (int i = 0; i < 1; i++) {
        ReleaseAndClear(m_effects[i]);
        m_effectEnabled[i] = false;
    }
}

// 0x80116668
void Core::UpdateEffect(int effect) {
    if (m_effects[effect] != 0) {
        m_effects[effect]->Update();
    }
}

// 0x801166A8
void Core::EnableEffect(int effect, bool enable) {
    if (m_effects[effect] != 0) {
        m_effectEnabled[effect] = enable;
    }
}

// 0x801166C8
void Core::Draw(float minZ, float maxZ) {
    Begin();
    m_minZ = minZ;
    m_maxZ = maxZ;
    Entry** entry = m_drawList;
    DrawColour colour;
    char unused[0x8]; // TODO: frame space of the original (inline slots, source unknown)
    for (; *entry != 0; entry++) {
        FeDrawable* owner = (*entry)->m_owner;
        if (owner != 0) {
            float z = owner->fn_80107A2C();
            if (z >= minZ && z <= maxZ) {
                DrawEntry(*entry, colour);
            }
        }
    }
    End();
}

// 0x80116778
// NONMATCHING: the colour sits at sp+0x4C in the target, 0x48 here (frame equal with the filler); code otherwise identical
void Core::DrawRange(tUID from, tUID to) {
    Begin();
    Entry** entry = m_drawList;
    DrawColour colour;
    char unused[0x10]; // TODO: frame space of the original (inline slots, source unknown)
    m_minZ = 0.1f;
    m_maxZ = 1.0f;
    bool drawing = false;
    for (; *entry != 0; entry++) {
        if ((*entry)->m_owner != 0) {
            tUID uid = (*entry)->m_owner->GetUID();
            if (uid == from) {
                drawing = true;
            }
            if (uid == to) {
                break;
            }
            if (drawing == true) {
                DrawEntry(*entry, colour);
            }
        }
    }
    End();
}

// 0x80116840
// NONMATCHING: the colour sits at sp+0x3C in the target, 0x38 here (one 4-byte slot above it, source unknown); frame and code otherwise identical
void Core::DrawToDivider() {
    Begin();
    Entry** entry = m_drawList;
    DrawColour colour;
    m_minZ = 0.1f;
    m_maxZ = 1.0f;
    for (; *entry != 0; entry++) {
        if ((*entry)->m_owner != 0) {
            tUID uid = (*entry)->m_owner->GetUID();
            DrawEntry(*entry, colour);
            if (uid == MakeUIDLocal("FeDivider")) {
                break;
            }
        }
    }
    End();
}

// 0x801168E4
// NONMATCHING: the colour sits at sp+0x3C in the target, 0x38 here (as DrawToDivider); frame and code otherwise identical
void Core::DrawFromDivider() {
    Begin();
    Entry** entry = m_drawList;
    DrawColour colour;
    m_minZ = 0.1f;
    m_maxZ = 1.0f;
    for (; *entry != 0; entry++) {
        if ((*entry)->m_owner != 0) {
            tUID uid = (*entry)->m_owner->GetUID();
            if (uid == MakeUIDLocal("FeDivide")) {
                entry++;
                break;
            }
        }
    }
    for (; *entry != 0; entry++) {
        if ((*entry)->m_owner != 0) {
            DrawEntry(*entry, colour);
        }
    }
    End();
}

// 0x801169B0
void Core::Begin() {
    Collect();
    p3dPddi()->PushState(1);
    p3dPddi()->PushState(2);
    p3dPddi()->SetCullMode(0);
    float n, f, fov, aspect;
    p3dPddi()->GetProjection(&n, &f, &fov, &aspect);
    float width = fn_80104AC0(fn_80104A3C());
    aspect = fn_80104ACC(fn_80104A3C()) / width;
    p3dPddi()->SetProjection(0.1f, 10.0f, 1.5707f, aspect);
    p3dPddi()->SetProjectionMode(0);
    p3dPddi()->SetZWrite(0);
    p3dPddi()->SetAlphaRef(0.007874016f);
    p3dStack()->Push();
    p3dStack()->LoadIdentity();
    p3dStack()->Translate(-0.5f, -0.5f / aspect, 2.0f);
    p3dStack()->Translate(-0.0f, -0.0f / aspect, -1.5f);
}

// 0x80116BE4
void Core::End() {
    p3dStack()->Pop();
    p3dPddi()->PopState(1);
    p3dPddi()->PopState(2);
}

// 0x80116C60
int Core::AddEntry(tDrawable* drawable, FeDrawable* owner) {
    char unused[0x10]; // TODO: frame space of the original (inline slots, source unknown)
    for (unsigned int i = 0; i < 0x100; i++) {
        if (!m_entries[i].m_used) {
            m_entries[i].Init();
            m_entries[i].m_used = true;
            m_entries[i].SetDrawable(drawable);
            m_entries[i].SetOwner(owner);
            m_count = i + 1 > m_count ? i + 1 : m_count;
            return i;
        }
    }
    return 0;
}

// 0x80116D78
// NONMATCHING: frame 0x1B0 vs 0x178 (more inline slots in the target), and the inlined colour arithmetic is scheduled differently
void Core::DrawEntry(Entry* entry, const tColour& colour) {
    FeDrawable* owner = entry->m_owner;
#ifdef PORT
    // Widescreen: a page's draws are grouped into HUD elements apart from other pages' draws.
    bool page = (unsigned char)owner->fn_80107BE0() != 0;
    if (page) {
        port_ws_page(owner);
    }
#endif
    if (owner->IsVisible() == true) {
        if (owner->fn_80107BD8()) {
            int scissor[4];
            p3dPddi()->GetScissor(scissor);
            p3dPddi()->SetScissor(owner->fn_80107A10());
        }
        p3dStack()->Push();
        rmt::Matrix* top = p3dStack()->Top();
        rmt::Matrix translate;
        translate.Identity();
        float x, y;
        owner->fn_80108784(x, y);
        translate.FillTranslate(rmt::Vector(x, y, 0.0f));
        top->Mult(translate, *top);
        rmt::Matrix* matrix = owner->fn_80107A34();
        rmt::Matrix world;
        world.Identity();
        world.Mult(*matrix, *top);
        p3dStack()->Load(&world);
        entry->Display(colour);
        if (entry->m_child != 0) {
            DrawColour childColour;
            (tColour&)childColour = entry->GetColour(colour);
            DrawEntry(entry->m_child, childColour);
        }
        p3dStack()->Pop();
    }
    if (!(unsigned char)owner->fn_80107BE0() && entry->m_sibling != 0) {
        DrawEntry(entry->m_sibling, colour);
    }
#ifdef PORT
    if (page) {
        port_ws_page(0);
    }
#endif
}

// 0x8011701C
void Core::Collect() {
    unsigned int i;
    for (i = 0; i < 0x100; i++) {
        m_drawList[i] = 0;
    }
    Entry** list = m_drawList;
    for (i = 0; i < m_count; i++) {
        if (m_entries[i].m_used) {
            FeDrawable* owner = m_entries[i].m_owner;
            if (owner != 0 && (unsigned char)owner->fn_80107BE0()) {
                *list = &m_entries[i];
                list++;
            }
        }
    }
}

// 0x801170D4
// @rename 0x801170D4 __ct__Q26Pure2D10DrawColourFv
inline DrawColour::DrawColour() {
    c = 0xFFFFFFFF;
}

} // namespace Pure2D

// 0x801170E0
// @rename 0x801170E0 Cast__35tSafeEntityCaster<Q26Pure2D6Effect>FP7tEntity
