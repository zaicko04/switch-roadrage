#ifndef SCROOBY_FERESOURCEMANAGER_H
#define SCROOBY_FERESOURCEMANAGER_H

// FeResourceManager: Scrooby's resource manager (fonts, memory buffers, sprites, text bibles,
// text styles, movie clips and 3D models), one rVector of entries per kind.
// TU .text 0x8011753C-0x8011C350 (provisional units scrooby/FeResourceManager.cpp, then the
// __sinit 0x8011C2D8, the inline P3dLoadCallback 0x8011C2E8 and the adjustor thunks
// 0x8011C330-0x8011C350), .data 0x8024A6C8-0x8024B328.
// vtables: main 0x8024AF54 { AddRef, Release }, @4 0x8024AF64, @8 0x8024AF70.

#include "scrooby/FeAllocatesMemory.h"
#include "scrooby/Project.h"
#include "scrooby/FeStringBuffer.h"
#include "scrooby/AsyncFileLoader.h"
#include "scrooby/rVector.h"

// 0x8011DBC4 AsyncFileLoader::LoadCementLibrary, called by FeResourceManager::Update without a
// file name (r4 is not set); kept as a plain call for that reason.
extern "C" void fn_8011DBC4(AsyncFileLoader* loader);

// TODO(header): Scrooby::ResourceManager (interface, vtable 0x8024B2F8: three pure slots, no dtor)
namespace Scrooby {
class ResourceManager {
public:
    virtual void LoadAll(ResourceManagerCallback* callback) = 0;
    virtual void LoadProject(Project* project, ResourceManagerCallback* callback) = 0;
    virtual void UnloadProject(Project* project) = 0;
};
} // namespace Scrooby
// end TODO(header)

class FeTextStyle;
class FeMovieClip;
class FeResourceTextBible;
class FeParent;
class FeMovie;
class FeSprite;
class FeText;
class FePure3dObject;
class tFont;
class tSprite;
class tRefCounted;

class FeResourceManager : public IRefCount,
                          public AsyncFileLoaderCallback,
                          public Scrooby::ResourceManager,
                          public FeAllocatesMemory {
public:
    // Resource kinds: the load type of the pending AsyncFileLoader read (m_loadType) and the
    // index of SetUnloadPolicy.
    enum Type {
        TYPE_FONT,
        TYPE_MEMORY_BUFFER,
        TYPE_SPRITE,
        TYPE_TEXT_BIBLE,
        TYPE_TEXT_STYLE,
        TYPE_MOVIE_CLIP,
        TYPE_3D_MODEL,
        TYPE_NONE
    };
    // Entry load states
    enum State { STATE_NONE, STATE_NEEDED, STATE_LOADING, STATE_PENDING, STATE_LOADED };

    // vtable 0x8024B128 { dtor 0x801183AC }, size 0x20
    class ResourceManagerEntryBase {
    public:
        FeStringBuffer m_name; // 0x0
        bool m_loaded;   // 0x10 (wanted; cleared once loaded)
        int m_refCount;  // 0x14
        int m_state;     // 0x18

        ResourceManagerEntryBase() : m_loaded(false), m_refCount(0), m_state(STATE_NEEDED) {
            m_name = "";
        }
        virtual ~ResourceManagerEntryBase() {}
        ResourceManagerEntryBase& operator=(const ResourceManagerEntryBase& other) {
            if (this == &other) {
                return *this;
            }
            m_name = other.m_name;
            m_loaded = other.m_loaded;
            m_refCount = other.m_refCount;
            m_state = other.m_state;
            return *this;
        }
        int GetState() { return m_state; }
    };
    // vtable 0x8024AFF0, size 0x2C
    class FontEntry : public ResourceManagerEntryBase {
    public:
        FontEntry() : m_size(0), m_buffer(0), m_font(0) {}
        virtual ~FontEntry() {}
        FontEntry& operator=(const FontEntry& other) {
            if (this != &other) {
                ResourceManagerEntryBase::operator=(other);
                m_size = other.m_size;
                m_buffer = other.m_buffer;
                m_font = other.m_font;
            }
            return *this;
        }
        int m_size;    // 0x20 point size
        int m_buffer;  // 0x24 index into m_buffers
        tFont* m_font; // 0x28
    };
    // vtable 0x8024B030, size 0x28
    class MemoryBufferEntry : public ResourceManagerEntryBase {
    public:
        MemoryBufferEntry() : m_data(0), m_size(0) {}
        virtual ~MemoryBufferEntry() {}
        MemoryBufferEntry& operator=(const MemoryBufferEntry& other) {
            if (this != &other) {
                ResourceManagerEntryBase::operator=(other);
                m_data = other.m_data;
                m_size = other.m_size;
            }
            return *this;
        }
        char* m_data; // 0x20
        int m_size;   // 0x24
    };
    // vtable 0x8024B068, size 0x24
    class SpriteEntry : public ResourceManagerEntryBase {
    public:
        SpriteEntry() : m_sprite(0) {}
        virtual ~SpriteEntry() {}
        SpriteEntry& operator=(const SpriteEntry& other) {
            if (this != &other) {
                ResourceManagerEntryBase::operator=(other);
                m_sprite = other.m_sprite;
            }
            return *this;
        }
        tSprite* m_sprite; // 0x20
    };
    // vtable 0x8024B0A4, size 0x24
    class TextBibleEntry : public ResourceManagerEntryBase {
    public:
        TextBibleEntry() : m_bible(0) {}
        virtual ~TextBibleEntry() {}
        TextBibleEntry& operator=(const TextBibleEntry& other) {
            if (this != &other) {
                ResourceManagerEntryBase::operator=(other);
                m_bible = other.m_bible;
            }
            return *this;
        }
        FeResourceTextBible* m_bible; // 0x20
    };
    // vtable 0x8024B0E0, size 0x28
    class TextStyleEntry : public ResourceManagerEntryBase {
    public:
        TextStyleEntry() : m_style(0), m_pendingFonts(0) {}
        virtual ~TextStyleEntry() {}
        TextStyleEntry& operator=(const TextStyleEntry& other) {
            if (this != &other) {
                ResourceManagerEntryBase::operator=(other);
                m_style = other.m_style;
            }
            return *this;
        }
        FeTextStyle* m_style; // 0x20
        int m_pendingFonts;   // 0x24 marks to pass on to the style's font once it is loaded
    };
    // vtable 0x8024B11C, size 0x24
    class MovieClipEntry : public ResourceManagerEntryBase {
    public:
        MovieClipEntry() : m_clip(0) {}
        virtual ~MovieClipEntry() {}
        MovieClipEntry& operator=(const MovieClipEntry& other) {
            if (this != &other) {
                ResourceManagerEntryBase::operator=(other);
                m_clip = other.m_clip;
            }
            return *this;
        }
        int GetState() {
            if (m_clip == 0) {
                return m_loaded == true ? STATE_LOADING : STATE_NEEDED;
            }
            return STATE_LOADED;
        }
        FeMovieClip* m_clip; // 0x20
    };
    // The Pure3D objects of a 3D model (zeroed by the out-of-line weak 0x80117528).
    struct ModelObjects {
        ModelObjects();
        tRefCounted* m_unk0; // 0x0
        tRefCounted* m_unk4; // 0x4
        tRefCounted* m_unk8; // 0x8
    };
    // vtable 0x8024B164, size 0x6C
    class ThreeDModelEntry : public ResourceManagerEntryBase {
    public:
        ThreeDModelEntry() : m_unk20(""), m_unk30(""), m_unk40(""), m_unk50("") {}
        virtual ~ThreeDModelEntry() {}
        ThreeDModelEntry& operator=(const ThreeDModelEntry& other) {
            if (this != &other) {
                ResourceManagerEntryBase::operator=(other);
                m_unk20 = other.m_unk20;
                m_unk30 = other.m_unk30;
                m_unk40 = other.m_unk40;
                m_unk50 = other.m_unk50;
                m_objects = other.m_objects;
            }
            return *this;
        }
        FeStringBuffer m_unk20;       // 0x20
        FeStringBuffer m_unk30;       // 0x30
        FeStringBuffer m_unk40;       // 0x40
        FeStringBuffer m_unk50;       // 0x50
        ModelObjects m_objects; // 0x60
    };

    FeResourceManager();
    virtual void AddRef();
    virtual void Release();
    virtual ~FeResourceManager();
    virtual void LoadAll(Scrooby::ResourceManagerCallback* callback);
    virtual void LoadProject(Scrooby::Project* project, Scrooby::ResourceManagerCallback* callback);
    virtual void UnloadProject(Scrooby::Project* project);
    virtual void OnLoadComplete(int size, char* buffer);

    int AddFont(const FeStringBuffer& name, int size);  // 0x80117FA0
    int AddMemoryBuffer(const FeStringBuffer& name);    // 0x80118408
    int AddSprite(const FeStringBuffer& name);          // 0x80118708
    int AddTextBible(const FeStringBuffer& name);       // 0x801189E8
    int AddTextStyle(const FeStringBuffer& name);       // 0x80118D6C
    int AddMovieClip(const FeStringBuffer& name);       // 0x80119054
    int AddThreeDModel(const FeStringBuffer& name, const FeStringBuffer& unk20, const FeStringBuffer& unk50,
                       const FeStringBuffer& unk30, const FeStringBuffer& unk40); // 0x80119334
    void LoadNext();                              // 0x801197D0
    void UnloadFont(int index);                   // 0x80119B88
    void UnloadMemoryBuffer(int index);           // stripped
    void UnloadSprite(int index);                 // 0x80119C30
    void UnloadTextBible(int index);              // stripped
    void UnloadTextStyle(int index);              // stripped
    void UnloadMovieClip(int index);              // stripped
    void UnloadThreeDModel(int index);            // 0x80119D28
    Scrooby::ResourceManagerCallback* GetCallback(); // 0x80119E5C
    int FindFont(const FeStringBuffer& name, int size); // 0x80119E64
    int FindMemoryBuffer(const FeStringBuffer& name);   // 0x80119EEC
    int FindSprite(const FeStringBuffer& name);         // 0x80119F5C
    int FindTextBible(const FeStringBuffer& name);      // 0x80119FCC
    int FindTextStyle(const FeStringBuffer& name);      // 0x8011A03C
    int FindMovieClip(const FeStringBuffer& name);      // 0x8011A0AC
    int FindThreeDModel(const FeStringBuffer& name);    // 0x8011A11C
    tFont* GetFont(int index);                    // 0x8011A18C
    char* GetMemoryBuffer(int index);             // 0x8011A1A0
    tSprite* GetSprite(int index);                // 0x8011A1B4
    FeResourceTextBible* GetTextBible(int index); // 0x8011A1C8
    FeTextStyle* GetTextStyle(int index);         // 0x8011A1DC
    ModelObjects* GetThreeDModel(int index);      // 0x8011A1F0
    void MarkParent(FeParent* parent, Scrooby::ResourceManagerCallback* callback); // 0x8011A354
    void OnSpriteLoaded(int size, char* buffer);  // 0x8011A4EC
    void OnThreeDModelLoaded(int size, char* buffer); // 0x8011A6D0
    void MarkFont(int index, Scrooby::ResourceManagerCallback* callback); // 0x8011A7A4
    void LoadFont(int index);                     // 0x8011A7F8
    void LoadMemoryBuffer(int index);             // 0x8011AA04
    void LoadSprite(int index);                   // 0x8011AAA0
    void LoadTextBible(int index);                // 0x8011AB40
    void LoadTextStyle(int index);                // 0x8011ABF0
    void LoadMovieClip(int index);                // 0x8011AC8C
    void LoadThreeDModel(int index);              // 0x8011AD28
    void MarkMemoryBuffer(int index, Scrooby::ResourceManagerCallback* callback); // 0x8011ADC4
    void MarkSprite(FeSprite* sprite, Scrooby::ResourceManagerCallback* callback); // 0x8011AECC
    void MarkSprite(int index, Scrooby::ResourceManagerCallback* callback); // 0x8011AF4C
    void MarkText(FeText* text, Scrooby::ResourceManagerCallback* callback); // 0x8011AFA0
    void MarkTextBible(int index, Scrooby::ResourceManagerCallback* callback); // 0x8011B050
    void MarkTextStyle(int index, Scrooby::ResourceManagerCallback* callback); // 0x8011B0A4
    void MarkMovie(FeMovie* movie, Scrooby::ResourceManagerCallback* callback); // 0x8011B168
    void MarkMovieClip(int index, Scrooby::ResourceManagerCallback* callback); // 0x8011B16C
    void MarkPure3dObject(FePure3dObject* object, Scrooby::ResourceManagerCallback* callback); // 0x8011B1C0
    bool FindSpriteInInventory(int index);        // 0x8011B21C
    void MarkThreeDModel(int index, Scrooby::ResourceManagerCallback* callback); // 0x8011B310
    void Update();                                // 0x8011B540
    void SetCallback(Scrooby::ResourceManagerCallback* callback); // 0x8011B5B4
    void SetLanguage(int language);               // 0x8011B5C4
    void SetPath(const char* path);               // 0x8011B630
    void SetUnloadPolicy(int type, int policy);   // 0x8011B69C
    void UnloadAll();                             // 0x8011B6F4
    void ReleaseFont(int index);                  // stripped
    void ReleaseSprite(int index);                // stripped
    void UnmarkParent(FeParent* parent);          // 0x8011BB48
    void UnmarkMovie(FeMovie* movie);             // 0x8011BCC4
    void UnmarkSprite(FeSprite* sprite);          // 0x8011BCC8
    void UnmarkText(FeText* text);                // 0x8011BD84
    void ReleaseTextBible(int index);             // 0x8011BE28
    void ReleaseTextStyle(int index);             // 0x8011BF28
    void UnmarkPure3dObject(FePure3dObject* object); // 0x8011C1E4
    void ReleaseThreeDModel(int index);           // 0x8011C238
    void SetLoadCallback(void (*callback)(bool)); // 0x8011C29C

    Scrooby::ResourceManagerCallback* m_callback; // 0xC
    int m_loading;                        // 0x10 entry being loaded, -1 = idle
    int m_loadType;                       // 0x14 Type of the pending file read
    AsyncFileLoader* m_loader;            // 0x18
    int m_refCount;                       // 0x1C
    rVector<FontEntry> m_fonts;           // 0x20
    rVector<MemoryBufferEntry> m_buffers; // 0x34
    rVector<SpriteEntry> m_sprites;       // 0x48
    rVector<TextBibleEntry> m_bibles;     // 0x5C
    rVector<TextStyleEntry> m_styles;     // 0x70
    rVector<MovieClipEntry> m_clips;      // 0x84
    rVector<ThreeDModelEntry> m_models;   // 0x98
    int m_fontPolicy;                     // 0xAC 1 = unload when no longer used
    int m_bufferPolicy;                   // 0xB0
    int m_spritePolicy;                   // 0xB4
    int m_biblePolicy;                    // 0xB8
    int m_stylePolicy;                    // 0xBC
    int m_clipPolicy;                     // 0xC0
    int m_modelPolicy;                    // 0xC4
    char* m_path;                         // 0xC8
    void (*m_loadCallback)(bool);         // 0xCC
};

#endif
