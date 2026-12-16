// UNIT-NOTE: radcore radTypeInfoInstanceMethod TU (typeinfoinstancemethod.cpp): .text
// 0x801E6EA4-0x801E7218 (ends with the dtor thunk 0x801E7210).
#include "radcore/radtypeinfo.h"
#include "radcore/radmemory.h"

// @rename 0x801E6EA4 radTypeInfoInstanceMethodCreate__FP9IRefCountPCci
// @rename 0x801E6EF4 __ct__25radTypeInfoInstanceMethodFP9IRefCountPCc
// @rename 0x801E7210 @4@__dt__25radTypeInfoInstanceMethodFv
// @rename 0x801E9E78 radTypeInfoSystemGet__Fv

// 0x801E6EA4
radTypeInfoInstanceMethod* radTypeInfoInstanceMethodCreate(IRefCount* object, const char* methodName,
                                                           radMemoryAllocator allocator) {
    return new (allocator) radTypeInfoInstanceMethod(object, methodName);
}

// 0x801E6EF4
radTypeInfoInstanceMethod::radTypeInfoInstanceMethod(IRefCount* object, const char* methodName)
    : radRefCount(0), m_object(object) {
    m_method = radTypeInfoSystemGet()->GetMethod(object, methodName);
}

// 0x801E7014
radTypeInfoInstanceMethod::~radTypeInfoInstanceMethod() {
}

// 0x801E70F8
void radTypeInfoInstanceMethod::AddRef() {
    radRefCount::AddRef();
}

// 0x801E7108
void radTypeInfoInstanceMethod::Release() {
    radRefCount::Release();
}

// 0x801E7164
// NONMATCHING: argument register shuffle (90%)
int radTypeInfoInstanceMethod::Invoke(radTypeInfoArg* args, unsigned int numArgs) {
    unsigned int n = numArgs;
    IRadTypeInfoMethod* method = m_method;
    IRefCount* object = m_object;
    return method->Invoke(object, args, n);
}

// 0x801E71A8
IRefCount* radTypeInfoInstanceMethod::GetObject() {
    return m_object;
}

// 0x801E71B0
const char* radTypeInfoInstanceMethod::GetName() {
    return m_method->GetName();
}

// 0x801E71E0
unsigned int radTypeInfoInstanceMethod::GetHashedName() {
    return m_method->GetHashedName();
}
