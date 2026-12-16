#ifndef RADCORE_RADSCRIPT_H
#define RADCORE_RADSCRIPT_H

// radcore scripts: a text file of object blocks that create (or look up) objects in a name space
// and call their type-info methods:
//     [create|with] <type> named <name> [option <PC|PS2|XBOX|GCN|...>] { <method> ( <args> ) ... }
// radRemoteScript runs a script sent by the host through the "rs" remote command.
// TUs: radscript.cpp .text 0x801E40E8-0x801E5A00, remotescript .text 0x801E5A00-0x801E5F70
// (both in src/radcore/radScript.cpp).
// game/GlobalSound.h still carries a TODO(header) copy of IRadScript (as IRadScriptLoader) with
// placeholder slots; it should switch to this header.

#include "radcore/radnamespace.h" // IRadNameSpace, radObject, radRefCount, ref<T>, type info
#include "radcore/radfile.h"      // IRadFile, IRadFileCompletionCallback
#include "radcore/RemoteCommand.h" // IRadRemoteCommand, fn_801D45B8 / fn_801D4608 / fn_801D46C8

typedef void (*radScriptLoadCallback)(void* userData);

class IRadScript : public IRefCount {
public:
    virtual void LoadAsync(const char* fileName, radScriptLoadCallback callback, void* userData,
                           radMemoryAllocator allocator) = 0;           // 0x10
    virtual void Load(const char* fileName, radMemoryAllocator allocator) = 0; // 0x14
    virtual void SetBuffer(const char* buffer, unsigned int size) = 0; // 0x18
    virtual void UnloadBuffer() = 0;                                    // 0x1C
    virtual void SetUnk18(int value) = 0;                               // 0x20
    virtual void Run(const char* objectName, const char* typeName) = 0; // 0x24 (wildcard patterns)
    virtual void SetNameSpace(IRadNameSpace* nameSpace) = 0;            // 0x28
    virtual IRadNameSpace* GetNameSpace() = 0;                          // 0x2C
    virtual void SetObjectAllocator(radMemoryAllocator allocator) = 0;  // 0x30
};

class radScript : public IRadScript, public IRadFileCompletionCallback, public radRefCount {
public:
    radScript(radMemoryAllocator allocator);

    virtual void AddRef();
    virtual void Release();
    virtual void LoadAsync(const char* fileName, radScriptLoadCallback callback, void* userData,
                           radMemoryAllocator allocator);
    virtual void Load(const char* fileName, radMemoryAllocator allocator);
    virtual void SetBuffer(const char* buffer, unsigned int size);
    virtual void UnloadBuffer();
    virtual void SetUnk18(int value);
    virtual void Run(const char* objectName, const char* typeName);
    virtual void SetNameSpace(IRadNameSpace* nameSpace);
    virtual IRadNameSpace* GetNameSpace();
    virtual void SetObjectAllocator(radMemoryAllocator allocator);

    virtual ~radScript();
    virtual bool IsToken(radKey key);                          // 0x58
    virtual bool Expect(radKey key, const char* token);        // 0x5C (token: for the error text)
    virtual void Advance();                                    // 0x60
    virtual char* GetToken();                                  // 0x64 (returns it, then advances)
    virtual bool IsFloat(const char* s);                       // 0x68
    virtual bool IsInt(const char* s);                         // 0x6C
    virtual int ParsePlatforms(char* s, int* flags);           // 0x70
    virtual bool IsPlatformEnabled();                          // 0x74
    virtual bool BeginObject(char* name, char* type, bool create); // 0x78
    virtual bool EndObject();                                  // 0x7C
    virtual bool CheckParam(char* arg, IRadTypeInfoParam* param); // 0x80
    virtual bool CallMethod(char* name, char** args, int numArgs); // 0x84
    virtual bool EndMethod();                                  // 0x88
    virtual bool ParseObjectHeader(char** name, char** type, bool* create); // 0x8C
    virtual bool ParseMethodHeader(char** name, char** args, int* numArgs); // 0x90
    virtual void Tokenize();                                   // 0x94
    virtual void OnFileOperationsComplete(void* userData);     // 0x98

    // 0x0 IRadScript, 0x4 IRadFileCompletionCallback, 0x8 radRefCount (allocator 0xC, count 0x10)
    radMemoryAllocator m_objectAllocator;  // 0x14
    int m_unk18;                           // 0x18 (2)
    unsigned int m_size;                   // 0x1C
    char* m_buffer;                        // 0x20
    char* m_parseBuffer;                   // 0x24
    ref<IRadNameSpace> m_xNameSpace;       // 0x28
    ref<IRadFile> m_xFile;                 // 0x2C
    radScriptLoadCallback m_callback;      // 0x30
    void* m_userData;                      // 0x34
    int m_loadState;                       // 0x38 (0 size, 1 read)
    char* m_objectName;                    // 0x3C
    char* m_typeName;                      // 0x40
    char* m_methodName;                    // 0x44
    char m_unk48[0x80];                    // 0x48
    int m_unkC8;                           // 0xC8
    int m_platformStack[8];                // 0xCC
    int m_platformDepth;                   // 0xEC
    char* m_current;                       // 0xF0
    ref<IRefCount> m_xObject;              // 0xF4
    ref<IRadTypeInfo> m_xTypeInfo;         // 0xF8
};

class radRemoteScript : public IRefCount, public radRefCount {
public:
    radRemoteScript(radMemoryAllocator allocator);
    virtual ~radRemoteScript();

    virtual void AddRef();
    virtual void Release();

    static int RemoteCommand(int argc, char** argv, void* userData);

    radMemoryAllocator m_allocator;        // 0x10
    ref<IRadRemoteCommand> m_xRemoteCommand; // 0x14
    ref<IRadScript> m_xScript;             // 0x18

    static radRemoteScript* s_instance; // 0x802A9AA0
};

// Kept on their fn_ names: game/GlobalSound.cpp and others call them that way.
extern "C" {
void fn_801E40D8();                                             // debug-com stub (no-op)
IRadScript* fn_801E40E8(radMemoryAllocator allocator);          // radScriptCreate
void fn_801E41DC(radMemoryAllocator allocator);                 // radScriptInitialize
void fn_801E422C();                                             // radScriptTerminate
void fn_801E5A00(radMemoryAllocator allocator);                 // radRemoteScriptInitialize
void fn_801E5D7C();                                             // radRemoteScriptTerminate
}

#endif
