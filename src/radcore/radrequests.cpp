// UNIT-NOTE: radcore file system request TU (radcore requests): .text 0x801DB0CC-0x801DDD40,
// .data 0x802647B0-0x80264D68 (type names, RTTI lists and the request vtables, radRequest's last),
// .sdata 0x802A8110-0x802A81C8 (RTTI).
// The implicit (weak) request dtors at the end (0x801DD030-0x801DDD40) are emitted in reverse
// declaration order; FileCompletionRequest's copy was dropped by the linker in favour of the
// raddrive TU's (0x801DA614).
#include "radcore/radrequests.h"
#include "radcore/radcementlibrary.h"

extern "C" char* strcpy(char* dst, const char* src);
extern "C" void* memcpy(void* dst, const void* src, unsigned long n);

// 0x801DB0CC
radFileRequest::~radFileRequest() {
    if (m_state == radDrive::Complete) {
        m_file->m_lastError = 0;
    }
    m_file->m_numRequests--;
    m_file->Release();
}

// 0x801DB16C
bool radFileRequest::IsCancellable(void* owner) {
    if (m_state != radDrive::InProgress) {
        return owner == m_file;
    }
    return false;
}

// 0x801DB194
bool radFileRequest::IsOwnedBy(void* owner) {
    return owner == m_file;
}

// 0x801DB1A8
radDriveRequest::~radDriveRequest() {
    if (m_state == radDrive::Complete) {
        m_drive->m_lastError = 0;
    }
    m_drive->m_numRequests--;
    m_drive->Release();
}

// 0x801DB248
bool radDriveRequest::IsCancellable(void* owner) {
    if (m_state != radDrive::InProgress) {
        return owner == m_drive;
    }
    return false;
}

// 0x801DB270
bool radDriveRequest::IsOwnedBy(void* owner) {
    return owner == m_drive;
}

// 0x801DB284
FileOpenRequest::FileOpenRequest(radFile* file, int flags, bool writeAccess) : radFileRequest(file) {
    m_flags = flags;
    m_writeAccess = writeAccess;
    m_alternateDrive = 0;
    m_firstTry = true;
}

// 0x801DB32C
int FileOpenRequest::DoRequest(radDrive* drive) {
    int source = 0;
    radDrive* libraryDrive = 0;
    radCementLibrary* library;
    if (m_firstTry) {
        m_library = drive->GetCementLibraries();
        m_firstTry = false;
    }
    if (m_state != radDrive::InProgress) {
        drive->GetAlternateDrive(&m_alternateDrive);
        bool useOffset = drive->vf24(m_file->m_name);
        if (m_library != 0 && m_library->IsLibrary()) {
            source = 1;
            library = (radCementLibrary*)m_library->GetLibrary();
            library->AddRef();
            m_state = library->FindFile(m_file->m_name, &m_file->m_handle, (IRadFile**)&m_file->m_library,
                                        &m_file->m_offset, &m_file->m_size);
            if (m_state == radDrive::Complete) {
                if (useOffset) {
                    m_state = drive->OpenFile(m_file->m_name, m_flags, m_writeAccess, true,
                                              &m_file->m_offset, &m_file->m_handle, &m_file->m_size);
                } else if (m_file->m_drive != ((radFile*)library->GetFile())->m_drive) {
                    libraryDrive = ((radFile*)library->GetFile())->m_drive;
                    libraryDrive->AddRef();
                }
            }
            library->Release();
        } else if (m_alternateDrive != 0) {
            source = 2;
            if (useOffset) {
                m_state = m_alternateDrive->OpenFile(m_file->m_name, m_flags, m_writeAccess, false, 0,
                                                     &m_file->m_handle, &m_file->m_size);
            } else {
                m_state = m_alternateDrive->OpenFile(m_file->m_name, m_flags, m_writeAccess,
                                                     &m_file->m_handle, &m_file->m_size);
            }
            if (m_state == radDrive::Queued) {
                m_alternateDrive->Release();
                m_alternateDrive = 0;
            }
        } else {
            source = 3;
            if (useOffset) {
                m_state = drive->OpenFile(m_file->m_name, m_flags, m_writeAccess, false, 0,
                                          &m_file->m_handle, &m_file->m_size);
            } else {
                m_state = drive->OpenFile(m_file->m_name, m_flags, m_writeAccess, &m_file->m_handle,
                                          &m_file->m_size);
            }
        }
    } else if (m_alternateDrive != 0) {
        m_state = m_alternateDrive->ServiceDrive();
    } else {
        m_state = drive->ServiceDrive();
    }

    if (m_state == radDrive::Error) {
        if (m_library != 0) {
            m_library = m_library->GetNext();
            m_state = radDrive::Queued;
            if (m_alternateDrive != 0) {
                m_alternateDrive->Release();
                m_alternateDrive = 0;
            }
        } else if (m_alternateDrive != 0) {
            m_alternateDrive->Release();
            m_alternateDrive = 0;
            drive->vf6C();
            m_state = radDrive::Queued;
        } else {
            m_file->m_lastError = drive->GetLastError();
        }
    } else if (m_state == radDrive::Complete) {
        if (source == 1) {
            if (libraryDrive != 0) {
                m_file->m_open = true;
                m_file->m_drive->Release();
                m_file->m_drive = libraryDrive;
                drive->MoveRequests(m_file, this, libraryDrive, m_file->m_priority);
                return m_state;
            }
        } else if (m_alternateDrive != 0) {
            if (m_file->m_handle != 0) {
                m_file->m_open = true;
                m_file->m_drive->Release();
                m_file->m_drive = m_alternateDrive;
                drive->MoveRequests(m_file, this, m_alternateDrive, m_file->m_priority);
                m_alternateDrive = 0;
                return m_state;
            }
            m_alternateDrive->Release();
            m_alternateDrive = 0;
            m_state = drive->OpenFile(m_file->m_name, m_flags, m_writeAccess, &m_file->m_handle,
                                      &m_file->m_size);
            return m_state;
        }
        m_file->m_open = true;
    }
    return m_state;
}

// 0x801DB84C
FileCloseRequest::FileCloseRequest(radFile* file) : radFileRequest(file) {}

// 0x801DB8D8
int FileCloseRequest::DoRequest(radDrive* drive) {
    if (!m_file->vf60()) {
        m_file->m_open = false;
        m_file->m_library->Release();
        m_file->m_library = 0;
        m_state = radDrive::Complete;
    } else {
        if (m_state != radDrive::InProgress) {
            m_state = drive->CloseFile(&m_file->m_handle);
        } else {
            m_state = drive->ServiceDrive();
        }
        if (m_state == radDrive::Error) {
            m_file->m_lastError = drive->GetLastError();
        }
        if (m_state != radDrive::InProgress && m_state != radDrive::Queued) {
            m_file->m_open = false;
        }
    }
    return m_state;
}

// 0x801DB9DC
FileReadRequest::FileReadRequest(radFile* file, void* buffer, unsigned int bytes)
    : radFileRequest(file) {
    m_buffer = (char*)buffer;
    m_bytes = bytes;
    m_bytesDone = 0;
    m_fillingCache = false;
}

// 0x801DBA80
int FileReadRequest::DoRequest(radDrive* drive) {
    radFile* cacheFile = m_file;
    if (!m_file->vf60() && m_file->m_library->m_cacheSize != 0) {
        cacheFile = m_file->m_library;
    }
    if (cacheFile->m_cacheSize < m_bytes) {
        if (m_state != radDrive::InProgress) {
            unsigned int bytes = m_bytes - m_bytesDone;
            m_state = drive->ReadFile(&m_file->m_handle, m_file->m_position + m_file->m_offset,
                                      m_buffer, bytes, &m_bytesRead);
        } else {
            m_state = drive->ServiceDrive();
        }
        if (m_state == radDrive::Complete || m_state == radDrive::Partial) {
            m_buffer += m_bytesRead;
            m_bytesDone += m_bytesRead;
            m_file->m_position += m_bytesRead;
        } else if (m_state == radDrive::Error) {
            m_file->m_lastError = drive->GetLastError();
        }
        return m_state;
    }

    if (m_fillingCache) {
        if (m_state != radDrive::InProgress) {
            m_state = drive->ReadFile(&m_file->m_handle, m_cachePosition, m_cacheBuffer,
                                      m_cacheBytes, &m_cacheBytesRead);
        } else {
            m_state = drive->ServiceDrive();
        }
        if (m_state == radDrive::Partial) {
            m_cacheBuffer += m_cacheBytesRead;
            m_cacheBytes -= m_cacheBytesRead;
            m_cachePosition += m_cacheBytesRead;
        }
        if (m_state == radDrive::Error) {
            m_file->m_lastError = drive->GetLastError();
        }
        if (m_state != radDrive::Complete) {
            return m_state;
        }
        cacheFile->m_cacheValid = true;
        m_fillingCache = false;
    }

    unsigned int bytesLeft = m_bytes - m_bytesDone;
    m_state = radDrive::Partial;
    if (cacheFile->m_cacheValid) {
        unsigned int position = m_file->m_position + m_file->m_offset;
        if (cacheFile->m_cachePosition <= position &&
            cacheFile->m_cachePosition + cacheFile->m_cacheLength > position) {
            unsigned int available =
                cacheFile->m_cacheLength - (position - cacheFile->m_cachePosition);
            if (available < bytesLeft) {
                m_bytesRead = available;
                m_state = radDrive::Partial;
            } else {
                m_bytesRead = bytesLeft;
                m_state = radDrive::Complete;
            }
            memcpy(m_buffer,
                   cacheFile->m_cache +
                       (m_file->m_position + m_file->m_offset - cacheFile->m_cachePosition),
                   m_bytesRead);
            m_buffer += m_bytesRead;
            m_bytesDone += m_bytesRead;
            m_file->m_position += m_bytesRead;
        }
    }
    if (m_state == radDrive::Complete) {
        return m_state;
    }

    m_cacheBytes = cacheFile->m_cacheSize;
    m_cachePosition = m_file->m_position + m_file->m_offset;
    if (cacheFile->m_size - (m_file->m_position + m_file->m_offset) < m_cacheBytes) {
        if (cacheFile->m_size < m_cacheBytes) {
            m_cacheBytes = cacheFile->m_size;
            m_cachePosition = 0;
        } else {
            m_cachePosition = cacheFile->m_size - m_cacheBytes;
        }
    }
    m_cacheBuffer = cacheFile->m_cache;
    cacheFile->m_cacheLength = m_cacheBytes;
    cacheFile->m_cachePosition = m_cachePosition;
    m_fillingCache = true;
    m_state = radDrive::Queued;
    return m_state;
}

// 0x801DBE08
FileWriteRequest::FileWriteRequest(radFile* file, const void* buffer, unsigned int bytes)
    : radFileRequest(file) {
    m_buffer = (const char*)buffer;
    m_bytes = bytes;
    m_bytesDone = 0;
}

// 0x801DBEA8
int FileWriteRequest::DoRequest(radDrive* drive) {
    m_file->m_cacheValid = false;
    if (m_state != radDrive::InProgress) {
        unsigned int bytes = m_bytes - m_bytesDone;
        m_state = drive->WriteFile(&m_file->m_handle, m_file->m_position, m_buffer,
                                   bytes, &m_bytesWritten, &m_file->m_size);
    } else {
        m_state = drive->ServiceDrive();
    }
    if (m_state == radDrive::Complete || m_state == radDrive::Partial) {
        m_buffer += m_bytesWritten;
        m_bytesDone += m_bytesWritten;
        m_file->m_position += m_bytesWritten;
    } else if (m_state == radDrive::Error) {
        m_file->m_lastError = drive->GetLastError();
    }
    return m_state;
}

// 0x801DBFA8
FileSetPositionRequest::FileSetPositionRequest(radFile* file, unsigned int position)
    : radFileRequest(file) {
    m_position = position;
}

// 0x801DC03C
int FileSetPositionRequest::DoRequest(radDrive* drive) {
    m_file->m_position = m_position;
    m_state = radDrive::Complete;
    return m_state;
}

// 0x801DC058
FileGetPositionRequest::FileGetPositionRequest(radFile* file, unsigned int* position)
    : radFileRequest(file) {
    m_position = position;
}

// 0x801DC0EC
int FileGetPositionRequest::DoRequest(radDrive* drive) {
    *m_position = m_file->m_position;
    m_state = radDrive::Complete;
    return m_state;
}

// 0x801DC10C
FileGetSizeRequest::FileGetSizeRequest(radFile* file, unsigned int* size) : radFileRequest(file) {
    m_size = size;
}

// 0x801DC1A0
int FileGetSizeRequest::DoRequest(radDrive* drive) {
    *m_size = m_file->m_size;
    m_state = radDrive::Complete;
    return m_state;
}

// 0x801DC1C0
FileCancelRequest::FileCancelRequest(radFile* file) : radFileRequest(file) {}

// 0x801DC24C
int FileCancelRequest::DoRequest(radDrive* drive) {
    m_state = radDrive::InProgress;
    drive->CancelRequests(m_file, m_file->m_priority);
    m_state = radDrive::Complete;
    return m_state;
}

// 0x801DC298
FileCompletionRequest::FileCompletionRequest(radFile* file, IRadFileCompletionCallback* callback,
                                             void* userData)
    : radFileRequest(file) {
    m_callback = callback;
    m_userData = userData;
    m_callback->AddRef();
}

// 0x801DC34C
int FileCompletionRequest::DoRequest(radDrive* drive) {
    m_callback->OnFileOperationsComplete(m_userData);
    m_callback->Release();
    m_state = radDrive::Complete;
    return m_state;
}

// 0x801DC3AC
bool FileCompletionRequest::IsCancellable(void* owner) {
    return false;
}

// 0x801DC3B4
DriveOpenRequest::DriveOpenRequest(radInstanceDrive* drive) : radDriveRequest(drive) {}

// 0x801DC440
int DriveOpenRequest::DoRequest(radDrive* drive) {
    if (m_state != radDrive::InProgress) {
        m_state = drive->Initialize();
    } else {
        m_state = drive->ServiceDrive();
    }
    if (m_state == radDrive::Error) {
        m_drive->m_lastError = drive->GetLastError();
    }
    return m_state;
}

// 0x801DC4C8
DriveMediaRequest::DriveMediaRequest(radInstanceDrive* drive, radMediaInfo* info)
    : radDriveRequest(drive) {
    m_info = info;
}

// 0x801DC55C
int DriveMediaRequest::DoRequest(radDrive* drive) {
    if (m_state != radDrive::InProgress) {
        m_state = drive->Initialize();
    } else {
        m_state = drive->ServiceDrive();
    }
    if (m_state == radDrive::Error) {
        m_drive->m_lastError = drive->GetLastError();
    } else if (m_state == radDrive::Complete) {
        *m_info = *(radMediaInfo*)&drive->m_unkC;
    }
    return m_state;
}

// 0x801DC620
DriveFormatRequest::DriveFormatRequest(radInstanceDrive* drive) : radDriveRequest(drive) {}

// 0x801DC6AC
int DriveFormatRequest::DoRequest(radDrive* drive) {
    if (m_state != radDrive::InProgress) {
        m_state = drive->Format();
    } else {
        m_state = drive->ServiceDrive();
    }
    if (m_state == radDrive::Error) {
        m_drive->m_lastError = drive->GetLastError();
    }
    return m_state;
}

// 0x801DC734
DriveCreateDirectoryRequest::DriveCreateDirectoryRequest(radInstanceDrive* drive, const char* name)
    : radDriveRequest(drive) {
    strcpy(m_name, name);
}

// 0x801DC7D4
int DriveCreateDirectoryRequest::DoRequest(radDrive* drive) {
    if (m_state != radDrive::InProgress) {
        m_state = drive->CreateDir(m_name);
    } else {
        m_state = drive->ServiceDrive();
    }
    if (m_state == radDrive::Error) {
        m_drive->m_lastError = drive->GetLastError();
    }
    return m_state;
}

// 0x801DC860
DriveDestroyDirectoryRequest::DriveDestroyDirectoryRequest(radInstanceDrive* drive,
                                                           const char* name)
    : radDriveRequest(drive) {
    strcpy(m_name, name);
}

// 0x801DC900
int DriveDestroyDirectoryRequest::DoRequest(radDrive* drive) {
    if (m_state != radDrive::InProgress) {
        m_state = drive->DestroyDir(m_name);
    } else {
        m_state = drive->ServiceDrive();
    }
    if (m_state == radDrive::Error) {
        m_drive->m_lastError = drive->GetLastError();
    }
    return m_state;
}

// 0x801DC98C
DriveFileDestroyRequest::DriveFileDestroyRequest(radInstanceDrive* drive, const char* name)
    : radDriveRequest(drive) {
    strcpy(m_name, name);
}

// 0x801DCA2C
int DriveFileDestroyRequest::DoRequest(radDrive* drive) {
    if (m_state != radDrive::InProgress) {
        m_state = drive->DestroyFile(m_name);
    } else {
        m_state = drive->ServiceDrive();
    }
    if (m_state == radDrive::Error) {
        m_drive->m_lastError = drive->GetLastError();
    }
    return m_state;
}

// 0x801DCAB8
DriveFindFirstRequest::DriveFindFirstRequest(radInstanceDrive* drive, const char* spec,
                                             radDirectoryEntry* entry)
    : radDriveRequest(drive) {
    m_entry = entry;
    strcpy(m_spec, spec);
}

// 0x801DCB60
int DriveFindFirstRequest::DoRequest(radDrive* drive) {
    if (m_state != radDrive::InProgress) {
        m_state = drive->FindFirst(m_spec, m_entry, &m_drive->m_findHandle);
    } else {
        m_state = drive->ServiceDrive();
    }
    if (m_state == radDrive::Error) {
        m_drive->m_lastError = drive->GetLastError();
    }
    return m_state;
}

// 0x801DCBF8
DriveFindNextRequest::DriveFindNextRequest(radInstanceDrive* drive, radDirectoryEntry* entry)
    : radDriveRequest(drive) {
    m_entry = entry;
}

// 0x801DCC8C
int DriveFindNextRequest::DoRequest(radDrive* drive) {
    if (m_state != radDrive::InProgress) {
        m_state = drive->FindNext(&m_drive->m_findHandle, m_entry);
    } else {
        m_state = drive->ServiceDrive();
    }
    if (m_state == radDrive::Error) {
        m_drive->m_lastError = drive->GetLastError();
    }
    return m_state;
}

// 0x801DCD20
DriveFindCloseRequest::DriveFindCloseRequest(radInstanceDrive* drive) : radDriveRequest(drive) {}

// 0x801DCDAC
int DriveFindCloseRequest::DoRequest(radDrive* drive) {
    if (m_state != radDrive::InProgress) {
        m_state = drive->FindClose(&m_drive->m_findHandle);
    } else {
        m_state = drive->ServiceDrive();
    }
    if (m_state == radDrive::Error) {
        m_drive->m_lastError = drive->GetLastError();
    }
    return m_state;
}

// 0x801DCE3C
DriveCancelRequest::DriveCancelRequest(radInstanceDrive* drive) : radDriveRequest(drive) {}

// 0x801DCEC8
int DriveCancelRequest::DoRequest(radDrive* drive) {
    m_state = radDrive::InProgress;
    drive->CancelRequests(m_drive, m_drive->m_priority);
    m_state = radDrive::Complete;
    return m_state;
}

// 0x801DCF14
DriveCompletionRequest::DriveCompletionRequest(radInstanceDrive* drive,
                                               IRadDriveCompletionCallback* callback,
                                               void* userData)
    : radDriveRequest(drive) {
    m_callback = callback;
    m_userData = userData;
    m_callback->AddRef();
}

// 0x801DCFC8
int DriveCompletionRequest::DoRequest(radDrive* drive) {
    m_callback->OnDriveOperationsComplete(m_userData);
    m_callback->Release();
    m_state = radDrive::Complete;
    return m_state;
}

// 0x801DD028
bool DriveCompletionRequest::IsCancellable(void* owner) {
    return false;
}

// @rename 0x801DD030 __dt__22DriveCompletionRequestFv
// @rename 0x801DD0E0 __dt__18DriveCancelRequestFv
// @rename 0x801DD190 __dt__21DriveFindCloseRequestFv
// @rename 0x801DD240 __dt__20DriveFindNextRequestFv
// @rename 0x801DD2F0 __dt__21DriveFindFirstRequestFv
// @rename 0x801DD3A0 __dt__23DriveFileDestroyRequestFv
// @rename 0x801DD450 __dt__28DriveDestroyDirectoryRequestFv
// @rename 0x801DD500 __dt__27DriveCreateDirectoryRequestFv
// @rename 0x801DD5B0 __dt__18DriveFormatRequestFv
// @rename 0x801DD660 __dt__17DriveMediaRequestFv
// @rename 0x801DD710 __dt__16DriveOpenRequestFv
// @rename 0x801DD7C0 __dt__17FileCancelRequestFv
// @rename 0x801DD870 __dt__18FileGetSizeRequestFv
// @rename 0x801DD920 __dt__22FileGetPositionRequestFv
// @rename 0x801DD9D0 __dt__22FileSetPositionRequestFv
// @rename 0x801DDA80 __dt__16FileWriteRequestFv
// @rename 0x801DDB30 __dt__15FileReadRequestFv
// @rename 0x801DDBE0 __dt__16FileCloseRequestFv
// @rename 0x801DDC90 __dt__15FileOpenRequestFv
// @data 0x80264D50 __vt__10radRequest
