#ifndef RADCORE_REMOTECOMMAND_H
#define RADCORE_REMOTECOMMAND_H

// radcore remote commands: functions registered by name that the host can call over the debug
// communication channel. FunctionList (the name -> function table), RemoteCommandServer (the
// IRadRemoteCommand singleton) and RemoteCommandTarget (the host-link side).
// TUs: src/radcore/functionlist.cpp (FunctionList), src/radcore/remotecommandserver.cpp (server),
// src/radcore/remotecommandtarget.cpp (target).

#include "radcore/radobject.hpp" // radObject, radRefCount, radMemoryAllocator
#include "radcore/ref.hpp"
#include "radcore/IRadDbgComChannel.h"

// Returns non-zero on success.
typedef int (*radRemoteCommandFunction)(int argc, char** argv, void* userData);

class FunctionList : public radRefCount {
public:
    struct Entry {
        char m_name[0x100];                  // 0x0
        radRemoteCommandFunction m_function; // 0x100
        void* m_userData;                    // 0x104
        Entry* m_next;                       // 0x108
    };

    IMPLEMENT_REFCOUNTED(FunctionList)

    FunctionList(radMemoryAllocator allocator);
    virtual ~FunctionList();
    void Add(const char* name, radRemoteCommandFunction function, void* userData);
    bool Remove(const char* name);
    void Lookup(const char* name, radRemoteCommandFunction* function, void** userData);
    const char* GetNext();
    void Reset();
    void RemoveAll();
    unsigned int GetCount();

    // 0x0 vptr, 0x4 radObject allocator, 0x8 ref count
    Entry* m_head;                  // 0xC
    unsigned int m_count;           // 0x10
    Entry* m_iterator;              // 0x14
    radMemoryAllocator m_allocator; // 0x18
};

class IRadRemoteCommand : public IRefCount {
public:
    virtual void RegisterRemoteCommand(const char* name, radRemoteCommandFunction function,
                                       void* userData) = 0;   // 0x10
    virtual bool UnregisterRemoteCommand(const char* name) = 0; // 0x14
};

class RemoteCommandServer;

// Host link of the remote command server: receives "list functions" (0) and "run command" (3)
// messages and sends back the function count (1), the names (2) and command results (4).
class RemoteCommandTarget : public IRadDbgComChannelStatusCallback,
                            public IRadDbgComChannelReceiveCallback,
                            public IRadDbgComChannelSendCallback,
                            public radRefCount {
public:
    IMPLEMENT_REFCOUNTED(RemoteCommandTarget)

    RemoteCommandTarget(radMemoryAllocator allocator);
    virtual ~RemoteCommandTarget();
    virtual void OnStatusChange(radDbgComConnectionState state);
    virtual void OnReceiveComplete(bool successful, unsigned int bytesReceived);
    virtual void OnSendComplete(bool successful);
    void Flush();

    void fn_801D5214(unsigned int count);          // msg 1: function count
    void fn_801D5358(const char* name);            // msg 2: one function name
    void fn_801D5494(int result);            // msg 4: command result (bool)
    void fn_801D55D8(RemoteCommandServer* server); // Initialize: opens the channel
    void fn_801D564C();                            // Terminate

    // 0x0 / 0x4 / 0x8 callback vptrs, 0xC radRefCount
    ref<IRadDbgComChannel> m_channel;   // 0x18
    RemoteCommandServer* m_server;      // 0x1C
    bool m_attached;                    // 0x20
    char m_receiveBuffer[0x2800];       // 0x21
    char m_sendBuffer[2][0x2800];       // 0x2821
    bool m_sending;                     // 0x7821
    unsigned int m_sendSize;            // 0x7824
    char* m_sendPtr;                    // 0x7828
    bool m_firstBuffer;                 // 0x782C (m_sendPtr is in m_sendBuffer[0])
    bool m_overflow;                    // 0x782D
    bool m_detachPending;               // 0x782E
    radMemoryAllocator m_allocator;     // 0x7830
};

class RemoteCommandServer : public IRadRemoteCommand, public radRefCount {
public:
    IMPLEMENT_REFCOUNTED(RemoteCommandServer)

    RemoteCommandServer(radMemoryAllocator allocator);
    virtual ~RemoteCommandServer();
    void Initialize();
    void Terminate();
    virtual void RegisterRemoteCommand(const char* name, radRemoteCommandFunction function, void* userData);
    virtual bool UnregisterRemoteCommand(const char* name);
    void fn_801D4B18(const char* name, int argc, char* args); // runs a command from the host
    void fn_801D4C1C();                                       // sends the function list to the host
    void Service();

    // 0x0 IRadRemoteCommand vptr, 0x4 radRefCount
    ref<FunctionList> m_functionList;   // 0x10
    ref<RemoteCommandTarget> m_target;  // 0x14
    radMemoryAllocator m_allocator;     // 0x18
};

// Global entry points (names unknown; game/GlobalSound.cpp calls fn_801D469C).
extern "C" void fn_801D45B8(radMemoryAllocator allocator); // initialize: creates the server
extern "C" void fn_801D4608();                            // terminate
extern "C" void fn_801D469C();                            // service
extern "C" IRadRemoteCommand* fn_801D46C8();              // get the server

#endif
