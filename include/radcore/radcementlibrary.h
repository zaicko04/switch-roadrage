#ifndef RADCORE_RADCEMENTLIBRARY_H
#define RADCORE_RADCEMENTLIBRARY_H

// radcore cement libraries: a "RADCORE CEMENT LIBRARY" archive opened on a drive; files are looked
// up by a case-folded name hash in its sorted entry table. radCementLibraryList is the drive's list
// of registered libraries, kept sorted by search priority.
// TU (radcore cementlibrary.cpp): .text 0x801D9260-0x801DA12C (src/radcore/radCementLibrary.cpp),
// split over the radRemoteDrive / radCementLibraryList / radCementLibrary provisional units.
// Slot names are inferred from use.

#include "radcore/radobject.hpp" // radObject, radRefCount, radMemoryAllocator, IRefCount
#include "radcore/raddebug.h"   // fn_801D038C (debug print)
#include "radcore/raddispatch.h" // IRadDispatchCallback
#include "radcore/raddrive.h"     // radDrive, radFile, IRadFile

extern "C" void* fn_801D15B8(radMemoryAllocator allocator, unsigned int size,
                             unsigned int alignment);           // radMemoryAllocAligned
extern "C" void fn_801D1654(radMemoryAllocator allocator, void* p); // radMemoryFreeAligned
extern "C" void fn_801DA94C();                                     // radFileService

class radDrive;
class radCementLibrary;


class IRadCementLibraryCompletionCallback : public IRefCount {
public:
    virtual void OnCementLibraryLoaded(void* userData) = 0; // 0x10
};

class IRadCementLibrary : public IRefCount {
public:
    virtual int GetSearchPriority() = 0;                // 0x10
    virtual void SetSearchPriority(int priority) = 0;   // 0x14
    virtual void Cancel() = 0;                          // 0x18
    virtual void SetCompletionCallback(IRadCementLibraryCompletionCallback* callback,
                                       void* userData) = 0; // 0x1C
    virtual bool CheckForCompletion() = 0;              // 0x20
    virtual void WaitForCompletion() = 0;               // 0x24
    virtual int GetLastError() = 0;                     // 0x28
    virtual bool IsLoaded() = 0;                        // 0x2C
};


// Library file header (0x30 bytes at offset 0).
struct radCementLibraryHeader {
    char m_tag[0x20];            // 0x00 "RADCORE CEMENT LIBRARY"
    unsigned char m_versionMajor; // 0x20 (1)
    unsigned char m_versionMinor; // 0x21 (2)
    unsigned char m_unk22;
    unsigned char m_unk23;       // 0x23 (must be non-zero)
    unsigned int m_unk24;
    unsigned int m_unk28;
    unsigned int m_tableOffset;  // 0x2C
};

struct radCementLibraryEntry {
    unsigned int m_hash;   // 0x0
    unsigned int m_offset; // 0x4
    unsigned int m_size;   // 0x8
};

class radCementLibrary : public IRadCementLibrary, public IRadFileCompletionCallback, public radObject {
public:
    radCementLibrary(radDrive* drive, IRadFile* file);

    virtual void AddRef();
    virtual void Release();
    virtual int GetSearchPriority();
    virtual void SetSearchPriority(int priority);
    virtual void Cancel();
    virtual void SetCompletionCallback(IRadCementLibraryCompletionCallback* callback, void* userData);
    virtual bool CheckForCompletion();
    virtual void WaitForCompletion();
    virtual int GetLastError();
    virtual bool IsLoaded();
    virtual ~radCementLibrary();                        // 0x50
    virtual void OnFileOperationsComplete(void* userData); // 0x54
    virtual int FindFile(const char* fileName, void* arg, IRadFile** file, unsigned int* offset,
                         unsigned int* size);           // 0x58
    virtual IRadFile* GetFile();                        // 0x5C

    radCementLibraryEntry* FindEntry(unsigned int hash);
    void Register();            // 0x801D9B48
    void CallCompletionCallback(); // 0x801D9B7C

    // 0x0 / 0x4 interface vptrs, 0x8 radObject
    unsigned int m_refCount;   // 0x10
    radDrive* m_drive;         // 0x14
    IRadFile* m_file;          // 0x18
    int m_state;               // 0x1C (0 loading, 1 loaded, 2 failed)
    int m_lastError;           // 0x20
    unsigned int m_numEntries; // 0x24 (table header: 0x10 bytes read here, the last word is
    unsigned int m_unk28;      // 0x28  overwritten by m_entries)
    unsigned int m_unk2C;      // 0x2C
    radCementLibraryEntry* m_entries;  // 0x30
    radCementLibraryHeader* m_header;  // 0x34
    int m_priority;            // 0x38
    IRadCementLibraryCompletionCallback* m_callback; // 0x3C
    void* m_userData;          // 0x40
};

// 0x801D9260
void radCementLibraryCreate(IRadCementLibrary** library, radDrive* drive, const char* fileName,
                            int priority, radMemoryAllocator allocator, int cacheSpace);

// A drive's list of cement libraries (size 0x18), sorted by descending search priority.
class radCementLibraryList : public radRefCount {
public:
    IMPLEMENT_REFCOUNTED(radCementLibraryList)

    radCementLibraryList();
    virtual ~radCementLibraryList();
    virtual bool IsLibrary();                 // 0x14
    virtual IRadCementLibrary* GetLibrary();  // 0x18
    virtual int GetSearchPriority();          // 0x1C
    virtual radCementLibraryList* GetNext();  // 0x20

    static void Add(radCementLibraryList** head, IRadCementLibrary* library,
                    radMemoryAllocator allocator);                        // 0x801D9C90
    static void Remove(radCementLibraryList** head, IRadCementLibrary* library); // 0x801D9D00
    static void Resort(radCementLibraryList** head, IRadCementLibrary* library); // 0x801D9E20
    static void RemoveAll(radCementLibraryList** head);                  // 0x801D9F0C
    static void Insert(radCementLibraryList** head, radCementLibraryList* node); // 0x801DA000

    IRadCementLibrary* m_library;   // 0xC
    radCementLibraryList* m_prev;   // 0x10
    radCementLibraryList* m_next;   // 0x14
};

#endif
