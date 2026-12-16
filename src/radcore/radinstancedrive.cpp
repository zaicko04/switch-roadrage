// UNIT-NOTE: radcore radInstanceDrive TU (the IRadDrive handed out by radDriveOpen): .text
// 0x801DE440-0x801DEBF0, .data 0x80264F28-0x80265070 (type names, RTTI lists, radInstanceDrive
// and IRadDrive vtables), .sdata RTTI 0x802A81F8-0x802A8218.
#include "radcore/radrequests.h"

extern "C" unsigned long strlen(const char* s);

// 0x801DE440
radInstanceDrive::radInstanceDrive(radDrive* drive, int priority) {
    m_refCount = 1;
    m_priority = priority;
    m_lastError = 0;
    m_numRequests = 0;
    m_findHandle = 0xFFFFFFFF;
    m_drive = drive;
    m_drive->AddRef();
    m_drive->QueueRequest(new DriveOpenRequest(this), m_priority, false);
}

// 0x801DE51C
radInstanceDrive::~radInstanceDrive() {
    m_drive->Release();
}

// 0x801DE5A8
void radInstanceDrive::AddRef() {
    m_refCount++;
}

// 0x801DE5B8
void radInstanceDrive::Release() {
    m_refCount--;
    if (m_refCount == 0) {
        if (m_findHandle != 0xFFFFFFFF) {
            m_drive->QueueRequest(new DriveFindCloseRequest(this), m_priority, false);
        } else {
            delete this;
        }
    }
}

// 0x801DE65C
unsigned int radInstanceDrive::GetCapabilities() {
    return m_drive->GetCapabilities();
}

// 0x801DE68C
void radInstanceDrive::QueryMediaInfo(radMediaInfo* info) {
    m_drive->QueueRequest(new DriveMediaRequest(this, info), m_priority, false);
}

// 0x801DE6EC
void radInstanceDrive::FormatMedia() {
    m_drive->QueueRequest(new DriveFormatRequest(this), m_priority, false);
}

// 0x801DE744
void radInstanceDrive::CreateDirectoryAsync(const char* name) {
    m_drive->QueueRequest(new DriveCreateDirectoryRequest(this, name), m_priority, false);
}

// 0x801DE7A4
void radInstanceDrive::DestroyDirectoryAsync(const char* name) {
    m_drive->QueueRequest(new DriveDestroyDirectoryRequest(this, name), m_priority, false);
}

// 0x801DE804
void radInstanceDrive::FindFirst(const char* spec, radDirectoryEntry* entry) {
    m_drive->QueueRequest(new DriveFindFirstRequest(this, spec, entry), m_priority, false);
}

// 0x801DE86C
void radInstanceDrive::FindNext(radDirectoryEntry* entry) {
    m_drive->QueueRequest(new DriveFindNextRequest(this, entry), m_priority, false);
}

// 0x801DE8CC
void radInstanceDrive::DestroyFile(const char* name) {
    m_drive->QueueRequest(new DriveFileDestroyRequest(this, name), m_priority, false);
}

// 0x801DE92C
void radInstanceDrive::CancelAsync() {
    m_drive->QueueRequest(new DriveCancelRequest(this), m_priority, true);
}

// 0x801DE984
void radInstanceDrive::AddCompletionCallback(IRadDriveCompletionCallback* cb, void* userData) {
    m_drive->QueueRequest(new DriveCompletionRequest(this, cb, userData), m_priority, false);
}

// 0x801DE9EC
bool radInstanceDrive::CheckForCompletion() {
    return m_numRequests == 0;
}

// 0x801DEA00
void radInstanceDrive::WaitForCompletion() {
    while (m_numRequests != 0) {
        fn_801DA94C();
    }
}

// 0x801DEA3C
int radInstanceDrive::GetLastError() {
    return m_lastError;
}

// 0x801DEA44
void radInstanceDrive::RegisterErrorHandler(IRadDriveErrorCallback* cb, void* userData) {
    m_drive->RegisterErrorHandler(cb, userData);
}

// 0x801DEA68
void radInstanceDrive::UnregisterErrorHandler(IRadDriveErrorCallback* cb) {
    m_drive->UnregisterErrorHandler();
}

// 0x801DEA8C
void radInstanceDrive::SetCacheSize(unsigned int size) {
    m_drive->SetCacheSize(size);
}

// 0x801DEAB0
unsigned int radInstanceDrive::GetCacheSize() {
    return m_drive->GetCacheSize();
}

// 0x801DEAD4
void radInstanceDrive::FileOpen(IRadFile** file, const char* fileName, bool writeAccess, int flags,
                                int priority, int cacheSize, int allocator,
                                unsigned char cacheSpace) {
    char name[0x104];
    *file = 0;
    for (unsigned int i = 0; i < strlen(fileName) + 1; i++) {
        if (fileName[i] == '/') {
            name[i] = '\\';
        } else {
            name[i] = fileName[i];
        }
    }
    *file = new (allocator)
        radFile(m_drive, name, writeAccess, flags, priority, cacheSize, allocator, cacheSpace);
}

// 0x801DEBB8
void radInstanceDrive::SetBlockSize(unsigned int size) {
    m_drive->SetCreateSize(size);
}

// @rename 0x801DEBE8 @4@__dt__16radInstanceDriveFv
// @data 0x80265000 __vt__9IRadDrive
// @data 0x80205F64 __vt__9IRefCount
// @data 0x80265070 ...data.0
