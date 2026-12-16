// UNIT-NOTE: radcore radScript TU: .text 0x801E40E8-0x801E5A00 (ends with the radScript MI
// thunks 0x801E59E0-0x801E59F8), .data from 0x802659D8 (strings; vtable 0x80265B40),
// .sdata 0x802A8360-0x802A83C0, .sbss 0x802A9A98.
#include "radcore/radscript.h"
#include "radcore/radmemory.h" // fn_801D15B8 & co.

// @rename 0x801E9E78 radTypeInfoSystemGet__Fv
// @rename 0x801E9E88 radTypeInfoSystemInitialize__Fi
// @rename 0x801E9F24 radTypeInfoSystemTerminate__Fv

extern "C" {
unsigned long strlen(const char* s);
char* strcpy(char* dst, const char* src);
int strcmp(const char* a, const char* b);
int strncmp(const char* a, const char* b, unsigned long n);
int atoi(const char* s);
double fn_80100F8C(const char* s);                      // atof
bool fn_801E2A50(const char* s, const char* pattern);   // wildcard match ('*')
}
unsigned int HashString(const char* s); // game tWorldObject.cpp (0x8008C104)

// Script keywords, hashed by the type info system's initialization.
extern "C" radKey lbl_802A9AC0; // "create"
extern "C" radKey lbl_802A9AC4; // "with"
extern "C" radKey lbl_802A9AC8; // "named"
extern "C" radKey lbl_802A9ACC; // "option"
extern "C" radKey lbl_802A9AE4; // "{"
extern "C" radKey lbl_802A9AE8; // "}"
extern "C" radKey lbl_802A9AEC; // "("
extern "C" radKey lbl_802A9AF0; // ")"


static int s_scriptInitializeCount; // 0x802A9A98
// @data 0x802A9A98 s_scriptInitializeCount

// @rename 0x801E40E8 fn_801E40E8
#pragma auto_inline off // radremotescript.cpp calls it out of line
IRadScript* fn_801E40E8(radMemoryAllocator allocator) {
    return new (allocator) radScript(allocator);
}
#pragma auto_inline reset

// @rename 0x801E412C __ct__9radScriptFi
radScript::radScript(radMemoryAllocator allocator)
    : radRefCount(0), m_objectAllocator(0), m_unk18(2), m_size(0), m_buffer(0), m_parseBuffer(0),
      m_objectName(0), m_typeName(0), m_methodName(0), m_unkC8(0), m_platformDepth(0),
      m_current(0) {}

// @rename 0x801E41DC fn_801E41DC
void fn_801E41DC(radMemoryAllocator allocator) {
    if (s_scriptInitializeCount == 0) {
        fn_801E6BB8(allocator);
        radTypeInfoSystemInitialize(allocator);
    }
    s_scriptInitializeCount++;
}

// @rename 0x801E422C fn_801E422C
void fn_801E422C() {
    s_scriptInitializeCount--;
    if (s_scriptInitializeCount == 0) {
        radTypeInfoSystemTerminate();
        fn_801E6BCC();
    }
}

// @rename 0x801E4268 LoadAsync__9radScriptFPCcPFPv_vPvi
void radScript::LoadAsync(const char* fileName, radScriptLoadCallback callback, void* userData,
                          radMemoryAllocator allocator) {
    m_callback = callback;
    m_userData = userData;
    fn_801DA96C(&m_xFile, fileName, 0, 0, 1, 0, allocator, 0);
    m_xFile->GetSizeAsync(&m_size);
    m_loadState = 0;
    m_xFile->AddCompletionCallback(this, &m_loadState);
}

// @rename 0x801E4300 SetBuffer__9radScriptFPCcUi
void radScript::SetBuffer(const char* buffer, unsigned int size) {
    m_size = size + 1;
    m_buffer = (char*)fn_801D15B8(m_thisAllocator, m_size, 0x80);
    memcpy(m_buffer, buffer, m_size - 1);
    m_buffer[m_size - 1] = 0;
}

// @rename 0x801E4370 UnloadBuffer__9radScriptFv
void radScript::UnloadBuffer() {
    if (m_buffer != 0) {
        fn_801D1654(m_thisAllocator, m_buffer);
        m_buffer = 0;
        m_size = 0;
    }
}

// @rename 0x801E43B8 SetUnk18__9radScriptFi
void radScript::SetUnk18(int value) {
    m_unk18 = value;
}

// @rename 0x801E43C0 IsToken__9radScriptFUi
// The original goes through an inline wrapper here (one extra stack slot); Expect does not.
inline radKey radScriptKey(const char* s) {
    return HashString(s);
}
bool radScript::IsToken(radKey key) {
    if (key == radScriptKey(m_current)) {
        return true;
    }
    return false;
}

// @rename 0x801E4404 Expect__9radScriptFUiPCc
bool radScript::Expect(radKey key, const char* token) {
    if (key == HashString(m_current)) {
        Advance();
        return true;
    }
    Advance();
    return false;
}

// @rename 0x801E4474 Advance__9radScriptFv
void radScript::Advance() {
    m_current += strlen(m_current) + 1;
    while (m_current < m_parseBuffer + m_size && strlen(m_current) == 0) {
        m_current++;
    }
}

// @rename 0x801E44E8 GetToken__9radScriptFv
char* radScript::GetToken() {
    char* token = m_current;
    Advance();
    return token;
}

// @rename 0x801E4524 IsFloat__9radScriptFPCc
bool radScript::IsFloat(const char* s) {
    const char* p = s;
    bool hasPoint = false;
    for (unsigned int i = 0; i < strlen(s); i++, p++) {
        if ((*p < '0' || *p > '9') && *p != '-' && *p != '.') {
            return false;
        }
        if (*p == '.') {
            hasPoint = true;
        }
    }
    return hasPoint;
}

// @rename 0x801E45BC IsInt__9radScriptFPCc
bool radScript::IsInt(const char* s) {
    const char* p = s;
    for (unsigned int i = 0; i < strlen(s); i++, p++) {
        if ((*p < '0' || *p > '9') && *p != '-') {
            return false;
        }
    }
    return true;
}

// @rename 0x801E4638 ParsePlatforms__9radScriptFPcPi
int radScript::ParsePlatforms(char* s, int* flags) {
    if (strcmp(s, "DEFAULT") == 0) {
        *flags = -1;
        return 1;
    }
    int length = strlen(s);
    *flags = 0;
    if (*s == '|' || s[length] == '|') {
        return -1;
    }
    int count = 0;
    char* parts[8] = {0};
    parts[count] = s;
    count++;
    for (int i = 0; i < length; i++) {
        if (s[i] == '|') {
            parts[count] = &s[i + 1];
            count++;
        }
    }
    char* part;
    for (int j = 0; j < count; j++) {
        part = parts[j];
        if (strncmp(part, "PC", 2) == 0) {
            *flags |= 1;
        } else if (strncmp(part, "PS2", 3) == 0) {
            *flags |= 4;
        } else if (strncmp(part, "XBOX", 4) == 0) {
            *flags |= 2;
        } else if (strncmp(part, "GCN", 3) == 0) {
            *flags |= 8;
        } else {
            return -1;
        }
    }
    return count;
}

// @rename 0x801E4808 IsPlatformEnabled__9radScriptFv
bool radScript::IsPlatformEnabled() {
    int flags = 0;
    for (int i = 0; i < m_platformDepth; i++) {
        if (m_platformStack[i] != -1) {
            flags |= m_platformStack[i];
        }
    }
    if (flags == 0) {
        flags = -1;
    }
    if (flags & 8) {
        return true;
    }
    return false;
}

// @rename 0x801E4860 BeginObject__9radScriptFPcPcb
bool radScript::BeginObject(char* name, char* type, bool create) {
    m_typeName = 0;
    m_objectName = 0;
    m_methodName = 0;
    m_unkC8 = 0;
    if (create) {
        fn_801E6D9C(type, &m_xObject, m_objectAllocator);
#ifdef PORT
        if (m_xObject == 0) {
            port_fatal("script object '%s': no factory for type '%s'", name, type);
        }
#endif
        m_xNameSpace->AddInstance(name, m_xObject);
    } else {
        m_xObject = m_xNameSpace.Get()->GetInstance(name);
    }
    m_xTypeInfo = radTypeInfoSystemGet()->GetTypeInfo(m_xObject);
    m_typeName = type;
    m_objectName = name;
    return true;
}

// @rename 0x801E49AC EndObject__9radScriptFv
bool radScript::EndObject() {
    m_platformDepth--;
    m_objectName = 0;
    m_typeName = 0;
    m_xObject = 0;
    m_xTypeInfo = 0;
    return true;
}

// @rename 0x801E4A84 CheckParam__9radScriptFPcP17IRadTypeInfoParam
bool radScript::CheckParam(char* arg, IRadTypeInfoParam* param) {
    return true;
}

// @rename 0x801E4A8C CallMethod__9radScriptFPcPPci
bool radScript::CallMethod(char* name, char** args, int numArgs) {
    ref<IRadTypeInfoMethod> xMethod = m_xTypeInfo->GetMethodByName(name);
    if (xMethod == 0) {
        return false;
    }
    m_methodName = name;
    ref<IRadTypeInfoParam> xParam;
    if (numArgs != xMethod->GetNumberOfParams()) {
        return false;
    }
    int values[32];
    for (int i = 0; i < numArgs; i++) {
        char* arg = args[i];
        xParam = xMethod->GetParamAt(i);
        if (!CheckParam(arg, xParam)) {
            return false;
        }
        if (arg[0] == '"') {
            arg[strlen(arg) - 1] = 0;
            values[i] = (int)(arg + 1);
        } else if (IsFloat(arg)) {
            *(float*)&values[i] = fn_80100F8C(arg);
        } else if (IsInt(arg)) {
            values[i] = atoi(arg);
        } else if (strcmp(arg, "true") == 0 || strcmp(arg, "false") == 0) {
            values[i] = strcmp(arg, "true") == 0 ? 1 : 0;
        } else if (strncmp(arg, "ref:", 4) == 0) {
            values[i] = (int)m_xNameSpace.Get()->GetInstance(arg + 4);
        }
    }
    xMethod.Get()->Invoke(m_xObject, (radTypeInfoArg*)values, numArgs);
    xMethod = 0;
    return true;
}

// @rename 0x801E4E58 EndMethod__9radScriptFv
bool radScript::EndMethod() {
    m_platformDepth--;
    m_methodName = 0;
    return true;
}

// @rename 0x801E4E74 ParseObjectHeader__9radScriptFPPcPPcPb
bool radScript::ParseObjectHeader(char** name, char** type, bool* create) {
    int flags = -1;
    *name = 0;
    *type = 0;
    *create = true;
    if (IsToken(lbl_802A9AC0)) {
        *create = true;
        Advance();
    } else if (IsToken(lbl_802A9AC4)) {
        *create = false;
        Advance();
    }
    *type = GetToken();
    Expect(lbl_802A9AC8, "named");
    *name = GetToken();
    if (IsToken(lbl_802A9ACC)) {
        Expect(lbl_802A9ACC, "option");
        ParsePlatforms(GetToken(), &flags);
    }
    m_platformStack[m_platformDepth] = flags;
    m_platformDepth++;
    return true;
}

// @rename 0x801E5010 ParseMethodHeader__9radScriptFPPcPPcPi
bool radScript::ParseMethodHeader(char** name, char** args, int* numArgs) {
    *name = 0;
    *numArgs = 0;
    int flags = -1;
    *name = GetToken();
    Expect(lbl_802A9AEC, "(");
    while (!IsToken(lbl_802A9AF0)) {
        args[*numArgs] = GetToken();
        (*numArgs)++;
    }
    Expect(lbl_802A9AF0, ")");
    if (IsToken(lbl_802A9ACC)) {
        Expect(lbl_802A9ACC, "");
        ParsePlatforms(GetToken(), &flags);
    }
    m_platformStack[m_platformDepth] = flags;
    m_platformDepth++;
    return true;
}

// @rename 0x801E5184 Run__9radScriptFPCcPCc
void radScript::Run(const char* objectName, const char* typeName) {
    m_parseBuffer = (char*)fn_801D1564(1, m_size);
    memcpy(m_parseBuffer, m_buffer, m_size);
    m_current = m_parseBuffer;
    if (strlen(m_current) == 0) {
        Advance();
    }
    while (m_current + 1 < m_parseBuffer + m_size) {
        bool create = true;
        char* type = 0;
        char* name = 0;
        int unused; // gives the target frame its extra slot
        if (ParseObjectHeader(&name, &type, &create) && IsPlatformEnabled() &&
            fn_801E2A50(name, objectName) && fn_801E2A50(type, typeName)) {
            BeginObject(name, type, create);
            if (IsToken(lbl_802A9AE4)) {
                Expect(lbl_802A9AE4, "{");
                while (!IsToken(lbl_802A9AE8)) {
                    char* method = 0;
                    char* args[32];
                    int numArgs = 0;
                    if (ParseMethodHeader(&method, args, &numArgs) && IsPlatformEnabled()) {
                        CallMethod(method, args, numArgs);
                    }
                    EndMethod();
                }
                Expect(lbl_802A9AE8, "}");
            }
        } else if (IsToken(lbl_802A9AE4)) {
            Expect(lbl_802A9AE4, "{");
            while (!IsToken(lbl_802A9AE8)) {
                Advance();
            }
            Expect(lbl_802A9AE8, "}");
        }
        EndObject();
    }
    fn_801D1508(1, m_parseBuffer);
    m_parseBuffer = 0;
}

// @rename 0x801E5478 SetNameSpace__9radScriptFP13IRadNameSpace
void radScript::SetNameSpace(IRadNameSpace* nameSpace) {
    m_xNameSpace = nameSpace;
}

// @rename 0x801E54E4 GetNameSpace__9radScriptFv
IRadNameSpace* radScript::GetNameSpace() {
    return m_xNameSpace;
}

// @rename 0x801E54EC SetObjectAllocator__9radScriptFi
void radScript::SetObjectAllocator(radMemoryAllocator allocator) {
    m_objectAllocator = allocator;
}

// @rename 0x801E54F4 Load__9radScriptFPCci
void radScript::Load(const char* fileName, radMemoryAllocator allocator) {
    fn_801DA96C(&m_xFile, fileName, 0, 0, 1, 0, 1, 0);
    m_xFile->GetSizeAsync(&m_size);
    m_xFile->WaitForCompletion();
    m_buffer = (char*)fn_801D15B8(1, m_size + 1, 0x80);
    m_buffer[m_size] = 0;
    if (m_size != 0) {
        m_xFile->ReadAsync(m_buffer, m_size);
    }
    m_xFile->WaitForCompletion();
    unsigned int size = m_size; // unused; it gives the target frame its extra slot
    IRadFile* none = 0;
    m_xFile = none;
    Tokenize();
}

// @rename 0x801E5628 Tokenize__9radScriptFv
void radScript::Tokenize() {
    bool inQuotes = false;
    m_size++;
    for (unsigned int i = 0; i < m_size; i++) {
        char* p = m_buffer + i;
        char c = *p;
        if (c == ' ' || c == '\t') {
            if (!inQuotes) {
                *p = 0;
            }
        } else if (c == '\r' || c == '\n') {
            *p = 0;
        } else if (c == '"') {
            if (inQuotes) {
                inQuotes = false;
            } else {
                inQuotes = true;
            }
        }
    }
}

// @rename 0x801E56C0 Release__9radScriptFv
void radScript::Release() {
    radRefCount::Release();
}

// @rename 0x801E571C AddRef__9radScriptFv
void radScript::AddRef() {
    radRefCount::AddRef();
}

// @rename 0x801E572C OnFileOperationsComplete__9radScriptFPv
void radScript::OnFileOperationsComplete(void* userData) {
    switch (m_loadState) {
    case 0:
        m_buffer = (char*)fn_801D15B8(1, m_size + 1, 0x80);
        m_buffer[m_size] = 0;
        if (m_size != 0) {
            m_xFile->ReadAsync(m_buffer, m_size);
        }
        m_loadState = 1;
        m_xFile->AddCompletionCallback(this, &m_loadState);
        break;
    case 1: {
        IRadFile* none = 0;
        m_xFile = none;
        Tokenize();
        AddRef();
        m_callback(m_userData);
        Release();
        break;
    }
    }
}

// @rename 0x801E5888 __dt__9radScriptFv
radScript::~radScript() {
    fn_801D1654(1, m_buffer);
    m_buffer = 0;
    m_size = 0;
}

// @rename 0x801E59E0 @4@Release__9radScriptFv
// @rename 0x801E59E8 @4@AddRef__9radScriptFv
// @rename 0x801E59F0 @4@OnFileOperationsComplete__9radScriptFPv
// @rename 0x801E59F8 @8@__dt__9radScriptFv
