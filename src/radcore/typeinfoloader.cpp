// UNIT-NOTE: radcore radTypeInfoLoader TU (typeinfoloader.cpp): .text 0x801E789C-0x801E85D0
// (ref<IRadTypeInfoSystem>'s dtor 0x801E79A4 is weak; ends with the MI thunks
// 0x801E85B0-0x801E85C8). Its .data (vtable 0x802661A0) is the tail of 0x80265F58-0x802661C8,
// shared with the typeinfo TU.
#include "radcore/radtypeinfo.h"
#include "radcore/radmemory.h"

// @rename 0x801E79A4 __dt__25ref<18IRadTypeInfoSystem>Fv
// @rename 0x801E85B0 @4@Release__17radTypeInfoLoaderFv
// @rename 0x801E85B8 @4@AddRef__17radTypeInfoLoaderFv
// @rename 0x801E85C0 @4@OnFileOperationsComplete__17radTypeInfoLoaderFPv
// @rename 0x801E85C8 @8@__dt__17radTypeInfoLoaderFv
// @rename 0x801E77E4 radTypeInfoCreate__Fi
// @rename 0x801E9E78 radTypeInfoSystemGet__Fv
// @rename 0x801E8A40 radTypeInfoMethodCreate__Fi
// @rename 0x801E8F0C radTypeInfoEnumCreate__Fi
// @rename 0x801E9238 radTypeInfoParamCreate__Fi
// @rename 0x801E952C radTypeInfoIntLiteralCreate__Fi
// @data 0x80205F64 __vt__9IRefCount
// @data 0x80205ECC __vt__26IRadFileCompletionCallback
// @data 0x802661A0 __vt__18IRadTypeInfoLoader

// Type info file words are little endian.
static inline unsigned int SwapBytes(unsigned int value) {
#ifdef PORT
    return value; // already in the port's byte order
#endif
    union {
        unsigned int m_word;
        unsigned char m_bytes[4];
    } src, dst;
    src.m_word = value;
    dst.m_bytes[0] = src.m_bytes[3];
    dst.m_bytes[1] = src.m_bytes[2];
    dst.m_bytes[2] = src.m_bytes[1];
    dst.m_bytes[3] = src.m_bytes[0];
    return dst.m_word;
}

static inline const char* ReadString(unsigned int*& p) {
    unsigned int length = SwapBytes(*p++);
    const char* string = (const char*)p;
    p += length / 4;
    return string;
}

// Type info file records (tag word, then the record).
enum {
    radTypeInfoTagType = 0x40,   // name, number of methods, number of enums
    radTypeInfoTagMethod = 0x41, // name, number of params, return param, params
    radTypeInfoTagEnd = 0x42,
    radTypeInfoTagSkip = 0x43,   // one word
    radTypeInfoTagEnum = 0x44    // name, number of values, values
};

// 0x801E789C
radTypeInfoLoader* radTypeInfoLoaderCreate(radMemoryAllocator allocator) {
    return new (allocator) radTypeInfoLoader();
}

// 0x801E78D0
radTypeInfoLoader::radTypeInfoLoader()
    : radRefCount(0), m_allocator(0), m_callback(0), m_userData(0), m_buffer(0), m_size(0),
      m_file(0) {
    m_loadEnums = false;
}

// 0x801E7A0C
void radTypeInfoLoader::Load(IRadTypeInfoSystem* system, radMemoryAllocator allocator,
                             const char* fileName, radTypeInfoLoadCallback callback, void* userData,
                             bool loadEnums) {
    m_allocator = allocator;
    m_callback = callback;
    m_userData = userData;
    m_system = system;
    m_loadEnums = loadEnums;
    fn_801DA96C(&m_file, fileName, 0, 0, 1, 0, 1, 0);
    m_file->GetSizeAsync(&m_size);
    m_file->AddCompletionCallback(this, 0);
}

// 0x801E7AF8
void radTypeInfoLoader::Release() {
    radRefCount::Release();
}

// 0x801E7B54
void radTypeInfoLoader::AddRef() {
    radRefCount::AddRef();
}

// 0x801E7B64
// NONMATCHING: stack frame 0x18 smaller than the target and a few register swaps (97%)
void radTypeInfoLoader::OnFileOperationsComplete(void* userData) {
    unsigned int numEnums = 0;
    unsigned int numMethods = 0;
    unsigned int enumIndex = 0;
    unsigned int methodIndex;
    unsigned int* p = (unsigned int*)m_buffer;
    ref<IRadTypeInfo> typeInfo;

    switch ((int)userData) {
    case 0:
        m_buffer = (char*)fn_801D15B8(m_allocator, m_size, 0x80);
        m_file->ReadAsync(m_buffer, m_size);
        m_file->AddCompletionCallback(this, (void*)1);
        break;
    case 1:
        while (p < (unsigned int*)(m_buffer + m_size)) {
            unsigned int tag = SwapBytes(*p++);
            switch (tag) {
            case radTypeInfoTagType: {
                if (typeInfo != 0) {
                    m_system->AddTypeInfo(typeInfo);
                    typeInfo = 0;
                }
                typeInfo = radTypeInfoCreate(m_allocator);
                const char* name = ReadString(p);
                typeInfo->SetName(name);
                methodIndex = 1;
                enumIndex = 0;
                numMethods = SwapBytes(*p++);
                numMethods++;
                numEnums = SwapBytes(*p++);
                break;
            }
            case radTypeInfoTagMethod: {
                ref<IRadTypeInfoMethod> method = radTypeInfoMethodCreate(m_allocator);
                const char* methodName = ReadString(p);
                unsigned int numParams = SwapBytes(*p++);
                const char* returnName = ReadString(p);
                const char* returnTypeName = ReadString(p);
                int returnIndirection = SwapBytes(*p++);
                ref<IRadTypeInfoParam> returnType = radTypeInfoParamCreate(m_allocator);
                returnType->Set(returnName, returnTypeName, returnIndirection);
                method->Set(methodName, methodIndex - 1, returnType);
                for (unsigned int i = 0; i < numParams; i++) {
                    unsigned int length = SwapBytes(*p++);
                    const char* paramName = (const char*)p;
                    p += length / 4;
                    length = SwapBytes(*p++);
                    const char* paramTypeName = (const char*)p;
                    p += length / 4;
                    int indirection = SwapBytes(*p++);
                    ref<IRadTypeInfoParam> param = radTypeInfoParamCreate(m_allocator);
                    param->Set(paramName, paramTypeName, indirection);
                    method->AddParam(param);
                }
                typeInfo->AddMethod(method);
                methodIndex++;
                if (methodIndex == numMethods) {
                    numMethods = 0;
                }
                break;
            }
            case radTypeInfoTagEnd:
                break;
            case radTypeInfoTagEnum: {
                const char* enumName = ReadString(p);
                unsigned int numValues = SwapBytes(*p++);
                ref<IRadTypeInfoEnum> typeEnum;
                if (m_loadEnums) {
                    typeEnum = radTypeInfoEnumCreate(m_allocator);
                    typeEnum->SetName(enumName);
                }
                for (unsigned int i = 0; i < numValues; i++) {
                    const char* valueName = ReadString(p);
                    int value = SwapBytes(*p++);
                    if (m_loadEnums) {
                        ref<IRadTypeInfoIntLiteral> literal = radTypeInfoIntLiteralCreate(m_allocator);
                        literal->Set(valueName, value);
                        typeEnum->AddValue(literal);
                    }
                }
                if (m_loadEnums) {
                    if (numEnums != 0) {
                        typeInfo->AddEnum(typeEnum);
                    } else {
                        radTypeInfoSystemGet()->AddEnum(typeEnum);
                    }
                }
                enumIndex++;
                if (methodIndex == numEnums) {
                    numMethods = 0;
                }
                break;
            }
            case radTypeInfoTagSkip: {
                unsigned int unused = SwapBytes(*p++);
                break;
            }
            }
        }
        if (typeInfo != 0) {
            m_system->AddTypeInfo(typeInfo);
            typeInfo = 0;
        }
        if (m_callback != 0) {
            m_callback(m_userData);
        }
        break;
    }
}

// 0x801E84B8
radTypeInfoLoader::~radTypeInfoLoader() {
    fn_801D1654(m_allocator, m_buffer);
}
