#ifndef RADCORE_RADGCNMEMCARD_H
#define RADCORE_RADGCNMEMCARD_H

// radcore GameCube memory card support.
// radGcnMemcardInformation: the banner / comment description used when the memory card drive
// creates a save file (lives in the radplatform TU, see radplatform.h).
// radGcnMemcardDrive / radGcnMemcardGenerateIconsAsync: TU radgcnmemcarddrive.cpp, .text
// 0x801DF3AC-0x801E29A8 (src/radcore/radGcnMemcardDrive.cpp).

#include "radcore/radmemory.h" // radMemoryAllocator, radObject, radRefCount, IRefCount
#include "radcore/radfile.h"   // IRadFile, IRadFileCompletionCallback
#include "radcore/raddrive.h"  // radDrive
#include "sdk/card.h"

class IRadGcnMemcardInformation : public IRefCount {
public:
    virtual void SetTitle(const char* title) = 0;       // 0x10 (char[32] copy)
    virtual const char* GetTitle() = 0;                 // 0x14
    virtual void SetIconFile(const char* name) = 0;     // 0x18 (char[32] copy)
    virtual const char* GetIconFile() = 0;              // 0x1C
    virtual void SetFormat(int format) = 0;             // 0x20
    virtual int GetFormat() = 0;                        // 0x24
    virtual void SetUnk54(int value) = 0;               // 0x28
    virtual int GetUnk54() = 0;                         // 0x2C
};

class radGcnMemcardInformation : public IRadGcnMemcardInformation, public radRefCount {
public:
    virtual void AddRef();
    virtual void Release();
    virtual void SetTitle(const char* title);
    virtual const char* GetTitle();
    virtual void SetIconFile(const char* name);
    virtual const char* GetIconFile();
    virtual void SetFormat(int format);
    virtual int GetFormat();
    virtual void SetUnk54(int value);
    virtual int GetUnk54();

    radGcnMemcardInformation();
    virtual ~radGcnMemcardInformation();

    char m_title[32];    // 0x10 (default "Radical Entertainment Ltd.")
    char m_iconFile[32]; // 0x30 (default "")
    int m_format;        // 0x50 (default 2)
    int m_unk54;         // 0x54
};

// Builds a save file's banner / icon block (CARDStat banner + icons) for the memory card drive:
// reads the banner file (BNR1) the drive passes in, then the icon TPL named by the memcard
// information, and packs them into one 8 KB-aligned block.
// Part of the radGcnMemcardDrive TU (.text ..0x801E29A0; it starts in provisional
// radInstanceDrive).
class radGcnMemcardGenerateIconsAsync : public IRadFileCompletionCallback, public radRefCount {
public:
    virtual void AddRef();
    virtual void Release();
    virtual void OnFileOperationsComplete(void* userData);
    // 0x801E1120 (in provisional radInstanceDrive): opens "opening.bnr", reads it, then runs
    // OnFileOperationsComplete(0) when that completes.
    radGcnMemcardGenerateIconsAsync(int channel, const char* comment, void** ppIconData,
                                    unsigned int* pIconDataSize, CARDStat* stat,
                                    CARDCallback callback);
    virtual ~radGcnMemcardGenerateIconsAsync();

    int m_channel;                     // 0x10 (passed back to m_callback)
    bool m_failed;                     // 0x14
    void** m_ppIconData;               // 0x18 out: the banner / icon block
    unsigned int* m_pIconDataSize;     // 0x1C out: its size
    char m_comment[0x20];              // 0x20 second comment line ("" = memcard information title)
    CARDStat* m_pStat;                 // 0x40
    CARDCallback m_callback;           // 0x44
    IRadFile* m_pBannerFile;           // 0x48 "opening.bnr"
    IRadFile* m_pIconFile;             // 0x4C
    unsigned int m_iconFileSize;       // 0x50
    IRadGcnMemcardInformation* m_pInformation; // 0x54
    void* m_pBanner;                   // 0x58 banner file (BNR1)
    void* m_pIcons;                    // 0x5C icon file (TPL)
};

// A FindFirst / FindNext in progress (radMemoryAlloc'd from allocator 1). Its address is the find
// handle (-1: none).
struct radGcnMemcardFind {
    int m_index;        // 0x0 next CARD file number to look at
    char m_spec[0x104]; // 0x4 file name pattern
};

// One open file. Handles are 1-based indices into radGcnMemcardDrive::m_files.
struct radGcnMemcardFile {
    CARDFileInfo m_info;  // 0x0 (m_info.length == -1: entry free)
    bool m_writeAccess;   // 0x14
    bool m_replacing;     // 0x15 created as "~name"; replaces "name" on close
    int m_replacedFileNo; // 0x18 file number of the "name" being replaced (-1: none)
    int m_tempFileNo;     // 0x1C file number of the "~name" file (-1: none)
};

// The memory card drive ("MEMCARDA:" / "MEMCARDB:"). One CARD operation runs at a time over all
// drives (s_busy / s_activeDrive); each operation is a static CARD callback stepping through
// m_state. size 0x4C0
class radGcnMemcardDrive : public radDrive {
public:
    radGcnMemcardDrive(int unk, const char* driveName);
    virtual ~radGcnMemcardDrive();

    virtual unsigned int GetCapabilities();
    virtual int Initialize();
    virtual int OpenFile(const char* fileName, int flags, bool writeAccess, unsigned int* handle,
                         unsigned int* size);
    virtual int CloseFile(unsigned int* handle);
    virtual int ReadFile(unsigned int* handle, unsigned int position, void* buffer,
                         unsigned int bytes, unsigned int* bytesRead);
    virtual int WriteFile(unsigned int* handle, unsigned int position, const void* data,
                          unsigned int bytes, unsigned int* bytesWritten, unsigned int* size);
    virtual int Format();
    virtual int DestroyFile(const char* fileName);
    virtual int FindFirst(const char* spec, radDirectoryEntry* entry, unsigned int* handle);
    virtual int FindNext(unsigned int* handle, radDirectoryEntry* entry);
    virtual int FindClose(unsigned int* handle);
    virtual int ServiceDrive();
    virtual void SetCreateSize(unsigned int size);

    void SetError(int result);
    bool Probe();
    void FindNextFile(radGcnMemcardFind* find, radDirectoryEntry* entry);
    void CloseFind(unsigned int* handle);
    void Mount(int flags, CARDCallback callback);
    int Unmount();
    bool IsMounted();
    void UpdateFreeSpace();

    // Takes a free file slot; returns its handle, 0 if all are in use.
    unsigned int NewHandle(bool writeAccess) {
        for (unsigned int i = 0; i < 8; i++) {
            if ((unsigned int)m_files[i].m_info.length == 0xFFFFFFFF) {
                m_files[i].m_info.length = 0;
                m_files[i].m_writeAccess = writeAccess;
                m_files[i].m_replacing = false;
                m_files[i].m_replacedFileNo = -1;
                m_files[i].m_tempFileNo = -1;
                return i + 1;
            }
        }
        return 0;
    }
    CARDFileInfo* GetFileInfo(unsigned int handle) { return &m_files[handle - 1].m_info; }
    void GetReplacedFileNo(unsigned int handle, int* fileNo) {
        if (fileNo != 0) {
            *fileNo = m_files[handle - 1].m_replacedFileNo;
        }
    }
    void GetTempFileNo(unsigned int handle, int* fileNo) {
        if (fileNo != 0) {
            *fileNo = m_files[handle - 1].m_tempFileNo;
        }
    }

    int m_operation; // 0x204 (1 open, 2 close, 3 read, 4 write, 5 find, 6 destroy, 7 format)
    union {
        char m_fileName[0x104]; // 0x208 open / destroy / find
        struct {
            unsigned int m_handle;      // 0x208
            unsigned int m_position;    // 0x20C
            void* m_buffer;             // 0x210
            unsigned int m_size;        // 0x214
            unsigned int* m_pBytesDone; // 0x218
            unsigned int* m_pFileSize;  // 0x21C
        } file;
    } m_request;                        // 0x208
    union {
        struct {
            int m_mode;                 // 0x30C (1 open/create, 2 create, 3 replace)
            bool m_writeAccess;         // 0x310
            unsigned int* m_pHandle;    // 0x314
            unsigned int m_createSize;  // 0x318
            unsigned int* m_pSize;      // 0x31C
            void* m_pIconData;          // 0x320 banner / icon block
            unsigned int m_iconDataSize; // 0x324
            CARDStat m_stat;            // 0x328
        } open;
        struct {
            radDirectoryEntry* m_pEntry; // 0x30C
            unsigned int* m_pHandle;    // 0x310
        } find;
    } m_args;                           // 0x30C
    int m_state;          // 0x394 step of the CARD callback in progress
    int m_status;         // 0x398 radDrive::CompletionStatus of the operation
    int m_channel;        // 0x39C
    unsigned int m_createSize; // 0x3A0 data size of the files OpenFile creates (-1 by default)
    int m_mountCount;     // 0x3A4
    void* m_workArea;     // 0x3A8 CARDMount work area
    CARDCallback m_mountCallback; // 0x3AC
    int m_mountFlags;     // 0x3B0 (2 check, 4 clear stale "~" file, 8 free space, 0x10 sector size)
    int m_mountState;     // 0x3B4
    bool m_wasMounted;    // 0x3B8
    int m_3BC;            // 0x3BC unused
    radGcnMemcardFile m_files[8]; // 0x3C0
};

// radGcnMemcardInformationCreate. Kept on its fn_ name: done units call it that way.
extern "C" void fn_801E346C(IRadGcnMemcardInformation** information,
                            radMemoryAllocator allocator);

#endif
