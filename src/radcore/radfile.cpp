// UNIT-NOTE: radcore radFile TU (the IRadFile implementation): .text 0x801DDD40-0x801DE440,
// .data 0x80264D68-0x80264F28 (debug strings, type names, RTTI lists, radFile and IRadFile
// vtables), .sdata 0x802A81C8 ("\n") + RTTI, .sbss 0x802A9A4C-0x802A9A58 (open file count/list).
// The open-file limit (0x802A9A48) is set by radFileInitialize in radcore/raddrive.cpp.
#include "radcore/radrequests.h"
#include "radcore/radmemory.h" // fn_801D148C (radMemoryFree)

extern "C" char* strcpy(char* dst, const char* src);
extern "C" void* memcpy(void* dst, const void* src, unsigned long n);

#include "radcore/raddebug.h" // fn_801D038C, fn_801D03B4

// TODO(header): raddrive.cpp's open-file limit
extern unsigned int lbl_802A9A48;                 // max open files (radcore/raddrive.cpp)
// end TODO(header)

// @data 0x802A9A4C s_numOpenFiles
static unsigned int s_numOpenFiles;
// @data 0x802A9A50 s_openFiles
static radFile* s_openFiles;

// 0x801DDD40
radFile::radFile(radDrive* drive, const char* fileName, bool writeAccess, int flags, int priority,
                 unsigned int cacheSize, radMemoryAllocator allocator, int cacheSpace) {
    m_refCount = 1;
    m_priority = priority;
    m_lastError = 0;
    m_open = false;
    m_numRequests = 0;
    m_writeAccess = writeAccess;
    m_position = 0;
    m_library = 0;
    m_offset = 0;
    m_cacheSize = cacheSize;
    m_drive = drive;
    m_drive->AddRef();
    strcpy(m_name, fileName);

    m_nextFile = s_openFiles;
    s_openFiles = this;
    s_numOpenFiles++;
    if (s_numOpenFiles > lbl_802A9A48) {
        fn_801D038C("ERROR: The RadFileSystem has detected too many open files.\n");
        fn_801D038C("       The current open files are:\n");
        for (radFile* file = s_openFiles; file != 0; file = file->m_nextFile) {
            fn_801D038C("          ");
            fn_801D038C(file->m_name);
            fn_801D038C("\n");
        }
        fn_801D03B4("Too many open files, see output window for details.");
        while (true) {
        }
    }

    if (m_cacheSize != 0) {
        m_cacheMemory = fn_801D1564(allocator, m_cacheSize + 0x80);
        m_cache = (char*)m_cacheMemory;
        if ((unsigned int)m_cache & 0x7F) {
            m_cache = (char*)((unsigned int)m_cache & ~0x7F);
            m_cache += 0x80;
        }
        m_cacheValid = false;
    }
    m_unk138 = drive->GetCapabilities();
    m_drive->QueueRequest(new FileOpenRequest(this, flags, writeAccess), m_priority, false);
}

// 0x801DDF3C
radFile::~radFile() {
    if (m_cacheSize != 0) {
        fn_801D148C(m_cacheMemory);
    }
    m_drive->Release();
    s_numOpenFiles--;
    radFile** link = &s_openFiles;
    while (*link != this) {
        link = &(*link)->m_nextFile;
    }
    *link = m_nextFile;
}

// 0x801DE008
void radFile::AddRef() {
    m_refCount++;
}

// 0x801DE018
void radFile::Release() {
    m_refCount--;
    if (m_refCount == 0) {
        if (m_open) {
            m_drive->QueueRequest(new FileCloseRequest(this), m_priority, false);
        } else {
            delete this;
        }
    }
}

// 0x801DE0B8
void radFile::ReadAsync(void* buffer, unsigned int size) {
    m_drive->QueueRequest(new FileReadRequest(this, buffer, size), m_priority, false);
}

// 0x801DE120
void radFile::WriteAsync(const void* buffer, unsigned int size) {
    m_drive->QueueRequest(new FileWriteRequest(this, buffer, size), m_priority, false);
}

// 0x801DE188
void radFile::SetPositionAsync(unsigned int position) {
    m_drive->QueueRequest(new FileSetPositionRequest(this, position), m_priority, false);
}

// 0x801DE1E8
void radFile::GetPositionAsync(unsigned int* position) {
    m_drive->QueueRequest(new FileGetPositionRequest(this, position), m_priority, false);
}

// 0x801DE248
void radFile::GetSizeAsync(unsigned int* size) {
    m_drive->QueueRequest(new FileGetSizeRequest(this, size), m_priority, false);
}

// 0x801DE2A8
unsigned int radFile::GetSize() {
    return m_size;
}

// 0x801DE2B0
const char* radFile::GetFilename() {
    return m_name;
}

// 0x801DE2B8
void radFile::CancelAsync() {
    m_drive->QueueRequest(new FileCancelRequest(this), m_priority, true);
}

// 0x801DE310
void radFile::AddCompletionCallback(IRadFileCompletionCallback* cb, void* userData) {
    m_drive->QueueRequest(new FileCompletionRequest(this, cb, userData), m_priority, false);
}

// 0x801DE378
bool radFile::CheckForCompletion() {
    return m_numRequests == 0;
}

// 0x801DE38C
void radFile::WaitForCompletion() {
    while (m_numRequests != 0) {
        fn_801DA94C();
    }
}

// 0x801DE3C8
int radFile::GetLastError() {
    return m_lastError;
}

// 0x801DE3D0
bool radFile::IsOpen() {
    return m_open;
}

// 0x801DE3D8
void radFile::vf44(void* handle) {
    memcpy(handle, &m_handle, sizeof(m_handle));
}

// 0x801DE408
bool radFile::vf60() {
    return m_library == 0;
}

// 0x801DE41C
void radFile::SetPriority(int priority) {
    if (m_numRequests == 0) {
        m_priority = priority;
    }
}

// 0x801DE430
int radFile::GetPriority() {
    return m_priority;
}

// @rename 0x801DE438 @4@__dt__7radFileFv
// @data 0x80264EC4 __vt__8IRadFile
// @data 0x80205F64 __vt__9IRefCount
// @data 0x80264D68 ...data.0
// @data 0x802A81C8 @59
