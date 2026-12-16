#ifndef RADCORE_DEBUGCONSOLE_H
#define RADCORE_DEBUGCONSOLE_H

// radcore remote debug console: DebugConsole (IRadDebugConsole implementation, one per console window
// on the host) and ConsoleClient (the single host-link client that serialises the console requests into
// big-endian -> little-endian messages over an IRadDbgComChannel).
// Source TU: src/radcore/debugconsole.cpp.

#include "radcore/radobject.hpp" // radObject, radMemoryAllocator, IRefCount
#include "radcore/IRadDbgComChannel.h"

class ConsoleClient;

// Host input callbacks (first slot right after the RTTI header: no IRefCount base).
class IRadDebugConsoleKeyboardInputCallback {
public:
    virtual void OnKeyboardInput(unsigned int key) = 0; // 0x8
};

class IRadDebugConsolePointerInputCallback {
public:
    virtual void OnPointerInput(unsigned int a, unsigned int b) = 0; // 0x8
};

// Slot names other than AddRef/Release and the callback setters are unknown; comments give the
// message type each one sends.
class IRadDebugConsole : public IRefCount {
public:
    virtual void fn_801D3660(const char* text) = 0;                           // 0x10, msg 1 (256-char text)
    virtual void fn_801D3690(unsigned int value) = 0;                         // 0x14, msg 2
    virtual void fn_801D36C0() = 0;                                           // 0x18, msg 3
    virtual void fn_801D36E8(unsigned int a, unsigned int b) = 0;             // 0x1C, msg 4
    virtual void fn_801D3720(unsigned int value) = 0;                         // 0x20, msg 5
    virtual void fn_801D3750(const char* text, unsigned int a, unsigned int b) = 0; // 0x24, msg 6
    virtual void fn_801D3790(const char* text) = 0;                           // 0x28, msg 7
    virtual void SetKeyboardInputCallback(IRadDebugConsoleKeyboardInputCallback* callback) = 0; // 0x2C
    virtual void SetPointerInputCallback(IRadDebugConsolePointerInputCallback* callback) = 0;   // 0x30
};

class DebugConsole : public IRadDebugConsole, public radObject {
public:
    virtual ~DebugConsole();
    virtual void AddRef();
    virtual void Release();
    virtual void fn_801D3660(const char* text);
    virtual void fn_801D3690(unsigned int value);
    virtual void fn_801D36C0();
    virtual void fn_801D36E8(unsigned int a, unsigned int b);
    virtual void fn_801D3720(unsigned int value);
    virtual void fn_801D3750(const char* text, unsigned int a, unsigned int b);
    virtual void fn_801D3790(const char* text);
    virtual void SetKeyboardInputCallback(IRadDebugConsoleKeyboardInputCallback* callback);
    virtual void SetPointerInputCallback(IRadDebugConsolePointerInputCallback* callback);

    // 0x0 IRadDebugConsole vptr, 0x4 radObject
    DebugConsole* m_next;                                   // 0xC  ConsoleClient's console list
    unsigned int m_refCount;                                // 0x10
    IRadDebugConsolePointerInputCallback* m_pointerCallback; // 0x14
    IRadDebugConsoleKeyboardInputCallback* m_keyboardCallback; // 0x18
    ConsoleClient* m_client;                                // 0x1C
};

// Message buffers: one receive buffer and two alternating send buffers of 0x2800 bytes.
class ConsoleClient : public IRadDbgComChannelStatusCallback,
                      public IRadDbgComChannelReceiveCallback,
                      public IRadDbgComChannelSendCallback,
                      public radObject {
public:
    virtual ~ConsoleClient();
    void RemoveConsole(DebugConsole* console);
    virtual void OnStatusChange(radDbgComConnectionState state);
    virtual void OnReceiveComplete(bool successful, unsigned int bytesReceived);
    virtual void OnSendComplete(bool successful);
    void fn_801D3BE8(DebugConsole* console);                    // msg 8 (console destroyed)
    void fn_801D3C64(DebugConsole* console, const char* text);  // msg 1
    void fn_801D3D0C(DebugConsole* console, unsigned int value); // msg 2
    void fn_801D3D98(DebugConsole* console);                    // msg 3
    void fn_801D3E14(DebugConsole* console, unsigned int a, unsigned int b); // msg 4
    void fn_801D3EB0(DebugConsole* console, unsigned int value); // msg 5
    void fn_801D3F3C(DebugConsole* console, const char* text, unsigned int a, unsigned int b); // msg 6
    void fn_801D4000(DebugConsole* console, const char* text);  // msg 7
    void Flush();
    void Receive();
    char* GetReceiveBuffer();
    bool IsValidConsole(DebugConsole* console);
    virtual void AddRef();
    virtual void Release();

    static ConsoleClient* s_theClient; // lbl_802A9A18

    // 0x0 / 0x4 / 0x8 callback vptrs, 0xC radObject
    unsigned int m_refCount;          // 0x14
    IRadDbgComChannel* m_channel;     // 0x18
    bool m_attached;                  // 0x1C
    char m_receiveBuffer[0x2800];     // 0x1D
    char m_sendBuffer[2][0x2800];     // 0x281D
    bool m_sending;                   // 0x781D
    unsigned int m_sendSize;          // 0x7820
    char* m_sendPtr;                  // 0x7824
    bool m_firstBuffer;               // 0x7828 (m_sendPtr is in m_sendBuffer[0])
    bool m_hostReady;                 // 0x7829 (msg 11 from the host)
    DebugConsole* m_consoles;         // 0x782C
    bool m_overflow;                  // 0x7830
    bool m_detachPending;             // 0x7831
};

#endif
