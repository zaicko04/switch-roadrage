#ifndef SCROOBY_FERESOURCETEXTBIBLE_H
#define SCROOBY_FERESOURCETEXTBIBLE_H

// FeResourceTextBible: a Scrooby text bible, one string table per language (10 languages). Each
// language's table is loaded from the memory buffer "<name><suffix>" registered with the resource
// manager; GetString(key) looks a key up in the table of the current language.
// TU src/scrooby/FeResourceTextBible.cpp: .text 0x801142A0-0x8011492C (FeResourceTextBible
// 0x801142A0-0x801147B4, then lPath),
// .data 0x8024A258-0x8024A2C8, .sdata 0x802A49B8-0x802A49E8 (vtables __vt__19FeResourceTextBible
// 0x8024A2AC, __vt__5lPath 0x8024A2B8).
// Layout: vptr 0x0, m_handles 0x4, m_tables 0x2C (10 x 0x18), m_name 0x11C, m_language 0x21C,
// m_unk220 0x220; size 0x224.

#include "scrooby/FeAllocatesMemory.h"
#include "scrooby/FeString.h"

// FeTextBibleTable: one language's string table (real name unknown), a loaded "XLAT" memory
// buffer: header { "XLAT", u32 4, u32 count } followed by count sorted { u32 hash, u32 offset }
// entries; the u32s are read byte by byte (little endian). TU src/scrooby/FeTextBibleTable.cpp:
// .text 0x8011513C-0x80115628, .data 0x8024A318-0x8024A348,
// .sdata 0x802A4A00-0x802A4A10, .rodata 0x80200690 (the language letters).
class FeTextBibleTable {
public:
    struct Entry {
        unsigned int m_hash;   // 0x0
        unsigned int m_offset; // 0x4 (of the string, from the buffer start)
    };

    static void fn_8011513C();           // 0x8011513C (empty; called from ~FeResourceTextBible)
    unsigned int Find(const char* key);  // 0x80115140 (hash of a key)
    bool IsLoaded();                     // 0x801151AC
    const char* GetSuffix();             // 0x801151D4 (file-name suffix of the language)
    int SetBuffer(void* buffer);         // 0x801151F4 (check the magic, byte-swap the buffer)
    void SetLanguage(int language);      // 0x80115290
    FeString GetString(unsigned int hash); // 0x80115298
    void Swap();                         // 0x80115448
    FeTextBibleTable();                  // 0x801155B8
    ~FeTextBibleTable();                 // 0x801155E8

    int m_language;                // 0x0
    unsigned char* m_buffers[4];   // 0x4
    unsigned char m_current;       // 0x14 (buffer searched first)
    bool m_swapped;                // 0x15
};

class FeResourceTextBible : public FeAllocatesMemory {
public:
    FeResourceTextBible(const char* unused, const char* name); // 0x801142A0 ("NO_NAME", file name)
    virtual ~FeResourceTextBible();                     // 0x801143A0

    void AddBuffer(const char* fileName, int language); // 0x8011440C (register "<name><suffix>")
    bool Load();                                        // 0x8011446C (current language's table)
    FeString GetString(const char* key);                // 0x80114504
    FeString GetString(unsigned int hash);              // 0x80114580
    void SetName(const char* name);                     // 0x801146F8
    void SetLanguage(int language);                     // 0x8011471C

    int m_handles[10];              // 0x4 (resource-manager memory buffer handles)
    FeTextBibleTable m_tables[10];  // 0x2C
    char m_name[0x100];             // 0x11C
    int m_language;                 // 0x21C
    int m_unk220;                   // 0x220
};

// lPath: splits a file path into directory, name and extension.
class lPath {
public:
    lPath(const char* path); // 0x801147B4

    char m_dir[0x103];  // 0x0 (with the trailing separator)
    char m_name[0x100]; // 0x103
    char m_ext[0x100];  // 0x203
    char m_path[0x400]; // 0x303

    virtual ~lPath(); // 0x801148E0 (vptr 0x704)
};

#endif
