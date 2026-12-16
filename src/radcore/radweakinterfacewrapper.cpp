// UNIT-NOTE: radcore radweakinterfacewrapper.cpp TU: .text 0x801D33A8-0x801D355C,
// .data 0x802632C0-~0x802633C0. No .sdata / .bss / .ctors.
// @rename 0x801D3554 @4@__dt__23radWeakInterfaceWrapperFv
#include "radcore/radweakinterfacewrapper.h"

// 0x801D33A8
void radWeakInterfaceWrapperCreate(IRadWeakInterfaceWrapper** wrapper, radMemoryAllocator allocator) {
    *wrapper = new (allocator) radWeakInterfaceWrapper();
}

// 0x801D33F0
radWeakInterfaceWrapper::radWeakInterfaceWrapper() : radRefCount(1), m_pWeakInterface(0) {}

// 0x801D3450
radWeakInterfaceWrapper::~radWeakInterfaceWrapper() {}

// 0x801D34D8
void radWeakInterfaceWrapper::AddRef() {
    radRefCount::AddRef();
}

// 0x801D34E8
void radWeakInterfaceWrapper::Release() {
    radRefCount::Release();
}

// 0x801D3544
void radWeakInterfaceWrapper::SetWeakInterface(void* weakInterface) {
    m_pWeakInterface = weakInterface;
}

// 0x801D354C
void* radWeakInterfaceWrapper::GetWeakInterface() {
    return m_pWeakInterface;
}
