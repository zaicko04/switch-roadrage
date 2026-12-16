// The CMemoryCard TU: .text 0x80019BDC-0x8001BB08, .data 0x80205C98-0x80205FB0.
// UNIT-NOTE: one TU spread over the provisional units CMemoryCard.cpp (0x80019BDC-0x8001B7A8),
// CMemoryCardFileCallback.cpp (0x8001B7A8-0x8001B894), CMemoryCardDriveErrorCallback.cpp
// (0x8001B894-0x8001BAF8) and CMemoryCardDriveCallback.cpp (0x8001BAF8-0x8001BB08); those files
// #include this one. The callback vtables point into all of them, and the last two functions
// (0x8001BAE8, 0x8001BAF8) are the weak inline AddRef()s. (docs/re/classes.txt lists a 19-slot
// CMemoryCard vtable, but only 3 slots are real: the rest is the next TU's jump table.)
#include "game/CMemoryCard.h"
#include "game/TextBible.h"

extern "C" int sprintf(char* s, const char* format, ...);
extern "C" char* strcpy(char* dst, const char* src);
extern "C" unsigned long strlen(const char* s);
extern "C" void* memcpy(void* dst, const void* src, unsigned long n);
extern "C" void* memset(void* dst, int c, unsigned long n);
extern "C" int memcmp(const void* a, const void* b, unsigned long n);
extern "C" int strcmp(const char* a, const char* b);


// TODO(header): EventManager singleton
extern "C" EventManager lbl_80269D84;
// end TODO(header)

// File names copied by the (unused) copy states; 32 bytes each (.rodata 0x801FC698).
extern "C" const char lbl_801FC698[][32];

static const char* s_saveFileName = "HIGH-SCORE.SAV";
static const char* s_saveFileExt = ".SAV";

static char s_iconData[0x3C4];

// 0x80019BDC
CMemoryCard::CMemoryCard() {
    m_state = STATE_IDLE;
    m_drive = 0;
    m_file = 0;
    m_unk164 = 0;
    m_error = false;
    m_pending = false;
    m_statusCallback = 0;
    m_selectCallback = 0;
    m_formatCallback = 0;
    m_loadCallback = 0;
    m_saveCallback = 0;
    m_deleteCallback = 0;
    m_driveError = 0;
    m_result = 0;
    m_copyIndex = 0;
    m_copyRemaining = 0;
    m_copyBuffer = 0;
    m_copySrc = 0;
    m_copyChunk = 0;
    m_numFiles = 0;
    m_fileListValid = false;
    m_hasSystemFile = false;
    m_hasSaveFile = false;
    m_unk1214 = 0;
    m_channel = 0;
    m_bufferPos = 0;
    m_fileName[0] = 0;
    m_dirName[0] = 0;
    m_cardName[0] = 0;
    m_buffer = m_bufferStorage;
    while ((unsigned int)m_buffer & 0x1F) {
        m_buffer++;
    }
}

// 0x80019CB8
CMemoryCard::~CMemoryCard() {
    if (m_file) {
        m_file->Release();
    }
    if (m_copySrc) {
        m_copySrc->Release();
    }
    if (m_drive) {
        m_drive->UnregisterErrorHandler(m_errorCallback);
        m_drive->Release();
    }
    if (m_driveCallback) {
        m_driveCallback->Release();
    }
    if (m_fileCallback) {
        m_fileCallback->Release();
    }
    delete[] m_copyBuffer;
    m_copyBuffer = 0;
}

// 0x80019DD0
void CMemoryCard::Init() {
    m_fileCallback = new CMemoryCardFileCallback(this);
    m_errorCallback = new CMemoryCardDriveErrorCallback(this);
    CMemoryCardBuffer::GetInstance();
    lbl_80269D84.AddListener(this, 1, 0);
}

// 0x80019E5C
void CMemoryCard::HandleEvent(int id, void*, unsigned int) {
    if (id == 1 && m_driveCallback) {
        m_driveCallback->Release();
        m_driveCallback = 0;
    }
}

// 0x80019EB0
bool CMemoryCard::FindCard(CMemoryCardSelectCardCallback* cb) {
#ifdef PORT
    // The original has no return statement and returns SelectFirstCard's result (still in r3);
    // GCC treats falling off the end as unreachable.
    bool found = SelectFirstCard(cb);
    if (found) {
        m_unk1211 = true;
    }
    return found;
#else
    if (SelectFirstCard(cb)) {
        m_unk1211 = true;
    }
#endif
}

// 0x80019EEC
bool CMemoryCard::GetStatus(bool* noCard) {
    *noCard = false;
    if (m_mediaInfo.m_mediaState != 0) {
        if (m_mediaInfo.m_mediaState == 2) {
            *noCard = false;
            return true;
        }
        *noCard = true;
        return false;
    }
    *noCard = false;
    return m_mediaInfo.m_freeSpace >= 0x8000;
}

// 0x80019F44
// NONMATCHING: regalloc only: the original keeps `ok` in r0 (shared with the 0 constant) and the
// state in r4; here ok is r5, state r0. (The empty `else if (== 1)` gives the dead "b".)
bool CMemoryCard::CanSave(bool* noCard) {
    bool ok;
    *noCard = ok = false;
    if (m_mediaInfo.m_mediaState != 0) {
        if (m_mediaInfo.m_mediaState == 2) {
            ok = true;
        } else if (m_mediaInfo.m_mediaState == 1) {
        }
    } else {
        ok = m_mediaInfo.m_freeSpace >= 0x8000;
    }
    return ok;
}

// 0x80019F8C
const char* CMemoryCard::GetFileName(unsigned int index) {
    if (index < m_numFiles && m_fileListValid) {
        return m_fileNames[index];
    }
    return 0;
}

// 0x80019FC0
int CMemoryCard::GetNumFiles() {
    if (m_fileListValid) {
        return m_numFiles;
    }
    return 0;
}

// 0x80019FDC
bool CMemoryCard::SelectFirstCard(CMemoryCardSelectCardCallback* cb) {
    ClearError();
    m_unk1214 = -1;
    m_channel = -1;
    return SelectNextCard(cb);
}

// 0x8001A02C
bool CMemoryCard::SelectNextCard(CMemoryCardSelectCardCallback* cb) {
    ClearError();
    ClearError();
    CreateDriveCallback();
    m_selectCallback = cb;
    if (m_channel < 1) {
        m_channel = 1;
    } else if (m_channel > 1) {
        return false;
    } else {
        m_channel++;
    }
    if (m_channel == 1) {
        strcpy(m_cardName, lbl_8027ADAC.GetString(0x80));
        sprintf(m_drivePath, "MEMCARDCHANNELA:");
    } else {
        strcpy(m_cardName, lbl_8027ADAC.GetString(0x81));
        sprintf(m_drivePath, "MEMCARDCHANNELB:");
    }
    m_state = STATE_OPEN_DRIVE;
    m_pending = true;
    return true;
}

// 0x8001A124
void CMemoryCard::Format(CMemoryCardFormatCallback* cb) {
    ClearError();
    CreateDriveCallback();
    m_state = STATE_FORMAT;
    m_pending = true;
    m_formatCallback = cb;
}

// 0x8001A178
void CMemoryCard::Save(const char* name, CMemoryCardSaveCallback* cb) {
    ClearError();
    CreateDriveCallback();
    m_bufferPos = 0;
    m_copyIndex = 0;
    m_copyChunk = 0;
    m_state = STATE_SAVE_OPEN;
    m_pending = true;
    strcpy(m_fileName, name);
    m_saveCallback = cb;
    int sum;
    ComputeChecksum(&sum);
    memcpy(m_buffer, &sum, 4);
}

// 0x8001A210
void CMemoryCard::Load(const char* name, CMemoryCardLoadCallback* cb) {
    ClearError();
    CreateDriveCallback();
    m_bufferPos = 0;
    memset(m_buffer, 0, MEMCARD_SAVE_SIZE + 4);
    m_state = STATE_LOAD;
    m_pending = true;
    strcpy(m_fileName, name);
    m_loadCallback = cb;
}

// 0x8001A294
void CMemoryCard::Delete(const char* name, CMemoryCardDeleteCallback* cb) {
    ClearError();
    CreateDriveCallback();
    m_state = STATE_DELETE;
    m_pending = true;
    strcpy(m_fileName, name);
    m_deleteCallback = cb;
}

// 0x8001A300
const char* CMemoryCard::GetSaveFileName() {
    return s_saveFileName;
}

// 0x8001A308
void CMemoryCard::Update() {
    char path[256];
    if (!m_pending) {
        return;
    }
    m_pending = false;
    switch (m_state) {
    case STATE_OPEN_DRIVE:
        if (m_drive) {
            m_drive->UnregisterErrorHandler(m_errorCallback);
            m_drive->Release();
            m_drive = 0;
        }
        m_mediaInfo.m_mediaState = 3;
        m_numFiles = 0;
        m_fileListValid = false;
        m_hasSystemFile = false;
        m_hasSaveFile = false;
        fn_801DA98C(&m_drive, m_drivePath, 1, 0);
        m_drive->SetBlockSize(MEMCARD_SAVE_SIZE);
        m_drive->AddCompletionCallback(m_driveCallback, 0);
        m_drive->RegisterErrorHandler(m_errorCallback, 0);
        break;
    case STATE_QUERY_MEDIA:
        m_drive->QueryMediaInfo(&m_mediaInfo);
        m_drive->AddCompletionCallback(m_driveCallback, 0);
        break;
    case STATE_FIND_FIRST:
        sprintf(m_fileName, "*.*");
        m_drive->FindFirst(m_fileName, &m_dirEntry);
        m_drive->AddCompletionCallback(m_driveCallback, 0);
        break;
    case STATE_SAVE_WRITE:
        m_file->WriteAsync(m_buffer, MEMCARD_SAVE_SIZE);
        m_file->AddCompletionCallback(m_fileCallback, 0);
        break;
    case STATE_ICON_WRITE:
        BuildIcon(s_iconData);
        m_file->WriteAsync(s_iconData, sizeof(s_iconData));
        m_file->AddCompletionCallback(m_fileCallback, 0);
        break;
    case STATE_LOAD_READ:
        m_file->ReadAsync(m_buffer, MEMCARD_SAVE_SIZE);
        m_file->AddCompletionCallback(m_fileCallback, 0);
        break;
    case STATE_FORMAT:
        m_drive->FormatMedia();
        m_drive->AddCompletionCallback(m_driveCallback, 0);
        break;
    case STATE_SAVE_OPEN:
        if (m_file) {
            m_file->Release();
            m_file = 0;
        }
        if (strcmp(m_fileName, GetSaveFileName()) == 0) {
            sprintf(path, "%s", m_fileName);
        } else {
            sprintf(path, "%s%s", m_fileName, s_saveFileExt);
        }
        m_drive->FileOpen(&m_file, path, true, 3, 1, 0, 0, 0);
        m_file->WaitForCompletion();
        m_file->AddCompletionCallback(m_fileCallback, 0);
        break;
    case STATE_ICON_OPEN:
        if (m_file) {
            m_file->Release();
            m_file = 0;
        }
        sprintf(path, "%s", "icon.sys");
        m_drive->FileOpen(&m_file, path, true, 3, 1, 0, 0, 0);
        m_file->AddCompletionCallback(m_fileCallback, 0);
        break;
    case STATE_LOAD:
        m_state = STATE_LOAD_OPEN;
    case STATE_LOAD_OPEN:
        if (m_file) {
            m_file->Release();
            m_file = 0;
        }
        if (strcmp(m_fileName, s_saveFileName) == 0) {
            sprintf(path, "%s", m_fileName);
        } else {
            sprintf(path, "%s%s", m_fileName, s_saveFileExt);
        }
        m_drive->FileOpen(&m_file, path, false, 0, 1, 0, 0, 0);
        m_file->AddCompletionCallback(m_fileCallback, 0);
        break;
    case STATE_DELETE:
        if (m_file) {
            m_file->Release();
            m_file = 0;
        }
        sprintf(path, "%s%s", m_fileName, s_saveFileExt);
        m_drive->DestroyFile(path);
        m_drive->AddCompletionCallback(m_driveCallback, 0);
        break;
    case STATE_COPY_OPEN_SRC:
        if (m_copySrc) {
            m_copySrc->Release();
            m_copySrc = 0;
        }
        fn_801DA96C(&m_copySrc, lbl_801FC698[m_copyIndex], 0, 0, 1, 0, 1, 0);
        m_copySrc->AddCompletionCallback(m_fileCallback, 0);
        break;
    case STATE_COPY_READ:
        m_copyChunk = 100000;
        if (m_copyChunk > m_copyRemaining) {
            m_copyChunk = m_copyRemaining;
        }
        m_copyRemaining -= m_copyChunk;
        if (!m_copyBuffer) {
            m_copyBuffer = new char[100000];
        }
        memset(m_copyBuffer, 0, 100000);
        m_copySrc->ReadAsync(m_copyBuffer, m_copyChunk);
        m_copySrc->AddCompletionCallback(m_fileCallback, 0);
        break;
    case STATE_COPY_OPEN_DST:
        if (m_file) {
            m_file->Release();
            m_file = 0;
        }
        sprintf(path, "%s/%s", m_dirName, lbl_801FC698[m_copyIndex]);
        m_drive->FileOpen(&m_file, path, true, 3, 1, 0, 0, 0);
        m_file->AddCompletionCallback(m_fileCallback, 0);
        break;
    case STATE_COPY_WRITE:
        m_file->WriteAsync(m_copyBuffer, m_copyChunk);
        m_file->AddCompletionCallback(m_fileCallback, 0);
        break;
    }
}

// 0x8001AA2C
void CMemoryCard::OnDriveComplete() {
    char msg[200];
    switch (m_state) {
    case STATE_OPEN_DRIVE:
        if (!m_error) {
            m_state = STATE_QUERY_MEDIA;
            m_pending = true;
        } else {
            Finish();
        }
        break;
    case STATE_QUERY_MEDIA:
        if (m_mediaInfo.m_mediaState == 0) {
            m_state = STATE_FIND_FIRST;
            m_pending = true;
        } else {
            m_error = true;
            switch (m_mediaInfo.m_mediaState) {
            case 1:
                m_result = 2;
                m_driveError = 4;
                break;
            case 2:
                m_result = 4;
                m_driveError = 9;
                break;
            case 4:
                m_result = 7;
                m_driveError = 8;
                break;
            case 3:
                m_result = 6;
                m_driveError = 3;
                break;
            case 5:
                m_result = 5;
                m_driveError = 3;
                break;
            default:
                m_result = 11;
                m_driveError = 3;
                break;
            }
            Finish();
        }
        break;
    case STATE_FIND_FIRST:
        if (!m_error) {
            if (m_dirEntry.m_type == 2) {
                m_fileListValid = true;
                m_unk1211 = false;
                Finish();
            } else {
                if (m_dirEntry.m_type == 0) {
                    if (!IsSystemFile(m_dirEntry.m_name)) {
                        if (IsSaveFile(m_dirEntry.m_name)) {
                            m_hasSaveFile = true;
                        } else {
                            strcpy(m_fileNames[m_numFiles], m_dirEntry.m_name);
                            int len = strlen(m_fileNames[m_numFiles]);
                            int extLen = strlen(s_saveFileExt);
                            m_fileNames[m_numFiles][len - extLen] = 0;
                            sprintf(msg, "File (#%d) : %s->%s\n", m_numFiles, m_dirEntry.m_name,
                                    m_fileNames[m_numFiles]);
                            m_numFiles++;
                        }
                    } else {
                        m_hasSystemFile = true;
                    }
                }
                m_drive->FindNext(&m_dirEntry);
                m_drive->AddCompletionCallback(m_driveCallback, 0);
            }
        } else {
            if (m_driveError == 1) {
                ClearError();
            }
            m_fileListValid = true;
            m_unk1211 = false;
            Finish();
        }
        break;
    case STATE_FORMAT:
        if (!m_error) {
            m_state = STATE_OPEN_DRIVE;
            m_pending = true;
        } else {
            Finish();
        }
        break;
    case STATE_5:
        if (m_error && m_driveError == 1) {
            ClearError();
            m_hasSystemFile = true;
        }
        if (!m_error) {
            m_state = STATE_SAVE_OPEN;
            m_pending = true;
        } else {
            Finish();
        }
        break;
    case STATE_LOAD:
        if (m_error && m_driveError == 1) {
            ClearError();
            m_hasSystemFile = true;
        }
        if (!m_error) {
            m_state = STATE_LOAD_OPEN;
            m_pending = true;
        } else {
            Finish();
        }
        break;
    case STATE_DELETE:
        Finish();
        break;
    }
}

// 0x8001ADC8
void CMemoryCard::OnFileComplete() {
    int stored;
    int sum;
    switch (m_state) {
    case STATE_SAVE_WRITE:
        m_file->Release();
        m_file = 0;
        Finish();
        break;
    case STATE_ICON_WRITE:
        m_file->Release();
        m_file = 0;
        if (!m_error) {
            m_state = STATE_COPY_OPEN_SRC;
            m_pending = true;
        } else {
            Finish();
        }
        break;
    case STATE_LOAD_READ:
        m_file->Release();
        m_file = 0;
        memcpy(&stored, m_buffer, 4);
        ComputeChecksum(&sum);
        if (memcmp(&stored, &sum, 4) != 0) {
            m_error = true;
            m_result = 9;
        }
        Finish();
        break;
    case STATE_SAVE_OPEN:
        if (!m_error) {
            m_state = STATE_SAVE_WRITE;
            m_pending = true;
        } else {
            Finish();
        }
        break;
    case STATE_ICON_OPEN:
        if (!m_error) {
            m_state = STATE_ICON_WRITE;
            m_pending = true;
        } else {
            Finish();
        }
        break;
    case STATE_LOAD_OPEN:
        if (!m_error) {
            m_state = STATE_LOAD_READ;
            m_pending = true;
        } else {
            Finish();
        }
        break;
    case STATE_COPY_OPEN_SRC:
        if (!m_error) {
            m_copyRemaining = m_copySrc->GetSize();
            m_state = STATE_COPY_OPEN_DST;
            m_pending = true;
        } else {
            Finish();
        }
        break;
    case STATE_COPY_READ:
        if (m_copyRemaining == 0) {
            m_copySrc->Release();
            m_copySrc = 0;
        }
        if (!m_error) {
            m_state = STATE_COPY_WRITE;
            m_pending = true;
        } else {
            Finish();
        }
        break;
    case STATE_COPY_OPEN_DST:
        if (!m_error) {
            m_state = STATE_COPY_READ;
            m_pending = true;
        } else {
            Finish();
        }
        break;
    case STATE_COPY_WRITE:
        if (m_copyRemaining == 0) {
            m_file->Release();
            m_file = 0;
            if (!m_error) {
                if (++m_copyIndex >= 1) {
                    Finish();
                } else {
                    m_state = STATE_COPY_OPEN_SRC;
                    m_pending = true;
                }
            } else {
                Finish();
            }
        } else {
            if (!m_error) {
                m_state = STATE_COPY_READ;
                m_pending = true;
            } else {
                Finish();
            }
        }
        break;
    }
}

// 0x8001B0D8
void CMemoryCard::OnDriveError(int error) {
    char msg[256];
    sprintf(msg, "MemoryCard drive error: %d\n", error);
    m_driveError = error;
    switch (m_driveError) {
    case 0:
        m_result = 0;
        break;
    case 1:
        m_result = 1;
        break;
    case 4:
        m_result = 2;
        break;
    case 9:
        m_result = 4;
        break;
    case 7:
        m_result = 5;
        break;
    case 3:
        m_result = 6;
        break;
    case 8:
        m_result = 7;
        break;
    case 5:
        m_result = 3;
        break;
    case 6:
        m_result = 8;
        break;
    default:
        m_result = 12;
        break;
    }
    if (error != 0) {
        m_error = true;
    } else {
        m_error = false;
    }
    delete[] m_copyBuffer;
    m_copyBuffer = 0;
}

// 0x8001B1EC
void CMemoryCard::Reset() {
    m_driveCallback->m_owner = 0;
    m_driveCallback->Release();
    m_driveCallback = 0;
    m_driveCallback = new CMemoryCardDriveCallback(this);
    m_statusCallback = 0;
    m_selectCallback = 0;
    m_state = STATE_IDLE;
    m_pending = true;
    m_pending = false;
}

// 0x8001B280
void CMemoryCard::ClearError() {
    m_error = false;
    m_driveError = 0;
    m_result = 0;
}

// 0x8001B294
void CMemoryCard::Finish() {
    m_state = STATE_IDLE;
    m_pending = false;
    if (m_copyBuffer) {
        delete[] m_copyBuffer;
        m_copyBuffer = 0;
    }
    NotifyCallbacks();
}

// 0x8001B2F0
void CMemoryCard::ComputeChecksum(int* sum) {
    char* p = m_buffer + 4;
    unsigned int i = 0;
    int total = 0;
    for (; i < MEMCARD_SAVE_SIZE - 4; i++) {
        total += *p;
        p++;
    }
    *sum = total;
}

// 0x8001B480
void CMemoryCard::NotifyCallbacks() {
    CMemoryCardStatusCallback* status = m_statusCallback;
    m_statusCallback = 0;
    CMemoryCardSelectCardCallback* select = m_selectCallback;
    m_selectCallback = 0;
    CMemoryCardFormatCallback* format = m_formatCallback;
    m_formatCallback = 0;
    CMemoryCardLoadCallback* load = m_loadCallback;
    m_loadCallback = 0;
    CMemoryCardSaveCallback* save = m_saveCallback;
    m_saveCallback = 0;
    CMemoryCardDeleteCallback* del = m_deleteCallback;
    m_deleteCallback = 0;
    if (status) {
        status->OnMemoryCardStatus(m_result, m_mediaInfo.m_mediaState);
    }
    if (select) {
        select->OnMemoryCardSelectCard(m_result);
    }
    if (format) {
        format->OnMemoryCardFormat(m_result);
    }
    if (load) {
        load->OnMemoryCardLoad(m_result);
    }
    if (save) {
        save->OnMemoryCardSave(m_result);
    }
    if (del) {
        del->OnMemoryCardDelete(m_result);
    }
}

// 0x8001B59C
void CMemoryCard::CreateDriveCallback() {
    if (!m_driveCallback) {
        m_driveCallback = new CMemoryCardDriveCallback(this);
    }
}

// 0x8001B5F8
void CMemoryCard::BuildIcon(void*) {}

// 0x8001B5FC
bool CMemoryCard::IsSystemFile(const char* name) {
    if (strcmp(name, "icon.sys") == 0) {
        return true;
    }
    for (int i = 0; i < 1; i++) {
        if (strcmp(name, lbl_801FC698[i]) == 0) {
            return true;
        }
    }
    return false;
}

// 0x8001B680
bool CMemoryCard::IsSaveFile(const char* name) {
    return strcmp(name, s_saveFileName) == 0;
}

// 0x8001B6B4
CMemoryCardDriveCallback::CMemoryCardDriveCallback(CMemoryCard* owner) : m_refCount(1), m_owner(owner) {}

// 0x8001B6E8
CMemoryCardDriveCallback::~CMemoryCardDriveCallback() {}

// 0x8001B734
void CMemoryCardDriveCallback::Release() {
    if (--m_refCount == 0) {
        delete this;
    }
}

// 0x8001B77C
void CMemoryCardDriveCallback::OnDriveOperationsComplete(void*) {
    if (m_owner) {
        m_owner->OnDriveComplete();
    }
}

// 0x8001B7A8
CMemoryCardFileCallback::CMemoryCardFileCallback(CMemoryCard* owner) : m_refCount(1), m_owner(owner) {}

// 0x8001B7DC
CMemoryCardFileCallback::~CMemoryCardFileCallback() {}

// 0x8001B828
void CMemoryCardFileCallback::Release() {
    if (--m_refCount == 0) {
        delete this;
    }
}

// 0x8001B870
void CMemoryCardFileCallback::OnFileOperationsComplete(void*) {
    m_owner->OnFileComplete();
}

// 0x8001B894
CMemoryCardDriveErrorCallback::CMemoryCardDriveErrorCallback(CMemoryCard* owner) : m_owner(owner) {}

// 0x8001B8B4
CMemoryCardDriveErrorCallback::~CMemoryCardDriveErrorCallback() {}

// 0x8001B900
bool CMemoryCardDriveErrorCallback::OnDriveError(int error, const char*, const char*, void*) {
    m_owner->OnDriveError(error);
    return false;
}

static CMemoryCardBuffer* s_bufferInstance;

// 0x8001B928
CMemoryCardBuffer* CMemoryCardBuffer::GetInstance() {
    if (!s_bufferInstance) {
        s_bufferInstance = new CMemoryCardBuffer();
    }
    return s_bufferInstance;
}

// 0x8001B978
CMemoryCardBuffer::CMemoryCardBuffer() {
    m_resetOnWrite = true;
    m_data = lbl_802778AC.m_buffer + 4;
    m_pos = &lbl_802778AC.m_bufferPos;
}

// 0x8001B9A0
bool CMemoryCardBuffer::Read(void* dst, unsigned int size) {
    m_resetOnWrite = true;
    if (lbl_802778AC.m_state != CMemoryCard::STATE_IDLE) {
        return false;
    }
    memcpy(dst, m_data + *m_pos, size);
    *m_pos += size;
    return true;
}

// 0x8001BA28
bool CMemoryCardBuffer::Write(const void* src, unsigned int size) {
    if (m_resetOnWrite) {
        *m_pos = 0;
        memset(m_data, 0, MEMCARD_SAVE_SIZE);
        m_resetOnWrite = false;
    }
    if (lbl_802778AC.m_state != CMemoryCard::STATE_IDLE) {
        return false;
    }
    memcpy(m_data + *m_pos, src, size);
    *m_pos += size;
    return true;
}

// (merged from game/CMemoryCardFileCallback.cpp)
// @rename 0x8001B7A8 __ct__23CMemoryCardFileCallbackFP11CMemoryCard
// @rename 0x8001B7DC __dt__23CMemoryCardFileCallbackFv
// @rename 0x8001B828 Release__23CMemoryCardFileCallbackFv
// @rename 0x8001B870 OnFileOperationsComplete__23CMemoryCardFileCallbackFPv
// (merged from game/CMemoryCardDriveErrorCallback.cpp)
// @rename 0x8001B894 __ct__29CMemoryCardDriveErrorCallbackFP11CMemoryCard
// @rename 0x8001B8B4 __dt__29CMemoryCardDriveErrorCallbackFv
// @rename 0x8001B900 OnDriveError__29CMemoryCardDriveErrorCallbackFiPCcPCcPv
// @rename 0x8001B928 GetInstance__17CMemoryCardBufferFv
// @rename 0x8001B978 __ct__17CMemoryCardBufferFv
// @rename 0x8001B9A0 Read__17CMemoryCardBufferFPvUi
// @rename 0x8001BA28 Write__17CMemoryCardBufferFPCvUi
// @rename 0x8001BAE8 AddRef__23CMemoryCardFileCallbackFv
// (merged from game/CMemoryCardDriveCallback.cpp)
// @rename 0x8001BAF8 AddRef__24CMemoryCardDriveCallbackFv
