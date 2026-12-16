// UNIT-NOTE: radcore drive TU (radcore drive.cpp + the radFile* free functions): .text
// 0x801DA12C-0x801DB0CC, .data 0x80264640-0x802647B0 (type names, RTTI lists, radDrive vtable
// 0x802646F8, IRadDispatchCallback vtable 0x80264788), .sdata 0x802A80B8-0x802A80F8 and
// 0x802A80FC-0x802A810C, .sbss 0x802A9A30-0x802A9A3C and 0x802A9A40-0x802A9A4C, .bss 0x8029FF38
// (mounted-drive table).
// 0x801DA614 is FileCompletionRequest's implicit dtor, emitted here (weak) by the delete in
// ProcessQueue; the request TU's copy was dropped by the linker.
#define RADCORE_RADFILE_NO_C_API // defines radFileOpen with its real parameter types below
#include "radcore/radrequests.h"
#include "radcore/radcementlibrary.h"
#include "radcore/radremotedrive.h" // radRemoteDriveCreate, g_radRemoteDriveCreated
#include "radcore/radmemory.h"      // IRadMemoryPool, fn_801D16B0
#include "radcore/radtimer.h"       // fn_801E3854 & co.

extern "C" char* strcpy(char* dst, const char* src);
extern "C" char* strcat(char* dst, const char* src);
extern "C" int strcmp(const char* a, const char* b);
extern "C" char* strchr(const char* s, int c);
extern "C" char* fn_80100E74(char* dst, const char* src, unsigned long n); // strncpy
extern "C" unsigned char lbl_801FE6F8[256];                             // __upper_map
inline int msl_toupper(int c) {
    return c == -1 ? -1 : lbl_801FE6F8[(unsigned char)c];
}

// TODO(header): the GameCube drives and the remote file server (other units)
extern "C" void fn_801DEBF0(radDrive** drive, int unk, const char* driveName,
                            radMemoryAllocator allocator); // DVD drive create
extern "C" void fn_801DF484(radDrive** drive, int unk, const char* driveName,
                            radMemoryAllocator allocator); // memory card drive create
extern "C" bool fn_801E2A50(const char* name, const char* pattern); // wildcard match ('?')
extern "C" void fn_801E40D8();             // remote file server service
// end TODO(header)

// The C API (kept on their fn_ names: the callers use them).
extern "C" {
void fn_801DA90C(unsigned int maxRequests, unsigned int maxOpenFiles,
                 radMemoryAllocator allocator); // radFileInitialize
void fn_801DA92C();                             // radFileTerminate
void fn_801DA94C();                             // radFileService
void fn_801DA96C(IRadFile** file, const char* fileName, bool writeAccess, int flags, int priority,
                 unsigned int cacheSize, radMemoryAllocator allocator,
                 int cacheSpace);               // radFileOpen
void fn_801DA98C(IRadDrive** drive, const char* driveName, int priority,
                 radMemoryAllocator allocator); // radDriveOpen
void fn_801DA9AC(IRadCementLibrary** library, const char* fileName, int priority,
                 radMemoryAllocator allocator, int cacheSpace); // radLoadCementLibrary
}

void radFileSplitName(const char* name, char* fullName, char* driveName, char** fileName);
void radFileSystemInitialize(unsigned int maxRequests, unsigned int maxOpenFiles,
                             radMemoryAllocator allocator);
void radFileSystemTerminate();
void radFileSystemService();
void radFileSystemOpenFile(IRadFile** file, const char* fileName, bool writeAccess, int flags,
                           int priority, unsigned int cacheSize, radMemoryAllocator allocator,
                           int cacheSpace);
void radFileSystemOpenDrive(IRadDrive** drive, const char* driveName, int priority,
                            radMemoryAllocator allocator);
void radFileSystemGetDrive(radDrive** drive, const char* driveName, radMemoryAllocator allocator);
void radFileSystemRemoveDrive(radDrive* drive);
void radFileSystemLoadCementLibrary(IRadCementLibrary** library, const char* fileName,
                                    int priority, radMemoryAllocator allocator, int cacheSpace);
void radFileSystemCreateRequestPool(unsigned int maxRequests, radMemoryAllocator allocator);
void radFileSystemDestroyRequestPool();

struct radDriveTableEntry {
    char m_name[0x14]; // 0x0
    radDrive* m_drive; // 0x14
};

// @data 0x80205F64 __vt__9IRefCount
// @data 0x80264788 __vt__20IRadDispatchCallback
// @data 0x802A80B8 s_defaultCacheSize
static unsigned int s_defaultCacheSize = 0x19000; // 0x802A80B8
// @data 0x802ABEB8 s_defaultDriveName
static const char s_defaultDriveName[] = "DVD:"; // 0x802ABEB8 (.sdata2)
// @data 0x80202E58 s_remoteDriveName
static const char s_remoteDriveName[] = "REMOTEDRIVE:"; // 0x80202E58 (.rodata)
// @data 0x80202E68 s_memcardDriveName
static const char s_memcardDriveName[] = "MEMCARDCHANNEL?:"; // 0x80202E68
// @data 0x8029FF38 s_drives
static radDriveTableEntry s_drives[20];          // 0x8029FF38
// @data 0x802A9A30 s_unk802A9A30
static bool s_unk802A9A30;                       // 0x802A9A30 (handed to every drive)
// @data 0x802A9A31 s_initialized
static bool s_initialized;                       // 0x802A9A31
// @data 0x802A9A34 s_dispatcher
static IRadDispatcher* s_dispatcher;             // 0x802A9A34
// @data 0x802A9A38 s_numDrives
static unsigned int s_numDrives;                 // 0x802A9A38
// @data 0x802A9A40 s_requestPool
static IRadMemoryPool* s_requestPool;            // 0x802A9A40
unsigned int lbl_802A9A48;                       // max open files (radFile)

// 0x801DA12C
radDrive::radDrive(int unk, const char* driveName) {
    m_unk5C = s_defaultCacheSize;
    m_lastError = 0;
    m_unk1DC = unk;
    m_refCount = 1;
    m_errorCallback = 0;
    m_numRequests = 0;
    m_current = 0;
    m_errorMessage[0] = 0;
    for (unsigned int i = 0; i < 3; i++) {
        m_queue[i] = 0;
    }
    strcpy(m_name, driveName);
    m_cementLibraries = 0;
    radCementLibraryList::Add(&m_cementLibraries, 0, m_thisAllocator);
}

// 0x801DA20C
radDrive::~radDrive() {
    radFileSystemRemoveDrive(this);
    radCementLibraryList::RemoveAll(&m_cementLibraries);
}

// 0x801DA294
void radDrive::AddRef() {
    m_refCount++;
}

// 0x801DA2A4
void radDrive::Release() {
    m_refCount--;
    if (m_refCount == 0) {
        delete this;
    }
}

// 0x801DA2F4
void radDrive::RegisterErrorHandler(IRadDriveErrorCallback* callback, void* userData) {
    m_errorCallback = callback;
    m_errorUserData = userData;
}

// 0x801DA300
void radDrive::UnregisterErrorHandler() {
    m_errorCallback = 0;
}

// 0x801DA30C
void radDrive::SetCacheSize(unsigned int size) {
    m_unk5C = size;
}

// 0x801DA314
unsigned int radDrive::GetCacheSize() {
    return m_unk5C;
}

// 0x801DA31C
bool radDrive::vf24(const char* fileName) {
    return false;
}

// 0x801DA324
bool radDrive::vf28() {
    return false;
}

// 0x801DA32C
void radDrive::QueueRequest(radRequest* request, unsigned int priority, bool atFront) {
    if (!atFront) {
        radRequest** link = &m_queue[priority];
        while (*link != 0) {
            link = &(*link)->m_next;
        }
        *link = request;
    } else {
        request->m_next = m_queue[priority];
        m_queue[priority] = request;
    }
    m_numRequests++;
    if (m_numRequests == 1) {
        ProcessQueue();
    }
}

// 0x801DA3A8
void radDrive::OnDispatchCallack(void* userData) {
    ProcessQueue();
}

// 0x801DA3C8
void radDrive::ProcessQueue() {
    int status;
    do {
        if (m_numRequests == 0) {
            return;
        }
        if (m_current == 0) {
            unsigned int priority;
            for (priority = 0; priority < 3; priority++) {
                if (m_queue[priority] != 0) {
                    break;
                }
            }
            m_current = m_queue[priority];
            m_currentPriority = priority;
            m_queue[priority] = m_current->m_next;
        }
        FileCompletionRequest* completion = dynamic_cast<FileCompletionRequest*>(m_current);
        if (completion != 0) {
            IRadFileCompletionCallback* callback = completion->m_callback;
            void* userData = completion->m_userData;
            m_current = 0;
            delete completion;
            m_numRequests--;
            if (m_numRequests != 0) {
                s_dispatcher->QueueCallback(this, 0);
            }
            callback->OnFileOperationsComplete(userData);
            callback->Release();
            return;
        }
        status = m_current->DoRequest(this);
        if (status == Error) {
            if (m_errorCallback != 0) {
                if (!m_errorCallback->OnDriveError(m_lastError, m_name, m_errorMessage,
                                                   m_errorUserData)) {
                    status = Complete;
                }
            } else {
                status = Complete;
            }
        }
        if (status == Complete) {
            radRequest* request = m_current;
            m_current = 0;
            delete request;
            m_numRequests--;
        } else if (status == Partial) {
            m_current->m_next = m_queue[m_currentPriority];
            m_queue[m_currentPriority] = m_current;
            m_current = 0;
        }
    } while (status == Complete);
    if (m_numRequests != 0) {
        s_dispatcher->QueueCallback(this, 0);
    }
}

// @rename 0x801DA614 __dt__21FileCompletionRequestFv

// 0x801DA670
void radDrive::CancelRequests(void* owner, unsigned int priority) {
    radRequest** link = &m_queue[priority];
    while (*link != 0) {
        if ((*link)->IsCancellable(owner)) {
            radRequest* request = *link;
            *link = request->m_next;
            m_numRequests--;
            delete request;
        } else {
            link = &(*link)->m_next;
        }
    }
}

// 0x801DA714
void radDrive::MoveRequests(void* owner, radRequest* keep, radDrive* to, unsigned int priority) {
    radRequest** link = &m_queue[priority];
    while (*link != 0) {
        if ((*link)->IsOwnedBy(owner) && *link != keep) {
            radRequest* request = *link;
            *link = request->m_next;
            request->m_next = 0;
            m_numRequests--;
            to->QueueRequest(request, priority, false);
        } else {
            link = &(*link)->m_next;
        }
    }
}

// 0x801DA7F8
int radDrive::OpenFile(const char* fileName, int flags, bool writeAccess, bool useOffset,
                       unsigned int* offset, unsigned int* handle, unsigned int* size) {
    return Error;
}

// 0x801DA800
int radDrive::WriteFile(unsigned int* handle, unsigned int position, const void* data,
                        unsigned int bytes, unsigned int* bytesWritten, unsigned int* size) {
    return Error;
}

// 0x801DA808
int radDrive::Format() {
    return Error;
}

// 0x801DA810
int radDrive::CreateDir(const char* name) {
    return Error;
}

// 0x801DA818
int radDrive::DestroyDir(const char* name) {
    return Error;
}

// 0x801DA820
int radDrive::DestroyFile(const char* fileName) {
    return Error;
}

// 0x801DA828
int radDrive::FindFirst(const char* spec, radDirectoryEntry* entry, unsigned int* handle) {
    return Error;
}

// 0x801DA830
int radDrive::FindNext(unsigned int* handle, radDirectoryEntry* entry) {
    return Error;
}

// 0x801DA838
int radDrive::FindClose(unsigned int* handle) {
    return Error;
}

// 0x801DA840
void radDrive::GetAlternateDrive(radDrive** drive) {
    *drive = 0;
}

// 0x801DA84C
void radDrive::vf6C() {}

// 0x801DA850
void radDrive::SetCreateSize(unsigned int size) {}

// 0x801DA854
void radDrive::RegisterCementLibrary(radCementLibrary* library) {
    radCementLibraryList::Add(&m_cementLibraries, library, m_thisAllocator);
}

// 0x801DA87C
void radDrive::UnregisterCementLibrary(radCementLibrary* library) {
    AddRef();
    radCementLibraryList::Remove(&m_cementLibraries, library);
    Release();
}

// 0x801DA8D8
void radDrive::OnCementLibraryPriorityChanged(radCementLibrary* library) {
    radCementLibraryList::Resort(&m_cementLibraries, library);
}

// 0x801DA8FC
radCementLibraryList* radDrive::GetCementLibraries() {
    return m_cementLibraries;
}

// @rename 0x801DA904 @4@__dt__8radDriveFv

// 0x801DA90C
void fn_801DA90C(unsigned int maxRequests, unsigned int maxOpenFiles, radMemoryAllocator allocator) {
    radFileSystemInitialize(maxRequests, maxOpenFiles, allocator);
}

// 0x801DA92C
void fn_801DA92C() {
    radFileSystemTerminate();
}

// 0x801DA94C
void fn_801DA94C() {
    radFileSystemService();
}

// 0x801DA96C
void fn_801DA96C(IRadFile** file, const char* fileName, bool writeAccess, int flags, int priority,
                 unsigned int cacheSize, radMemoryAllocator allocator, int cacheSpace) {
    radFileSystemOpenFile(file, fileName, writeAccess, flags, priority, cacheSize, allocator,
                          cacheSpace);
}

// 0x801DA98C
void fn_801DA98C(IRadDrive** drive, const char* driveName, int priority,
                 radMemoryAllocator allocator) {
    radFileSystemOpenDrive(drive, driveName, priority, allocator);
}

// 0x801DA9AC
void fn_801DA9AC(IRadCementLibrary** library, const char* fileName, int priority,
                 radMemoryAllocator allocator, int cacheSpace) {
    radFileSystemLoadCementLibrary(library, fileName, priority, allocator, cacheSpace);
}

// 0x801DA9CC
void radFileSplitName(const char* name, char* fullName, char* driveName, char** fileName) {
    const char* colon = strchr(name, ':');
    if (colon != 0) {
        unsigned int length = colon - name + 1;
        fn_80100E74(driveName, name, length);
        driveName[length] = 0;
    } else {
        strcpy(driveName, s_defaultDriveName);
    }
    strcpy(fullName, driveName);
    strcat(fullName, "\\");
    if (colon == 0) {
        colon = name;
    } else {
        colon++;
    }
    if (*colon == '\\' || *colon == '/') {
        colon++;
    }
    *fileName = strchr(fullName, 0);
    strcat(fullName, colon);
    for (char* c = fullName; *c != 0; c++) {
        if (*c == '/') {
            *c = '\\';
        }
    }
}

// 0x801DAAD0
void radFileSystemInitialize(unsigned int maxRequests, unsigned int maxOpenFiles,
                             radMemoryAllocator allocator) {
    lbl_802A9A48 = maxOpenFiles;
    s_initialized = true;
    radFileSystemCreateRequestPool(maxRequests, allocator);
    fn_801D0420(&s_dispatcher, 0x14, allocator);
}

// 0x801DAB1C
void radFileSystemTerminate() {
    fn_801E3854();
    unsigned int start = fn_801E3910();
    while (s_dispatcher->Service() != 0 && fn_801E3910() - start < 10) {
    }
    fn_801E388C();
    radFileSystemDestroyRequestPool();
    s_dispatcher->Release();
    s_initialized = false;
}

// 0x801DAB9C
void radFileSystemService() {
    s_dispatcher->Service();
    if (g_radRemoteDriveCreated) {
        fn_801E40D8();
    }
}

// 0x801DABDC
void radFileSystemOpenFile(IRadFile** file, const char* fileName, bool writeAccess, int flags,
                           int priority, unsigned int cacheSize, radMemoryAllocator allocator,
                           int cacheSpace) {
    char fullName[0x104];
    char driveName[0x14];
    char* name;
    radDrive* drive;
    *file = 0;
    name = 0;
    radFileSplitName(fileName, fullName, driveName, &name);
    radFileSystemGetDrive(&drive, driveName, allocator);
    if (drive != 0) {
        *file = new (allocator)
            radFile(drive, name, writeAccess, flags, priority, cacheSize, allocator, cacheSpace);
        drive->Release();
    }
}

// 0x801DACAC
void radFileSystemOpenDrive(IRadDrive** drive, const char* driveName, int priority,
                            radMemoryAllocator allocator) {
    radDrive* realDrive;
    radFileSystemGetDrive(&realDrive, driveName, allocator);
    if (realDrive == 0) {
        *drive = 0;
    } else {
        *drive = new (allocator) radInstanceDrive(realDrive, priority);
        realDrive->Release();
    }
}

// 0x801DAD3C
void radFileSystemGetDrive(radDrive** drive, const char* driveName, radMemoryAllocator allocator) {
    char name[0x100];
    *drive = 0;
    strcpy(name, driveName);
    for (char* c = name; *c != 0; c++) {
        *c = msl_toupper(*c);
    }
    char* colon = strchr(name, ':');
    if (colon == 0) {
        return;
    }
    if (strcmp(colon, ":") != 0 && strcmp(colon, ":\\") != 0 && strcmp(colon, ":/") != 0) {
        return;
    }
    colon[1] = 0;
    radDriveTableEntry* freeEntry = 0;
    for (unsigned int i = 0; i < 20; i++) {
        if (s_drives[i].m_drive != 0) {
            if (strcmp(name, s_drives[i].m_name) == 0) {
                *drive = s_drives[i].m_drive;
                s_drives[i].m_drive->AddRef();
                return;
            }
        } else if (freeEntry == 0) {
            freeEntry = &s_drives[i];
        }
    }
    if (freeEntry == 0) {
        return;
    }
    if (strcmp(s_remoteDriveName, name) == 0) {
        radRemoteDriveCreate(drive, (int)&s_unk802A9A30, s_remoteDriveName, allocator);
    } else if (strcmp(s_defaultDriveName, name) == 0) {
        fn_801DEBF0(drive, (int)&s_unk802A9A30, s_defaultDriveName, allocator);
    } else if (fn_801E2A50(name, s_memcardDriveName)) {
        fn_801DF484(drive, (int)&s_unk802A9A30, name, allocator);
    }
    if (*drive != 0) {
        strcpy(freeEntry->m_name, name);
        freeEntry->m_drive = *drive;
        s_numDrives++;
    }
}

// 0x801DAF4C
void radFileSystemRemoveDrive(radDrive* drive) {
    for (unsigned int i = 0; i < 20; i++) {
        if (s_drives[i].m_drive == drive) {
            s_drives[i].m_drive = 0;
            s_numDrives--;
            return;
        }
    }
}

// 0x801DAFA0
void radFileSystemLoadCementLibrary(IRadCementLibrary** library, const char* fileName,
                                    int priority, radMemoryAllocator allocator, int cacheSpace) {
    char fullName[0x104];
    char driveName[0x14];
    char* name;
    radDrive* drive;
    *library = 0;
    name = 0;
    radFileSplitName(fileName, fullName, driveName, &name);
    radFileSystemGetDrive(&drive, driveName, allocator);
    if (drive != 0) {
        *library = 0;
        radCementLibraryCreate(library, drive, name, priority, allocator, cacheSpace);
        drive->Release();
    }
}

// 0x801DB044
void radFileSystemCreateRequestPool(unsigned int maxRequests, radMemoryAllocator allocator) {
    fn_801D16B0(&s_requestPool, 0x114, maxRequests, false, 0, allocator);
}

// 0x801DB07C
void radFileSystemDestroyRequestPool() {
    unsigned int elementSize;
    unsigned int numAllocated;
    unsigned int numFree;
    s_requestPool->GetStatus(&elementSize, &numFree, &numAllocated);
    s_requestPool->Release();
}
