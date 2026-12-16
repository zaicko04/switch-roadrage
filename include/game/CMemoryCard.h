#ifndef GAME_CMEMORYCARD_H
#define GAME_CMEMORYCARD_H

#include "game/EventListener.h"

#include "radcore/radfile.h" // IRadDrive, IRadFile and their callbacks, radMediaInfo, radDirectoryEntry

// Client callbacks (implemented by the GUI screens / BootCheck in other units).
class CMemoryCardStatusCallback {
public:
    virtual void OnMemoryCardStatus(int result, int mediaState) = 0;
};
class CMemoryCardSelectCardCallback {
public:
    virtual void OnMemoryCardSelectCard(int result) = 0;
};
class CMemoryCardFormatCallback {
public:
    virtual void OnMemoryCardFormat(int result) = 0;
};
class CMemoryCardLoadCallback {
public:
    virtual void OnMemoryCardLoad(int result) = 0;
};
class CMemoryCardSaveCallback {
public:
    virtual void OnMemoryCardSave(int result) = 0;
};
class CMemoryCardDeleteCallback {
public:
    virtual void OnMemoryCardDelete(int result) = 0;
};

class CMemoryCard;

// size 0xC
class CMemoryCardDriveCallback : public IRadDriveCompletionCallback {
public:
    CMemoryCardDriveCallback(CMemoryCard* owner);
    virtual void AddRef() { m_refCount++; }
    virtual void Release();
    virtual void OnDriveOperationsComplete(void* userData);
    virtual ~CMemoryCardDriveCallback();

    int m_refCount;        // 0x4
    CMemoryCard* m_owner;  // 0x8
};

// size 0xC
class CMemoryCardFileCallback : public IRadFileCompletionCallback {
public:
    CMemoryCardFileCallback(CMemoryCard* owner);
    virtual void AddRef() { m_refCount++; }
    virtual void Release();
    virtual void OnFileOperationsComplete(void* userData);
    virtual ~CMemoryCardFileCallback();

    int m_refCount;        // 0x4
    CMemoryCard* m_owner;  // 0x8
};

// size 0x8
class CMemoryCardDriveErrorCallback : public IRadDriveErrorCallback {
public:
    CMemoryCardDriveErrorCallback(CMemoryCard* owner);
    virtual bool OnDriveError(int error, const char* driveName, const char* fileName, void* userData);
    virtual ~CMemoryCardDriveErrorCallback();

    CMemoryCard* m_owner; // 0x4
};

// Sequential reader/writer over the memory card save buffer (singleton, size 0xC).
class CMemoryCardBuffer {
public:
    static CMemoryCardBuffer* GetInstance();
    CMemoryCardBuffer();
    bool Read(void* dst, unsigned int size);
    bool Write(const void* src, unsigned int size);

    char* m_data;          // 0x0 (the card save buffer, past the checksum)
    unsigned int* m_pos;   // 0x4
    bool m_resetOnWrite;   // 0x8
};

enum {
    MEMCARD_FILE_NAME_LEN = 0x21,
    MEMCARD_MAX_FILES = 127,
    MEMCARD_SAVE_SIZE = 0x2000
};

// The memory card manager: a state machine driven by Update() and the radcore drive/file
// completion callbacks. size 0x32B0; the global instance is lbl_802778AC.
class CMemoryCard : public EventListener {
public:
    enum State {
        STATE_NONE = 0,
        STATE_OPEN_DRIVE = 1,
        STATE_QUERY_MEDIA = 2,
        STATE_FIND_FIRST = 3,
        STATE_FORMAT = 4,
        STATE_5 = 5,
        STATE_SAVE_OPEN = 6,
        STATE_SAVE_WRITE = 7,
        STATE_ICON_OPEN = 8,
        STATE_ICON_WRITE = 9,
        STATE_COPY_OPEN_SRC = 10,
        STATE_COPY_READ = 11,
        STATE_COPY_OPEN_DST = 12,
        STATE_COPY_WRITE = 13,
        STATE_LOAD = 14,
        STATE_LOAD_OPEN = 15,
        STATE_LOAD_READ = 16,
        STATE_DELETE = 17,
        STATE_IDLE = 18
    };

    CMemoryCard();
    virtual ~CMemoryCard();
    virtual void HandleEvent(int id, void* data, unsigned int userData);
    virtual void Update();

    void Init();
    bool FindCard(CMemoryCardSelectCardCallback* cb); // no return statement: yields SelectFirstCard's result
    bool GetStatus(bool* noCard);
    bool CanSave(bool* noCard);
    const char* GetFileName(unsigned int index);
    int GetNumFiles();
    bool SelectFirstCard(CMemoryCardSelectCardCallback* cb);
    bool SelectNextCard(CMemoryCardSelectCardCallback* cb);
    void Format(CMemoryCardFormatCallback* cb);
    void Save(const char* name, CMemoryCardSaveCallback* cb);
    void Load(const char* name, CMemoryCardLoadCallback* cb);
    void Delete(const char* name, CMemoryCardDeleteCallback* cb);
    static const char* GetSaveFileName();
    void OnDriveComplete();
    void OnFileComplete();
    void OnDriveError(int error);
    void Reset();
    void ClearError();
    void Finish();
    void ComputeChecksum(int* sum);
    void NotifyCallbacks();
    void CreateDriveCallback();
    void BuildIcon(void* icon);
    bool IsSystemFile(const char* name);
    bool IsSaveFile(const char* name);
    bool HasSaveFile() { return m_hasSaveFile; }
    int GetUnk1214() { return m_unk1214; }
    int GetChannel() { return m_channel; }
    char* GetCardName() { return m_cardName; }

    int m_state;                                    // 0x8
    IRadDrive* m_drive;                             // 0xc
    radMediaInfo m_mediaInfo;                       // 0x10
    radDirectoryEntry m_dirEntry;                   // 0x5c
    IRadFile* m_file;                               // 0x160
    int m_unk164;                                   // 0x164
    bool m_error;                                   // 0x168
    bool m_pending;                                 // 0x169
    CMemoryCardDriveCallback* m_driveCallback;      // 0x16c
    CMemoryCardFileCallback* m_fileCallback;        // 0x170
    CMemoryCardDriveErrorCallback* m_errorCallback; // 0x174
    CMemoryCardStatusCallback* m_statusCallback;    // 0x178
    CMemoryCardSelectCardCallback* m_selectCallback; // 0x17c
    CMemoryCardFormatCallback* m_formatCallback;    // 0x180
    CMemoryCardLoadCallback* m_loadCallback;        // 0x184
    CMemoryCardSaveCallback* m_saveCallback;        // 0x188
    CMemoryCardDeleteCallback* m_deleteCallback;    // 0x18c
    int m_driveError;                               // 0x190
    int m_result;                                   // 0x194
    int m_copyIndex;                                // 0x198
    int m_copyRemaining;                            // 0x19c
    char* m_copyBuffer;                             // 0x1a0
    IRadFile* m_copySrc;                            // 0x1a4
    int m_copyChunk;                                // 0x1a8
    char m_fileNames[MEMCARD_MAX_FILES][MEMCARD_FILE_NAME_LEN]; // 0x1ac
    char m_pad120b;                                 // 0x120b
    unsigned int m_numFiles;                        // 0x120c
    bool m_fileListValid;                           // 0x1210
    bool m_unk1211;                                 // 0x1211
    bool m_hasSystemFile;                           // 0x1212
    bool m_hasSaveFile;                             // 0x1213
    int m_unk1214;                                  // 0x1214
    int m_channel;                                  // 0x1218
    char m_cardName[0x19];                          // 0x121c
    char m_drivePath[0xe];                          // 0x1235
    char m_dirName[0x21];                           // 0x1243
    char m_fileName[0x21];                          // 0x1264
    char m_bufferStorage[0x2023];                   // 0x1285
    char* m_buffer;                                 // 0x32a8 (32-byte aligned into m_bufferStorage)
    unsigned int m_bufferPos;                       // 0x32ac
};

extern "C" CMemoryCard lbl_802778AC;

#endif
