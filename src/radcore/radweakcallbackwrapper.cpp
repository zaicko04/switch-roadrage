// UNIT-NOTE: radcore radweakcallbackwrapper.cpp TU: .text 0x801D31E0-0x801D33A8,
// .data 0x802631B8-0x802632C0. No .sdata / .bss / .ctors.
// @rename 0x801D33A0 @4@__dt__22radWeakCallbackWrapperFv
// (0x801D33A8 radWeakInterfaceWrapperCreate and 0x801D33F0 its ctor belong to radweakinterfacewrapper.cpp)
#include "radcore/radweakcallbackwrapper.h"

// 0x801D31E0
void radWeakCallbackWrapperCreate(IRadWeakCallbackWrapper** wrapper, radMemoryAllocator allocator) {
    *wrapper = new (allocator) radWeakCallbackWrapper();
}

// 0x801D3228
radWeakCallbackWrapper::radWeakCallbackWrapper() : radRefCount(1), m_pCallback(0), m_pUserData(0) {}

// 0x801D328C
radWeakCallbackWrapper::~radWeakCallbackWrapper() {}

// 0x801D3314
void radWeakCallbackWrapper::AddRef() {
    radRefCount::AddRef();
}

// 0x801D3324
void radWeakCallbackWrapper::Release() {
    radRefCount::Release();
}

// 0x801D3380
void radWeakCallbackWrapper::SetWeakCallback(void* callback) {
    m_pCallback = callback;
}

// 0x801D3388
void* radWeakCallbackWrapper::GetWeakCallback() {
    return m_pCallback;
}

// 0x801D3390
void radWeakCallbackWrapper::SetUserData(void* userData) {
    m_pUserData = userData;
}

// 0x801D3398
void* radWeakCallbackWrapper::GetUserData() {
    return m_pUserData;
}
