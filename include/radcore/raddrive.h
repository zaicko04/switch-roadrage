#ifndef RADCORE_RADDRIVE_H
#define RADCORE_RADDRIVE_H

// radcore file system: radDrive, the abstract base of every drive implementation (radRemoteDrive,
// the GameCube DVD and memory card drives). A drive owns three priority queues of radRequests
// (radcore/radrequests.h) and works through them from the dispatcher (OnDispatchCallack).
// TU radcore/radDrive.cpp (.text 0x801DA12C-0x801DB0CC, with the radFile* free functions and the
// mounted-drive table). vtable 0x802646F8, size 0x204.
//
// CodeWarrior lays the vtable out as [IRadDispatchCallback slots][radObject sub-vtable (rtti, -4,
// dtor thunk)][radDrive's own virtuals], all indexed from the primary vptr: the dtor is slot 0x20.
//
// The drive operations return a radDrive::CompletionStatus (as int, which the drive
// implementations use).

#include "radcore/raddispatch.h" // IRadDispatchCallback, radObject
#include "radcore/radfile.h"     // IRadDrive & co., radMediaInfo, radDirectoryEntry, radFile

class radRequest;
class radCementLibrary;
class radCementLibraryList; // radcore/radcementlibrary.h

class radDrive : public IRadDispatchCallback, public radObject {
public:
    // Request state (radRequest::m_state) and the result of every drive operation.
    enum CompletionStatus {
        Queued = 0,     // not started (yet / again)
        Complete = 1,
        InProgress = 2, // poll with ServiceDrive()
        Error = 3,
        Partial = 4     // a step finished, keep the request at the head of its queue
    };

    radDrive(int unk, const char* driveName); // 0x801DA12C
    virtual ~radDrive();                      // 0x20

    // IRadDispatchCallback
    virtual void AddRef();                          // 0x8
    virtual void Release();                         // 0xC
    virtual void OnDispatchCallack(void* userData); // 0x10

    virtual bool vf24(const char* fileName);        // 0x24 (false; true: open with the 0x38 form)
    virtual bool vf28();                            // 0x28 (false)
    virtual unsigned int GetCapabilities() = 0;     // 0x2C
    virtual int Initialize() = 0;                   // 0x30 (also refreshes the media info)
    virtual int OpenFile(const char* fileName, int flags, bool writeAccess, unsigned int* handle,
                         unsigned int* size) = 0;   // 0x34
    virtual int OpenFile(const char* fileName, int flags, bool writeAccess, bool useOffset,
                         unsigned int* offset, unsigned int* handle, unsigned int* size); // 0x38
    virtual int CloseFile(unsigned int* handle) = 0; // 0x3C
    virtual int ReadFile(unsigned int* handle, unsigned int position, void* buffer,
                         unsigned int bytes, unsigned int* bytesRead) = 0; // 0x40
    virtual int WriteFile(unsigned int* handle, unsigned int position, const void* data,
                          unsigned int bytes, unsigned int* bytesWritten,
                          unsigned int* size);      // 0x44
    virtual int Format();                           // 0x48
    virtual int CreateDir(const char* name);        // 0x4C
    virtual int DestroyDir(const char* name);       // 0x50
    virtual int DestroyFile(const char* fileName);  // 0x54
    virtual int FindFirst(const char* spec, radDirectoryEntry* entry,
                          unsigned int* handle);    // 0x58
    virtual int FindNext(unsigned int* handle, radDirectoryEntry* entry); // 0x5C
    virtual int FindClose(unsigned int* handle);    // 0x60
    virtual int ServiceDrive() = 0;                 // 0x64 (poll the operation in progress)
    virtual void GetAlternateDrive(radDrive** drive); // 0x68 (none: *drive = 0)
    virtual void vf6C();                            // 0x6C
    virtual void SetCreateSize(unsigned int size); // 0x70
    virtual void RegisterCementLibrary(radCementLibrary* library);          // 0x74
    virtual void UnregisterCementLibrary(radCementLibrary* library);        // 0x78
    virtual void OnCementLibraryPriorityChanged(radCementLibrary* library); // 0x7C
    virtual radCementLibraryList* GetCementLibraries();                     // 0x80

    int GetLastError() { return m_lastError; }

    void RegisterErrorHandler(IRadDriveErrorCallback* callback, void* userData); // 0x801DA2F4
    void UnregisterErrorHandler();                                               // 0x801DA300
    void SetCacheSize(unsigned int size);                                        // 0x801DA30C
    unsigned int GetCacheSize();                                                 // 0x801DA314
    void QueueRequest(radRequest* request, unsigned int priority, bool atFront); // 0x801DA32C
    void ProcessQueue();                                                         // 0x801DA3C8
    void CancelRequests(void* owner, unsigned int priority);                     // 0x801DA670
    void MoveRequests(void* owner, radRequest* keep, radDrive* to, unsigned int priority); // 0x801DA714

    // 0xC-0x58: the media info (radMediaInfo; DriveMediaRequest copies it out), spelled out
    // because the drives fill it in field by field.
    int m_unkC;                  // 0xC media state (1 after an error)
    unsigned int m_unk10;        // 0x10 free space
    char m_driveName[0x44];      // 0x14 volume name
    radCementLibraryList* m_cementLibraries; // 0x58
    unsigned int m_unk5C;        // 0x5C cache size (default 0x19000)
    int m_lastError;             // 0x60
    char m_errorMessage[0x164];  // 0x64 (the failing file name for the error handler)
    char m_name[0x14];           // 0x1C8 mount name ("DVD:", "REMOTEDRIVE:")
    int m_unk1DC;                // 0x1DC (the address of the file system's sbss flag 0x802A9A30)
    unsigned int m_refCount;     // 0x1E0
    IRadDriveErrorCallback* m_errorCallback; // 0x1E4
    void* m_errorUserData;       // 0x1E8
    radRequest* m_queue[3];      // 0x1EC one list per priority
    unsigned int m_numRequests;  // 0x1F8
    radRequest* m_current;       // 0x1FC
    unsigned int m_currentPriority; // 0x200
};

// The IRadDrive handed out by radDriveOpen: a per-client view of a shared radDrive (own priority,
// error and outstanding-request count). TU radcore/radInstanceDrive (.text 0x801DE440-0x801DEBF0), size 0x24.
class radInstanceDrive : public IRadDrive, public radObject {
public:
    radInstanceDrive(radDrive* drive, int priority); // 0x801DE440
    virtual ~radInstanceDrive();
    virtual void AddRef();
    virtual void Release();
    virtual unsigned int GetCapabilities();
    virtual void QueryMediaInfo(radMediaInfo* info);
    virtual void FormatMedia();
    virtual void CreateDirectoryAsync(const char* name);
    virtual void DestroyDirectoryAsync(const char* name);
    virtual void FindFirst(const char* spec, radDirectoryEntry* entry);
    virtual void FindNext(radDirectoryEntry* entry);
    virtual void DestroyFile(const char* name);
    virtual void CancelAsync();
    virtual void AddCompletionCallback(IRadDriveCompletionCallback* cb, void* userData);
    virtual bool CheckForCompletion();
    virtual void WaitForCompletion();
    virtual int GetLastError();
    virtual void RegisterErrorHandler(IRadDriveErrorCallback* cb, void* userData);
    virtual void UnregisterErrorHandler(IRadDriveErrorCallback* cb);
    virtual void SetCacheSize(unsigned int size);
    virtual unsigned int GetCacheSize();
    virtual void FileOpen(IRadFile** file, const char* name, bool writeAccess, int flags, int priority,
                          int cacheSize, int allocator, unsigned char cacheSpace);
    virtual void SetBlockSize(unsigned int size); // forwards to radDrive::vf70

    unsigned int m_refCount;    // 0xC
    radDrive* m_drive;          // 0x10
    int m_priority;             // 0x14
    int m_lastError;            // 0x18
    unsigned int m_numRequests; // 0x1C outstanding radDriveRequests
    unsigned int m_findHandle;  // 0x20 (-1 = none)
};

#endif
