// UNIT-NOTE: the first 0x1D4 bytes of this provisional unit (0x80117354-0x80117528) belong to the
// Pure2D::Poly TU (src/pure3d/tDrawable.cpp, included below). The FeResourceManager TU is .text
// 0x80117528-0x8011C350: the weak ModelObjects ctor 0x80117528, this unit, then its __sinit
// 0x8011C2D8 (constructs the static P3dLoadCallback; provisional unit game/P3dLoadCallback.cpp),
// the inline P3dLoadCallback::Done 0x8011C2E8 (game/P3dLoadCallback_2.cpp) and the adjustor
// thunks 0x8011C330-0x8011C350 (start of game/AsyncFileLoader.cpp). .data 0x8024A6C8-0x8024B440
// (ends with the P3dLoadCallback vtable 0x8024B424), .rodata from 0x802006A0.
// rVector<T> and entry members are emitted right after the first function that needs an
// out-of-line copy, not at the end of the TU.

// @rename 0x8011DEE0 __nw__17FeAllocatesMemoryFUli

#include "pure3d/Pure2DPoly.h"
#include "scrooby/FeResourceManager.h"
#include "scrooby/FeParent.h"
#include "scrooby/FeResourceEntry.h"
#include "scrooby/FeMovie.h"
#include "scrooby/FePolygon.h"
#include "scrooby/FePure3dObject.h"
#include "scrooby/FeSprite.h"
#include "scrooby/FeText.h"
#include "scrooby/FeTextChildTextBibleString.h"
#include "scrooby/FeProject.h"
#include "scrooby/FeTextStyle.h"
#include "scrooby/FeResourceTextBible.h"

// TODO(header): C library
extern "C" int sprintf(char* buf, const char* fmt, ...);
extern "C" unsigned long strlen(const char* s);
extern "C" char* strcpy(char* dst, const char* src);
// end TODO(header)

// TODO(header): Scrooby debug output / allocator (game/AsyncFileLoader.cpp)
extern "C" void fn_8011DD8C(const char* message); // debug print (empty in this build)
extern "C" int lbl_802A4D48;                      // heap of SetPath's copy
// end TODO(header)

// TODO(header): pure3d tInventory / tSafeEntityCaster / tLoadManager / tFile
class tFont : public tEntity {};
class tSprite : public tDrawable {};

class tSafeEntityCasterBase {
public:
    tSafeEntityCasterBase();
    virtual void* Cast(tEntity* entity) = 0;
};

template <class T>
class tSafeEntityCaster : public tSafeEntityCasterBase {
public:
    virtual void* Cast(tEntity* entity) { return dynamic_cast<T*>(entity); }
};

extern "C" unsigned long long fn_80146F38(const char* name); // tName::MakeUID

class tInventory {
public:
    virtual void vf08();
#ifdef PORT
    virtual void port_dtor_slot_vf08(); // GCC's second destructor slot
#endif
    virtual void* Find(tSafeEntityCasterBase* caster, unsigned long long uid); // +0xC
    virtual void Store(tEntity* entity);                                       // +0x10
    virtual void Remove(tEntity* entity);                                      // +0x14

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
extern "C" void fn_80150090(tInventory* inventory, const char* section); // AddSection
extern "C" void fn_80150154(tInventory* inventory, const char* section); // DeleteSection
extern "C" void fn_801503B8(tInventory* inventory, const char* section); // RemoveSectionElements
extern "C" void fn_80150470(tInventory* inventory, const char* section); // SelectSection
extern "C" void fn_80150674(tInventory* inventory, const char* section); // PushSection
extern "C" void fn_80150754(tInventory* inventory);                      // PopSection

class tFile : public tRefCounted {
public:
    void SetFilename(const char* name); // 0x80147BD0
    unsigned char m_pad8[0x24];
};
class tFileMem : public tFile {
public:
    tFileMem(char* data, int size, bool own); // 0x80147D18
};

class tFileHandler : public tRefCounted {
public:
    virtual void vf0C();
    virtual void vf10();
    virtual void vf14();
    virtual void vf18();
    virtual void vf1C();
    virtual void vf20();
    virtual void vf24();
    virtual void vf28();
};
class tImageHandler : public tFileHandler {
public:
    virtual void SetLoadType(int type);       // 0x2C
    virtual int GetLoadType();                // 0x30
    virtual void SetFullPath(bool fullPath);  // 0x34
};

// pure3d/tLoadManager.h cannot be included yet: it pulls in pure3d/tEntity.h / tContext.h, which
// clash with the tEntity / tDrawable / tContext stand-ins of pure3d/Pure2DPoly.h (this TU).
class tEntityStore;
class tLoadManager {
public:
    class AsyncDone {
    public:
        virtual void Done(int status) = 0;
    };
    int Load(tFile* file, tEntityStore* store); // 0x80152598
    unsigned int AsyncLoad(tFile* file, const char* section, AsyncDone* callback, void* user,
                           int unk);           // 0x80152708
    tFileHandler* GetHandler(const char* filename); // 0x80152A20
};
// end TODO(header)

// TODO(header): FeApp (Scrooby application object, 0x80104A3C..)
class FeApp {
public:
    virtual void vf08();
    virtual void vf0C();
    virtual void vf10();
    virtual void vf14();
    virtual void vf18();
    virtual void vf1C();
    virtual void vf20();
    virtual void vf24();
    virtual Scrooby::ResourceManager* GetResourceManager(); // +0x28
};
extern "C" FeApp* fn_80104A3C(); // FeApp::GetInstance
class FeFontLoader {
public:
    virtual tFont* LoadFont(char* name, char* data, int size, float pointSize); // +0x8
};
extern "C" FeFontLoader* fn_80104900(); // font loader of the app
// end TODO(header)

// TODO(header): movie clip resource (class unknown; deleted through its virtual dtor)
class FeMovieClip : public FeAllocatesMemory {
public:
    virtual ~FeMovieClip();
};
// end TODO(header)

// Loads the Pure3D files (sprites, models) of the resource manager asynchronously.
class P3dLoadCallback : public tLoadManager::AsyncDone {
public:
    virtual void Done(int status) {
        dynamic_cast<FeResourceManager*>(fn_80104A3C()->GetResourceManager())->LoadNext();
    }
};

static P3dLoadCallback sP3dLoadCallback;

// TODO(header): Scrooby header-level constants (also at the start of FeResourceTextBible's and the
// GUI TUs' data); unused here but they shift this TU's .data/.rodata offsets.
extern const char FeResourceManager_sTextBibleString[] = "textbiblestring";
extern const char FeResourceManager_sHardCodedString[] = "hardcodedstring";
static const char sLanguageLetters[] = "EFGUDNISRJ";
static const char sZeroBuffer[256] = {0};
// end TODO(header)

static const char sSectionName[] = "ScroobyResources";

inline tInventory* P3dInventory() {
    tContext* context = *fn_801402F0();
    return context->GetInventory();
}
inline tLoadManager* P3dLoadManager() { return (*fn_801402F0())->GetLoadManager(); }

template <class T>
inline T* p3dFind(const char* name) {
    return P3dInventory()->Find<T>(name);
}

// 0x80117528
#pragma auto_inline off
FeResourceManager::ModelObjects::ModelObjects() {
    m_unk0 = 0;
    m_unk4 = 0;
    m_unk8 = 0;
}
#pragma auto_inline reset

// 0x8011753C
FeResourceManager::FeResourceManager()
    : m_callback(0), m_loading(-1), m_loadType(TYPE_NONE), m_loader(0), m_refCount(0),
      m_fontPolicy(1), m_bufferPolicy(1), m_spritePolicy(1), m_biblePolicy(1), m_stylePolicy(1),
      m_clipPolicy(1), m_modelPolicy(1), m_path(0), m_loadCallback(0) {
    m_loader = new (lbl_802A4D4C) AsyncFileLoader;
    m_loader->AddRef();
    fn_80150090(P3dInventory(), sSectionName);
}

// @rename 0x80117708 __dt__48rVector<Q217FeResourceManager16ThreeDModelEntry>Fv
// @rename 0x80117778 __dt__Q217FeResourceManager16ThreeDModelEntryFv
// @rename 0x80117818 __dt__46rVector<Q217FeResourceManager14MovieClipEntry>Fv
// @rename 0x80117888 __dt__Q217FeResourceManager14MovieClipEntryFv
// @rename 0x801178F4 __dt__46rVector<Q217FeResourceManager14TextStyleEntry>Fv
// @rename 0x80117964 __dt__Q217FeResourceManager14TextStyleEntryFv
// @rename 0x801179D0 __dt__46rVector<Q217FeResourceManager14TextBibleEntry>Fv
// @rename 0x80117A40 __dt__Q217FeResourceManager14TextBibleEntryFv
// @rename 0x80117AAC __dt__43rVector<Q217FeResourceManager11SpriteEntry>Fv
// @rename 0x80117B1C __dt__Q217FeResourceManager11SpriteEntryFv
// @rename 0x80117B88 __dt__49rVector<Q217FeResourceManager17MemoryBufferEntry>Fv
// @rename 0x80117BF8 __dt__Q217FeResourceManager17MemoryBufferEntryFv
// @rename 0x80117C64 __dt__40rVector<Q217FeResourceManager9FontEntry>Fv
// @rename 0x80117CD4 __dt__Q217FeResourceManager9FontEntryFv

// 0x80117D40
FeResourceManager::~FeResourceManager() {
    char unused[0xC]; // TODO: frame space of the original (inline slots, source unknown)
    UnloadAll();
    if (m_path) {
        delete[] m_path;
    }
    m_loader->Release();
    m_loader->Release();
    fn_80150470(P3dInventory(), "default");
    fn_801503B8(P3dInventory(), sSectionName);
    fn_80150154(P3dInventory(), sSectionName);
}

// 0x80117F90
void FeResourceManager::AddRef() {
    m_refCount++;
}

// 0x80117FA0
// NONMATCHING: frame smaller than the original's (CW frame slots of inline calls the original source had; source unknown); code otherwise identical
int FeResourceManager::AddFont(const FeStringBuffer& fileName, int size) {
    FeStringBuffer name(fileName);
    name.Replace("/", "\\");
    int index = FindFont(name, size);
    if (index != -1) {
        return index;
    }
    FontEntry entry;
    entry.m_name = name;
    entry.m_size = size;
    entry.m_buffer = AddMemoryBuffer(name);
    entry.m_loaded = false;
    entry.m_font = 0;
    m_fonts.Insert(entry, m_fonts.m_size);
    return m_fonts.GetSize() - 1;
}

// @rename 0x801180FC Insert__40rVector<Q217FeResourceManager9FontEntry>FRCQ217FeResourceManager9FontEntryi
// @rename 0x801182CC __as__Q217FeResourceManager24ResourceManagerEntryBaseFRCQ217FeResourceManager24ResourceManagerEntryBase
// @rename 0x80118330 __ct__Q217FeResourceManager9FontEntryFv
// @rename 0x801183AC __dt__Q217FeResourceManager24ResourceManagerEntryBaseFv

// 0x80118408
int FeResourceManager::AddMemoryBuffer(const FeStringBuffer& name) {
    int index = FindMemoryBuffer(name);
    if (index != -1) {
        return index;
    }
    MemoryBufferEntry entry;
    entry.m_name = name;
    entry.m_loaded = false;
    entry.m_data = 0;
    m_buffers.Insert(entry, m_buffers.m_size);
    return m_buffers.GetSize() - 1;
}

// @rename 0x801184D8 Insert__49rVector<Q217FeResourceManager17MemoryBufferEntry>FRCQ217FeResourceManager17MemoryBufferEntryi
// @rename 0x80118690 __ct__Q217FeResourceManager17MemoryBufferEntryFv

// 0x80118708
int FeResourceManager::AddSprite(const FeStringBuffer& name) {
    char unused[0x4]; // TODO: frame space of the original (inline slots, source unknown)
    int index = FindSprite(name);
    if (index != -1) {
        return index;
    }
    SpriteEntry entry;
    entry.m_name = name;
    entry.m_loaded = false;
    entry.m_sprite = 0;
    m_sprites.Insert(entry, m_sprites.m_size);
    return m_sprites.GetSize() - 1;
}

// @rename 0x801187D4 Insert__43rVector<Q217FeResourceManager11SpriteEntry>FRCQ217FeResourceManager11SpriteEntryi
// @rename 0x80118974 __ct__Q217FeResourceManager11SpriteEntryFv

// 0x801189E8
// NONMATCHING: frame smaller than the original's (CW frame slots of inline calls the original source had; source unknown); code otherwise identical
// Text bibles are registered by file name without the extension.
int FeResourceManager::AddTextBible(const FeStringBuffer& fileName) {
    FeStringBuffer name(fileName);
    name.Replace("/", "\\");
    name = name.SubString(0, name.Length() - 4);
    int index = FindTextBible(name);
    if (index != -1) {
        return index;
    }
    TextBibleEntry entry;
    entry.m_name = name;
    entry.m_loaded = false;
    entry.m_bible = 0;
    m_bibles.Insert(entry, m_bibles.m_size);
    return m_bibles.GetSize() - 1;
}

// @rename 0x80118B58 Insert__46rVector<Q217FeResourceManager14TextBibleEntry>FRCQ217FeResourceManager14TextBibleEntryi
// @rename 0x80118CF8 __ct__Q217FeResourceManager14TextBibleEntryFv

// 0x80118D6C
int FeResourceManager::AddTextStyle(const FeStringBuffer& name) {
    int index = FindTextStyle(name);
    if (index != -1) {
        return index;
    }
    TextStyleEntry entry;
    entry.m_name = name;
    entry.m_loaded = false;
    entry.m_style = 0;
    m_styles.Insert(entry, m_styles.m_size);
    return m_styles.GetSize() - 1;
}

// @rename 0x80118E3C Insert__46rVector<Q217FeResourceManager14TextStyleEntry>FRCQ217FeResourceManager14TextStyleEntryi
// @rename 0x80118FDC __ct__Q217FeResourceManager14TextStyleEntryFv

// 0x80119054
int FeResourceManager::AddMovieClip(const FeStringBuffer& name) {
    char unused[0x4]; // TODO: frame space of the original (inline slots, source unknown)
    int index = FindMovieClip(name);
    if (index != -1) {
        return index;
    }
    MovieClipEntry entry;
    entry.m_name = name;
    entry.m_loaded = false;
    entry.m_clip = 0;
    m_clips.Insert(entry, m_clips.m_size);
    return m_clips.GetSize() - 1;
}

// @rename 0x80119120 Insert__46rVector<Q217FeResourceManager14MovieClipEntry>FRCQ217FeResourceManager14MovieClipEntryi
// @rename 0x801192C0 __ct__Q217FeResourceManager14MovieClipEntryFv

// 0x80119334
// NONMATCHING: frame smaller than the original's (CW frame slots of inline calls the original source had; source unknown); code otherwise identical
int FeResourceManager::AddThreeDModel(const FeStringBuffer& name, const FeStringBuffer& unk20,
                                      const FeStringBuffer& unk50, const FeStringBuffer& unk30,
                                      const FeStringBuffer& unk40) {
    int index = FindThreeDModel(name);
    if (index != -1) {
        return index;
    }
    ThreeDModelEntry entry;
    entry.m_name = name;
    entry.m_unk20 = unk20;
    entry.m_unk30 = unk30;
    entry.m_unk40 = unk40;
    entry.m_unk50 = unk50;
    entry.m_loaded = false;
    entry.m_objects.m_unk0 = 0;
    entry.m_objects.m_unk4 = 0;
    entry.m_objects.m_unk8 = 0;
    m_models.Insert(entry, m_models.m_size);
    return m_models.GetSize() - 1;
}

// NONMATCHING (0x801194C4, weak rVector<ThreeDModelEntry>::Insert): the original inlines
// ThreeDModelEntry::operator= in the grow loop (calling the base operator= out of line); ours
// calls it out of line.
// @rename 0x801194C4 Insert__48rVector<Q217FeResourceManager16ThreeDModelEntry>FRCQ217FeResourceManager16ThreeDModelEntryi
// @rename 0x80119724 __ct__Q217FeResourceManager16ThreeDModelEntryFv

// 0x801197D0
// Starts loading the next wanted resource; text styles first (they name fonts), sprites must all
// be loaded before movie clips and models. Tells the callback once everything is loaded.
void FeResourceManager::LoadNext() {
    char unused[0x30]; // TODO: frame space of the original (inline slots, source unknown)
    int i;
    if (m_loading == -1) {
        if (m_callback) {
            m_callback->OnResourceLoadComplete();
        }
        return;
    }
    for (i = 0; i < m_styles.GetSize(); i++) {
        int state = m_styles.GetState(i);
        if (state == STATE_LOADING) {
            return;
        }
        if (state == STATE_NEEDED) {
            LoadTextStyle(i);
            return;
        }
    }
    for (i = 0; i < m_buffers.GetSize(); i++) {
        int state = m_buffers.GetState(i);
        if (state == STATE_LOADING) {
            return;
        }
        if (state == STATE_NEEDED) {
            LoadMemoryBuffer(i);
            return;
        }
    }
    for (i = 0; i < m_fonts.GetSize(); i++) {
        FontEntry& font = m_fonts[i];
        int state = m_fonts.GetState(i);
        if (state == STATE_PENDING) {
            return;
        }
        if (state == STATE_LOADING) {
            return;
        }
        if (state == STATE_NEEDED && font.m_loaded) {
            LoadFont(i);
            LoadNext();
            return;
        }
    }
    for (i = 0; i < m_bibles.GetSize(); i++) {
        int state = m_bibles.GetState(i);
        if (state == STATE_PENDING) {
            return;
        }
        if (state == STATE_LOADING) {
            return;
        }
        if (state == STATE_NEEDED) {
            LoadTextBible(i);
            LoadNext();
            return;
        }
    }
    bool spritesLoaded = true;
    for (i = 0; i < m_sprites.GetSize(); i++) {
        SpriteEntry& sprite = m_sprites[i];
        int state = m_sprites.GetState(i);
        if (state == STATE_PENDING && !FindSpriteInInventory(i)) {
            return;
        }
        if (state == STATE_LOADING) {
            return;
        }
        if (state == STATE_NEEDED) {
            LoadSprite(i);
            return;
        }
        if (sprite.m_state != STATE_LOADED) {
            spritesLoaded = false;
        }
    }
    if (!spritesLoaded) {
        return;
    }
    for (i = 0; i < m_clips.GetSize(); i++) {
        int state = m_clips.GetState(i);
        if (state == STATE_PENDING) {
            return;
        }
        if (state == STATE_LOADING) {
            return;
        }
        if (state == STATE_NEEDED) {
            LoadMovieClip(i);
            return;
        }
    }
    for (i = 0; i < m_models.GetSize(); i++) {
        int state = m_models.GetState(i);
        if (state == STATE_PENDING) {
            return;
        }
        if (state == STATE_LOADING) {
            return;
        }
        if (state == STATE_NEEDED) {
            LoadThreeDModel(i);
            return;
        }
    }
    fn_801503B8(P3dInventory(), sSectionName);
    m_loading = -1;
    if (m_callback) {
        Scrooby::ResourceManagerCallback* callback = m_callback;
        m_callback = 0;
        callback->OnResourceLoadComplete();
    }
}

// 0x80119B88
void FeResourceManager::UnloadFont(int index) {
    char unused[0x4]; // TODO: frame space of the original (inline slots, source unknown)
    FontEntry& entry = m_fonts[index];
    entry.m_refCount = 0;
    if (entry.m_font) {
        char message[256] = {0};
        sprintf(message, "FeResourceManager::Unloading font %d\n", index);
        fn_8011DD8C(message);
        fn_8015A4C0(entry.m_font);
        entry.m_font = 0;
    }
    entry.m_loaded = false;
}

// @stripped
void FeResourceManager::UnloadMemoryBuffer(int index) {
    MemoryBufferEntry& entry = m_buffers[index];
    entry.m_refCount = 0;
    if (entry.m_data) {
        char message[256] = {0};
        sprintf(message, "FeResourceManager::Unloading Memory Buffer %d\n", index);
        fn_8011DD8C(message);
        fn_8011DE4C(entry.m_data);
        entry.m_data = 0;
    }
    entry.m_loaded = false;
}

// 0x80119C30
void FeResourceManager::UnloadSprite(int index) {
    SpriteEntry& entry = m_sprites[index];
    entry.m_refCount = 0;
    if (entry.m_sprite) {
        char message[256] = {0};
        sprintf(message, "FeResourceManager::Unloading Sprite \"%s\"\n", entry.m_name.GetBuffer());
        fn_8011DD8C(message);
        fn_80150674(P3dInventory(), sSectionName);
        P3dInventory()->Remove(entry.m_sprite);
        fn_80150754(P3dInventory());
        fn_8015A4C0(entry.m_sprite);
        entry.m_sprite = 0;
    }
    entry.m_loaded = false;
    char unused[0x8]; // TODO: frame space of the original (inline slots, source unknown)
}

// @stripped
void FeResourceManager::UnloadTextBible(int index) {
    TextBibleEntry& entry = m_bibles[index];
    entry.m_refCount = 0;
    if (entry.m_bible) {
        char message[256] = {0};
        sprintf(message, "FeResourceManager::Unloading Text Bible %d\n", index);
        fn_8011DD8C(message);
        delete entry.m_bible;
        entry.m_bible = 0;
    }
    entry.m_loaded = false;
}

// @stripped
void FeResourceManager::UnloadTextStyle(int index) {
    TextStyleEntry& entry = m_styles[index];
    entry.m_refCount = 0;
    if (entry.m_style) {
        char message[256] = {0};
        sprintf(message, "FeResourceManager::Unloading TextStyle %d\n", index);
        fn_8011DD8C(message);
        delete entry.m_style;
        entry.m_style = 0;
    }
    entry.m_loaded = false;
}

// @stripped
void FeResourceManager::UnloadMovieClip(int index) {
    MovieClipEntry& entry = m_clips[index];
    entry.m_refCount = 0;
    if (entry.m_clip) {
        char message[256] = {0};
        sprintf(message, "FeResourceManager::Unloading Movie Clip %d\n", index);
        fn_8011DD8C(message);
        delete entry.m_clip;
        entry.m_clip = 0;
    }
    entry.m_loaded = false;
}

// 0x80119D28
void FeResourceManager::UnloadThreeDModel(int index) {
    ThreeDModelEntry& entry = m_models[index];
    entry.m_refCount = 0;
    if (entry.m_objects.m_unk0) {
        char message[256] = {0};
        sprintf(message, "FeResourceManager::Unloading P3D model %d\n", index);
        fn_8011DD8C(message);
        if (entry.m_objects.m_unk0) {
            fn_8015A4C0(entry.m_objects.m_unk0);
            P3dInventory()->Remove((tEntity*)entry.m_objects.m_unk0);
        }
        if (entry.m_objects.m_unk4) {
            fn_8015A4C0(entry.m_objects.m_unk4);
            P3dInventory()->Remove((tEntity*)entry.m_objects.m_unk4);
        }
        if (entry.m_objects.m_unk8) {
            fn_8015A4C0(entry.m_objects.m_unk8);
            P3dInventory()->Remove((tEntity*)entry.m_objects.m_unk8);
        }
    }
    entry.m_objects.m_unk4 = 0;
    entry.m_objects.m_unk0 = 0;
    entry.m_objects.m_unk8 = 0;
    entry.m_loaded = false;
}

// 0x80119E5C
Scrooby::ResourceManagerCallback* FeResourceManager::GetCallback() {
    return m_callback;
}

// 0x80119E64
int FeResourceManager::FindFont(const FeStringBuffer& name, int size) {
    for (int i = 0; i < m_fonts.GetSize(); i++) {
        if (m_fonts[i].m_name == name && size == m_fonts[i].m_size) {
            return i;
        }
    }
    return -1;
}

// 0x80119EEC
int FeResourceManager::FindMemoryBuffer(const FeStringBuffer& name) {
    for (int i = 0; i < m_buffers.GetSize(); i++) {
        if (m_buffers[i].m_name == name) {
            return i;
        }
    }
    return -1;
}

// 0x80119F5C
int FeResourceManager::FindSprite(const FeStringBuffer& name) {
    for (int i = 0; i < m_sprites.GetSize(); i++) {
        if (m_sprites[i].m_name == name) {
            return i;
        }
    }
    return -1;
}

// 0x80119FCC
int FeResourceManager::FindTextBible(const FeStringBuffer& name) {
    for (int i = 0; i < m_bibles.GetSize(); i++) {
        if (m_bibles[i].m_name == name) {
            return i;
        }
    }
    return -1;
}

// 0x8011A03C
int FeResourceManager::FindTextStyle(const FeStringBuffer& name) {
    for (int i = 0; i < m_styles.GetSize(); i++) {
        if (m_styles[i].m_name == name) {
            return i;
        }
    }
    return -1;
}

// 0x8011A0AC
int FeResourceManager::FindMovieClip(const FeStringBuffer& name) {
    for (int i = 0; i < m_clips.GetSize(); i++) {
        if (m_clips[i].m_name == name) {
            return i;
        }
    }
    return -1;
}

// 0x8011A11C
int FeResourceManager::FindThreeDModel(const FeStringBuffer& name) {
    for (int i = 0; i < m_models.GetSize(); i++) {
        if (m_models[i].m_name == name) {
            return i;
        }
    }
    return -1;
}

// 0x8011A18C
tFont* FeResourceManager::GetFont(int index) {
    return m_fonts[index].m_font;
}

// 0x8011A1A0
char* FeResourceManager::GetMemoryBuffer(int index) {
    return m_buffers[index].m_data;
}

// 0x8011A1B4
tSprite* FeResourceManager::GetSprite(int index) {
    return m_sprites[index].m_sprite;
}

// 0x8011A1C8
FeResourceTextBible* FeResourceManager::GetTextBible(int index) {
    return m_bibles[index].m_bible;
}

// 0x8011A1DC
FeTextStyle* FeResourceManager::GetTextStyle(int index) {
    return m_styles[index].m_style;
}

// 0x8011A1F0
FeResourceManager::ModelObjects* FeResourceManager::GetThreeDModel(int index) {
    return &m_models[index].m_objects;
}

// 0x8011A204
void FeResourceManager::LoadAll(Scrooby::ResourceManagerCallback* callback) {
    int i;
    SetCallback(callback);
    for (i = 0; i < m_fonts.GetSize(); i++) {
        MarkFont(i, callback);
    }
    for (i = 0; i < m_buffers.GetSize(); i++) {
        MarkMemoryBuffer(i, callback);
    }
    for (i = 0; i < m_sprites.GetSize(); i++) {
        MarkSprite(i, callback);
    }
    for (i = 0; i < m_clips.GetSize(); i++) {
        MarkMovieClip(i, callback);
    }
    for (i = 0; i < m_models.GetSize(); i++) {
        MarkThreeDModel(i, callback);
    }
    for (i = 0; i < m_bibles.GetSize(); i++) {
        MarkTextBible(i, callback);
    }
    for (i = 0; i < m_styles.GetSize(); i++) {
        MarkTextStyle(i, callback);
    }
    LoadNext();
}

// 0x8011A354
// Marks the resources of every drawable below parent as wanted.
void FeResourceManager::MarkParent(FeParent* parent, Scrooby::ResourceManagerCallback* callback) {
    SetCallback(callback);
    int count = parent->GetChildCount();
    for (int i = 0; i < count; i++) {
        FeEntity* child = parent->GetChild(i);
        FeParent* childParent = dynamic_cast<FeParent*>(child);
        FeMovie* movie = dynamic_cast<FeMovie*>(child);
        FePolygon* polygon = dynamic_cast<FePolygon*>(child);
        FePure3dObject* object = dynamic_cast<FePure3dObject*>(child);
        FeSprite* sprite = dynamic_cast<FeSprite*>(child);
        FeText* text = dynamic_cast<FeText*>(child);
        if (movie) {
            MarkMovie(movie, callback);
        } else if (polygon) {
        } else if (object) {
            MarkPure3dObject(object, callback);
        } else if (sprite) {
            MarkSprite(sprite, callback);
        } else if (text) {
            MarkText(text, callback);
        } else if (childParent) {
            MarkParent(childParent, callback);
        }
    }
}

// 0x8011A4EC
// NONMATCHING: frame 0x60 smaller than the original's, and the loop index / found flag registers are swapped
void FeResourceManager::OnSpriteLoaded(int size, char* buffer) {
    SpriteEntry& entry = m_sprites[m_loading];
    entry.m_loaded = false;
    int i = strlen(entry.m_name.c_str()) - 1;
    bool found = false;
    while (!found && i > 0) {
        if (*entry.m_name.At(i) == '.') {
            found = true;
        } else {
            i--;
        }
    }
    char extension[256];
    if (found) {
        strcpy(extension, entry.m_name.At(i + 1));
    } else {
        strcpy(extension, "bmp");
    }
    tImageHandler* handler =
        dynamic_cast<tImageHandler*>(P3dLoadManager()->GetHandler(extension));
    handler->AddRef();
    if (handler) {
        handler->SetFullPath(true);
        handler->GetLoadType();
        handler->SetLoadType(2);
    }
    tFileMem* file = new tFileMem(buffer, size, true);
    file->AddRef();
    file->SetFilename(entry.m_name.c_str());
    fn_80150674(P3dInventory(), sSectionName);
    P3dLoadManager()->AsyncLoad(file, sSectionName, &sP3dLoadCallback, 0, lbl_802A4D4C);
    fn_80150754(P3dInventory());
    entry.m_state = STATE_PENDING;
    fn_8015A4C0(file);
}

// 0x8011A6D0
#pragma auto_inline off
void FeResourceManager::OnThreeDModelLoaded(int size, char* buffer) {
    char unused[0x18]; // TODO: frame space of the original (inline slots, source unknown)
    ThreeDModelEntry& entry = m_models[m_loading];
    entry.m_loaded = false;
    tFileMem* fileMem = new tFileMem(buffer, size, true);
    fileMem->AddRef();
    tFile* file = fileMem;
    file->SetFilename("dummy.p3d");
    P3dLoadManager()->Load(file, 0);
    P3dLoadManager()->AsyncLoad(file, 0, 0, 0, 0);
    fn_8015A4C0(file);
    entry.m_state = STATE_PENDING;
}
#pragma auto_inline reset

// 0x8011A7A4
void FeResourceManager::MarkFont(int index, Scrooby::ResourceManagerCallback* callback) {
    FontEntry& entry = m_fonts[index];
    entry.m_loaded = true;
    entry.m_refCount++;
    if (m_loading == -1) {
        m_loading = index;
    }
    SetCallback(callback);
}

// 0x8011A7F8
// NONMATCHING: frame 0x28 smaller than the original's (five more CW inline slots, source unknown); code otherwise identical
// Creates the font from its (loaded) memory buffer, for every wanted font sharing that buffer.
void FeResourceManager::LoadFont(int index) {
    FontEntry& entry = m_fonts[index];
    int count = m_fonts.GetSize();
    if (!entry.m_loaded) {
        entry.m_state = STATE_NEEDED;
        return;
    }
    int buffer = entry.m_buffer;
    MemoryBufferEntry& bufferEntry = m_buffers[buffer];
    char* data = bufferEntry.m_data;
    int size = bufferEntry.m_size;
    if (data == 0) {
        MarkMemoryBuffer(buffer, m_callback);
        return;
    }
    for (int i = 0; i < count; i++) {
        FontEntry& font = m_fonts[i];
        if (font.m_loaded && font.m_buffer == buffer) {
            fn_80150674(P3dInventory(), sSectionName);
            tFont* p3dFont = P3dInventory()->Find<tFont>(font.m_name.c_str());
            if (p3dFont == 0) {
                p3dFont = fn_80104900()->LoadFont(font.m_name.GetBuffer(), data, size, font.m_size);
                P3dInventory()->Store(p3dFont);
            }
            fn_80150754(P3dInventory());
            if (font.m_font) {
                fn_8015A4C0(font.m_font);
            }
            font.m_font = p3dFont;
            font.m_font->AddRef();
            font.m_loaded = false;
            font.m_state = STATE_LOADED;
        }
    }
}

// 0x8011AA04
void FeResourceManager::LoadMemoryBuffer(int index) {
    MemoryBufferEntry& entry = m_buffers[index];
    m_loading = index;
    FeStringBuffer path(m_path);
    path += entry.m_name;
    entry.m_state = STATE_LOADING;
    m_loadType = TYPE_MEMORY_BUFFER;
    m_loader->LoadFile(path.c_str(), this, 0, 0);
    char unused[0x4]; // TODO: frame space of the original (inline slots, source unknown)
}

// 0x8011AAA0
void FeResourceManager::LoadSprite(int index) {
    SpriteEntry& entry = m_sprites[index];
    m_loading = index;
    entry.m_loaded = true;
    FeStringBuffer path(m_path);
    path += entry.m_name;
    entry.m_state = STATE_LOADING;
    m_loadType = TYPE_SPRITE;
    m_loader->LoadFile(path.c_str(), this, 0, 0);
    char unused[0x4]; // TODO: frame space of the original (inline slots, source unknown)
}

// 0x8011AB40
void FeResourceManager::LoadTextBible(int index) {
    char unused[0x4]; // TODO: frame space of the original (inline slots, source unknown)
    TextBibleEntry& entry = m_bibles[index];
    if (!entry.m_loaded) {
        entry.m_state = STATE_LOADED;
        return;
    }
    FeResourceTextBible*& bible = entry.m_bible;
    if (bible == 0) {
        bible = new (lbl_802A4D4C) FeResourceTextBible("NO_NAME", entry.m_name.c_str());
    }
    if (bible->Load() == true) {
        entry.m_loaded = false;
        entry.m_state = STATE_LOADED;
    }
}

// 0x8011ABF0
void FeResourceManager::LoadTextStyle(int index) {
    TextStyleEntry& entry = m_styles[index];
    m_loading = index;
    FeStringBuffer path(m_path);
    path += entry.m_name;
    entry.m_state = STATE_LOADING;
    m_loadType = TYPE_TEXT_STYLE;
    m_loader->LoadFile(path.c_str(), this, 0, 0);
    char unused[0x4]; // TODO: frame space of the original (inline slots, source unknown)
}

// 0x8011AC8C
void FeResourceManager::LoadMovieClip(int index) {
    MovieClipEntry& entry = m_clips[index];
    m_loading = index;
    FeStringBuffer path(m_path);
    path += entry.m_name;
    entry.m_state = STATE_LOADING;
    m_loadType = TYPE_MOVIE_CLIP;
    m_loader->LoadFile(path.c_str(), this, 0, 0);
    char unused[0x4]; // TODO: frame space of the original (inline slots, source unknown)
}

// 0x8011AD28
void FeResourceManager::LoadThreeDModel(int index) {
    ThreeDModelEntry& entry = m_models[index];
    m_loading = index;
    FeStringBuffer path(m_path);
    path += entry.m_name;
    entry.m_state = STATE_LOADING;
    m_loadType = TYPE_3D_MODEL;
    m_loader->LoadFile(path.c_str(), this, 0, 0);
    char unused[0x4]; // TODO: frame space of the original (inline slots, source unknown)
}

// 0x8011ADC4
void FeResourceManager::MarkMemoryBuffer(int index, Scrooby::ResourceManagerCallback* callback) {
    MemoryBufferEntry& entry = m_buffers[index];
    entry.m_loaded = true;
    entry.m_refCount++;
    if (m_loading == -1) {
        m_loading = index;
    }
    SetCallback(callback);
}

// 0x8011AE18
void FeResourceManager::LoadProject(Scrooby::Project* project,
                                    Scrooby::ResourceManagerCallback* callback) {
    SetCallback(callback);
    FeProject* feProject = dynamic_cast<FeProject*>(project);
    int count = feProject->GetChildCount();
    for (int i = 0; i < count; i++) {
        FeScreen* screen = dynamic_cast<FeScreen*>(feProject->GetChild(i));
        MarkParent(screen, callback);
    }
    LoadNext();
}

// 0x8011AECC
void FeResourceManager::MarkSprite(FeSprite* sprite, Scrooby::ResourceManagerCallback* callback) {
    int count = sprite->GetChildCount();
    for (int i = 0; i < count; i++) {
        MarkSprite(dynamic_cast<FeResourceEntry*>(sprite->GetChild(i))->m_resource, callback);
    }
}

// 0x8011AF4C
void FeResourceManager::MarkSprite(int index, Scrooby::ResourceManagerCallback* callback) {
    SpriteEntry& entry = m_sprites[index];
    entry.m_loaded = true;
    entry.m_refCount++;
    if (m_loading == -1) {
        m_loading = index;
    }
    SetCallback(callback);
}

// 0x8011AFA0
void FeResourceManager::MarkText(FeText* text, Scrooby::ResourceManagerCallback* callback) {
    MarkTextStyle(text->GetTextStyle(), callback);
    int count = text->FeParent::GetChildCount();
    for (int i = 0; i < count; i++) {
        FeTextChildTextBibleString* string =
            dynamic_cast<FeTextChildTextBibleString*>(text->FeParent::GetChild(i));
        if (string) {
            MarkTextBible(string->GetTextBible(), callback);
        }
    }
}

// 0x8011B050
void FeResourceManager::MarkTextBible(int index, Scrooby::ResourceManagerCallback* callback) {
    TextBibleEntry& entry = m_bibles[index];
    entry.m_loaded = true;
    entry.m_refCount++;
    if (m_loading == -1) {
        m_loading = index;
    }
    SetCallback(callback);
}

// 0x8011B0A4
// NONMATCHING: frame smaller than the original's (CW frame slots of inline calls the original source had; source unknown); code otherwise identical
void FeResourceManager::MarkTextStyle(int index, Scrooby::ResourceManagerCallback* callback) {
    TextStyleEntry& entry = m_styles[index];
    entry.m_loaded = true;
    entry.m_refCount++;
    if (entry.m_style) {
        MarkFont(entry.m_style->GetFont(), callback);
    } else {
        entry.m_pendingFonts++;
    }
    if (m_loading == -1) {
        m_loading = index;
    }
    SetCallback(callback);
}

// 0x8011B168
void FeResourceManager::MarkMovie(FeMovie* movie, Scrooby::ResourceManagerCallback* callback) {
}

// 0x8011B16C
void FeResourceManager::MarkMovieClip(int index, Scrooby::ResourceManagerCallback* callback) {
    MovieClipEntry& entry = m_clips[index];
    entry.m_loaded = true;
    entry.m_refCount++;
    if (m_loading == -1) {
        m_loading = index;
    }
    SetCallback(callback);
}

// 0x8011B1C0
void FeResourceManager::MarkPure3dObject(FePure3dObject* object,
                                         Scrooby::ResourceManagerCallback* callback) {
    MarkThreeDModel(
        dynamic_cast<FeResourceEntry*>(object->FeParent::GetChild(0))->m_resource, callback);
}

// 0x8011B21C
// NONMATCHING: frame smaller than the original's (CW frame slots of inline calls the original source had; source unknown); code otherwise identical
// A sprite that is already in the Pure3D inventory needs no loading.
bool FeResourceManager::FindSpriteInInventory(int index) {
    SpriteEntry& entry = m_sprites[index];
    entry.m_loaded = false;
    FeStringBuffer& name = entry.m_name;
    fn_80150674(P3dInventory(), sSectionName);
    tSprite* sprite = p3dFind<tSprite>(name.c_str());
    fn_80150754(P3dInventory());
    if (sprite) {
        entry.m_sprite = sprite;
        entry.m_sprite->AddRef();
        entry.m_state = STATE_LOADED;
        return true;
    }
    return false;
}

// 0x8011B310
void FeResourceManager::MarkThreeDModel(int index, Scrooby::ResourceManagerCallback* callback) {
    ThreeDModelEntry& entry = m_models[index];
    entry.m_loaded = true;
    entry.m_refCount++;
    if (m_loading == -1) {
        m_loading = index;
    }
}

// 0x8011B344
// NONMATCHING: register allocation (this/size/buffer get r28-r30 instead of r29-r31, the text
// style entry r31 instead of r27).
void FeResourceManager::OnLoadComplete(int size, char* buffer) {
    char unused[0x60]; // frame space of the original (debug message buffer?)
    int i;
    int type = m_loadType;
    if (m_loadCallback) {
        m_loadCallback(true);
    }
    switch (type) {
    case TYPE_FONT:
        fn_8011DE4C(buffer);
        break;
    case TYPE_MEMORY_BUFFER: {
        MemoryBufferEntry& entry = m_buffers.m_data[m_loading];
        entry.m_loaded = false;
        entry.m_data = buffer;
        entry.m_size = size;
        entry.m_state = STATE_LOADED;
        break;
    }
    case TYPE_SPRITE:
        OnSpriteLoaded(size, buffer);
        break;
    case TYPE_MOVIE_CLIP: {
        MovieClipEntry& entry = m_clips.m_data[m_loading];
        entry.m_loaded = false;
        entry.m_state = STATE_LOADED;
        fn_8011DE4C(buffer);
        break;
    }
    case TYPE_3D_MODEL:
        OnThreeDModelLoaded(size, buffer);
        break;
    case TYPE_TEXT_BIBLE:
        m_bibles[m_loading].m_loaded = false;
        fn_8011DE4C(buffer);
        break;
    case TYPE_TEXT_STYLE: {
        TextStyleEntry& entry = m_styles.m_data[m_loading];
        entry.m_loaded = false;
        FeTextStyle* style = new (lbl_802A4D4C) FeTextStyle(buffer, size);
        for (i = 0; i < entry.m_pendingFonts; i++) {
            MarkFont(style->GetFont(), 0);
        }
        entry.m_pendingFonts = 0;
        entry.m_style = style;
        entry.m_state = STATE_LOADED;
        fn_8011DE4C(buffer);
        break;
    }
    }
    m_loadType = TYPE_NONE;
    LoadNext();
    if (m_loadCallback) {
        m_loadCallback(false);
    }
}

// 0x8011B540
void FeResourceManager::Update() {
    fn_8011DBC4(m_loader);
}

// 0x8011B564
void FeResourceManager::Release() {
    m_refCount--;
    if (m_refCount == 0) {
        delete this;
    }
}

// 0x8011B5B4
void FeResourceManager::SetCallback(Scrooby::ResourceManagerCallback* callback) {
    if (callback) {
        m_callback = callback;
    }
}

// 0x8011B5C4
void FeResourceManager::SetLanguage(int language) {
    for (int i = 0; i < m_bibles.GetSize(); i++) {
        FeResourceTextBible* bible = GetTextBible(i);
        bible->SetLanguage(language);
        bible->Load();
    }
}

// 0x8011B630
void FeResourceManager::SetPath(const char* path) {
    if (m_path) {
        delete[] m_path;
        m_path = 0;
    }
    m_path = (char*)fn_8011DE6C(lbl_802A4D48, strlen(path) + 1);
    strcpy(m_path, path);
}

// 0x8011B69C
void FeResourceManager::SetUnloadPolicy(int type, int policy) {
    switch (type) {
    case TYPE_FONT:
        m_fontPolicy = policy;
        break;
    case TYPE_MEMORY_BUFFER:
        m_bufferPolicy = policy;
        break;
    case TYPE_SPRITE:
        m_spritePolicy = policy;
        break;
    case TYPE_MOVIE_CLIP:
        m_clipPolicy = policy;
        break;
    case TYPE_3D_MODEL:
        m_modelPolicy = policy;
        break;
    case TYPE_TEXT_BIBLE:
        m_biblePolicy = policy;
        break;
    case TYPE_TEXT_STYLE:
        m_stylePolicy = policy;
        break;
    case TYPE_NONE:
        break;
    }
}

// 0x8011B6F4
// NONMATCHING: frame 0x60 smaller than the original's and register allocation differs (this/.data/.rodata bases)
void FeResourceManager::UnloadAll() {
    for (int i = 0; i < m_fonts.GetSize(); i++) {
        UnloadFont(i);
    }
    for (int i = 0; i < m_buffers.GetSize(); i++) {
        UnloadMemoryBuffer(i);
    }
    for (int i = 0; i < m_sprites.GetSize(); i++) {
        UnloadSprite(i);
    }
    for (int i = 0; i < m_clips.GetSize(); i++) {
        UnloadMovieClip(i);
    }
    for (int i = 0; i < m_models.GetSize(); i++) {
        UnloadThreeDModel(i);
    }
    for (int i = 0; i < m_bibles.GetSize(); i++) {
        UnloadTextBible(i);
    }
    for (int i = 0; i < m_styles.GetSize(); i++) {
        UnloadTextStyle(i);
    }
}

// @stripped
void FeResourceManager::ReleaseFont(int index) {
    FontEntry& entry = m_fonts[index];
    entry.m_refCount--;
    if (entry.m_refCount < 0) {
        entry.m_refCount = 0;
    }
    if (entry.m_refCount == 0 && m_fontPolicy == 1) {
        UnloadFont(index);
    }
}

// @stripped
void FeResourceManager::ReleaseSprite(int index) {
    SpriteEntry& entry = m_sprites[index];
    entry.m_refCount--;
    if (entry.m_refCount < 0) {
        entry.m_refCount = 0;
    }
    if (entry.m_refCount == 0 && m_spritePolicy == 1) {
        UnloadSprite(index);
    }
}

// 0x8011BB48
void FeResourceManager::UnmarkParent(FeParent* parent) {
    if (parent) {
        int count = parent->GetChildCount();
        for (int i = 0; i < count; i++) {
            FeEntity* child = parent->GetChild(i);
            FeParent* childParent = dynamic_cast<FeParent*>(child);
            FeMovie* movie = dynamic_cast<FeMovie*>(child);
            FePolygon* polygon = dynamic_cast<FePolygon*>(child);
            FePure3dObject* object = dynamic_cast<FePure3dObject*>(child);
            FeSprite* sprite = dynamic_cast<FeSprite*>(child);
            FeText* text = dynamic_cast<FeText*>(child);
            if (movie) {
                UnmarkMovie(movie);
            } else if (polygon) {
            } else if (object) {
                UnmarkPure3dObject(object);
            } else if (sprite) {
                UnmarkSprite(sprite);
            } else if (text) {
                UnmarkText(text);
            } else if (childParent) {
                UnmarkParent(childParent);
            }
        }
    }
}

// 0x8011BCC4
void FeResourceManager::UnmarkMovie(FeMovie* movie) {
}

// 0x8011BCC8
void FeResourceManager::UnmarkSprite(FeSprite* sprite) {
    int count = sprite->GetChildCount();
    for (int i = 0; i < count; i++) {
        ReleaseSprite(dynamic_cast<FeResourceEntry*>(sprite->GetChild(i))->m_resource);
    }
}

// 0x8011BD84
void FeResourceManager::UnmarkText(FeText* text) {
    ReleaseTextStyle(text->GetTextStyle());
    int count = text->FeParent::GetChildCount();
    for (int i = 0; i < count; i++) {
        FeTextChildTextBibleString* string =
            dynamic_cast<FeTextChildTextBibleString*>(text->FeParent::GetChild(i));
        if (string) {
            ReleaseTextBible(string->GetTextBible());
        }
    }
}

// 0x8011BE28
void FeResourceManager::ReleaseTextBible(int index) {
    TextBibleEntry& entry = m_bibles[index];
    entry.m_refCount--;
    if (entry.m_refCount < 0) {
        entry.m_refCount = 0;
    }
    if (entry.m_refCount == 0 && m_biblePolicy == 1) {
        UnloadTextBible(index);
    }
}

// 0x8011BF28
void FeResourceManager::ReleaseTextStyle(int index) {
    TextStyleEntry& entry = m_styles[index];
    entry.m_refCount--;
    if (entry.m_style) {
        ReleaseFont(entry.m_style->GetFont());
    }
    if (entry.m_refCount < 0) {
        entry.m_refCount = 0;
    }
    if (entry.m_refCount == 0 && m_stylePolicy == 1) {
        UnloadTextStyle(index);
    }
}

// 0x8011C07C
void FeResourceManager::UnloadProject(Scrooby::Project* project) {
    FeProject* feProject = dynamic_cast<FeProject*>(project);
    int count = feProject->GetChildCount();
    for (int i = 0; i < count; i++) {
        FeScreen* screen = dynamic_cast<FeScreen*>(feProject->GetChild(i));
        UnmarkParent(screen);
    }
    UnloadAll();
    m_fonts.Clear();
    m_buffers.Clear();
    m_sprites.Clear();
    m_bibles.Clear();
    m_styles.Clear();
    m_clips.Clear();
    m_models.Clear();
}

// 0x8011C1E4
void FeResourceManager::UnmarkPure3dObject(FePure3dObject* object) {
    char unused[0x4]; // TODO: frame space of the original (inline slots, source unknown)
    ReleaseThreeDModel(
        dynamic_cast<FeResourceEntry*>(object->FeParent::GetChild(0))->m_resource);
}

// 0x8011C238
void FeResourceManager::ReleaseThreeDModel(int index) {
    ThreeDModelEntry& entry = m_models[index];
    entry.m_refCount--;
    if (entry.m_refCount < 0) {
        entry.m_refCount = 0;
    }
    if (entry.m_refCount == 0 && m_modelPolicy == 1) {
        UnloadThreeDModel(index);
    }
}

// 0x8011C29C
void FeResourceManager::SetLoadCallback(void (*callback)(bool)) {
    m_loadCallback = callback;
}

// @rename 0x8011C2A4 Cast__25tSafeEntityCaster<5tFont>FP7tEntity

// (merged from game/P3dLoadCallback.cpp)
// @rename 0x8011C2D8 __sinit_FeResourceManager_cpp
// (merged from game/P3dLoadCallback_2.cpp)
// @rename 0x8011C2E8 Done__15P3dLoadCallbackFi

// Adjustor thunks at the end of the TU (were at the start of the provisional AsyncFileLoader unit)
// @rename 0x8011C330 @4@OnLoadComplete__17FeResourceManagerFiPc
// @rename 0x8011C338 @8@UnloadProject__17FeResourceManagerFPQ27Scrooby7Project
// @rename 0x8011C340 @8@LoadProject__17FeResourceManagerFPQ27Scrooby7ProjectPQ27Scrooby23ResourceManagerCallback
// @rename 0x8011C348 @8@LoadAll__17FeResourceManagerFPQ27Scrooby23ResourceManagerCallback
