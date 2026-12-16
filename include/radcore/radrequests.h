#ifndef RADCORE_RADREQUESTS_H
#define RADCORE_RADREQUESTS_H

// radcore file system requests: the queued operations a radDrive works through
// (radDrive::QueueRequest / ProcessQueue). radFileRequests belong to a radFile, radDriveRequests
// to a radInstanceDrive; both keep their owner referenced and count themselves in its
// m_numRequests. Requests are allocated with the global operator new.
// TU game/FileOpenRequest.cpp (.text 0x801DB0CC-0x801DDD40, .data 0x802647B0-0x80264D68).

#include "radcore/raddrive.h"

class radRequest {
public:
    radRequest() {
        m_state = radDrive::Queued;
        m_next = 0;
    }
    virtual ~radRequest() = 0;                                  // 0x8
    virtual int DoRequest(radDrive* drive) = 0; // 0xC
    virtual bool IsCancellable(void* owner) = 0;                // 0x10 (radDrive::FlushRequests)
    virtual bool IsOwnedBy(void* owner) = 0;                    // 0x14 (radDrive::MoveRequests)

    int m_state;         // 0x4 (radDrive::CompletionStatus)
    radRequest* m_next;  // 0x8 next in the drive's queue
};

inline radRequest::~radRequest() {}

class radFileRequest : public radRequest {
public:
    radFileRequest(radFile* file) {
        m_file = file;
        m_file->AddRef();
        m_file->m_numRequests++;
    }
    virtual ~radFileRequest();                  // 0x801DB0CC
    virtual bool IsCancellable(void* owner);    // 0x801DB16C
    virtual bool IsOwnedBy(void* owner);        // 0x801DB194

    radFile* m_file; // 0xC
};

class radDriveRequest : public radRequest {
public:
    radDriveRequest(radInstanceDrive* drive) {
        m_drive = drive;
        m_drive->AddRef();
        m_drive->m_numRequests++;
    }
    virtual ~radDriveRequest();                 // 0x801DB1A8
    virtual bool IsCancellable(void* owner);    // 0x801DB248
    virtual bool IsOwnedBy(void* owner);        // 0x801DB270

    radInstanceDrive* m_drive; // 0xC
};

// Request classes, in declaration order (their implicit dtors are emitted in reverse at the end of
// the TU).

class FileOpenRequest : public radFileRequest {
public:
    FileOpenRequest(radFile* file, int flags, bool writeAccess); // 0x801DB284
    virtual int DoRequest(radDrive* drive); // 0x801DB32C

    int m_flags;                          // 0x10
    bool m_writeAccess;                   // 0x14
    radDrive* m_alternateDrive;           // 0x18
    bool m_firstTry;                      // 0x1C
    radCementLibraryList* m_library;      // 0x20 cement library being searched
};

class FileCloseRequest : public radFileRequest {
public:
    FileCloseRequest(radFile* file); // 0x801DB84C
    virtual int DoRequest(radDrive* drive); // 0x801DB8D8
};

class FileReadRequest : public radFileRequest {
public:
    FileReadRequest(radFile* file, void* buffer, unsigned int bytes); // 0x801DB9DC
    virtual int DoRequest(radDrive* drive);    // 0x801DBA80

    char* m_buffer;                 // 0x10
    unsigned int m_bytes;           // 0x14
    unsigned int m_bytesDone;       // 0x18
    unsigned int m_bytesRead;       // 0x1C last transfer
    bool m_fillingCache;            // 0x20
    char* m_cacheBuffer;            // 0x24
    unsigned int m_cachePosition;   // 0x28
    unsigned int m_cacheBytes;      // 0x2C
    unsigned int m_cacheBytesRead;  // 0x30
};

class FileWriteRequest : public radFileRequest {
public:
    FileWriteRequest(radFile* file, const void* buffer, unsigned int bytes); // 0x801DBE08
    virtual int DoRequest(radDrive* drive);           // 0x801DBEA8

    const char* m_buffer;            // 0x10
    unsigned int m_bytes;            // 0x14
    unsigned int m_bytesDone;        // 0x18
    unsigned int m_bytesWritten;     // 0x1C last transfer
};

class FileSetPositionRequest : public radFileRequest {
public:
    FileSetPositionRequest(radFile* file, unsigned int position); // 0x801DBFA8
    virtual int DoRequest(radDrive* drive); // 0x801DC03C

    unsigned int m_position; // 0x10
};

class FileGetPositionRequest : public radFileRequest {
public:
    FileGetPositionRequest(radFile* file, unsigned int* position); // 0x801DC058
    virtual int DoRequest(radDrive* drive);  // 0x801DC0EC

    unsigned int* m_position; // 0x10
};

class FileGetSizeRequest : public radFileRequest {
public:
    FileGetSizeRequest(radFile* file, unsigned int* size);         // 0x801DC10C
    virtual int DoRequest(radDrive* drive); // 0x801DC1A0

    unsigned int* m_size; // 0x10
};

class FileCancelRequest : public radFileRequest {
public:
    FileCancelRequest(radFile* file);                              // 0x801DC1C0
    virtual int DoRequest(radDrive* drive); // 0x801DC24C
};

class FileCompletionRequest : public radFileRequest {
public:
    FileCompletionRequest(radFile* file, IRadFileCompletionCallback* callback,
                          void* userData);                         // 0x801DC298
    virtual int DoRequest(radDrive* drive); // 0x801DC34C
    virtual bool IsCancellable(void* owner);                      // 0x801DC3AC

    IRadFileCompletionCallback* m_callback; // 0x10
    void* m_userData;                       // 0x14
};

class DriveOpenRequest : public radDriveRequest {
public:
    DriveOpenRequest(radInstanceDrive* drive);                     // 0x801DC3B4
    virtual int DoRequest(radDrive* drive); // 0x801DC440
};

class DriveMediaRequest : public radDriveRequest {
public:
    DriveMediaRequest(radInstanceDrive* drive, radMediaInfo* info); // 0x801DC4C8
    virtual int DoRequest(radDrive* drive);  // 0x801DC55C

    radMediaInfo* m_info; // 0x10
};

class DriveFormatRequest : public radDriveRequest {
public:
    DriveFormatRequest(radInstanceDrive* drive);                   // 0x801DC620
    virtual int DoRequest(radDrive* drive); // 0x801DC6AC
};

class DriveCreateDirectoryRequest : public radDriveRequest {
public:
    DriveCreateDirectoryRequest(radInstanceDrive* drive, const char* name); // 0x801DC734
    virtual int DoRequest(radDrive* drive);          // 0x801DC7D4

    char m_name[0x100]; // 0x10
};

class DriveDestroyDirectoryRequest : public radDriveRequest {
public:
    DriveDestroyDirectoryRequest(radInstanceDrive* drive, const char* name); // 0x801DC860
    virtual int DoRequest(radDrive* drive);           // 0x801DC900

    char m_name[0x100]; // 0x10
};

class DriveFileDestroyRequest : public radDriveRequest {
public:
    DriveFileDestroyRequest(radInstanceDrive* drive, const char* name); // 0x801DC98C
    virtual int DoRequest(radDrive* drive);      // 0x801DCA2C

    char m_name[0x100]; // 0x10
};

class DriveFindFirstRequest : public radDriveRequest {
public:
    DriveFindFirstRequest(radInstanceDrive* drive, const char* spec,
                          radDirectoryEntry* entry);               // 0x801DCAB8
    virtual int DoRequest(radDrive* drive); // 0x801DCB60

    char m_spec[0x100];         // 0x10
    radDirectoryEntry* m_entry; // 0x110
};

class DriveFindNextRequest : public radDriveRequest {
public:
    DriveFindNextRequest(radInstanceDrive* drive, radDirectoryEntry* entry); // 0x801DCBF8
    virtual int DoRequest(radDrive* drive);           // 0x801DCC8C

    radDirectoryEntry* m_entry; // 0x10
};

class DriveFindCloseRequest : public radDriveRequest {
public:
    DriveFindCloseRequest(radInstanceDrive* drive);                // 0x801DCD20
    virtual int DoRequest(radDrive* drive); // 0x801DCDAC
};

class DriveCancelRequest : public radDriveRequest {
public:
    DriveCancelRequest(radInstanceDrive* drive);                   // 0x801DCE3C
    virtual int DoRequest(radDrive* drive); // 0x801DCEC8
};

class DriveCompletionRequest : public radDriveRequest {
public:
    DriveCompletionRequest(radInstanceDrive* drive, IRadDriveCompletionCallback* callback,
                           void* userData);                        // 0x801DCF14
    virtual int DoRequest(radDrive* drive); // 0x801DCFC8
    virtual bool IsCancellable(void* owner);                      // 0x801DD028

    IRadDriveCompletionCallback* m_callback; // 0x10
    void* m_userData;                        // 0x14
};

#endif
