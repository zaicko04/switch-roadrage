// UNIT-NOTE: radcore radTypeInfoSystem TU (typeinfosystem.cpp): .text 0x801E95D4-0x801EA22C (AddRef/
// Release and the static initializer follow the free functions; ends with the dtor thunk
// 0x801EA224), .ctors 0x801FC5B8.
// .data: the type_info / vtable records; .sbss 0x802A9AC0-0x802A9B20: the script keyword hashes;
// .bss 0x802A0188: the two static refs and their destructor chain nodes.
#include "radcore/radtypeinfo.h"
#include "radcore/radmemory.h"
#include "radcore/radstring.h" // IRadString, fn_801E29A8 (radStringCreate)

// @rename 0x801E95D4 __ct__17radTypeInfoSystemFi
// @rename 0x801E9FE8 AddRef__17radTypeInfoSystemFv
// @rename 0x801E9FF8 Release__17radTypeInfoSystemFv
// @rename 0x801EA054 __sinit_typeinfosystem_cpp
// @rename 0x801EA224 @4@__dt__17radTypeInfoSystemFv
// @rename 0x801E789C radTypeInfoLoaderCreate__Fi
// @rename 0x801E79A4 __dt__25ref<18IRadTypeInfoSystem>Fv
// @rename 0x800F9BFC __get_typeid
// @rename 0x801D2BBC radObjectBTreeCreate__FPP15IRadObjectBTreei
// @data 0x802A0194 s_stringNotFound
// @data 0x802A01A4 s_typeInfoSystem
// @data 0x802A9AC0 g_radScriptHashCreate
// @data 0x802A9AC4 g_radScriptHashWith
// @data 0x802A9AC8 g_radScriptHashNamed
// @data 0x802A9ACC g_radScriptHashOption
// @data 0x802A9AD0 g_radScriptHashPC
// @data 0x802A9AD4 g_radScriptHashPS2
// @data 0x802A9AD8 g_radScriptHashXBOX
// @data 0x802A9ADC g_radScriptHashGCN
// @data 0x802A9AE0 g_radScriptHashRef
// @data 0x802A9AE4 g_radScriptHashOpenBrace
// @data 0x802A9AE8 g_radScriptHashCloseBrace
// @data 0x802A9AEC g_radScriptHashOpenParen
// @data 0x802A9AF0 g_radScriptHashCloseParen
// @data 0x802A9AF4 g_radScriptHashBool
// @data 0x802A9AF8 g_radScriptHashChar
// @data 0x802A9AFC g_radScriptHashUnsignedChar
// @data 0x802A9B00 g_radScriptHashShort
// @data 0x802A9B04 g_radScriptHashUnsignedShort
// @data 0x802A9B08 g_radScriptHashInt
// @data 0x802A9B0C g_radScriptHashUnsignedInt
// @data 0x80205F64 __vt__9IRefCount
// @data 0x80266734 __vt__18IRadTypeInfoSystem
// @rename 0x801D2C80 radObjectListCreate__FPP14IRadObjectListi
// @data 0x802A9B10 g_radScriptHashLong
// @data 0x802A9B14 g_radScriptHashUnsignedLong
// @data 0x802A9B18 g_radScriptHashFloat
// @data 0x802A9B1C g_radScriptHashDouble
// @data 0x802A9B20 g_radScriptHashIRefCount

// TODO(header): MSL <typeinfo> (CW RTTI record { name, bases }; typeid(*p) calls 0x800F9BFC)
#ifdef PORT
// Port: the compiler's own RTTI. CodeWarrior's type_info::name() is the plain class name
// ("Destination"); GCC's is mangled ("11Destination"), so it is demangled to match.
// (No system string/stdlib headers here: their declarations clash with the decomp's own.)
#include <typeinfo>
extern "C" char* __cxa_demangle(const char* mangled, char* out, unsigned int* length, int* status);
extern "C" void free(void* p);
static const char* PortTypeName(const std::type_info& type, char* buffer, unsigned int size) {
    int status = 0;
    char* name = __cxa_demangle(type.name(), 0, 0, &status);
    const char* src = status == 0 && name ? name : type.name();
    unsigned int i = 0;
    for (; i + 1 < size && src[i]; i++) {
        buffer[i] = src[i];
    }
    buffer[i] = 0;
    free(name);
    return buffer;
}
#else
namespace std {
class type_info {
public:
    const char* name() const { return m_name; }

    const char* m_name;  // 0x0
    const void* m_bases; // 0x4
};
} // namespace std
#endif
// end TODO(header)

// TODO(header): MSL stdio / ctype
extern "C" int sprintf(char* buffer, const char* format, ...);
extern "C" unsigned char lbl_801FE6F8[256]; // __upper_map
inline int msl_toupper(int c) {
    return c == -1 ? -1 : lbl_801FE6F8[(unsigned char)c];
}
// end TODO(header)

// The out-of-line radcore string hash (game tWorldObject.cpp, 0x8008C104).
unsigned int HashString(const char* s);

// Script keyword hashes (used by radScript).
unsigned int g_radScriptHashCreate = HashString("create");
unsigned int g_radScriptHashWith = HashString("with");
unsigned int g_radScriptHashNamed = HashString("named");
unsigned int g_radScriptHashOption = HashString("option");
unsigned int g_radScriptHashPC = HashString("PC");
unsigned int g_radScriptHashPS2 = HashString("PS2");
unsigned int g_radScriptHashXBOX = HashString("XBOX");
unsigned int g_radScriptHashGCN = HashString("GCN");
unsigned int g_radScriptHashRef = HashString("ref:");
unsigned int g_radScriptHashOpenBrace = HashString("{");
unsigned int g_radScriptHashCloseBrace = HashString("}");
unsigned int g_radScriptHashOpenParen = HashString("(");
unsigned int g_radScriptHashCloseParen = HashString(")");
unsigned int g_radScriptHashBool = HashString("bool");
unsigned int g_radScriptHashChar = HashString("char");
unsigned int g_radScriptHashUnsignedChar = HashString("unsigned char");
unsigned int g_radScriptHashShort = HashString("short");
unsigned int g_radScriptHashUnsignedShort = HashString("unsigned short");
unsigned int g_radScriptHashInt = HashString("int");
unsigned int g_radScriptHashUnsignedInt = HashString("unsigned int");
unsigned int g_radScriptHashLong = HashString("long");
unsigned int g_radScriptHashUnsignedLong = HashString("unsigned long");
unsigned int g_radScriptHashFloat = HashString("float");
unsigned int g_radScriptHashDouble = HashString("double");
unsigned int g_radScriptHashIRefCount = HashString("IRefCount");

// The target keeps these two in .bss (absolute addressing), not .sbss.
#ifdef PORT
#define PORT_DATA_SECTION
#else
#define PORT_DATA_SECTION __declspec(section ".data")
#endif
PORT_DATA_SECTION static ref<IRadString> s_stringNotFound = 0;
PORT_DATA_SECTION static ref<IRadTypeInfoSystem> s_typeInfoSystem = 0;

// 0x801E95D4
radTypeInfoSystem::radTypeInfoSystem(radMemoryAllocator allocator)
    : radRefCount(0), m_allocator(allocator), m_keepStrings(false) {
    radObjectListCreate(&m_typeInfos, m_allocator);
    radObjectListCreate(&m_enums, m_allocator);
    radObjectBTreeCreate(&m_strings, m_allocator);
    s_typeInfoSystem = this;
}

// 0x801E96E0
radTypeInfoSystem::~radTypeInfoSystem() {
}

// 0x801E97F0
void radTypeInfoSystem::LoadTypeInfo(const char* fileName, radTypeInfoLoadCallback callback,
                                     void* userData) {
    ref<IRadTypeInfoLoader> loader = radTypeInfoLoaderCreate(1);
    int unused; // FRAME-PAD: stands in for inline temporaries of the original (unused)
    loader->Load(this, m_allocator, fileName, callback, userData, false);
}

// 0x801E989C
IRadTypeInfo* radTypeInfoSystem::GetTypeInfo(IRefCount* object) {
    if (object != 0) {
        char name[128];
        int unused; // (keeps the original stack layout)
#ifdef PORT
        char typeName[120];
        sprintf(name, "%s%s", "I", PortTypeName(typeid(*object), typeName, sizeof(typeName)));
#else
        sprintf(name, "%s%s", "I", typeid(*object).name());
#endif
        name[1] = msl_toupper(name[1]);
        unsigned int hash = radMakeKey(name);
        ref<IRadTypeInfo> typeInfo = 0;
        char frame[16]; // FRAME-PAD: stands in for inline temporaries of the original (unused)
        for (unsigned int i = 0; i < m_typeInfos->GetSize(); i++) {
            typeInfo = (IRadTypeInfo*)m_typeInfos->GetAt(i);
            if (hash == typeInfo->GetHashedName()) {
                return typeInfo;
            }
        }
    }
    return 0;
}

// 0x801E9A80
IRadTypeInfoMethod* radTypeInfoSystem::GetMethod(IRefCount* object, const char* methodName) {
    ref<IRadTypeInfo> typeInfo = GetTypeInfo(object);
    if (typeInfo != 0) {
        return typeInfo->GetMethodByName(methodName);
    }
    return 0;
}

// 0x801E9B4C
void radTypeInfoSystem::AddTypeInfo(IRadTypeInfo* typeInfo) {
    m_typeInfos->AddObject(typeInfo);
}

// 0x801E9B7C
void radTypeInfoSystem::AddEnum(IRadTypeInfoEnum* typeEnum) {
    m_enums->AddObject(typeEnum);
}

// 0x801E9BAC
unsigned int radTypeInfoSystem::GetNumberOfTypeInfos() {
    return m_typeInfos->GetSize();
}

// 0x801E9BDC
IRadTypeInfo* radTypeInfoSystem::GetTypeInfoAt(unsigned int index) {
    return (IRadTypeInfo*)m_typeInfos->GetAt(index);
}

// 0x801E9C0C
unsigned int radTypeInfoSystem::GetNumberOfEnums() {
    return m_enums->GetSize();
}

// 0x801E9C3C
IRadTypeInfoEnum* radTypeInfoSystem::GetEnumAt(unsigned int index) {
    return (IRadTypeInfoEnum*)m_enums->GetAt(index);
}

// 0x801E9C6C
bool radTypeInfoSystem::GetKeepStrings() {
    return m_keepStrings;
}

// 0x801E9C74
void radTypeInfoSystem::SetKeepStrings(bool keep) {
    m_keepStrings = keep;
}

// 0x801E9C7C
void radTypeInfoSystem::AddString(radKey key, const char* string) {
    if (m_keepStrings) {
        ref<IRadString> copy;
        fn_801E29A8(&copy, m_allocator);
        copy->Copy(string);
        m_strings->AddObject(key, copy);
    }
}

// 0x801E9D20
const char* radTypeInfoSystem::GetString(radKey key) {
    if (m_keepStrings) {
        ref<IRadString> string = (IRadString*)m_strings->FindObject(key);
        char frame[12]; // FRAME-PAD: stands in for inline temporaries of the original (unused)
        if (string == 0) {
            return s_stringNotFound->GetChars();
        }
        return string->GetChars();
    }
    return s_stringNotFound->GetChars();
}

// 0x801E9E48
void radTypeInfoSystem::RemoveAllStrings() {
    m_strings->RemoveAll();
}

// 0x801E9E78
IRadTypeInfoSystem* radTypeInfoSystemGet() {
    return s_typeInfoSystem;
}

// 0x801E9E88
void radTypeInfoSystemInitialize(radMemoryAllocator allocator) {
    if (s_typeInfoSystem == 0) {
        new (allocator) radTypeInfoSystem(allocator);
        fn_801E29A8(s_stringNotFound.Address(), allocator);
        s_stringNotFound->Copy("String Not Found");
    } else {
        s_typeInfoSystem->AddRef();
    }
}

// 0x801E9F24
void radTypeInfoSystemTerminate() {
    s_stringNotFound = 0;
    s_typeInfoSystem = 0;
}
