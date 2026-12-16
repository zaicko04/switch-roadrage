// UNIT-NOTE: radcore remote command server TU (radremotecommand/remotecommandserver.cpp).
// .text 0x801D45B8-0x801D4CEC: the global entry points 0x801D45B8-0x801D46D0, the constructor, the weak
// RemoteCommandTarget::Release/AddRef 0x801D47A8/0x801D4804, then the server methods.
// .sdata 0x802A7EF0-0x802A7F20 ("" + type_info), .data 0x80263668-0x80263758 (names, base lists,
// RemoteCommandServer + IRadRemoteCommand vtables), .sbss 0x802A9A20 (the server singleton).
#include "radcore/RemoteCommand.h"

extern "C" char* strcpy(char* dst, const char* src);
extern "C" int strcmp(const char* a, const char* b);
extern "C" void fn_801E40D8(); // empty stub

static RemoteCommandServer* s_server;

// 0x801D45B8
extern "C" void fn_801D45B8(radMemoryAllocator allocator) {
    s_server = new (allocator) RemoteCommandServer(allocator);
    s_server->Initialize();
}

// 0x801D4608
extern "C" void fn_801D4608() {
    s_server->Terminate();
    s_server->Release();
}

// 0x801D469C
extern "C" void fn_801D469C() {
    if (s_server != 0) {
        s_server->Service();
    }
}

// 0x801D46C8
extern "C" IRadRemoteCommand* fn_801D46C8() {
    return s_server;
}

// 0x801D46D0
RemoteCommandServer::RemoteCommandServer(radMemoryAllocator allocator)
    : radRefCount(1), m_functionList(0), m_target(0) {
    m_allocator = allocator;
}

// 0x801D4814
RemoteCommandServer::~RemoteCommandServer() {
    s_server = 0;
}

// 0x801D48FC
void RemoteCommandServer::Initialize() {
    m_functionList = new (m_allocator) FunctionList(m_allocator);
    m_target = new (m_allocator) RemoteCommandTarget(m_allocator);
    m_target->fn_801D55D8(this);
}

// 0x801D4A00
void RemoteCommandServer::Terminate() {
    m_target->fn_801D564C();
    m_target = 0;
    m_functionList.Get()->RemoveAll();
    m_functionList = 0;
}

// 0x801D4AD0
void RemoteCommandServer::RegisterRemoteCommand(const char* name, radRemoteCommandFunction function,
                                                void* userData) {
    m_functionList->Add(name, function, userData);
}

// 0x801D4AF4
bool RemoteCommandServer::UnregisterRemoteCommand(const char* name) {
    return m_functionList->Remove(name);
}

// 0x801D4B18
// NONMATCHING: same code, but the original frame has two more 8-byte slots below the locals
// (unidentified inline locals; all 16 ref->/ref.Get()-> combinations of the four calls tried)
void RemoteCommandServer::fn_801D4B18(const char* name, int argc, char* args) {
    radRemoteCommandFunction function = 0;
    void* userData = 0;
    m_functionList->Lookup(name, &function, &userData);
    if (function == 0) {
        m_target->fn_801D5494(true);
        return;
    }

    char** argv = (char**)fn_801D1564(m_thisAllocator, argc * sizeof(char*));
    for (int i = 0; i < argc; i++) {
        argv[i] = args;
        while (*args != '\0' && *args != '/') {
            args++;
        }
        *args = '\0';
        args++;
    }

    if (function(argc, argv, userData) == 0) {
        m_target->fn_801D5494(false);
    } else {
        m_target->fn_801D5494(true);
    }
    fn_801D1508(m_thisAllocator, argv);
}

// 0x801D4C1C
void RemoteCommandServer::fn_801D4C1C() {
    m_target->fn_801D5214(m_functionList->GetCount());
    m_functionList->Reset();
    for (unsigned int i = 0; i < m_functionList.Get()->GetCount(); i++) {
        char name[44];
        strcpy(name, m_functionList.Get()->GetNext());
        if (strcmp(name, "") != 0) {
            m_target.Get()->fn_801D5358(name);
        }
    }
}

// 0x801D4CB4
void RemoteCommandServer::Service() {
    fn_801E40D8();
}

// @rename 0x801D4640 Release__19RemoteCommandServerFv
// @rename 0x801D4CD4 AddRef__19RemoteCommandServerFv
// @rename 0x801D4CE4 @4@__dt__19RemoteCommandServerFv
// @rename 0x801D47A8 Release__19RemoteCommandTargetFv
// @rename 0x801D4804 AddRef__19RemoteCommandTargetFv
