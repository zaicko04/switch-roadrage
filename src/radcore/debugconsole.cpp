// UNIT-NOTE: radcore debug console TU (raddebugconsole/debugconsole.cpp): .text 0x801D355C-0x801D4260:
// DebugConsole 0x801D355C-0x801D37D0, ConsoleClient 0x801D37D0-0x801D4220, then the compiler's MI
// thunks 0x801D4220-0x801D4260. .sdata 0x802A7E90-0x802A7ED0 (type_info), .data ~0x802633C0-0x802635F0
// (names, base lists, ConsoleClient / interface / DebugConsole vtables), .sbss 0x802A9A18
// (ConsoleClient::s_theClient). No .bss / .ctors.
// The DebugConsole / ConsoleClient constructors (and the factory that creates them) were dead-stripped.
#include "radcore/DebugConsole.h"

extern "C" char* fn_80100E74(char* dst, const char* src, unsigned long n); // strncpy

static inline unsigned int SwapEndian(unsigned int value) {
    return __lwbrx(&value, 0);
}

// 0x801D355C
DebugConsole::~DebugConsole() {
    m_client->fn_801D3BE8(this);
    m_client->RemoveConsole(this);
    m_client->Release();
}

// 0x801D3600
void DebugConsole::AddRef() {
    m_refCount++;
}

// 0x801D3610
void DebugConsole::Release() {
    m_refCount--;
    if (m_refCount == 0) {
        delete this;
    }
}

// 0x801D3660
void DebugConsole::fn_801D3660(const char* text) {
    m_client->fn_801D3C64(this, text);
}

// 0x801D3690
void DebugConsole::fn_801D3690(unsigned int value) {
    m_client->fn_801D3D0C(this, value);
}

// 0x801D36C0
void DebugConsole::fn_801D36C0() {
    m_client->fn_801D3D98(this);
}

// 0x801D36E8
void DebugConsole::fn_801D36E8(unsigned int a, unsigned int b) {
    m_client->fn_801D3E14(this, a, b);
}

// 0x801D3720
void DebugConsole::fn_801D3720(unsigned int value) {
    m_client->fn_801D3EB0(this, value);
}

// 0x801D3750
void DebugConsole::fn_801D3750(const char* text, unsigned int a, unsigned int b) {
    m_client->fn_801D3F3C(this, text, a, b);
}

// 0x801D3790
void DebugConsole::fn_801D3790(const char* text) {
    m_client->fn_801D4000(this, text);
}

// 0x801D37C0
void DebugConsole::SetKeyboardInputCallback(IRadDebugConsoleKeyboardInputCallback* callback) {
    m_keyboardCallback = callback;
}

// 0x801D37C8
void DebugConsole::SetPointerInputCallback(IRadDebugConsolePointerInputCallback* callback) {
    m_pointerCallback = callback;
}

ConsoleClient* ConsoleClient::s_theClient;

inline char* ConsoleClient::GetReceiveBuffer() {
    char* buffer = m_receiveBuffer;
    return buffer;
}

inline void ConsoleClient::Receive() {
    m_channel->ReceiveAsync(GetReceiveBuffer(), sizeof(m_receiveBuffer), this);
}

// 0x801D37D0
ConsoleClient::~ConsoleClient() {
    if (m_channel != 0) {
        m_channel->RegisterStatusCallback(0);
        m_channel->Release();
    }
    s_theClient = 0;
}

// 0x801D3894
void ConsoleClient::RemoveConsole(DebugConsole* console) {
    DebugConsole** link = &m_consoles;
    while (*link != 0) {
        if (*link == console) {
            *link = (*link)->m_next;
            break;
        }
        link = &(*link)->m_next;
    }

    if (m_consoles == 0) {
        if (!m_sending) {
            if (m_channel != 0) {
                m_attached = false;
                m_channel->Detach();
            }
        } else {
            m_detachPending = true;
        }
    }
}

// 0x801D3928
void ConsoleClient::OnStatusChange(radDbgComConnectionState state) {
    switch (state) {
    case radDbgComAttached:
        Receive();
        m_attached = true;
        Flush();
        break;
    case radDbgComDetached:
        m_attached = false;
        m_consoles = 0;
        m_sendSize = 0;
        m_sendPtr = m_sendBuffer[0];
        m_firstBuffer = true;
        m_sending = false;
        break;
    case radDbgComAttaching:
        if (m_attached) {
            m_consoles = 0;
            m_attached = false;
            m_sendSize = 0;
            m_sendPtr = m_sendBuffer[0];
            m_firstBuffer = true;
            m_sending = false;
        }
        break;
    }
}

// 0x801D3A08
// NONMATCHING: same code; the frame has an extra 8-byte slot above the swap temporaries (here it lands
// below them) and the loop's saved registers are assigned in a different order
void ConsoleClient::OnReceiveComplete(bool successful, unsigned int bytesReceived) {
    if (successful) {
        char* p = m_receiveBuffer;
        while (bytesReceived != 0) {
            switch (SwapEndian(*(unsigned int*)p)) {
            case 9: {
                DebugConsole* console = *(DebugConsole**)(p + 4);
                if (IsValidConsole(console)) {
                    unsigned int key = SwapEndian(*(unsigned int*)(p + 8));
                    if (console->m_keyboardCallback != 0) {
                        console->m_keyboardCallback->OnKeyboardInput(key);
                    }
                }
                bytesReceived -= 12;
                p += 12;
                break;
            }
            case 10: {
                DebugConsole* console = *(DebugConsole**)(p + 4);
                if (IsValidConsole(console)) {
                    unsigned int b = SwapEndian(*(unsigned int*)(p + 12));
                    unsigned int a = SwapEndian(*(unsigned int*)(p + 8));
                    if (console->m_pointerCallback != 0) {
                        console->m_pointerCallback->OnPointerInput(a, b);
                    }
                }
                bytesReceived -= 16;
                p += 16;
                break;
            }
            case 11:
                m_hostReady = true;
                bytesReceived -= 4;
                p += 4;
                Flush();
                break;
            }
        }
        Receive();
    }
}

// 0x801D3B74
void ConsoleClient::OnSendComplete(bool successful) {
    m_sending = false;
    if (successful) {
        Flush();
    }
    if (m_detachPending && !m_sending) {
        m_attached = false;
        m_channel->Detach();
    }
}

// 0x801D3BE8
void ConsoleClient::fn_801D3BE8(DebugConsole* console) {
    if (m_sendSize + 8 <= sizeof(m_sendBuffer[0])) {
        unsigned int* msg = (unsigned int*)m_sendPtr;
        msg[0] = SwapEndian(8);
        msg[1] = (unsigned int)console;
        m_sendPtr += 8;
        m_sendSize += 8;
        Flush();
    } else if (!m_overflow) {
        m_overflow = true;
    }
}

// 0x801D3C64
void ConsoleClient::fn_801D3C64(DebugConsole* console, const char* text) {
    if (m_sendSize + 0x108 <= sizeof(m_sendBuffer[0])) {
        unsigned int* msg = (unsigned int*)m_sendPtr;
        msg[0] = SwapEndian(1);
        msg[1] = (unsigned int)console;
        fn_80100E74((char*)(msg + 2), text, 0x100);
        ((char*)msg)[0x107] = 0;
        m_sendPtr += 0x108;
        m_sendSize += 0x108;
        Flush();
    } else if (!m_overflow) {
        m_overflow = true;
    }
}

// 0x801D3D0C
void ConsoleClient::fn_801D3D0C(DebugConsole* console, unsigned int value) {
    if (m_sendSize + 12 <= sizeof(m_sendBuffer[0])) {
        unsigned int* msg = (unsigned int*)m_sendPtr;
        msg[0] = SwapEndian(2);
        msg[1] = (unsigned int)console;
        msg[2] = SwapEndian(value);
        m_sendPtr += 12;
        m_sendSize += 12;
        Flush();
    } else if (!m_overflow) {
        m_overflow = true;
    }
}

// 0x801D3D98
void ConsoleClient::fn_801D3D98(DebugConsole* console) {
    if (m_sendSize + 8 <= sizeof(m_sendBuffer[0])) {
        unsigned int* msg = (unsigned int*)m_sendPtr;
        msg[0] = SwapEndian(3);
        msg[1] = (unsigned int)console;
        m_sendPtr += 8;
        m_sendSize += 8;
        Flush();
    } else if (!m_overflow) {
        m_overflow = true;
    }
}

// 0x801D3E14
void ConsoleClient::fn_801D3E14(DebugConsole* console, unsigned int a, unsigned int b) {
    if (m_sendSize + 16 <= sizeof(m_sendBuffer[0])) {
        unsigned int* msg = (unsigned int*)m_sendPtr;
        msg[0] = SwapEndian(4);
        msg[1] = (unsigned int)console;
        msg[2] = SwapEndian(a);
        msg[3] = SwapEndian(b);
        m_sendPtr += 16;
        m_sendSize += 16;
        Flush();
    } else if (!m_overflow) {
        m_overflow = true;
    }
}

// 0x801D3EB0
void ConsoleClient::fn_801D3EB0(DebugConsole* console, unsigned int value) {
    if (m_sendSize + 12 <= sizeof(m_sendBuffer[0])) {
        unsigned int* msg = (unsigned int*)m_sendPtr;
        msg[0] = SwapEndian(5);
        msg[1] = (unsigned int)console;
        msg[2] = SwapEndian(value);
        m_sendPtr += 12;
        m_sendSize += 12;
        Flush();
    } else if (!m_overflow) {
        m_overflow = true;
    }
}

// 0x801D3F3C
void ConsoleClient::fn_801D3F3C(DebugConsole* console, const char* text, unsigned int a, unsigned int b) {
    if (m_sendSize + 0x64 <= sizeof(m_sendBuffer[0])) {
        unsigned int* msg = (unsigned int*)m_sendPtr;
        msg[0] = SwapEndian(6);
        msg[1] = (unsigned int)console;
        msg[2] = SwapEndian(a);
        msg[3] = SwapEndian(b);
        fn_80100E74((char*)(msg + 4), text, 0x54);
        ((char*)msg)[0x63] = 0;
        m_sendPtr += 0x64;
        m_sendSize += 0x64;
        Flush();
    } else if (!m_overflow) {
        m_overflow = true;
    }
}

// 0x801D4000
void ConsoleClient::fn_801D4000(DebugConsole* console, const char* text) {
    if (m_sendSize + 0x5C <= sizeof(m_sendBuffer[0])) {
        unsigned int* msg = (unsigned int*)m_sendPtr;
        msg[0] = SwapEndian(7);
        msg[1] = (unsigned int)console;
        fn_80100E74((char*)(msg + 2), text, 0x54);
        ((char*)msg)[0x5B] = 0;
        m_sendPtr += 0x5C;
        m_sendSize += 0x5C;
        Flush();
    } else if (!m_overflow) {
        m_overflow = true;
    }
}

// 0x801D40A8
void ConsoleClient::Flush() {
    if (m_attached && !m_sending && m_sendSize != 0 && m_hostReady) {
        if (m_firstBuffer) {
            m_channel->SendAsync(m_sendBuffer[0], m_sendSize, this);
            m_sendPtr = m_sendBuffer[1];
        } else {
            m_channel->SendAsync(m_sendBuffer[1], m_sendSize, this);
            m_sendPtr = m_sendBuffer[0];
        }
        m_firstBuffer = !m_firstBuffer;
        m_sendSize = 0;
        m_sending = true;
        m_hostReady = false;
    }
}

// 0x801D4194
bool ConsoleClient::IsValidConsole(DebugConsole* console) {
    for (DebugConsole* c = m_consoles; c != 0; c = c->m_next) {
        if (c == console) {
            return true;
        }
    }
    return false;
}

// 0x801D41C0
void ConsoleClient::AddRef() {
    m_refCount++;
}

// 0x801D41D0
void ConsoleClient::Release() {
    m_refCount--;
    if (m_refCount == 0) {
        delete this;
    }
}

// @data 0x802A9A18 s_theClient__13ConsoleClient
// @rename 0x801D4220 @4@__dt__12DebugConsoleFv
// @rename 0x801D4228 @4@Release__13ConsoleClientFv
// @rename 0x801D4230 @4@AddRef__13ConsoleClientFv
// @rename 0x801D4238 @4@OnReceiveComplete__13ConsoleClientFbUi
// @rename 0x801D4240 @8@Release__13ConsoleClientFv
// @rename 0x801D4248 @8@AddRef__13ConsoleClientFv
// @rename 0x801D4250 @8@OnSendComplete__13ConsoleClientFb
// @rename 0x801D4258 @12@__dt__13ConsoleClientFv
