#ifndef RADCORE_RADREMOTEDRIVE_H
#define RADCORE_RADREMOTEDRIVE_H

// radcore remote drive: a radDrive whose files live on the host PC, reached through the Radical File
// Server over a debug communication channel (port 0xE123). Every operation sends one request message
// and waits for one reply; all message words are little endian.
// TU (radcore remotedrive.cpp): .text 0x801D7F08-0x801D9260 (src/radcore/radRemoteDrive.cpp).

#include "radcore/radcementlibrary.h" // radDrive, radObject
#include "radcore/IRadDbgComChannel.h"

#include "radcore/radtimer.h"         // fn_801E3854 (radTimeInitialize) & co.

// 0x801D7F08
void radRemoteDriveCreate(radDrive** drive, int unk, const char* driveName,
                          radMemoryAllocator allocator);

// Set once the first remote drive has been created (radDrive.cpp then services the file server).
extern bool g_radRemoteDriveCreated; // 0x802A9A3C

// Pending operation (m_operation).
enum {
    radRemoteDriveOpNone = 0,
    radRemoteDriveOpInitialize = 1,
    radRemoteDriveOpOpen = 2,
    radRemoteDriveOpClose = 3,
    radRemoteDriveOpWrite = 4,
    radRemoteDriveOpRead = 5,
    radRemoteDriveOpDestroy = 6
};

// Largest read / write chunk.
#define RAD_REMOTE_DRIVE_MAX_TRANSFER 0x5000

class radRemoteDrive : public radDrive,
                       public IRadDbgComChannelSendCallback,
                       public IRadDbgComChannelReceiveCallback {
public:
    radRemoteDrive(int unk, const char* driveName, IRadDbgComChannel* channel);
    virtual ~radRemoteDrive();

    virtual void AddRef() { radDrive::AddRef(); }
    virtual void Release() { radDrive::Release(); }

    virtual unsigned int GetCapabilities();
    virtual int Initialize();
    virtual int OpenFile(const char* fileName, int flags, bool writeAccess, unsigned int* handle,
                         unsigned int* size);
    virtual int CloseFile(unsigned int* handle);
    virtual int ReadFile(unsigned int* handle, unsigned int position, void* buffer, unsigned int bytes,
                         unsigned int* bytesRead);
    virtual int WriteFile(unsigned int* handle, unsigned int position, const void* data,
                          unsigned int bytes, unsigned int* bytesWritten, unsigned int* size);
    virtual int DestroyFile(const char* fileName);
    virtual int ServiceDrive();
    virtual void OnSendComplete(bool successful);
    virtual void OnReceiveComplete(bool successful, unsigned int bytesReceived);

    void SendOpenRequest();    // 0x801D82CC
    void SendCloseRequest();   // 0x801D8438
    void SendDestroyRequest(); // 0x801D8594
    void SendReadRequest();    // 0x801D872C
    void SendWriteRequest();   // 0x801D88C8
    void SetError();           // 0x801D91AC

    // 0x0 radDrive, 0x204 / 0x208 channel callback vptrs
    IRadDbgComChannel* m_channel;   // 0x20C
    unsigned int m_capabilities;    // 0x210
    int m_operation;                // 0x214
    bool m_replyPending;            // 0x218
    int m_status;                   // 0x21C (1 done, 2 pending, 3 failed, 4 short transfer)
    unsigned int m_connectStartTime; // 0x220
    bool m_connecting;              // 0x224 (waiting for the host to attach)
    bool m_connectErrorReported;    // 0x225
    char m_bufferSpace[0x5090];     // 0x226
    char* m_buffer;                 // 0x52B8 (m_bufferSpace aligned to 64)
    // Arguments of the pending operation.
    union {
        const char* m_fileName;     // 0x52BC open / destroy
        unsigned int* m_handle;     //        close / read / write
    };
    union {
        unsigned int* m_handleOut;  // 0x52C0 open
        unsigned int m_position;    //        read / write
    };
    union {
        int m_flags;                // 0x52C4 open
        void* m_data;               //        read / write
    };
    union {
        bool m_writeAccess;         // 0x52C8 open
        unsigned int m_numBytes;    //        read / write
    };
    unsigned int* m_result;         // 0x52CC open: size, read / write: bytes transferred
    unsigned int* m_sizeOut;        // 0x52D0 write: new file size
};

#endif
