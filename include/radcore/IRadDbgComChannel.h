#ifndef RADCORE_IRADDBGCOMCHANNEL_H
#define RADCORE_IRADDBGCOMCHANNEL_H

// radcore debug communication (host link) channel interfaces, as used by the debug console client
// (ConsoleClient), the remote command target (RemoteCommandTarget) and radRemoteDrive.
// Only the slots used so far are named; the names follow radcore's raddebugcommunication.hpp API
// style and are inferred from use.

#include "radcore/IRefCount.h"

// Connection states passed to IRadDbgComChannelStatusCallback::OnStatusChange (0 / 1 / 2).
enum radDbgComConnectionState {
    radDbgComDetached = 0,
    radDbgComAttaching = 1,
    radDbgComAttached = 2
};

// No IRefCount base (its type_info has no base list).
class IRadDbgComChannelStatusCallback {
public:
    virtual void OnStatusChange(radDbgComConnectionState state) = 0; // 0x8
};

class IRadDbgComChannelReceiveCallback : public IRefCount {
public:
    virtual void OnReceiveComplete(bool successful, unsigned int bytesReceived) = 0; // 0x10
};

class IRadDbgComChannelSendCallback : public IRefCount {
public:
    virtual void OnSendComplete(bool successful) = 0; // 0x10
};

class IRadDbgComChannel : public IRefCount {
public:
    virtual void RegisterStatusCallback(IRadDbgComChannelStatusCallback* callback) = 0; // 0x10
    virtual void Attach() = 0;                                                         // 0x14
    virtual void Detach() = 0;                                                         // 0x18
    // 0x1C: current connection state (second argument: optional status text, always 0 here)
    virtual void GetStatus(radDbgComConnectionState* state, char* message) = 0;
    virtual void SendAsync(void* buffer, unsigned int bytes,
                           IRadDbgComChannelSendCallback* callback) = 0; // 0x20
    virtual void ReceiveAsync(void* buffer, unsigned int bytes,
                              IRadDbgComChannelReceiveCallback* callback) = 0; // 0x24
};

// Opens a host channel on the given port (radDbgComTargetCreateChannel; GameCube stub).
// Ports: 0xE666 remote commands, 0xE123 remote file server.
extern "C" void fn_801E40DC(unsigned int port, IRadDbgComChannel** channel, int allocator);

#endif
