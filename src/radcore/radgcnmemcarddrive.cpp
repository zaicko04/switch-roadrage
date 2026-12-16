// UNIT-NOTE: radcore GameCube memory card drive TU (radGcnMemcardDrive, the CARD callbacks and
// radGcnMemcardGenerateIconsAsync): .text 0x801DF3AC-0x801E29A8 (ends with the drive and
// GenerateIconsAsync dtor thunks 0x801E2998/0x801E29A0), .data 0x80265250-0x80265548 (strings,
// vtable 0x802653C4), .sdata 0x802A8244, .sbss 0x802A9A58-0x802A9A6C. GameCube-only backend.
// .sbss 0x802A9A58-0x802A9A6C. GameCube-only backend.
// @rename 0x801E2998 @4@__dt__18radGcnMemcardDriveFv
#include "radcore/radgcnmemcard.h"
#include "radcore/radplatform.h"
#include "radcore/radstring.h"
#include "sdk/os.h"
#ifdef PORT
#include "port/platform.h"
#endif

extern "C" {
char* strcpy(char* dst, const char* src);
char* strcat(char* dst, const char* src);
unsigned long strlen(const char* s);
char* fn_80100E74(char* dst, const char* src, unsigned long n); // strncpy
int fn_800FD8EC(const void* a, const void* b, unsigned long n); // memcmp
void* memset(void* dst, int c, unsigned long n);
void* memcpy(void* dst, const void* src, unsigned long n);
int sprintf(char* buf, const char* format, ...);
}

// Dolphin SDK DVD / TPL bits used here.
struct DVDDiskID {
    char gameName[4]; // 0x0
    char company[2];  // 0x4
};
extern "C" DVDDiskID* fn_800D8AA4(void); // DVDGetCurrentDiskID

struct TPLHeader {
    unsigned short height;       // 0x0
    unsigned short width;        // 0x2
    unsigned int format;         // 0x4
    void* data;                  // 0x8
    unsigned int wrapS;          // 0xC
    unsigned int wrapT;          // 0x10
    unsigned int minFilter;      // 0x14
    unsigned int magFilter;      // 0x18
    float LODBias;               // 0x1C
    unsigned char edgeLODEnable; // 0x20
    unsigned char minLOD;        // 0x21
    unsigned char maxLOD;        // 0x22
    unsigned char unpacked;      // 0x23
};

struct TPLClutHeader {
    unsigned short numEntries;   // 0x0
    unsigned char unpacked;      // 0x2
    unsigned char pad;           // 0x3
    unsigned int format;         // 0x4
    void* data;                  // 0x8
};

struct TPLDescriptor {
    TPLHeader* textureHeader;    // 0x0
    TPLClutHeader* CLUTHeader;   // 0x4
};

struct TPLPalette {
    unsigned int versionNumber;  // 0x0
    unsigned int numDescriptors; // 0x4
    TPLDescriptor* descriptorArray; // 0x8
};

extern "C" TPLDescriptor* fn_800EC970(TPLPalette* palette, unsigned int id); // TPLGet

enum {
    GX_TF_RGB5A3 = 5,
    GX_TF_C8 = 9,
};

static bool s_busy;                          // 0x802A9A58 a CARD operation is running
static bool s_cardInitialized;               // 0x802A9A59
static radGcnMemcardDrive* s_activeDrive;    // 0x802A9A5C the drive running it
static radGcnMemcardDrive* s_drives[2];      // 0x802A9A60 the drive of each channel
static DVDDiskID* s_diskID;                  // 0x802A9A68

static void ConvertName(const char* name, char* cardName);
static radGcnMemcardDrive* GetDrive(int channel);
static void MountCallback(s32 channel, s32 result);
static void DetachCallback(s32 channel, s32 result);
static void InitializeCallback(s32 channel, s32 result);
static void OpenCallback(s32 channel, s32 result);
static void CloseCallback(s32 channel, s32 result);
static void ReadCallback(s32 channel, s32 result);
static void WriteCallback(s32 channel, s32 result);
static void FindCallback(s32 channel, s32 result);
static void DestroyCallback(s32 channel, s32 result);
static void FormatCallback(s32 channel, s32 result);

// 0x801DF3AC
// TPLBind: turns the offsets in a loaded TPL file into pointers.
static void BindTPL(TPLPalette* palette) {
    unsigned short i;
    palette->descriptorArray =
        (TPLDescriptor*)((unsigned int)palette->descriptorArray + (unsigned int)palette);
    for (i = 0; i < palette->numDescriptors; i++) {
        if (palette->descriptorArray[i].textureHeader != 0) {
            palette->descriptorArray[i].textureHeader =
                (TPLHeader*)((unsigned int)palette +
                             (unsigned int)palette->descriptorArray[i].textureHeader);
            if (!palette->descriptorArray[i].textureHeader->unpacked) {
                palette->descriptorArray[i].textureHeader->data =
                    (void*)((unsigned int)palette +
                            (unsigned int)palette->descriptorArray[i].textureHeader->data);
                palette->descriptorArray[i].textureHeader->unpacked = true;
            }
        }
        if (palette->descriptorArray[i].CLUTHeader != 0) {
            palette->descriptorArray[i].CLUTHeader =
                (TPLClutHeader*)((unsigned int)palette +
                                 (unsigned int)palette->descriptorArray[i].CLUTHeader);
            if (!palette->descriptorArray[i].CLUTHeader->unpacked) {
                palette->descriptorArray[i].CLUTHeader->data =
                    (void*)((unsigned int)palette +
                            (unsigned int)palette->descriptorArray[i].CLUTHeader->data);
                palette->descriptorArray[i].CLUTHeader->unpacked = true;
            }
        }
    }
}

// 0x801DF484
// radGcnMemcardDriveCreate (radDrive.cpp calls it by this name).
extern "C" void fn_801DF484(radDrive** drive, int unk, const char* driveName,
                            radMemoryAllocator allocator) {
    *drive = new (allocator) radGcnMemcardDrive(unk, driveName);
}

// 0x801DF4DC
radGcnMemcardDrive::radGcnMemcardDrive(int unk, const char* driveName) : radDrive(unk, driveName) {
    m_state = 0;
    m_createSize = (unsigned int)-1;
    m_mountCount = 0;
    m_workArea = 0;
    m_mountCallback = 0;
    m_mountFlags = 0;
    m_mountState = 0;
    if (!s_cardInitialized) {
        char message[0x100];
        fn_800DFB44();
        s_cardInitialized = true;
        s_diskID = fn_800D8AA4();
        sprintf(message, "Game Name: %s, Company Name: %s\n", s_diskID->gameName,
                s_diskID->company);
    }
    for (int i = 0; i < 8; i++) {
        m_files[i].m_info.length = -1;
    }
    m_channel = driveName[strlen(driveName) - 2] - 'A';
    s_drives[m_channel] = this;
    m_status = Complete;
}

// 0x801DF5E4
radGcnMemcardDrive::~radGcnMemcardDrive() {}

// 0x801DF64C
unsigned int radGcnMemcardDrive::GetCapabilities() {
    return 0xF;
}

// 0x801DF654
int radGcnMemcardDrive::Initialize() {
    if (s_busy) {
        return Queued;
    }
    s_activeDrive = this;
    s_busy = true;
    m_unkC = 3;
    m_unk10 = 0;
    char letter[2];
    letter[0] = 'A' + m_channel;
    letter[1] = 0;
    strcpy(m_driveName, "GCN Memcard ");
    strcat(m_driveName, letter);
    m_operation = 0;
    m_state = 0;
    m_lastError = 0;
    m_status = InProgress;
    InitializeCallback(m_channel, 0);
    return ServiceDrive();
}

// 0x801DF70C
int radGcnMemcardDrive::OpenFile(const char* fileName, int flags, bool writeAccess,
                                 unsigned int* handle, unsigned int* size) {
    if (s_busy) {
        return Queued;
    }
    s_activeDrive = this;
    s_busy = true;
    m_operation = 1;
    m_state = 0;
    ConvertName(fileName, m_request.m_fileName);
    m_args.open.m_mode = flags;
    m_args.open.m_writeAccess = writeAccess;
    m_args.open.m_pHandle = handle;
    m_args.open.m_createSize = m_createSize;
    m_args.open.m_pSize = size;
    m_args.open.m_pIconData = 0;
    m_args.open.m_iconDataSize = 0;
    m_lastError = 0;
    m_status = InProgress;
    OpenCallback(m_channel, 0);
    return ServiceDrive();
}

// 0x801DF7C8
// NONMATCHING: GC backend, regalloc/scheduling only (target frame larger)
int radGcnMemcardDrive::CloseFile(unsigned int* handle) {
    if (s_busy) {
        return Queued;
    }
    s_activeDrive = this;
    s_busy = true;
    m_operation = 2;
    m_state = 0;
    m_request.file.m_handle = *handle;
    m_lastError = 0;
    m_status = InProgress;
    CloseCallback(m_channel, 0);
    return ServiceDrive();
}

// 0x801DF850
// NONMATCHING: GC backend, regalloc/scheduling only (target frame larger)
int radGcnMemcardDrive::ReadFile(unsigned int* handle, unsigned int position, void* buffer,
                                 unsigned int bytes, unsigned int* bytesRead) {
    bool misaligned = false;
    if ((unsigned int)buffer & 0x1F) {
        misaligned = true;
    }
    if (bytes & 0x1FFF) {
        misaligned = true;
    }
    if (misaligned) {
        m_lastError = 7;
        return Error;
    }
    if (s_busy) {
        return Queued;
    }
    s_activeDrive = this;
    s_busy = true;
    m_operation = 3;
    m_state = 0;
    m_request.file.m_handle = *handle;
    m_request.file.m_position = position;
    m_request.file.m_buffer = buffer;
    m_request.file.m_size = bytes;
    m_request.file.m_pBytesDone = bytesRead;
    *m_request.file.m_pBytesDone = 0;
    m_lastError = 0;
    m_status = InProgress;
    ReadCallback(m_channel, 0);
    return ServiceDrive();
}

// 0x801DF928
int radGcnMemcardDrive::WriteFile(unsigned int* handle, unsigned int position, const void* data,
                                  unsigned int bytes, unsigned int* bytesWritten,
                                  unsigned int* size) {
    bool misaligned = false;
    if (position & 0x1FFF) {
        misaligned = true;
    }
    if ((unsigned int)data & 0x1F) {
        misaligned = true;
    }
    if (bytes & 0x1FFF) {
        misaligned = true;
    }
    if (misaligned) {
        m_lastError = 7;
        return Error;
    }
    if (s_busy) {
        return Queued;
    }
    s_activeDrive = this;
    s_busy = true;
    m_operation = 4;
    m_state = 0;
    m_request.file.m_handle = *handle;
    m_request.file.m_position = position;
    m_request.file.m_buffer = (void*)data;
    m_request.file.m_size = bytes;
    m_request.file.m_pBytesDone = bytesWritten;
    m_request.file.m_pFileSize = size;
    *m_request.file.m_pBytesDone = 0;
    m_lastError = 0;
    m_status = InProgress;
    WriteCallback(m_channel, 0);
    return ServiceDrive();
}

// 0x801DFA10
int radGcnMemcardDrive::DestroyFile(const char* fileName) {
    if (s_busy) {
        return Queued;
    }
    s_activeDrive = this;
    s_busy = true;
    m_operation = 6;
    m_state = 0;
    ConvertName(fileName, m_request.m_fileName);
    m_lastError = 0;
    m_status = InProgress;
    DestroyCallback(m_channel, 0);
    return ServiceDrive();
}

// 0x801DFAA0
int radGcnMemcardDrive::FindFirst(const char* spec, radDirectoryEntry* entry,
                                  unsigned int* handle) {
    if (s_busy) {
        return Queued;
    }
    s_activeDrive = this;
    s_busy = true;
    m_operation = 5;
    m_state = 0;
    strcpy(m_request.m_fileName, spec);
    m_args.find.m_pEntry = entry;
    m_args.find.m_pHandle = handle;
    m_lastError = 0;
    m_status = InProgress;
    FindCallback(m_channel, 0);
    return ServiceDrive();
}

// 0x801DFB3C
int radGcnMemcardDrive::FindNext(unsigned int* handle, radDirectoryEntry* entry) {
    if (s_busy) {
        return Queued;
    }
    s_activeDrive = this;
    s_busy = true;
    if (!IsMounted()) {
        SetError(CARD_RESULT_NOCARD);
        return Error;
    }
    radGcnMemcardFind* find = (radGcnMemcardFind*)*handle;
    find->m_index++;
    m_lastError = 0;
    FindNextFile(find, entry);
    if (entry->m_type == 2) {
        radGcnMemcardDrive* drive = GetDrive(m_channel);
        drive->CloseFind(drive->m_args.find.m_pHandle);
    }
    s_busy = false;
    s_activeDrive = 0;
    m_status = Complete;
    return ServiceDrive();
}

// 0x801DFC18
int radGcnMemcardDrive::FindClose(unsigned int* handle) {
    if (s_busy) {
        return Queued;
    }
    s_activeDrive = this;
    s_busy = true;
    CloseFind(handle);
    s_busy = false;
    s_activeDrive = 0;
    m_status = Complete;
    return ServiceDrive();
}

// 0x801DFC8C
int radGcnMemcardDrive::Format() {
    if (s_busy) {
        return Queued;
    }
    s_activeDrive = this;
    s_busy = true;
    m_operation = 7;
    m_state = 0;
    m_lastError = 0;
    m_status = InProgress;
    FormatCallback(m_channel, 0);
    return ServiceDrive();
}

// 0x801DFD10
int radGcnMemcardDrive::ServiceDrive() {
    return m_status;
}

// 0x801DFD18
static radGcnMemcardDrive* GetDrive(int channel) {
    return s_drives[channel];
}

// 0x801DFD28
// Drops a leading '/' or '\' and turns the others into '_'.
static void ConvertName(const char* name, char* cardName) {
    if (name == 0 || *name == 0) {
        *cardName = 0;
        return;
    }
    if (*name == '\\' || *name == '/') {
        name++;
    }
    while (*name != 0) {
        if (*name == '\\' || *name == '/') {
            *cardName = '_';
        } else {
            *cardName = *name;
        }
        name++;
        cardName++;
    }
    *cardName = 0;
}

// 0x801DFDA8
void radGcnMemcardDrive::SetError(int result) {
    switch (result) {
    case CARD_RESULT_ENCODING:
        m_lastError = 9;
        break;
    case CARD_RESULT_IOERROR:
    case CARD_RESULT_BROKEN:
        m_unkC = 5;
        m_lastError = 7;
        break;
    case -0x100: // wrong sector size (see MountCallback)
        m_unkC = 4;
        m_lastError = 8;
        break;
    case CARD_RESULT_WRONGDEVICE:
        m_unkC = 3;
        m_lastError = 3;
        break;
    case CARD_RESULT_BUSY:
    case CARD_RESULT_NOCARD:
        m_unkC = 1;
        m_lastError = 4;
        break;
    case CARD_RESULT_NOFILE:
        m_lastError = 1;
        break;
    case CARD_RESULT_NOENT:
    case CARD_RESULT_INSSPACE:
    case CARD_RESULT_LIMIT:
        m_lastError = 6;
        break;
    case CARD_RESULT_READY:
    case CARD_RESULT_UNLOCKED:
        m_lastError = 0;
        break;
    case CARD_RESULT_EXIST:
    case CARD_RESULT_NOPERM:
    case CARD_RESULT_NAMETOOLONG:
    default:
        m_lastError = 7;
        break;
    }
}

// 0x801DFE9C
void radGcnMemcardDrive::SetCreateSize(unsigned int size) {
    m_createSize = size;
}

// 0x801DFEA4
bool radGcnMemcardDrive::Probe() {
    s32 memSize = 0;
    s32 sectorSize = 0;
    s32 result = CARD_RESULT_BUSY;
    OSTick start = OSGetTick();
    OSTick now = start;
    while (result == CARD_RESULT_BUSY && (s32)(start - now) < 100) {
        result = fn_800E2990(m_channel, &memSize, &sectorSize);
        now = OSGetTick();
    }
    bool present = result >= 0;
    if (result >= 0) {
        m_unkC = 0;
        m_lastError = 0;
    } else {
        m_unkC = 1;
        m_lastError = 4;
    }
    return present;
}

// 0x801DFF4C
#pragma push
#pragma dont_inline on
void radGcnMemcardDrive::FindNextFile(radGcnMemcardFind* find, radDirectoryEntry* entry) {
    CARDStat stat;
    for (; find->m_index < CARD_MAX_FILE; find->m_index++) {
        if (fn_800E4F84(m_channel, find->m_index, &stat) >= 0 &&
            fn_801E2A50(stat.fileName, find->m_spec) &&
            fn_800FD8EC(stat.gameName, s_diskID->gameName, 4) == 0 &&
            fn_800FD8EC(stat.company, s_diskID->company, 2) == 0) {
            strcpy(entry->m_name, stat.fileName);
            entry->m_type = 0;
            return;
        }
    }
    entry->m_type = 2;
}
#pragma pop

// 0x801E001C
void radGcnMemcardDrive::CloseFind(unsigned int* handle) {
    if ((int)*handle != -1) {
        radGcnMemcardFind* find = (radGcnMemcardFind*)*handle;
        *handle = (unsigned int)-1;
        fn_801D1508(1, find);
        if (!IsMounted()) {
            SetError(CARD_RESULT_NOCARD);
        } else {
            SetError(Unmount());
        }
    }
}

// 0x801E009C
void radGcnMemcardDrive::Mount(int flags, CARDCallback callback) {
    bool callNow = true;
    s32 result = 0;
    m_wasMounted = IsMounted();
    m_mountCallback = callback;
    m_mountFlags = flags;
    m_mountState = 0;
    if (Probe()) {
        m_mountCount++;
        if (!m_wasMounted) {
            m_workArea = fn_801D15B8(m_thisAllocator, CARD_WORKAREA_SIZE, 0x20);
            result = fn_800E30D8(m_channel, m_workArea, DetachCallback, MountCallback);
            if (result == 0) {
                callNow = false;
            } else {
                DetachCallback(m_channel, result);
            }
        }
    }
    if (callNow) {
        m_mountCallback(m_channel, result);
    }
}

// 0x801E0180
// NONMATCHING: GC backend, regalloc/scheduling only (scheduling)
int radGcnMemcardDrive::Unmount() {
    int result = 0;
    bool wasMounted = IsMounted();
    if (!IsMounted()) {
        return CARD_RESULT_NOCARD;
    }
    m_mountCount--;
    if (wasMounted && !IsMounted()) {
        result = fn_800E3314(m_channel);
        fn_801D1654(m_thisAllocator, m_workArea);
        m_workArea = 0;
    }
    return result;
}

// 0x801E0218
// NONMATCHING: GC backend, regalloc/scheduling only (target frame larger)
static void MountCallback(s32 channel, s32 result) {
    radGcnMemcardDrive* drive = GetDrive(channel);
    if (!drive->IsMounted() && drive->m_mountState != 6) {
        drive->SetError(result);
        drive->m_mountState = 6;
        MountCallback(channel, result);
    } else if (drive->m_mountState == 0) {
        if ((unsigned int)(result + 3) <= 2 || result == CARD_RESULT_ENCODING ||
            result == CARD_RESULT_FATAL_ERROR || result == CARD_RESULT_IOERROR) {
            drive->m_mountState = 6;
            MountCallback(channel, result);
        } else {
            drive->m_mountState = 1;
            MountCallback(channel, result);
        }
    } else if (drive->m_mountState == 1) {
        if (drive->m_mountFlags & 2) {
            switch (result) {
            case CARD_RESULT_READY:
            case CARD_RESULT_BROKEN:
                drive->m_mountState = 2;
                result = fn_800E2968(channel, MountCallback);
                if (result < 0) {
                    if (result == CARD_RESULT_BROKEN) {
                        result = CARD_RESULT_ENCODING;
                    }
                    drive->m_mountState = 6;
                    MountCallback(channel, result);
                }
                break;
            default:
                drive->m_mountState = 6;
                MountCallback(channel, result);
                break;
            }
        } else {
            drive->m_mountState = 3;
            MountCallback(channel, result);
        }
    } else if (drive->m_mountState == 2) {
        switch (result) {
        case CARD_RESULT_READY:
            drive->m_mountState = 3;
            break;
        case CARD_RESULT_BROKEN:
        case CARD_RESULT_ENCODING:
            drive->m_mountState = 6;
            break;
        default:
            drive->m_mountState = 6;
            break;
        }
        MountCallback(channel, result);
    } else if (drive->m_mountState == 3) {
        if (result < 0) {
            drive->Unmount();
            drive->SetError(result);
            drive->m_mountState = 6;
            MountCallback(channel, result);
        } else {
            drive->m_mountState = 4;
            bool done = true;
            if (!drive->m_wasMounted && (drive->m_mountFlags & 4)) {
                // a "~name" left over from an interrupted save: finish its rename, or delete it
                radGcnMemcardFind find;
                radDirectoryEntry entry;
                find.m_index = 0;
                strcpy(find.m_spec, "~*");
                drive->FindNextFile(&find, &entry);
                if (entry.m_type == 2) {
                    drive->m_mountState = 4;
                } else if (entry.m_type == 0) {
                    CARDFileInfo info;
                    char* name = entry.m_name + 1;
                    drive->m_mountState = 3;
                    s32 openResult = fn_800E3E24(channel, name, &info);
                    if (openResult >= 0) {
                        fn_800E3F9C(&info);
                    }
                    if (openResult == CARD_RESULT_NOFILE) {
                        done = false;
                        result = fn_800E5224(channel, entry.m_name, name, MountCallback);
                        if (result < 0) {
                            MountCallback(channel, result);
                        }
                    } else {
                        done = false;
                        result = fn_800E4C7C(channel, entry.m_name, MountCallback);
                        if (result < 0) {
                            MountCallback(channel, result);
                        }
                    }
                }
            }
            if (done) {
                MountCallback(channel, result);
            }
        }
    } else if (drive->m_mountState == 4) {
        if (result < 0) {
            drive->Unmount();
            drive->m_mountState = 6;
        } else {
            drive->m_mountState = 5;
            if (drive->m_mountFlags & 8) {
                drive->UpdateFreeSpace();
            }
        }
        MountCallback(channel, result);
    } else if (drive->m_mountState == 5) {
        if (result < 0) {
            drive->Unmount();
            drive->m_mountState = 6;
        } else {
            drive->m_mountState = 6;
            if ((drive->m_mountFlags & 8) && (drive->m_mountFlags & 0x10)) {
                u32 sectorSize = 0;
                result = fn_800DFE84(channel, &sectorSize);
                if (sectorSize != 0x2000) {
                    result = -0x100;
                    drive->Unmount();
                }
            }
        }
        MountCallback(channel, result);
    } else if (drive->m_mountState == 6) {
        drive->SetError(result);
        drive->m_mountCallback(channel, result);
    }
}

// 0x801E077C
// NONMATCHING: GC backend, regalloc/scheduling only (target frame larger)
static void DetachCallback(s32 channel, s32 result) {
    radGcnMemcardDrive* drive = GetDrive(channel);
    drive->Probe();
    drive->m_mountCount = 0;
    drive->UpdateFreeSpace();
    if (drive->m_workArea != 0) {
        fn_801D1654(drive->m_thisAllocator, drive->m_workArea);
        drive->m_workArea = 0;
    }
}

// 0x801E07DC
bool radGcnMemcardDrive::IsMounted() {
    return m_mountCount > 0;
}

// 0x801E07FC
void radGcnMemcardDrive::UpdateFreeSpace() {
    if (m_mountCount > 0) {
        s32 bytesNotUsed = 0;
        s32 filesNotUsed = 0;
        if (fn_800DFD34(m_channel, &bytesNotUsed, &filesNotUsed) == 0) {
            m_unk10 = bytesNotUsed;
            if (filesNotUsed == 0) {
                m_unk10 = 0;
            }
        }
    } else {
        m_unk10 = 0;
    }
}

// The end of every CARD operation (spelled out at each use in the binary).
inline void Finish(radGcnMemcardDrive* drive) {
    s_busy = false;
    s_activeDrive = 0;
    drive->m_lastError = 0;
    drive->m_status = radDrive::Complete;
}

inline void Fail(radGcnMemcardDrive* drive) {
#ifdef PORT
    port_log("[card] operation %d failed in state %d, error %d: %s", drive->m_operation, drive->m_state,
             drive->m_lastError, drive->m_errorMessage);
#endif
    s_busy = false;
    s_activeDrive = 0;
    drive->m_status = radDrive::Error;
}

// 0x801E0878
// NONMATCHING: GC backend, regalloc/scheduling only (target frame larger)
static void InitializeCallback(s32 channel, s32 result) {
    radGcnMemcardDrive* drive = GetDrive(channel);
    if (drive->m_state == 0) {
        drive->m_state = 1;
        drive->Mount(-1, InitializeCallback);
    } else if (drive->m_mountCount <= 0 && drive->m_state != 2) {
        drive->SetError(result);
        drive->m_state = 2;
        InitializeCallback(channel, result);
    } else if (drive->m_state == 1) {
        drive->SetError(result);
        drive->m_state = 2;
        InitializeCallback(channel, drive->Unmount());
    } else if (drive->m_state == 2) {
        Finish(drive);
    }
}

// 0x801E09D0
// NONMATCHING: GC backend, regalloc/scheduling only (target frame larger)
static void OpenCallback(s32 channel, s32 result) {
    radGcnMemcardDrive* drive = GetDrive(channel);
    unsigned int handle = *drive->m_args.open.m_pHandle;
    int mode = drive->m_args.open.m_mode;
    if (drive->m_state == 0) {
        drive->m_lastError = 7;
        unsigned int newHandle = drive->NewHandle(drive->m_args.open.m_writeAccess);
        *drive->m_args.open.m_pHandle = newHandle;
        drive->m_state = 1;
        OpenCallback(channel, result);
    } else if (drive->m_state == 1) {
        drive->m_state = 2;
        drive->Mount(-1, OpenCallback);
    } else if (drive->m_mountCount <= 0 && drive->m_state != 14) {
        drive->SetError(CARD_RESULT_NOCARD);
        drive->m_state = 14;
        OpenCallback(channel, CARD_RESULT_NOCARD);
    } else if (drive->m_state == 2) {
        if (result == 0) {
            if (mode == 2) {
                drive->m_state = 5;
            } else {
                drive->m_state = 3;
            }
            OpenCallback(channel, 0);
        } else {
            drive->SetError(result);
            drive->m_state = 14;
            OpenCallback(channel, result);
        }
    } else if (drive->m_state == 3) {
        drive->m_state = 4;
        OpenCallback(channel, fn_800E3E24(drive->m_channel, drive->m_request.m_fileName,
                                          drive->GetFileInfo(handle)));
    } else if (drive->m_state == 4) {
        if (result == 0) {
            if (mode == 3 && drive->m_unk10 >= 0x8000) {
                CARDFileInfo* info = drive->GetFileInfo(handle);
                drive->m_state = 12;
                drive->m_files[handle - 1].m_replacing = true;
                drive->m_files[handle - 1].m_replacedFileNo = info->fileNo;
                fn_800E3F9C(info);
                OpenCallback(channel, 0);
            } else {
                drive->m_state = 13;
                OpenCallback(channel, 0);
            }
        } else if (mode == 3 || mode == 1) {
            drive->m_state = 5;
            OpenCallback(channel, 0);
        } else {
            drive->SetError(result);
            drive->m_state = 14;
            OpenCallback(channel, 0);
        }
    } else if (drive->m_state == 5) {
        char comment[0x20];
        int skip;
        if (drive->m_request.m_fileName[0] == '~') {
            skip = 1;
        } else {
            skip = 0;
        }
        fn_80100E74(comment, &drive->m_request.m_fileName[skip], 0x20);
        drive->m_state = 6;
        new (1) radGcnMemcardGenerateIconsAsync(channel, comment, &drive->m_args.open.m_pIconData,
                                                &drive->m_args.open.m_iconDataSize,
                                                &drive->m_args.open.m_stat, OpenCallback);
    } else if (drive->m_state == 6) {
        drive->m_state = 7;
        s32 r = fn_800E4128(drive->m_channel, drive->m_request.m_fileName,
                            drive->m_args.open.m_createSize + drive->m_args.open.m_iconDataSize,
                            drive->GetFileInfo(handle), OpenCallback);
        if (r != 0) {
            OpenCallback(channel, r);
        }
    } else if (drive->m_state == 7) {
        if (result == 0) {
            drive->m_files[handle - 1].m_tempFileNo = drive->GetFileInfo(handle)->fileNo;
            drive->UpdateFreeSpace();
            drive->m_state = 8;
            OpenCallback(channel, 0);
        } else {
            drive->m_state = 9;
            OpenCallback(channel, result);
        }
    } else if (drive->m_state == 8) {
        drive->m_state = 9;
        s32 r = fn_800E4998(drive->GetFileInfo(handle), drive->m_args.open.m_pIconData,
                            drive->m_args.open.m_iconDataSize, 0, OpenCallback);
        if (r < 0) {
            OpenCallback(channel, r);
        }
    } else if (drive->m_state == 9) {
        if (drive->m_args.open.m_pIconData != 0) {
            fn_801D1654(1, drive->m_args.open.m_pIconData);
        }
        if (result < 0) {
            drive->SetError(result);
            drive->m_state = 14;
            OpenCallback(channel, 0);
        } else {
            CARDStat stat;
            CARDFileInfo* info = drive->GetFileInfo(handle);
            fn_800E4F84(channel, info->fileNo, &stat);
            stat.bannerFormat = drive->m_args.open.m_stat.bannerFormat;
            stat.iconAddr = drive->m_args.open.m_stat.iconAddr;
            stat.iconFormat = drive->m_args.open.m_stat.iconFormat;
            stat.iconSpeed = drive->m_args.open.m_stat.iconSpeed;
            stat.commentAddr = drive->m_args.open.m_stat.commentAddr;
            memcpy(stat.gameName, s_diskID->gameName, 4);
            memcpy(stat.company, s_diskID->company, 2);
            drive->m_state = 10;
            s32 r = fn_800E50B0(channel, info->fileNo, &stat, OpenCallback);
            if (r < 0) {
                OpenCallback(channel, r);
            }
        }
    } else if (drive->m_state == 10) {
        if (result < 0) {
            drive->SetError(result);
            drive->m_state = 14;
        } else {
            drive->m_state = 13;
        }
        OpenCallback(channel, result);
    } else if (drive->m_state == 12) {
        char tempName[0x104];
        tempName[0] = '~';
        strcpy(tempName + 1, drive->m_request.m_fileName);
        strcpy(drive->m_request.m_fileName, tempName);
        drive->m_state = 5;
        OpenCallback(channel, result);
    } else if (drive->m_state == 13) {
        CARDStat stat;
        fn_800E4F84(drive->m_channel, drive->GetFileInfo(handle)->fileNo, &stat);
        *drive->m_args.open.m_pSize = stat.length;
        drive->UpdateFreeSpace();
        Finish(drive);
    } else if (drive->m_state == 14) {
        drive->UpdateFreeSpace();
        drive->Unmount();
        drive->m_files[handle - 1].m_info.length = -1;
        sprintf(drive->m_errorMessage, "Failed to open file %s on card\n",
                drive->m_request.m_fileName);
        Fail(drive);
    }
}

// 0x801E113C
radGcnMemcardGenerateIconsAsync::radGcnMemcardGenerateIconsAsync(
    int channel, const char* comment, void** ppIconData, unsigned int* pIconDataSize,
    CARDStat* stat, CARDCallback callback)
    : radRefCount(0), m_channel(channel), m_failed(true), m_ppIconData(ppIconData),
      m_pIconDataSize(pIconDataSize), m_pStat(stat), m_callback(callback), m_pBannerFile(0),
      m_pIconFile(0), m_pInformation(0), m_pBanner(0), m_pIcons(0) {
    AddRef();
    IRadPlatform* platform = fn_801E3460();
    platform->AddRef();
    platform->GetMemcardInformation(&m_pInformation);
    if (comment != 0) {
        strcpy(m_comment, comment);
    } else {
        m_comment[0] = 0;
    }
#ifdef PORT
    // The banner and icon files are big-endian GameCube data (BNR1, TPL) that the code below reads
    // in place; on the port nothing shows card icons anyway. Report a file without banner, icons or
    // comment, so CARDSetStatus gets a valid status and the save data starts at offset 0.
    if (m_pInformation != 0) {
        m_pInformation->Release();
        m_pInformation = 0;
    }
    *m_ppIconData = 0;
    *m_pIconDataSize = 0;
    m_pStat->bannerFormat = 0;
    m_pStat->iconAddr = 0xFFFFFFFF;
    m_pStat->iconFormat = 0;
    m_pStat->iconSpeed = 0;
    m_pStat->commentAddr = 0xFFFFFFFF;
    m_failed = false;
#endif
    if (m_pInformation != 0) {
        fn_801DA96C(&m_pBannerFile, "opening.bnr", false, 0, 0, 0, m_thisAllocator, 0);
        m_pBannerFile->SetPositionAsync(0);
        m_pBanner = fn_801D15B8(m_thisAllocator, 0x1960, 0x20);
        m_pBannerFile->ReadAsync(m_pBanner, 0x1960);
        m_pBannerFile->AddCompletionCallback(this, 0);
    }
    platform->Release();
    Release();
}

// 0x801E1318
void radGcnMemcardGenerateIconsAsync::Release() {
    radRefCount::Release();
}

// 0x801E1374
void radGcnMemcardGenerateIconsAsync::AddRef() {
    radRefCount::AddRef();
}

// 0x801E1384
// NONMATCHING: GC backend, regalloc/scheduling only (target frame larger)
// CloseFile. Closes the CARD file, deletes the file the handle replaces (if any) and
// renames the "~name" temporary to "name".
static void CloseCallback(s32 channel, s32 result) {
    radGcnMemcardDrive* drive = GetDrive(channel);
    if (drive->m_mountCount <= 0 && drive->m_state != 5 && drive->m_state != 6) {
        drive->m_state = 6;
        drive->SetError(CARD_RESULT_NOCARD);
        drive->Probe();
        if (drive->m_lastError == 0) {
            drive->m_lastError = 7;
        }
        CloseCallback(channel, CARD_RESULT_NOCARD);
    } else if (drive->m_state == 0) {
        drive->m_state = 1;
        CloseCallback(channel, result);
    } else if (drive->m_state == 1) {
        drive->m_state = 4;
        int closeResult = fn_800E3F9C(drive->GetFileInfo(drive->m_request.file.m_handle));
        int replacedFileNo = -1;
        drive->GetReplacedFileNo(drive->m_request.file.m_handle, &replacedFileNo);
        if (drive->m_files[drive->m_request.file.m_handle - 1].m_replacing && replacedFileNo >= 0) {
            drive->m_state = 3;
            result = fn_800E4B50(channel, replacedFileNo, CloseCallback);
            if (result < 0) {
                CloseCallback(channel, result);
            }
        } else {
            CloseCallback(channel, closeResult);
        }
    } else if (drive->m_state == 3) {
        if (result < 0) {
            drive->SetError(result);
            drive->m_state = 6;
            CloseCallback(channel, result);
        } else {
            drive->m_state = 4;
            int tempFileNo = -1;
            bool done = true;
            drive->GetTempFileNo(drive->m_request.file.m_handle, &tempFileNo);
            if (tempFileNo >= 0) {
                CARDStat stat;
                char name[0x104];
                result = fn_800E4F84(channel, tempFileNo, &stat);
                if (result >= 0) {
                    strcpy(name, stat.fileName);
                    done = false;
                    result = fn_800E5224(channel, name, name + 1, CloseCallback);
                    if (result < 0) {
                        CloseCallback(channel, result);
                    }
                } else {
                    drive->SetError(result);
                    drive->m_state = 6;
                }
            }
            if (done) {
                CloseCallback(channel, result);
            }
        }
    } else if (drive->m_state == 4) {
        if (result < 0) {
            drive->SetError(result);
            drive->m_state = 6;
        } else {
            drive->m_state = 5;
        }
        CloseCallback(channel, result);
    } else if (drive->m_state == 5) {
        if (drive->m_mountCount > 0) {
            drive->UpdateFreeSpace();
            drive->Unmount();
        }
        drive->m_files[drive->m_request.file.m_handle - 1].m_info.length = -1;
        Finish(drive);
    } else if (drive->m_state == 6) {
        if (drive->m_mountCount > 0) {
            drive->UpdateFreeSpace();
            drive->Unmount();
        }
        drive->m_files[drive->m_request.file.m_handle - 1].m_info.length = -1;
        Fail(drive);
    }
}

// 0x801E17E4
// NONMATCHING: GC backend, regalloc/scheduling only (target frame larger)
// WriteFile.
static void ReadCallback(s32 channel, s32 result) {
    radGcnMemcardDrive* drive = GetDrive(channel);
    if (drive->m_mountCount <= 0 && drive->m_state != 5) {
        drive->SetError(result);
        drive->m_state = 5;
        ReadCallback(channel, result);
    } else if (drive->m_state == 0) {
        drive->m_lastError = 7;
        if (!drive->Probe()) {
            drive->m_state = 5;
        } else {
            CARDStat stat;
            fn_800E4F84(channel, drive->GetFileInfo(drive->m_request.file.m_handle)->fileNo,
                        &stat);
            unsigned int offset = stat.offsetData;
            if (offset & 0x1FFF) {
                offset = (offset & ~0x1FFF) + 0x2000;
            }
            drive->m_request.file.m_position += offset;
            drive->m_state = 1;
        }
        ReadCallback(channel, 0);
    } else if (drive->m_state == 1) {
        drive->m_state = 2;
        s32 r = fn_800E2968(drive->m_channel, ReadCallback);
        if (r != 0) {
            ReadCallback(drive->m_channel, r);
        }
    } else if (drive->m_state == 2) {
        if (result < 0) {
            drive->SetError(result);
            drive->m_state = 5;
            ReadCallback(channel, result);
        } else {
            drive->m_state = 3;
            *drive->m_request.file.m_pBytesDone += drive->m_request.file.m_size;
            result = fn_800E4630(drive->GetFileInfo(drive->m_request.file.m_handle),
                                 drive->m_request.file.m_buffer, drive->m_request.file.m_size,
                                 drive->m_request.file.m_position, ReadCallback);
            if (result < 0) {
                ReadCallback(channel, result);
            }
        }
    } else if (drive->m_state == 3) {
        if (result < 0) {
            drive->SetError(result);
            drive->m_state = 5;
        } else {
            drive->m_state = 4;
        }
        ReadCallback(channel, result);
    } else if (drive->m_state == 4) {
        Finish(drive);
    } else if (drive->m_state == 5) {
        strcpy(drive->m_errorMessage, "Failed to read from file.\n");
        Fail(drive);
    }
}

// 0x801E1A38
// NONMATCHING: GC backend, regalloc/scheduling only (target frame larger)
// ReadFile.
static void WriteCallback(s32 channel, s32 result) {
    radGcnMemcardDrive* drive = GetDrive(channel);
    if (drive->m_mountCount <= 0 && drive->m_state != 5) {
        drive->SetError(result);
        drive->m_state = 5;
        WriteCallback(channel, result);
    } else if (drive->m_state == 0) {
        drive->m_lastError = 7;
        if (!drive->m_files[drive->m_request.file.m_handle - 1].m_writeAccess) {
            drive->m_state = 5;
        } else if (!drive->Probe()) {
            drive->m_state = 5;
        } else {
            CARDStat stat;
            fn_800E4F84(channel, drive->m_files[drive->m_request.file.m_handle - 1].m_info.fileNo,
                        &stat);
            unsigned int offset = stat.offsetData;
            if (offset & 0x1FFF) {
                offset = (offset & ~0x1FFF) + 0x2000;
            }
            drive->m_request.file.m_position += offset;
            drive->m_state = 1;
        }
        WriteCallback(channel, 0);
    } else if (drive->m_state == 1) {
        drive->m_state = 2;
        s32 r = fn_800E2968(drive->m_channel, WriteCallback);
        if (r != 0) {
            WriteCallback(drive->m_channel, r);
        }
    } else if (drive->m_state == 2) {
        if (result < 0) {
            drive->SetError(result);
            drive->m_state = 5;
            WriteCallback(channel, result);
        } else {
            CARDStat stat;
            drive->m_state = 3;
            unsigned int size = drive->m_request.file.m_size;
            *drive->m_request.file.m_pBytesDone += size;
            if (fn_800E4F84(drive->m_channel,
                            drive->GetFileInfo(drive->m_request.file.m_handle)->fileNo,
                            &stat) >= 0) {
                *drive->m_request.file.m_pFileSize = stat.length;
            }
            result = fn_800E4998(drive->GetFileInfo(drive->m_request.file.m_handle),
                                 drive->m_request.file.m_buffer, size,
                                 drive->m_request.file.m_position, WriteCallback);
            if (result < 0) {
                WriteCallback(channel, result);
            }
        }
    } else if (drive->m_state == 3) {
        if (result < 0) {
            drive->SetError(result);
            drive->m_state = 5;
        } else {
            drive->m_state = 4;
        }
        WriteCallback(channel, result);
    } else if (drive->m_state == 4) {
        Finish(drive);
    } else if (drive->m_state == 5) {
        strcpy(drive->m_errorMessage, "Failed to read from file.\n");
        Fail(drive);
    }
}

// 0x801E1CE8
// NONMATCHING: GC backend, regalloc/scheduling only (target frame larger)
// FindFirst / FindNext.
static void FindCallback(s32 channel, s32 result) {
    radGcnMemcardDrive* drive = GetDrive(channel);
    if (drive->m_state == 0) {
        drive->m_lastError = 7;
        drive->CloseFind(drive->m_args.find.m_pHandle);
        radGcnMemcardFind* find = (radGcnMemcardFind*)fn_801D1564(1, sizeof(radGcnMemcardFind));
        ConvertName(drive->m_request.m_fileName, find->m_spec);
        find->m_index = 0;
        *drive->m_args.find.m_pHandle = (unsigned int)find;
        drive->m_state = 1;
        drive->Mount(-1, FindCallback);
    } else if (drive->m_mountCount <= 0 && drive->m_state != 3) {
        drive->SetError(CARD_RESULT_NOCARD);
        drive->m_state = 3;
        FindCallback(channel, CARD_RESULT_NOCARD);
    } else if (drive->m_state == 1) {
        radGcnMemcardFind* find = (radGcnMemcardFind*)*drive->m_args.find.m_pHandle;
        if (result < 0) {
            drive->SetError(result);
            drive->m_state = 3;
            FindCallback(channel, result);
        } else {
            drive->FindNextFile(find, drive->m_args.find.m_pEntry);
            drive->m_lastError = 0;
            drive->m_state = 2;
            FindCallback(channel, result);
        }
    } else if (drive->m_state == 2) {
        Finish(drive);
    } else if (drive->m_state == 3) {
        strcpy(drive->m_errorMessage, "Find files operation failed\n");
        Fail(drive);
    }
}

// 0x801E1EC4
// NONMATCHING: GC backend, regalloc/scheduling only (target frame larger)
// DestroyFile.
static void DestroyCallback(s32 channel, s32 result) {
    radGcnMemcardDrive* drive = GetDrive(channel);
    if (drive->m_state == 0) {
        drive->m_lastError = 7;
        if (!drive->Probe()) {
            drive->m_state = 5;
        } else {
            drive->m_state = 1;
        }
        DestroyCallback(channel, 0);
    } else if (drive->m_state == 1) {
        drive->m_state = 2;
        drive->Mount(-1, DestroyCallback);
    } else if (drive->m_mountCount <= 0 && drive->m_state != 5 && drive->m_state != 4) {
        drive->SetError(result);
        drive->m_state = 5;
        DestroyCallback(channel, result);
    } else if (drive->m_state == 2) {
        if (result < 0) {
            drive->SetError(result);
            drive->m_state = 5;
            DestroyCallback(channel, result);
        } else {
            drive->m_state = 3;
            result = fn_800E4C7C(channel, drive->m_request.m_fileName, DestroyCallback);
            if (result < 0) {
                DestroyCallback(channel, result);
            }
        }
    } else if (drive->m_state == 3) {
        drive->Unmount();
        drive->UpdateFreeSpace();
        if (result < 0) {
            drive->SetError(result);
            drive->m_state = 5;
        } else {
            drive->m_state = 4;
        }
        DestroyCallback(channel, result);
    } else if (drive->m_state == 4) {
        Finish(drive);
    } else if (drive->m_state == 5) {
        strcpy(drive->m_errorMessage, "Failed to destroy file [");
        strcat(drive->m_errorMessage, drive->m_request.m_fileName);
        strcat(drive->m_errorMessage, "]\n");
        Fail(drive);
    }
}

// 0x801E2168
// NONMATCHING: GC backend, regalloc/scheduling only (target frame larger)
// Format.
static void FormatCallback(s32 channel, s32 result) {
    radGcnMemcardDrive* drive = GetDrive(channel);
    if (drive->m_state == 0) {
        drive->m_lastError = 7;
        if (!drive->Probe()) {
            drive->m_state = 5;
        } else {
            drive->m_state = 1;
        }
        FormatCallback(channel, 0);
    } else if (drive->m_state == 1) {
        drive->m_state = 2;
        drive->Mount(0x11, FormatCallback);
    } else if (drive->m_mountCount <= 0 && drive->m_state != 5 && drive->m_state != 4) {
        drive->SetError(result);
        drive->m_state = 5;
        FormatCallback(channel, result);
    } else if (drive->m_state == 2) {
        switch (result) {
        case CARD_RESULT_READY:
        case CARD_RESULT_BROKEN:
        case CARD_RESULT_ENCODING:
            drive->m_state = 3;
            result = fn_800E3B5C(channel, FormatCallback);
            if (result < 0) {
                FormatCallback(channel, result);
            }
            break;
        default:
            drive->SetError(result);
            drive->m_unkC = 3;
            drive->m_state = 5;
            FormatCallback(channel, result);
            break;
        }
    } else if (drive->m_state == 3) {
        drive->Unmount();
        if (result < 0) {
            drive->Probe();
            drive->m_unkC = 3;
            drive->SetError(result);
            drive->m_state = 5;
        } else {
            drive->m_unkC = 0;
            drive->m_state = 4;
        }
        FormatCallback(channel, result);
    } else if (drive->m_state == 4) {
        Finish(drive);
    } else if (drive->m_state == 5) {
        strcpy(drive->m_errorMessage, "Failed to format memory card\n");
        Fail(drive);
    }
}

// 0x801E23D8
// NONMATCHING: GC backend, regalloc/scheduling only (target frame 0x18 larger)
void radGcnMemcardGenerateIconsAsync::OnFileOperationsComplete(void* userData) {
    int step = (int)userData;
    if (step == 0) {
        // the banner file is loaded: open the icon file
        if (*(unsigned int*)m_pBanner == 'BNR1') {
            radMemoryAllocator allocator = m_thisAllocator;
            fn_801DA96C(&m_pIconFile, m_pInformation->GetIconFile(), false, 0, 0, 0, allocator,
                        0);
            m_pIconFile->GetSizeAsync(&m_iconFileSize);
            m_pIconFile->AddCompletionCallback(this, (void*)1);
        }
    } else if (step == 1) {
        // have its size: read it
        m_pIcons = fn_801D15B8(m_thisAllocator, m_iconFileSize, 0x20);
        m_pIconFile->ReadAsync(m_pIcons, m_iconFileSize);
        m_pIconFile->AddCompletionCallback(this, (void*)2);
    } else if (step == 2) {
        int speed = m_pInformation->GetFormat();
        int anim = m_pInformation->GetUnk54();
        int clutIcon = -1;
        unsigned int size;
        unsigned int i;

        BindTPL((TPLPalette*)m_pIcons);
        size = 0x120;
        for (i = 0; i < ((TPLPalette*)m_pIcons)->numDescriptors && (int)i < 8; i++) {
            switch (fn_800EC970((TPLPalette*)m_pIcons, i)->textureHeader->format) {
            case GX_TF_RGB5A3:
                size += 0x800;
                break;
            case GX_TF_C8:
                clutIcon = i;
                size += 0x400;
                break;
            }
        }
        if (clutIcon >= 0) {
            size += 0x200;
        }
        if (size & 0x1FFF) {
            size = (size & ~0x1FFF) + 0x2000;
        }

        *m_ppIconData = fn_801D15B8(m_thisAllocator, size, 0x20);
        *m_pIconDataSize = size;
        m_pStat->bannerFormat &= ~CARD_STAT_ANIM_MASK;
        memset(*m_ppIconData, 0, size);

        char* data = (char*)*m_ppIconData;
        m_pStat->commentAddr = 0;
        strcpy(data, "The Simpsons(TM) Road Rage");
        if (m_comment != 0) {
            fn_80100E74(data + 0x20, m_comment, 0x20);
        } else {
            fn_80100E74(data + 0x20, m_pInformation->GetTitle(), 0x20);
        }
        m_pStat->iconAddr = (data + 0x40) - (char*)*m_ppIconData;
        m_pStat->bannerFormat = CARD_STAT_BANNER_RGB5A3;
        memcpy(data + 0x40, (char*)m_pBanner + 0x20, 0x1800);
        data += 0x1840;

        int shift = 0;
        for (i = 0; i < ((TPLPalette*)m_pIcons)->numDescriptors && (int)i < 8; i++, shift += 2) {
            switch (fn_800EC970((TPLPalette*)m_pIcons, i)->textureHeader->format) {
            case GX_TF_RGB5A3:
                m_pStat->iconFormat =
                    (m_pStat->iconFormat & ~(3 << shift)) | (CARD_STAT_ICON_RGB5A3 << shift);
                break;
            case GX_TF_C8:
                m_pStat->iconFormat =
                    (m_pStat->iconFormat & ~(3 << shift)) | (CARD_STAT_ICON_C8 << shift);
                break;
            }
            m_pStat->iconSpeed = (m_pStat->iconSpeed & ~(3 << shift)) | (speed << shift);
        }
        for (shift = i * 2; (int)i < 8; i++, shift += 2) {
            m_pStat->iconSpeed &= ~(3 << shift);
        }
        m_pStat->bannerFormat |= anim;

        clutIcon = -1;
        TPLDescriptor* descriptor;
        for (i = 0, shift = 0; i < ((TPLPalette*)m_pIcons)->numDescriptors && (int)i < 8; i++, shift += 2) {
            descriptor = fn_800EC970((TPLPalette*)m_pIcons, i);
            switch ((m_pStat->iconFormat >> shift) & 3) {
            case CARD_STAT_ICON_RGB5A3:
                memcpy(data, descriptor->textureHeader->data, 0x800);
                data += 0x800;
                break;
            case CARD_STAT_ICON_C8:
                memcpy(data, descriptor->textureHeader->data, 0x400);
                clutIcon = i;
                data += 0x400;
                break;
            }
        }
        if (clutIcon >= 0) {
            memcpy(data, fn_800EC970((TPLPalette*)m_pIcons, i)->CLUTHeader->data, 0x200);
        }
        m_failed = false;
    }
}

// 0x801E2860
radGcnMemcardGenerateIconsAsync::~radGcnMemcardGenerateIconsAsync() {
    if (m_pBannerFile != 0) {
        m_pBannerFile->Release();
    }
    if (m_pIconFile != 0) {
        m_pIconFile->Release();
    }
    if (m_pInformation != 0) {
        m_pInformation->Release();
    }
    if (m_pBanner != 0) {
        fn_801D1654(m_thisAllocator, m_pBanner);
    }
    if (m_pIcons != 0) {
        fn_801D1654(m_thisAllocator, m_pIcons);
    }
    if (m_callback != 0) {
        m_callback(m_channel, m_failed ? -4 : 0);
    }
}

// @rename 0x801E29A0 @4@__dt__31radGcnMemcardGenerateIconsAsyncFv
