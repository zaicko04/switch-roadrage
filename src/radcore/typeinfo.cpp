// UNIT-NOTE: radcore radTypeInfo TU (typeinfo.cpp): .text 0x801E7218-0x801E789C (AddRef/Release
// follow radTypeInfoCreate; ends with the dtor thunk 0x801E7894). Its .data (type_info names,
// vtables) is the head of 0x80265F58-0x802661C8, shared with the typeinfoloader TU.
#include "radcore/radtypeinfo.h"
#include "radcore/radmemory.h"

// @rename 0x801E7828 AddRef__11radTypeInfoFv
// @rename 0x801E7838 Release__11radTypeInfoFv
// @rename 0x801E7894 @4@__dt__11radTypeInfoFv
// @rename 0x801E9E78 radTypeInfoSystemGet__Fv
// @rename 0x801D2C80 radObjectListCreate__FPP14IRadObjectListi
// @data 0x80205F64 __vt__9IRefCount
// @data 0x80266038 __vt__12IRadTypeInfo

// 0x801E7218
radTypeInfo::radTypeInfo(radMemoryAllocator allocator) : radRefCount(0), m_allocator(allocator) {
    radObjectListCreate(&m_methods, allocator);
    radObjectListCreate(m_enums.Address(), allocator);
}

// 0x801E72C4
radTypeInfo::~radTypeInfo() {
}

// 0x801E73A8
void radTypeInfo::SetName(const char* name) {
    m_hashedName = radMakeKey(name);
    radTypeInfoSystemGet()->AddString(m_hashedName, name);
}

// 0x801E742C
const char* radTypeInfo::GetName() {
    return radTypeInfoSystemGet()->GetString(m_hashedName);
}

// 0x801E746C
unsigned int radTypeInfo::GetHashedName() {
    return m_hashedName;
}

// 0x801E7474
unsigned int radTypeInfo::GetNumberOfMethods() {
    return m_methods->GetSize();
}

// 0x801E74A4
void radTypeInfo::AddMethod(IRadTypeInfoMethod* method) {
    m_methods->AddObject(method);
}

// 0x801E74D4
IRadTypeInfoMethod* radTypeInfo::GetMethodAt(unsigned int index) {
    return (IRadTypeInfoMethod*)m_methods->GetAt(index);
}

// 0x801E7504
IRadTypeInfoMethod* radTypeInfo::GetMethodByName(const char* name) {
    unsigned int hash = radMakeKey(name);
    IRadTypeInfoMethod* method;
    char frame[8]; // FRAME-PAD: stands in for inline temporaries of the original (unused)
    for (unsigned int i = 0; i < m_methods->GetSize(); i++) {
        method = (IRadTypeInfoMethod*)m_methods->GetAt(i);
        if (hash == method->GetHashedName()) {
            return method;
        }
    }
    return 0;
}

// 0x801E75CC
unsigned int radTypeInfo::GetNumberOfEnums() {
    return m_enums->GetSize();
}

// 0x801E75FC
IRadTypeInfoEnum* radTypeInfo::GetEnumAt(unsigned int index) {
    return (IRadTypeInfoEnum*)m_enums->GetAt(index);
}

// 0x801E762C
IRadTypeInfoEnum* radTypeInfo::GetEnumByName(const char* name) {
    ref<IRadTypeInfoEnum> typeEnum = 0;
    unsigned int hash = radMakeKey(name);
    char frame[12]; // FRAME-PAD: stands in for inline temporaries of the original (unused)
    for (unsigned int i = 0; i < m_enums->GetSize(); i++) {
        typeEnum = (IRadTypeInfoEnum*)m_enums->GetAt(i);
        if (hash == typeEnum->GetHashedName()) {
            return typeEnum;
        }
    }
    return 0;
}

// 0x801E77B4
void radTypeInfo::AddEnum(IRadTypeInfoEnum* typeEnum) {
    m_enums->AddObject(typeEnum);
}

#pragma auto_inline off
// 0x801E77E4
radTypeInfo* radTypeInfoCreate(radMemoryAllocator allocator) {
    return new (allocator) radTypeInfo(allocator);
}
#pragma auto_inline reset
