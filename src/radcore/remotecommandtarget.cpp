// UNIT-NOTE: radcore RemoteCommandTarget TU (radremotecommand/remotecommandtarget.cpp):
// .text 0x801D4CEC-0x801D56E0 (MI thunks 0x801D56A8-0x801D56E0). .sdata 0x802A7F20-0x802A7F58
// (type_info), .data 0x80263758-0x802638F8. No .bss / .ctors.
#include "radcore/RemoteCommand.h"

extern "C" char* strcpy(char* dst, const char* src);

static inline unsigned int SwapEndian(unsigned int value) {
    return __lwbrx(&value, 0);
}

// 0x801D4CEC
RemoteCommandTarget::RemoteCommandTarget(radMemoryAllocator allocator)
    : radRefCount(0), m_channel(0) {
    m_attached = false;
    m_sending = false;
    m_sendSize = 0;
    m_sendPtr = m_sendBuffer[0];
    m_firstBuffer = true;
    m_overflow = false;
    m_detachPending = false;
    m_allocator = allocator;
}

// 0x801D4DEC
RemoteCommandTarget::~RemoteCommandTarget() {
    if (m_channel != 0) {
        m_channel->RegisterStatusCallback(0);
        m_channel = 0;
    }
}

// 0x801D4F20
void RemoteCommandTarget::OnStatusChange(radDbgComConnectionState state) {
    switch (state) {
    case radDbgComAttached:
        m_channel.Get()->ReceiveAsync(m_receiveBuffer, sizeof(m_receiveBuffer), this);
        m_attached = true;
        break;
    case radDbgComDetached:
        m_attached = false;
        m_sendSize = 0;
        m_sendPtr = m_sendBuffer[0];
        m_firstBuffer = true;
        m_sending = false;
        break;
    case radDbgComAttaching:
        if (m_attached) {
            m_attached = false;
            m_sendSize = 0;
            m_sendPtr = m_sendBuffer[0];
            m_firstBuffer = true;
            m_sending = false;
        }
        break;
    }
}

// 0x801D4FF0
void RemoteCommandTarget::OnReceiveComplete(bool successful, unsigned int bytesReceived) {
    if (successful) {
        char* p = m_receiveBuffer;
        while (bytesReceived != 0) {
            switch (SwapEndian(*(unsigned int*)p)) {
            case 0:
                m_server->fn_801D4C1C();
                bytesReceived -= 4;
                p += 4;
                break;
            case 3: {
                int length = SwapEndian(*(unsigned int*)(p + 0x2C));
                m_server->fn_801D4B18(p + 4, length, p + 0x30);
                bytesReceived -= 0x130;
                p += 0x130;
                break;
            }
            }
        }
        m_channel->ReceiveAsync(m_receiveBuffer, sizeof(m_receiveBuffer), this);
    }
}

// 0x801D50C4
void RemoteCommandTarget::OnSendComplete(bool successful) {
    m_sending = false;
    if (successful) {
        Flush();
    }
    if (m_detachPending && !m_sending) {
        m_attached = false;
        m_channel.Get()->Detach();
    }
}

// 0x801D5138
void RemoteCommandTarget::Flush() {
    if (m_attached && !m_sending && m_sendSize != 0) {
        if (m_firstBuffer) {
            m_channel.Get()->SendAsync(m_sendBuffer[0], m_sendSize, this);
            m_sendPtr = m_sendBuffer[1];
        } else {
            m_channel->SendAsync(m_sendBuffer[1], m_sendSize, this);
            m_sendPtr = m_sendBuffer[0];
        }
        m_firstBuffer = !m_firstBuffer;
        m_sendSize = 0;
        m_sending = true;
    }
}

// 0x801D5214
void RemoteCommandTarget::fn_801D5214(unsigned int count) {
    if (m_sendSize + 4 <= sizeof(m_sendBuffer[0])) {
        unsigned int* msg = (unsigned int*)m_sendPtr;
        msg[0] = SwapEndian(1);
        msg[1] = SwapEndian(count);
        m_sendPtr += 8;
        m_sendSize += 8;
        Flush();
    } else if (!m_overflow) {
        m_overflow = true;
    }
}

// 0x801D5358
void RemoteCommandTarget::fn_801D5358(const char* name) {
    if (m_sendSize + 0x2C <= sizeof(m_sendBuffer[0])) {
        unsigned int* msg = (unsigned int*)m_sendPtr;
        msg[0] = SwapEndian(2);
        strcpy((char*)(msg + 1), name);
        m_sendPtr += 0x2C;
        m_sendSize += 0x2C;
        Flush();
    } else if (!m_overflow) {
        m_overflow = true;
    }
}

// 0x801D5494
void RemoteCommandTarget::fn_801D5494(int result) {
    if (m_sendSize + 8 <= sizeof(m_sendBuffer[0])) {
        unsigned int* msg = (unsigned int*)m_sendPtr;
        msg[0] = SwapEndian(4);
        msg[1] = SwapEndian(result);
        m_sendPtr += 8;
        m_sendSize += 8;
        Flush();
    } else if (!m_overflow) {
        m_overflow = true;
    }
}

// 0x801D55D8
void RemoteCommandTarget::fn_801D55D8(RemoteCommandServer* server) {
    m_server = server;
    fn_801E40DC(0xE666, &m_channel, m_allocator);
    if (m_channel != 0) {
        m_channel->RegisterStatusCallback(this);
        m_channel->Attach();
    }
}

// 0x801D564C
void RemoteCommandTarget::fn_801D564C() {
    m_server = 0;
    if (m_channel != 0) {
        if (m_sending) {
            m_detachPending = true;
        } else {
            m_channel->Detach();
        }
    }
}

// @rename 0x801D56A8 @4@Release__19RemoteCommandTargetFv
// @rename 0x801D56B0 @4@AddRef__19RemoteCommandTargetFv
// @rename 0x801D56B8 @4@OnReceiveComplete__19RemoteCommandTargetFbUi
// @rename 0x801D56C0 @8@Release__19RemoteCommandTargetFv
// @rename 0x801D56C8 @8@AddRef__19RemoteCommandTargetFv
// @rename 0x801D56D0 @8@OnSendComplete__19RemoteCommandTargetFb
// @rename 0x801D56D8 @12@__dt__19RemoteCommandTargetFv
