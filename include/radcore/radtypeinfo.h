#ifndef RADCORE_RADTYPEINFO_H
#define RADCORE_RADTYPEINFO_H

// radcore script type information: the type info system (a list of types and global enums plus a
// debug string table keyed by name hash), the types, methods, parameters, enums and enum values it
// holds, the binary type info file loader, and the instance method / distributor pair that calls a
// method by name on registered objects.
//
// TUs (.text):
//   radTypeInfoInstanceMethod 0x801E6EA4-0x801E7218 (src/radcore/typeinfoinstancemethod.cpp)
//   radTypeInfo               0x801E7218-0x801E789C (src/radcore/typeinfo.cpp)
//   radTypeInfoLoader         0x801E789C-0x801E85D0 (src/radcore/typeinfoloader.cpp)
//   radTypeInfoMethod         0x801E85D0-0x801E8AE8
//   radTypeInfoEnum           0x801E8AE8-0x801E8FB4
//   radTypeInfoParam          0x801E8FB4-0x801E9368
//   radTypeInfoIntLiteral     0x801E9368-0x801E95D4
//   radTypeInfoSystem         0x801E95D4-0x801EA22C
//   radTypeInfoDistributor    0x801EA22C-0x801EA770

#include "radcore/radobjectlist.h" // IRadObjectList, radObjectListCreate, radObjectBTree, ref<T>

#include "radcore/radfile.h"       // IRadFile, IRadFileCompletionCallback, fn_801DA96C (radFileOpen)

// radMakeKey: the radcore string hash (h = h * 31 + c over signed chars). The game TUs call the
// out-of-line copy (0x8008C104); the type info / name space TUs inline it. Kept here rather than in
// radcore/radobject.hpp: an inline body there shifts the anonymous label numbers (@N) of all users.
#ifndef RADCORE_RADMAKEKEY_DEFINED
#define RADCORE_RADMAKEKEY_DEFINED
inline radKey radMakeKey(const char* s) {
    if (s != 0) {
        radKey hash = 0;
        while (*s != 0) {
            hash = (hash << 5) - hash + *s;
            s++;
        }
        return hash;
    }
    return 0;
}
#endif

class IRadTypeInfoParam;
class IRadTypeInfoMethod;
class IRadTypeInfoEnum;
class IRadTypeInfoIntLiteral;
class IRadTypeInfo;
class IRadTypeInfoSystem;

// One call argument, as the script engine hands it over.
union radTypeInfoArg {
    int m_int;
    float m_float;
};

typedef void (*radTypeInfoLoadCallback)(void* userData);

// ---------------------------------------------------------------------------------------------
// Interfaces
// ---------------------------------------------------------------------------------------------

class IRadTypeInfoParam : public IRefCount {
public:
    virtual void Set(const char* name, const char* typeName, int indirection) = 0; // 0x10
    virtual const char* GetName() = 0;                                             // 0x14
    virtual unsigned int GetHashedName() = 0;                                      // 0x18
    virtual const char* GetTypeName() = 0;                                         // 0x1C
    virtual unsigned int GetHashedType() = 0;                                      // 0x20
    virtual int GetIndirection() = 0;                                              // 0x24
    virtual bool Equals(IRadTypeInfoParam* other) = 0;                             // 0x28
};

class IRadTypeInfoMethod : public IRefCount {
public:
    virtual void Set(const char* name, unsigned int index, IRadTypeInfoParam* returnType) = 0; // 0x10
    virtual void AddParam(IRadTypeInfoParam* param) = 0;                                    // 0x14
    virtual const char* GetName() = 0;                                                      // 0x18
    virtual unsigned int GetHashedName() = 0;                                               // 0x1C
    virtual unsigned int GetNumberOfParams() = 0;                                           // 0x20
    virtual IRadTypeInfoParam* GetParamAt(unsigned int index) = 0;                          // 0x24
    virtual IRadTypeInfoParam* GetReturnType() = 0;                                         // 0x28
    virtual unsigned int GetIndex() = 0;                                                    // 0x2C
    virtual int Invoke(void* object, radTypeInfoArg* args, unsigned int numArgs) = 0;       // 0x30
};

class IRadTypeInfoIntLiteral : public IRefCount {
public:
    virtual void Set(const char* name, int value) = 0; // 0x10
    virtual const char* GetName() = 0;                 // 0x14
    virtual unsigned int GetHashedName() = 0;          // 0x18
    virtual int GetValue() = 0;                        // 0x1C
};

class IRadTypeInfoEnum : public IRefCount {
public:
    virtual void SetName(const char* name) = 0;                        // 0x10
    virtual void AddValue(IRadTypeInfoIntLiteral* value) = 0;          // 0x14
    virtual const char* GetName() = 0;                                 // 0x18
    virtual unsigned int GetHashedName() = 0;                          // 0x1C
    virtual unsigned int GetNumberOfValues() = 0;                      // 0x20
    virtual IRadTypeInfoIntLiteral* GetValueAt(unsigned int index) = 0; // 0x24
    virtual int FindValue(const char* name) = 0;                       // 0x28
};

class IRadTypeInfo : public IRefCount {
public:
    virtual void SetName(const char* name) = 0;                          // 0x10
    virtual const char* GetName() = 0;                                   // 0x14
    virtual unsigned int GetHashedName() = 0;                            // 0x18
    virtual unsigned int GetNumberOfMethods() = 0;                       // 0x1C
    virtual IRadTypeInfoMethod* GetMethodAt(unsigned int index) = 0;     // 0x20
    virtual IRadTypeInfoMethod* GetMethodByName(const char* name) = 0;   // 0x24
    virtual unsigned int GetNumberOfEnums() = 0;                         // 0x28
    virtual IRadTypeInfoEnum* GetEnumAt(unsigned int index) = 0;         // 0x2C
    virtual IRadTypeInfoEnum* GetEnumByName(const char* name) = 0;       // 0x30
    virtual void AddMethod(IRadTypeInfoMethod* method) = 0;              // 0x34
    virtual void AddEnum(IRadTypeInfoEnum* typeEnum) = 0;                // 0x38
};

class IRadTypeInfoSystem : public IRefCount {
public:
    virtual void LoadTypeInfo(const char* fileName, radTypeInfoLoadCallback callback,
                              void* userData) = 0;                                       // 0x10
    virtual IRadTypeInfo* GetTypeInfo(IRefCount* object) = 0;                            // 0x14
    virtual IRadTypeInfoMethod* GetMethod(IRefCount* object, const char* methodName) = 0; // 0x18
    virtual void AddTypeInfo(IRadTypeInfo* typeInfo) = 0;                                // 0x1C
    virtual void AddEnum(IRadTypeInfoEnum* typeEnum) = 0;                                // 0x20
    virtual unsigned int GetNumberOfTypeInfos() = 0;                                     // 0x24
    virtual IRadTypeInfo* GetTypeInfoAt(unsigned int index) = 0;                         // 0x28
    virtual unsigned int GetNumberOfEnums() = 0;                                         // 0x2C
    virtual IRadTypeInfoEnum* GetEnumAt(unsigned int index) = 0;                         // 0x30
    virtual bool GetKeepStrings() = 0;                                                   // 0x34
    virtual void SetKeepStrings(bool keep) = 0;                                          // 0x38
    virtual void AddString(radKey key, const char* string) = 0;                          // 0x3C
    virtual const char* GetString(radKey key) = 0;                                       // 0x40
    virtual void RemoveAllStrings() = 0;                                                 // 0x44
};

class IRadTypeInfoLoader : public IRefCount {
public:
    virtual void Load(IRadTypeInfoSystem* system, radMemoryAllocator allocator, const char* fileName,
                      radTypeInfoLoadCallback callback, void* userData, bool loadEnums) = 0; // 0x10
};

class IRadTypeInfoInstanceMethod : public IRefCount {
public:
    virtual int Invoke(radTypeInfoArg* args, unsigned int numArgs) = 0; // 0x10
    virtual IRefCount* GetObject() = 0;                                 // 0x14
    virtual const char* GetName() = 0;                                  // 0x18
    virtual unsigned int GetHashedName() = 0;                           // 0x1C
};

class IRadTypeInfoDistributor : public IRefCount {
public:
    virtual void AddMethod(IRefCount* object, const char* methodName) = 0;    // 0x10
    virtual void RemoveMethod(IRefCount* object, const char* methodName) = 0; // 0x14
    virtual void Distribute(radTypeInfoArg* args, unsigned int numArgs) = 0;  // 0x18
};

// ---------------------------------------------------------------------------------------------
// Implementations
// ---------------------------------------------------------------------------------------------

// vtable 0x80265FD4, size 0x20
class radTypeInfo : public IRadTypeInfo, public radRefCount {
public:
    IMPLEMENT_REFCOUNTED(radTypeInfo)

    radTypeInfo(radMemoryAllocator allocator);
    virtual ~radTypeInfo();

    virtual void SetName(const char* name);
    virtual const char* GetName();
    virtual unsigned int GetHashedName();
    virtual unsigned int GetNumberOfMethods();
    virtual void AddMethod(IRadTypeInfoMethod* method);
    virtual IRadTypeInfoMethod* GetMethodAt(unsigned int index);
    virtual IRadTypeInfoMethod* GetMethodByName(const char* name);
    virtual unsigned int GetNumberOfEnums();
    virtual IRadTypeInfoEnum* GetEnumAt(unsigned int index);
    virtual IRadTypeInfoEnum* GetEnumByName(const char* name);
    virtual void AddEnum(IRadTypeInfoEnum* typeEnum);

    radMemoryAllocator m_allocator;  // 0x10
    unsigned int m_hashedName;       // 0x14
    ref<IRadObjectList> m_methods;   // 0x18
    ref<IRadObjectList> m_enums;     // 0x1C
};

// vtable 0x80266138, size 0x34
class radTypeInfoLoader : public IRadTypeInfoLoader,
                          public IRadFileCompletionCallback,
                          public radRefCount {
public:
    radTypeInfoLoader();

    virtual void Load(IRadTypeInfoSystem* system, radMemoryAllocator allocator, const char* fileName,
                      radTypeInfoLoadCallback callback, void* userData, bool loadEnums);
    virtual void Release();
    virtual void AddRef();
    virtual ~radTypeInfoLoader();
    virtual void OnFileOperationsComplete(void* userData);

    radMemoryAllocator m_allocator;     // 0x14
    radTypeInfoLoadCallback m_callback; // 0x18
    void* m_userData;                   // 0x1C
    char* m_buffer;                     // 0x20
    unsigned int m_size;                // 0x24
    ref<IRadTypeInfoSystem> m_system;   // 0x28
    ref<IRadFile> m_file;               // 0x2C
    bool m_loadEnums;                   // 0x30
};

// vtable 0x80266250, size 0x20
class radTypeInfoMethod : public IRadTypeInfoMethod, public radRefCount {
public:
    IMPLEMENT_REFCOUNTED(radTypeInfoMethod)

    radTypeInfoMethod();
    virtual ~radTypeInfoMethod();

    virtual void Set(const char* name, unsigned int index, IRadTypeInfoParam* returnType);
    virtual void AddParam(IRadTypeInfoParam* param);
    virtual const char* GetName();
    virtual unsigned int GetHashedName();
    virtual unsigned int GetNumberOfParams();
    virtual IRadTypeInfoParam* GetParamAt(unsigned int index);
    virtual IRadTypeInfoParam* GetReturnType();
    virtual unsigned int GetIndex();
    virtual int Invoke(void* object, radTypeInfoArg* args, unsigned int numArgs);

    unsigned int m_index;               // 0x10 (vtable slot index; 0xDEADBEEF until set)
    ref<IRadTypeInfoParam> m_returnType; // 0x14
    ref<IRadObjectList> m_params;        // 0x18
    unsigned int m_hashedName;           // 0x1C
};

// vtable 0x80266374, size 0x18
class radTypeInfoEnum : public IRadTypeInfoEnum, public radRefCount {
public:
    IMPLEMENT_REFCOUNTED(radTypeInfoEnum)

    radTypeInfoEnum();
    virtual ~radTypeInfoEnum();

    virtual void SetName(const char* name);
    virtual void AddValue(IRadTypeInfoIntLiteral* value);
    virtual const char* GetName();
    virtual unsigned int GetHashedName();
    virtual unsigned int GetNumberOfValues();
    virtual IRadTypeInfoIntLiteral* GetValueAt(unsigned int index);
    virtual int FindValue(const char* name);

    unsigned int m_hashedName;    // 0x10
    ref<IRadObjectList> m_values; // 0x14
};

// vtable 0x80266490, size 0x1C
class radTypeInfoParam : public IRadTypeInfoParam, public radRefCount {
public:
    IMPLEMENT_REFCOUNTED(radTypeInfoParam)

    radTypeInfoParam();

    virtual void Set(const char* name, const char* typeName, int indirection);
    virtual const char* GetName();
    virtual unsigned int GetHashedName();
    virtual const char* GetTypeName();
    virtual unsigned int GetHashedType();
    virtual int GetIndirection();
    virtual bool Equals(IRadTypeInfoParam* other);

    unsigned int m_hashedName; // 0x10
    unsigned int m_hashedType; // 0x14
    int m_indirection;         // 0x18 (pointer depth)
};

// vtable 0x802665B0, size 0x18
class radTypeInfoIntLiteral : public IRadTypeInfoIntLiteral, public radRefCount {
public:
    IMPLEMENT_REFCOUNTED(radTypeInfoIntLiteral)

    radTypeInfoIntLiteral();
    virtual ~radTypeInfoIntLiteral();

    virtual void Set(const char* name, int value);
    virtual const char* GetName();
    virtual unsigned int GetHashedName();
    virtual int GetValue();

    unsigned int m_hashedName; // 0x10
    int m_value;               // 0x14
};

// vtable 0x802666C4, size 0x24. The constructor makes it the global instance.
class radTypeInfoSystem : public IRadTypeInfoSystem, public radRefCount {
public:
    IMPLEMENT_REFCOUNTED(radTypeInfoSystem)

    radTypeInfoSystem(radMemoryAllocator allocator);
    virtual ~radTypeInfoSystem();

    virtual void LoadTypeInfo(const char* fileName, radTypeInfoLoadCallback callback, void* userData);
    virtual IRadTypeInfo* GetTypeInfo(IRefCount* object);
    virtual IRadTypeInfoMethod* GetMethod(IRefCount* object, const char* methodName);
    virtual void AddTypeInfo(IRadTypeInfo* typeInfo);
    virtual void AddEnum(IRadTypeInfoEnum* typeEnum);
    virtual unsigned int GetNumberOfTypeInfos();
    virtual IRadTypeInfo* GetTypeInfoAt(unsigned int index);
    virtual unsigned int GetNumberOfEnums();
    virtual IRadTypeInfoEnum* GetEnumAt(unsigned int index);
    virtual bool GetKeepStrings();
    virtual void SetKeepStrings(bool keep);
    virtual void AddString(radKey key, const char* string);
    virtual const char* GetString(radKey key);
    virtual void RemoveAllStrings();

    radMemoryAllocator m_allocator;  // 0x10
    bool m_keepStrings;              // 0x14
    ref<IRadObjectList> m_typeInfos; // 0x18
    ref<IRadObjectList> m_enums;     // 0x1C
    ref<IRadObjectBTree> m_strings;  // 0x20 (IRadString by name hash)
};

// vtable 0x80265EE0, size 0x18
class radTypeInfoInstanceMethod : public IRadTypeInfoInstanceMethod, public radRefCount {
public:
    radTypeInfoInstanceMethod(IRefCount* object, const char* methodName);
    virtual ~radTypeInfoInstanceMethod();

    virtual void AddRef();
    virtual void Release();
    virtual int Invoke(radTypeInfoArg* args, unsigned int numArgs);
    virtual IRefCount* GetObject();
    virtual const char* GetName();
    virtual unsigned int GetHashedName();

    ref<IRefCount> m_object;           // 0x10
    ref<IRadTypeInfoMethod> m_method;  // 0x14
};

// vtable 0x80266860, size 0x18
class radTypeInfoDistributor : public IRadTypeInfoDistributor, public radRefCount {
public:
    radTypeInfoDistributor(radMemoryAllocator allocator);

    virtual void AddRef();
    virtual void Release();
    virtual void AddMethod(IRefCount* object, const char* methodName);
    virtual void RemoveMethod(IRefCount* object, const char* methodName);
    virtual void Distribute(radTypeInfoArg* args, unsigned int numArgs);
    virtual ~radTypeInfoDistributor();

    radMemoryAllocator m_allocator; // 0x10
    ref<IRadObjectList> m_methods;  // 0x14 (IRadTypeInfoInstanceMethod)
};

// ---------------------------------------------------------------------------------------------
// Free functions
// ---------------------------------------------------------------------------------------------

radTypeInfoInstanceMethod* radTypeInfoInstanceMethodCreate(IRefCount* object, const char* methodName,
                                                           radMemoryAllocator allocator); // 0x801E6EA4
radTypeInfo* radTypeInfoCreate(radMemoryAllocator allocator);                // 0x801E77E4
radTypeInfoLoader* radTypeInfoLoaderCreate(radMemoryAllocator allocator);    // 0x801E789C
radTypeInfoMethod* radTypeInfoMethodCreate(radMemoryAllocator allocator);    // 0x801E8A40
radTypeInfoEnum* radTypeInfoEnumCreate(radMemoryAllocator allocator);        // 0x801E8F0C
radTypeInfoParam* radTypeInfoParamCreate(radMemoryAllocator allocator);      // 0x801E9238
radTypeInfoIntLiteral* radTypeInfoIntLiteralCreate(radMemoryAllocator allocator); // 0x801E952C
IRadTypeInfoSystem* radTypeInfoSystemGet();                                  // 0x801E9E78
void radTypeInfoSystemInitialize(radMemoryAllocator allocator);              // 0x801E9E88
void radTypeInfoSystemTerminate();                                           // 0x801E9F24
radTypeInfoDistributor* radTypeInfoDistributorCreate(radMemoryAllocator allocator); // 0x801EA2C0

// Calls virtual slot `index` (vtable word index + 1) of object with up to 7 int and 8 float
// arguments (hand-written asm, 0x801EA22C).
extern "C" int fn_801EA22C(void* object, unsigned int index, int* intArgs, float* floatArgs);
#ifdef PORT
// Calls virtual function `slot` (0-based) of object with the arguments in declared order; bit i of
// floatMask marks args[i] as a float. Lives in port/src/radcore_invoke.cpp.
extern "C" int PortInvokeMethod(void* object, unsigned int slot, const radTypeInfoArg* args,
                                unsigned int numArgs, unsigned int floatMask);
#endif

// Name hashes of the script keywords and the built-in types (radTypeInfoSystem static init;
// sbss 0x802A9AC0-0x802A9B20).
extern unsigned int g_radScriptHashCreate;        // "create"
extern unsigned int g_radScriptHashWith;          // "with"
extern unsigned int g_radScriptHashNamed;         // "named"
extern unsigned int g_radScriptHashOption;        // "option"
extern unsigned int g_radScriptHashPC;            // "PC"
extern unsigned int g_radScriptHashPS2;           // "PS2"
extern unsigned int g_radScriptHashXBOX;          // "XBOX"
extern unsigned int g_radScriptHashGCN;           // "GCN"
extern unsigned int g_radScriptHashRef;           // "ref:"
extern unsigned int g_radScriptHashOpenBrace;     // "{"
extern unsigned int g_radScriptHashCloseBrace;    // "}"
extern unsigned int g_radScriptHashOpenParen;     // "("
extern unsigned int g_radScriptHashCloseParen;    // ")"
extern unsigned int g_radScriptHashBool;          // "bool"
extern unsigned int g_radScriptHashChar;          // "char"
extern unsigned int g_radScriptHashUnsignedChar;  // "unsigned char"
extern unsigned int g_radScriptHashShort;         // "short"
extern unsigned int g_radScriptHashUnsignedShort; // "unsigned short"
extern unsigned int g_radScriptHashInt;           // "int"
extern unsigned int g_radScriptHashUnsignedInt;   // "unsigned int"
extern unsigned int g_radScriptHashLong;          // "long"
extern unsigned int g_radScriptHashUnsignedLong;  // "unsigned long"
extern unsigned int g_radScriptHashFloat;         // "float"
extern unsigned int g_radScriptHashDouble;        // "double"
extern unsigned int g_radScriptHashIRefCount;     // "IRefCount"

#endif
