#ifndef RADCORE_RADFILE_H
#define RADCORE_RADFILE_H

// radcore file system: the public interfaces (IRadFile, IRadDrive and their callbacks) and the
// layout of radFile, the IRadFile implementation (TU radcore/radFile, .text 0x801DDD40-0x801DE440,
// vtable 0x80264EC4.., size 0x15C).
//

#include "radcore/radobject.hpp" // radMemoryAllocator, radObject, IRefCount

class IRadDriveCompletionCallback : public IRefCount {
public:
    virtual void OnDriveOperationsComplete(void* userData) = 0; // 0x10
};

class IRadFileCompletionCallback : public IRefCount {
public:
    virtual void OnFileOperationsComplete(void* userData) = 0; // 0x10
};

// Called by radDrive::ProcessQueue when an operation fails; returning true retries it.
class IRadDriveErrorCallback {
public:
    virtual bool OnDriveError(int error, const char* driveName, const char* fileName,
                              void* userData) = 0; // 0x8
};

// What a drive knows about its media (radDrive::m_mediaInfo, DriveMediaRequest). size 0x4C
struct radMediaInfo {
    int m_mediaState;         // 0x0
    unsigned int m_freeSpace; // 0x4
    char m_pad8[0x44];        // 0x8
};

// FindFirst / FindNext result.
struct radDirectoryEntry {
    int m_type;          // 0x0 (0 = file, 2 = end of directory)
    char m_name[0x100];  // 0x4
};

class IRadFile : public IRefCount {
public:
    virtual void ReadAsync(void* buffer, unsigned int size) = 0;        // 0x10
    virtual void WriteAsync(const void* buffer, unsigned int size) = 0; // 0x14
    virtual void SetPositionAsync(unsigned int position) = 0;           // 0x18
    virtual void GetPositionAsync(unsigned int* position) = 0;          // 0x1C
    virtual void GetSizeAsync(unsigned int* size) = 0;                  // 0x20
    virtual unsigned int GetSize() = 0; // 0x24
    virtual void CancelAsync() = 0;     // 0x28
    virtual void AddCompletionCallback(IRadFileCompletionCallback* cb, void* userData) = 0; // 0x2c
    virtual bool CheckForCompletion() = 0; // 0x30
    virtual void WaitForCompletion() = 0;  // 0x34
    virtual int GetLastError() = 0; // 0x38
    virtual bool IsOpen() = 0;      // 0x3C
    virtual const char* GetFilename() = 0; // 0x40
    virtual void vf44(void* handle) = 0;   // 0x44 GetFileHandle (copies the 4-byte drive handle)
    virtual void SetPriority(int priority) = 0; // 0x48 (only while no request is outstanding)
    virtual int GetPriority() = 0;              // 0x4C
};

class IRadDrive : public IRefCount {
public:
    virtual unsigned int GetCapabilities() = 0;                                   // 0x10
    virtual void QueryMediaInfo(radMediaInfo* info) = 0;                          // 0x14
    virtual void FormatMedia() = 0;                                               // 0x18
    virtual void CreateDirectoryAsync(const char* name) = 0;                      // 0x1C
    virtual void DestroyDirectoryAsync(const char* name) = 0;                     // 0x20
    virtual void FindFirst(const char* spec, radDirectoryEntry* entry) = 0;       // 0x24
    virtual void FindNext(radDirectoryEntry* entry) = 0;                          // 0x28
    virtual void DestroyFile(const char* name) = 0;                               // 0x2c
    virtual void CancelAsync() = 0;                                               // 0x30
    virtual void AddCompletionCallback(IRadDriveCompletionCallback* cb, void* userData) = 0; // 0x34
    virtual bool CheckForCompletion() = 0;                                        // 0x38
    virtual void WaitForCompletion() = 0;                                         // 0x3C
    virtual int GetLastError() = 0;                                               // 0x40
    virtual void RegisterErrorHandler(IRadDriveErrorCallback* cb, void* userData) = 0;     // 0x44
    virtual void UnregisterErrorHandler(IRadDriveErrorCallback* cb) = 0;                   // 0x48
    virtual void SetCacheSize(unsigned int size) = 0;                                     // 0x4C
    virtual unsigned int GetCacheSize() = 0;                                              // 0x50
    virtual void FileOpen(IRadFile** file, const char* name, bool writeAccess, int flags, int priority,
                          int cacheSize, int allocator, unsigned char cacheSpace) = 0;    // 0x54
    virtual void SetBlockSize(unsigned int size) = 0;                                     // 0x58
};

class radDrive;

typedef unsigned int radFileHandle;

// The C API (radcore/radDrive.cpp), on its fn_ names like the callers. radFileOpen keeps the
// all-int parameter list the existing callers declare (radDrive.cpp itself defines it with
// bool writeAccess / unsigned cacheSize and opts out with RADCORE_RADFILE_NO_C_API).
#ifndef RADCORE_RADFILE_NO_C_API
extern "C" void fn_801DA94C(); // radFileService
extern "C" void fn_801DA96C(IRadFile** file, const char* name, int writeAccess, int flags,
                            int priority, int cacheSize, radMemoryAllocator allocator,
                            int cacheSpace); // radFileOpen
extern "C" void fn_801DA98C(IRadDrive** drive, const char* driveName, int priority,
                            radMemoryAllocator allocator); // radDriveOpen
#endif

// vtable: [IRadFile 0x8-0x4C][radObject sub-vtable 0x50-0x58][~radFile 0x5C][vf60]
class radFile : public IRadFile, public radObject {
public:
    radFile(radDrive* drive, const char* fileName, bool writeAccess, int flags, int priority,
            unsigned int cacheSize, radMemoryAllocator allocator, int cacheSpace); // 0x801DDD40
    virtual void AddRef();
    virtual void Release();
    virtual void ReadAsync(void* buffer, unsigned int size);
    virtual void WriteAsync(const void* buffer, unsigned int size);
    virtual void SetPositionAsync(unsigned int position);
    virtual void GetPositionAsync(unsigned int* position);
    virtual void GetSizeAsync(unsigned int* size);
    virtual unsigned int GetSize();
    virtual void CancelAsync();
    virtual void AddCompletionCallback(IRadFileCompletionCallback* cb, void* userData);
    virtual bool CheckForCompletion();
    virtual void WaitForCompletion();
    virtual int GetLastError();
    virtual bool IsOpen();
    virtual const char* GetFilename();
    virtual void vf44(void* handle);
    virtual void SetPriority(int priority);
    virtual int GetPriority();
    virtual ~radFile();
    virtual bool vf60(); // 0x60 (0x801DE408; m_library == 0, i.e. false for a file inside a cement library)

    unsigned int m_refCount;     // 0xC
    radDrive* m_drive;           // 0x10
    int m_priority;              // 0x14
    int m_lastError;             // 0x18
    bool m_open;                 // 0x1C
    unsigned int m_numRequests;  // 0x20 outstanding radFileRequests
    bool m_writeAccess;          // 0x24
    char m_name[0x103];          // 0x25
    unsigned int m_position;     // 0x128
    unsigned int m_size;         // 0x12C
    radFile* m_library;          // 0x130 cement library file this one lives in
    unsigned int m_offset;       // 0x134 start of the data in the (library) file
    unsigned int m_unk138;       // 0x138
    unsigned int m_cacheSize;    // 0x13C
    bool m_cacheValid;           // 0x140
    unsigned int m_cachePosition; // 0x144
    unsigned int m_cacheLength;  // 0x148
    void* m_cacheMemory;         // 0x14C
    char* m_cache;               // 0x150 (m_cacheMemory aligned to 0x80)
    radFileHandle m_handle;      // 0x154
    radFile* m_nextFile;         // 0x158
};

#endif
