// UNIT-NOTE: radcore remote drive TU (remotedrive.cpp): .text 0x801D7F08-0x801D9260.
// .data 0x802640C0-0x80264340 (strings, type_info lists, vtable), .sdata 0x802A80F8 (connect
// timeout), .sbss 0x802A9A3C. No .bss / .ctors.
#include "radcore/radremotedrive.h"

extern "C" char* strcpy(char* dst, const char* src);
extern "C" void* memcpy(void* dst, const void* src, unsigned long n);
extern "C" int sprintf(char* buffer, const char* format, ...);

// @data 0x802A80F8 s_connectTimeout
static unsigned int s_connectTimeout = 5000;
// @data 0x802A9A3C g_radRemoteDriveCreated
bool g_radRemoteDriveCreated;

static inline unsigned int SwapEndian(unsigned int value) {
    return __lwbrx(&value, 0);
}
static inline int SwapEndian(int value) {
    return __lwbrx(&value, 0);
}

// Host messages (request, then reply).
struct radRemoteOpenRequest {
    int m_type;        // 0
    unsigned int m_flags;
    unsigned int m_writeAccess;
    char m_fileName[0x104];
};
struct radRemoteOpenReply {
    int m_type;
    unsigned int m_handle;      // 0xFFFFFFFF: failed
    unsigned int m_size;
};
struct radRemoteCloseRequest {
    int m_type;        // 1
    unsigned int m_handle;
};
struct radRemoteCloseReply {
    int m_type;
};
struct radRemoteDestroyRequest {
    int m_type;        // 2
    char m_fileName[0x104];
};
struct radRemoteDestroyReply {
    int m_type;
    unsigned int m_result;      // non-zero: failed
};
struct radRemoteReadRequest {
    int m_type;        // 3
    unsigned int m_handle;
    unsigned int m_position;
    unsigned int m_numBytes;
};
struct radRemoteReadReply {
    int m_type;
    unsigned int m_numBytes;
    unsigned int m_unk8;
    unsigned int m_unkC;
    char m_data[RAD_REMOTE_DRIVE_MAX_TRANSFER];
};
struct radRemoteWriteRequest {
    int m_type;        // 4
    unsigned int m_handle;
    unsigned int m_position;
    unsigned int m_numBytes;
    char m_data[RAD_REMOTE_DRIVE_MAX_TRANSFER];
};
struct radRemoteWriteReply {
    int m_type;
    unsigned int m_numBytes;
    unsigned int m_size;
};

// 0x801D7F08
void radRemoteDriveCreate(radDrive** drive, int unk, const char* driveName, radMemoryAllocator allocator) {
    IRadDbgComChannel* channel;
    fn_801E40DC(0xE123, &channel, allocator);
    if (channel == 0) {
        *drive = 0;
    } else {
        *drive = new (allocator) radRemoteDrive(unk, driveName, channel);
        channel->Release();
    }
}

// 0x801D7FA8
radRemoteDrive::radRemoteDrive(int unk, const char* driveName, IRadDbgComChannel* channel)
    : radDrive(unk, driveName), m_capabilities(1), m_operation(radRemoteDriveOpNone),
      m_replyPending(false), m_connecting(false), m_connectErrorReported(false) {
    fn_801E3854();
    m_unkC = 1;
    strcpy(m_driveName, driveName);
    m_unk10 = 0x10000000;
    m_buffer = m_bufferSpace;
    if ((unsigned int)m_buffer & 0x3F) {
        m_buffer = (char*)((unsigned int)m_buffer & ~0x3F);
        m_buffer += 0x40;
    }
    m_channel = channel;
    m_channel->AddRef();
    m_channel->Attach();
    g_radRemoteDriveCreated = true;
}

// 0x801D80D0
radRemoteDrive::~radRemoteDrive() {
    m_channel->Detach();
    m_channel->Release();
    fn_801E388C();
}

// 0x801D8174
unsigned int radRemoteDrive::GetCapabilities() {
    return m_capabilities;
}

// 0x801D817C
int radRemoteDrive::Initialize() {
    if (m_operation != radRemoteDriveOpNone) {
        return 0;
    }
    radDbgComConnectionState state;
    m_channel->GetStatus(&state, 0);
    if (state == radDbgComAttached) {
        m_unkC = 0;
        m_status = 1;
        m_lastError = 0;
    } else {
        m_connectStartTime = fn_801E389C();
        m_connecting = true;
        m_operation = radRemoteDriveOpInitialize;
        m_status = 2;
    }
    return m_status;
}

// 0x801D8218
int radRemoteDrive::OpenFile(const char* fileName, int flags, bool writeAccess, unsigned int* handle,
                             unsigned int* size) {
    if (m_operation != radRemoteDriveOpNone) {
        return 0;
    }
    if (*fileName == '\\') {
        fileName++;
    }
    m_fileName = fileName;
    m_flags = flags;
    m_writeAccess = writeAccess;
    m_handleOut = handle;
    m_result = size;
    m_operation = radRemoteDriveOpOpen;
    m_status = 2;
    radDbgComConnectionState state;
    m_channel->GetStatus(&state, 0);
    if (state != radDbgComAttached) {
        m_connectStartTime = fn_801E389C();
        m_connecting = true;
    } else {
        SendOpenRequest();
    }
    return m_status;
}

// 0x801D82CC
void radRemoteDrive::SendOpenRequest() {
    radRemoteOpenRequest* request = (radRemoteOpenRequest*)m_buffer;
    request->m_type = SwapEndian(0);
    request->m_flags = SwapEndian(m_flags);
    request->m_writeAccess = SwapEndian(m_writeAccess);
    strcpy(request->m_fileName, m_fileName);
    m_replyPending = true;
    m_channel->ReceiveAsync(m_buffer, sizeof(radRemoteOpenReply), this);
    m_channel->SendAsync(m_buffer, sizeof(radRemoteOpenRequest), this);
}

// 0x801D83A0
int radRemoteDrive::CloseFile(unsigned int* handle) {
    if (m_operation != radRemoteDriveOpNone) {
        return 0;
    }
    m_handle = handle;
    m_operation = radRemoteDriveOpClose;
    m_status = 2;
    radDbgComConnectionState state;
    m_channel->GetStatus(&state, 0);
    if (state != radDbgComAttached) {
        m_connectStartTime = fn_801E389C();
        m_connecting = true;
    } else {
        SendCloseRequest();
    }
    return m_status;
}

// 0x801D8438
void radRemoteDrive::SendCloseRequest() {
    radRemoteCloseRequest* request = (radRemoteCloseRequest*)m_buffer;
    request->m_type = SwapEndian(1);
    request->m_handle = SwapEndian(*m_handle);
    m_replyPending = true;
    m_channel->ReceiveAsync(m_buffer, sizeof(radRemoteCloseReply), this);
    m_channel->SendAsync(m_buffer, sizeof(radRemoteCloseRequest), this);
}

// 0x801D84EC
int radRemoteDrive::DestroyFile(const char* fileName) {
    if (m_operation != radRemoteDriveOpNone) {
        return 0;
    }
    if (*fileName == '\\') {
        fileName++;
    }
    m_fileName = fileName;
    m_operation = radRemoteDriveOpDestroy;
    m_status = 2;
    radDbgComConnectionState state;
    m_channel->GetStatus(&state, 0);
    if (state != radDbgComAttached) {
        m_connectStartTime = fn_801E389C();
        m_connecting = true;
    } else {
        SendDestroyRequest();
    }
    return m_status;
}

// 0x801D8594
void radRemoteDrive::SendDestroyRequest() {
    radRemoteDestroyRequest* request = (radRemoteDestroyRequest*)m_buffer;
    request->m_type = SwapEndian(2);
    char* dst = request->m_fileName;
    const char* src = m_fileName;
    while (*src != 0) {
        if (*src == '/') {
            *dst = '\\';
            dst++;
            src++;
        } else {
            *dst++ = *src++;
        }
    }
    *dst = 0;
    m_replyPending = true;
    m_channel->ReceiveAsync(m_buffer, sizeof(radRemoteDestroyReply), this);
    m_channel->SendAsync(m_buffer, sizeof(radRemoteDestroyRequest), this);
}

// 0x801D8684
int radRemoteDrive::ReadFile(unsigned int* handle, unsigned int position, void* buffer,
                             unsigned int bytes, unsigned int* bytesRead) {
    if (m_operation != radRemoteDriveOpNone) {
        return 0;
    }
    m_handle = handle;
    m_position = position;
    m_data = buffer;
    m_numBytes = bytes;
    m_result = bytesRead;
    m_operation = radRemoteDriveOpRead;
    m_status = 2;
    radDbgComConnectionState state;
    m_channel->GetStatus(&state, 0);
    if (state != radDbgComAttached) {
        m_connectStartTime = fn_801E389C();
        m_connecting = true;
    } else {
        SendReadRequest();
    }
    return m_status;
}

// 0x801D872C
void radRemoteDrive::SendReadRequest() {
    unsigned int bytes = RAD_REMOTE_DRIVE_MAX_TRANSFER;
    if (m_numBytes < RAD_REMOTE_DRIVE_MAX_TRANSFER) {
        bytes = m_numBytes;
    }
    radRemoteReadRequest* request = (radRemoteReadRequest*)m_buffer;
    request->m_type = SwapEndian(3);
    request->m_handle = SwapEndian(*m_handle);
    request->m_position = SwapEndian(m_position);
    request->m_numBytes = SwapEndian(bytes);
    m_replyPending = true;
    m_channel->ReceiveAsync(m_buffer, sizeof(radRemoteReadReply), this);
    m_channel->SendAsync(m_buffer, sizeof(radRemoteReadRequest), this);
}

// 0x801D881C
int radRemoteDrive::WriteFile(unsigned int* handle, unsigned int position, const void* data,
                              unsigned int bytes, unsigned int* bytesWritten, unsigned int* size) {
    if (m_operation != radRemoteDriveOpNone) {
        return 0;
    }
    m_handle = handle;
    m_position = position;
    m_data = (void*)data;
    m_numBytes = bytes;
    m_result = bytesWritten;
    m_sizeOut = size;
    m_operation = radRemoteDriveOpWrite;
    m_status = 2;
    radDbgComConnectionState state;
    m_channel->GetStatus(&state, 0);
    if (state != radDbgComAttached) {
        m_connectStartTime = fn_801E389C();
        m_connecting = true;
    } else {
        SendWriteRequest();
    }
    return m_status;
}

// 0x801D88C8
void radRemoteDrive::SendWriteRequest() {
    unsigned int bytes = RAD_REMOTE_DRIVE_MAX_TRANSFER;
    if (m_numBytes < RAD_REMOTE_DRIVE_MAX_TRANSFER) {
        bytes = m_numBytes;
    }
    radRemoteWriteRequest* request = (radRemoteWriteRequest*)m_buffer;
    request->m_type = SwapEndian(4);
    request->m_handle = SwapEndian(*m_handle);
    request->m_position = SwapEndian(m_position);
    request->m_numBytes = SwapEndian(bytes);
    memcpy(request->m_data, m_data, bytes);
    m_replyPending = true;
    m_channel->ReceiveAsync(m_buffer, sizeof(radRemoteWriteReply), this);
    m_channel->SendAsync(m_buffer, sizeof(radRemoteWriteRequest) - (RAD_REMOTE_DRIVE_MAX_TRANSFER - bytes),
                         this);
}

// 0x801D89CC
int radRemoteDrive::ServiceDrive() {
    if (m_status == 2 && m_connecting) {
        radDbgComConnectionState state;
        m_channel->GetStatus(&state, 0);
        if (state != radDbgComAttached) {
            if (fn_801E389C() - m_connectStartTime > s_connectTimeout) {
                m_connecting = false;
                SetError();
                strcpy(m_errorMessage, "radFileSystem: Could not connect to Radical File Server on host\n");
                if (!m_connectErrorReported) {
                    m_connectErrorReported = true;
                }
            }
        } else {
            m_connecting = false;
            m_connectErrorReported = false;
            switch (m_operation) {
            case radRemoteDriveOpInitialize:
                m_unkC = 0;
                m_status = 1;
                m_lastError = 0;
                break;
            case radRemoteDriveOpOpen:
                SendOpenRequest();
                break;
            case radRemoteDriveOpClose:
                SendCloseRequest();
                break;
            case radRemoteDriveOpDestroy:
                SendDestroyRequest();
                break;
            case radRemoteDriveOpRead:
                SendReadRequest();
                break;
            case radRemoteDriveOpWrite:
                SendWriteRequest();
                break;
            }
        }
    }
    if (m_status != 2) {
        if (m_replyPending) {
            return 2;
        }
        m_operation = radRemoteDriveOpNone;
    }
    return m_status;
}

// 0x801D8DF8
void radRemoteDrive::OnSendComplete(bool successful) {
    m_replyPending = false;
    if (!successful) {
        SetError();
    }
}

// 0x801D8E28
void radRemoteDrive::OnReceiveComplete(bool successful, unsigned int bytesReceived) {
    if (successful) {
        switch (m_operation) {
        case radRemoteDriveOpOpen: {
            radRemoteOpenReply* reply = (radRemoteOpenReply*)m_buffer;
            if (bytesReceived != sizeof(radRemoteOpenReply) || SwapEndian(reply->m_type) != 0) {
                SetError();
                break;
            }
            *m_result = SwapEndian(reply->m_size);
            if (SwapEndian(reply->m_handle) == 0xFFFFFFFF) {
                sprintf(m_errorMessage, "Failed to open file [ %s ] on host server\n", m_fileName);
                fn_801D038C(m_errorMessage);
                m_status = 3;
                m_lastError = 1;
            } else if (SwapEndian(reply->m_handle) != 0) {
                *m_handleOut = SwapEndian(reply->m_handle);
                m_status = 1;
                m_lastError = 0;
            } else {
                *m_handleOut = 0;
                m_status = 1;
                m_lastError = 0;
            }
            break;
        }
        case radRemoteDriveOpClose: {
            radRemoteCloseReply* reply = (radRemoteCloseReply*)m_buffer;
            if (bytesReceived != sizeof(radRemoteCloseReply) || SwapEndian(reply->m_type) != 1) {
                SetError();
                break;
            }
            m_status = 1;
            m_lastError = 0;
            break;
        }
        case radRemoteDriveOpDestroy: {
            radRemoteDestroyReply* reply = (radRemoteDestroyReply*)m_buffer;
            if (bytesReceived != sizeof(radRemoteDestroyReply) || SwapEndian(reply->m_type) != 2) {
                SetError();
                break;
            }
            if (SwapEndian(reply->m_result) != 0) {
                sprintf(m_errorMessage, "Failed to destroy file  on host server\n");
                m_status = 3;
                m_lastError = 1;
            } else {
                m_status = 1;
                m_lastError = 0;
            }
            break;
        }
        case radRemoteDriveOpRead: {
            radRemoteReadReply* reply = (radRemoteReadReply*)m_buffer;
            if (SwapEndian(reply->m_type) != 3) {
                SetError();
                break;
            }
            if (SwapEndian(reply->m_numBytes) != 0) {
                memcpy(m_data, reply->m_data, SwapEndian(reply->m_numBytes));
            }
            *m_result = SwapEndian(reply->m_numBytes);
            if (SwapEndian(reply->m_numBytes) < m_numBytes) {
                m_status = 4;
                m_lastError = 0;
            } else {
                m_status = 1;
                m_lastError = 0;
            }
            break;
        }
        case radRemoteDriveOpWrite: {
            radRemoteWriteReply* reply = (radRemoteWriteReply*)m_buffer;
            if (bytesReceived != sizeof(radRemoteWriteReply) || SwapEndian(reply->m_type) != 4) {
                SetError();
                break;
            }
            *m_sizeOut = SwapEndian(reply->m_size);
            *m_result = SwapEndian(reply->m_numBytes);
            if (SwapEndian(reply->m_numBytes) < m_numBytes) {
                m_status = 4;
                m_lastError = 0;
            } else {
                m_status = 1;
                m_lastError = 0;
            }
            break;
        }
        }
    } else {
        SetError();
    }
}

// 0x801D91AC
void radRemoteDrive::SetError() {
    if (m_operation != radRemoteDriveOpNone) {
        if (m_operation == radRemoteDriveOpInitialize) {
            m_status = 1;
        } else {
            m_status = 3;
        }
        m_lastError = 4;
    }
    m_unkC = 1;
}

// @rename 0x801D91E8 Release__14radRemoteDriveFv
// @rename 0x801D9208 AddRef__14radRemoteDriveFv
// @rename 0x801D9228 @4@__dt__14radRemoteDriveFv
// @rename 0x801D9230 @516@Release__14radRemoteDriveFv
// @rename 0x801D9238 @516@AddRef__14radRemoteDriveFv
// @rename 0x801D9240 @516@OnSendComplete__14radRemoteDriveFb
// @rename 0x801D9248 @520@Release__14radRemoteDriveFv
// @rename 0x801D9250 @520@AddRef__14radRemoteDriveFv
// @rename 0x801D9258 @520@OnReceiveComplete__14radRemoteDriveFbUi
