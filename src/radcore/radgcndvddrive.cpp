// UNIT-NOTE: radcore GameCube DVD drive TU (radGcnDVDDrive, "DVD:"): .text 0x801DEBF0-0x801DF3AC,
// .data 0x80265070-0x80265250 (strings, the ServiceDrive/CheckDriveStatus jump table, type names,
// RTTI lists, vtable 0x802651CC), .sdata RTTI 0x802A8218-0x802A8240.
#include "radcore/raddrive.h"

extern "C" char* strcpy(char* dst, const char* src);
extern "C" void* memcpy(void* dst, const void* src, unsigned long n);
extern "C" int sprintf(char* s, const char* format, ...);

#include "sdk/dvd.h" // DVDFileInfo, fn_800D68F8 (DVDInit) & co.

#include "radcore/raddebug.h" // fn_801D038C (debug print)

extern "C" {
void* fn_801D15B8(radMemoryAllocator allocator, unsigned int size,
                  unsigned int alignment);                    // radMemoryAllocAligned
void fn_801D1654(radMemoryAllocator allocator, void* p);      // radMemoryFreeAligned
}

class radGcnDVDDrive : public radDrive {
public:
    radGcnDVDDrive(int unk, const char* driveName); // 0x801DEC48
    virtual ~radGcnDVDDrive();

    virtual unsigned int GetCapabilities();
    virtual int Initialize();
    virtual int OpenFile(const char* fileName, int flags, bool writeAccess, unsigned int* handle,
                         unsigned int* size);
    virtual int CloseFile(unsigned int* handle);
    virtual int ReadFile(unsigned int* handle, unsigned int position, void* buffer,
                         unsigned int bytes, unsigned int* bytesRead);
    virtual int ServiceDrive();

    bool CheckDriveStatus();
    unsigned int AllocateHandle();
    void FreeHandle(unsigned int handle);
    DVDFileInfo* GetFileInfo(unsigned int handle);

    int m_busy;                    // 0x204 a read is in flight
    int m_status;                  // 0x208 result of the read in flight
    unsigned int m_currentHandle;  // 0x20C
    DVDFileInfo m_files[64];       // 0x210 handle n = m_files[n - 1]
    char* m_readBuffer;            // 0x1110 bounce buffer for unaligned reads
    unsigned int m_readOffset;     // 0x1114
    unsigned int m_readBytes;      // 0x1118
    void* m_readDest;              // 0x111C
};

// 0x801DEBF0
extern "C" void fn_801DEBF0(radDrive** drive, int unk, const char* driveName,
                            radMemoryAllocator allocator) {
    *drive = new (allocator) radGcnDVDDrive(unk, driveName);
}

// 0x801DEC48
radGcnDVDDrive::radGcnDVDDrive(int unk, const char* driveName) : radDrive(unk, driveName) {
    m_busy = 0;
    m_readBuffer = 0;
    fn_800D68F8();
    for (int i = 0; i < 64; i++) {
        m_files[i].length = 0xFFFFFFFF;
    }
}

// 0x801DECC0
radGcnDVDDrive::~radGcnDVDDrive() {}

// 0x801DED28
unsigned int radGcnDVDDrive::GetCapabilities() {
    return 4;
}

// 0x801DED30
int radGcnDVDDrive::Initialize() {
    switch (fn_800D86A8()) {
    case 0:
    case 6:
        m_unkC = 0;
        break;
    case 4:
    case 5:
        m_unkC = 1;
        break;
    case 1:
    case 2:
    case 3:
    case 7:
    case 8:
    case 9:
        m_unkC = 0;
        break;
    case -1: // DVD_STATE_FATAL_ERROR: left as is
        break;
    }
    m_unk10 = 0;
    strcpy(m_driveName, "Game Cube DVD");
    m_lastError = 0;
    return Complete;
}

// 0x801DEDCC
int radGcnDVDDrive::OpenFile(const char* fileName, int flags, bool writeAccess,
                             unsigned int* handle, unsigned int* size) {
    char path[0x108];
    if (!CheckDriveStatus()) {
        return Error;
    }
    char* p = path;
    if (*fileName != '\\') {
        *p++ = '/';
    }
    while (*fileName != 0) {
        if (*fileName == '\\') {
            *p++ = '/';
            fileName++;
        } else {
            *p++ = *fileName++;
        }
    }
    *p = 0;
    unsigned int h = AllocateHandle();
    if (fn_800D64F8(path, GetFileInfo(h)) == 0) {
        FreeHandle(h);
        sprintf(m_errorMessage, "Failed to open file %s on DVD\n", path);
        m_lastError = 1;
        return Error;
    }
    *size = GetFileInfo(h)->length;
    *handle = h;
    m_lastError = 0;
    return Complete;
}

// 0x801DEEF8
int radGcnDVDDrive::CloseFile(unsigned int* handle) {
    if (!CheckDriveStatus()) {
        return Error;
    }
    unsigned int h = *handle;
    fn_800D65C0(GetFileInfo(h));
    FreeHandle(h);
    m_lastError = 0;
    return Complete;
}

// 0x801DEF64
int radGcnDVDDrive::ReadFile(unsigned int* handle, unsigned int position, void* buffer,
                             unsigned int bytes, unsigned int* bytesRead) {
    bool useBuffer;
    if (!CheckDriveStatus()) {
        return Error;
    }
    if (fn_800D865C(GetFileInfo(*handle)) != 0) {
        return Queued;
    }
    if (m_readBuffer != 0) {
        m_readBuffer -= 0x20;
        fn_801D1654(1, m_readBuffer);
        m_readBuffer = 0;
    }
    if (bytes > m_unk5C) {
        *bytesRead = m_unk5C;
        m_status = Partial;
    } else {
        *bytesRead = bytes;
        m_status = Complete;
    }
    m_readBuffer = 0;
    useBuffer = false;
    m_readOffset = 0;
    if ((position & 3) != 0) {
        fn_801D038C("radFile: Warning: File position is not a multiple of 4 bytes\n");
        useBuffer = true;
    }
    if ((unsigned int)buffer & 0x1F) {
        useBuffer = true;
    }
    if (*bytesRead & 0x1F) {
        useBuffer = true;
    }
    if (useBuffer == true) {
        m_readBuffer = (char*)fn_801D15B8(1, *bytesRead + 0x40, 0x20);
        m_readBuffer += 0x20;
        if ((position & 3) != 0) {
            m_readOffset = position & 3;
        }
        m_readBytes = *bytesRead;
        m_readDest = buffer;
        unsigned int length = *bytesRead + m_readOffset;
        if (length & 0x1F) {
            length = (length & ~0x1F) + 0x20;
        }
        if (fn_800D6808(GetFileInfo(*handle), m_readBuffer, length, position - m_readOffset, 0, 2) ==
            0) {
            sprintf(m_errorMessage, "Failed to issue read on DVD\n");
            m_lastError = 7;
            return Error;
        }
    } else {
        if (fn_800D6808(GetFileInfo(*handle), buffer, *bytesRead, position, 0, 2) == 0) {
            sprintf(m_errorMessage, "Failed to issue read on DVD\n");
            m_lastError = 7;
            return Error;
        }
    }
    m_busy = 1;
    m_currentHandle = *handle;
    return InProgress;
}

// 0x801DF17C
int radGcnDVDDrive::ServiceDrive() {
    int status = fn_800D865C(GetFileInfo(m_currentHandle));
    if (status == 1 || status == 2) {
        return InProgress;
    }
    if (status == 0) {
        m_lastError = 0;
    } else {
        m_status = Error;
        switch (status) {
        case -1:
            m_lastError = 7;
            break;
        case 6:
            m_lastError = 3;
            break;
        case 4:
            m_lastError = 4;
            break;
        case 5:
            m_lastError = 2;
            break;
        default:
            m_lastError = 7;
            break;
        }
    }
    if (m_readBuffer != 0 && m_status != Error) {
        memcpy(m_readDest, m_readBuffer + m_readOffset, m_readBytes);
        m_readBuffer -= 0x20;
        fn_801D1654(1, m_readBuffer);
        m_readBuffer = 0;
    }
    m_busy = 0;
    return m_status;
}

// 0x801DF294
bool radGcnDVDDrive::CheckDriveStatus() {
    switch (fn_800D86A8()) {
    case 5:
        m_lastError = 2;
        break;
    case 4:
        m_lastError = 4;
        break;
    case 6:
        m_lastError = 4;
        break;
    case 11:
        m_lastError = 7;
        break;
    case -1:
        m_lastError = 7;
        break;
    default:
        return true;
    }
    return false;
}

// 0x801DF32C
unsigned int radGcnDVDDrive::AllocateHandle() {
    for (unsigned int i = 0; i < 64; i++) {
        if (m_files[i].length == 0xFFFFFFFF) {
            m_files[i].length = 0;
            return i + 1;
        }
    }
    return 0;
}

// 0x801DF378
void radGcnDVDDrive::FreeHandle(unsigned int handle) {
    m_files[handle - 1].length = 0xFFFFFFFF;
}

// 0x801DF38C
DVDFileInfo* radGcnDVDDrive::GetFileInfo(unsigned int handle) {
    return &m_files[handle - 1];
}

// @rename 0x801DF3A4 @4@__dt__14radGcnDVDDriveFv
