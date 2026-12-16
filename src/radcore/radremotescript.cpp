// UNIT-NOTE: radcore radRemoteScript TU (runs scripts sent by the host through the "rs" remote
// command): .text 0x801E5A00-0x801E5F70, .sdata 0x802A83C8/0x802A83CC, .sbss 0x802A9AA0.
#include "radcore/radscript.h"

extern "C" {
unsigned long strlen(const char* s);
char* strcpy(char* dst, const char* src);
void* memcpy(void* dst, const void* src, unsigned long n);
}

radRemoteScript* radRemoteScript::s_instance; // 0x802A9AA0
// @data 0x802A9AA0 s_instance__15radRemoteScript

// @rename 0x801E5A00 fn_801E5A00
void fn_801E5A00(radMemoryAllocator allocator) {
    new (allocator) radRemoteScript(allocator);
}

// @rename 0x801E5A44 __ct__15radRemoteScriptFi
radRemoteScript::radRemoteScript(radMemoryAllocator allocator)
    : radRefCount(1), m_allocator(allocator) {
    s_instance = this;
    m_xScript = fn_801E40E8(m_allocator);
    fn_801D45B8(allocator);
    m_xRemoteCommand = fn_801D46C8();
    m_xRemoteCommand.Get()->RegisterRemoteCommand("rs", RemoteCommand, this);
}

// Runs the script text sent by the host (argv[3]: the name of an instance that picks the name space).
inline int radRemoteScriptRun(radRemoteScript* self, const char* instanceName, const char* text,
                              unsigned int size) {
    ref<IRadNameSpace> xNameSpace = fn_801E6028(instanceName);
    if (xNameSpace != 0) {
        self->m_xScript->SetNameSpace(xNameSpace);
        self->m_xScript->SetBuffer(text, size);
        self->m_xScript->Run("*", "*");
        self->m_xScript->UnloadBuffer();
        return 0;
    }
    return 1;
}

// NONMATCHING: locals 4 bytes lower than the target (the inlined Run's ref temp at 0x20 vs 0x24, the
// buffer at 0x2c vs 0x30); Get() combos over the m_xScript calls and fillers tried; code identical
// @rename 0x801E5BAC RemoteCommand__15radRemoteScriptFiPPcPv
int radRemoteScript::RemoteCommand(int argc, char** argv, void* userData) {
    radRemoteScript* self = (radRemoteScript*)userData;
    int result = 1;
    if (argc >= 2) {
        char instanceName[256];
        strcpy(instanceName, argv[3]);
        unsigned int size = 0;
        for (int i = 0; i < argc; i++) {
            size += strlen(argv[i]) + 1;
        }
        char* text = (char*)fn_801D1564(self->m_allocator, size);
        char* p = text;
        for (int j = 0; j < argc; j++) {
            memcpy(p, argv[j], strlen(argv[j]) + 1);
            p += strlen(argv[j]) + 1;
        }
        result = radRemoteScriptRun(self, instanceName, text, size);
        fn_801D1508(self->m_allocator, text);
    }
    return result;
}

// @rename 0x801E5D7C fn_801E5D7C
void fn_801E5D7C() {
    radRemoteScript::s_instance->Release();
}

// @rename 0x801E5DAC Release__15radRemoteScriptFv
void radRemoteScript::Release() {
    radRefCount::Release();
}

// @rename 0x801E5E08 AddRef__15radRemoteScriptFv
void radRemoteScript::AddRef() {
    radRefCount::AddRef();
}

// @rename 0x801E5E18 __dt__15radRemoteScriptFv
radRemoteScript::~radRemoteScript() {
    s_instance = 0;
    m_xRemoteCommand->UnregisterRemoteCommand("rs");
    IRadRemoteCommand* none = 0;
    m_xRemoteCommand = none;
    fn_801D4608();
}

// @rename 0x801E5F68 @4@__dt__15radRemoteScriptFv
