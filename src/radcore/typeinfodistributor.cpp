// UNIT-NOTE: radcore radTypeInfoDistributor TU (typeinfodistributor.cpp): .text
// 0x801EA22C-0x801EA770 (starts with the asm invoke trampoline; ends with the dtor thunk
// 0x801EA768).
#include "radcore/radtypeinfo.h"
#include "radcore/radmemory.h"

// @rename 0x801EA22C fn_801EA22C
// @rename 0x801EA2C0 radTypeInfoDistributorCreate__Fi
// @rename 0x801EA304 __ct__22radTypeInfoDistributorFi
// @rename 0x801EA768 @4@__dt__22radTypeInfoDistributorFv
// @rename 0x801E6EA4 radTypeInfoInstanceMethodCreate__FP9IRefCountPCci
// @rename 0x801D2C80 radObjectListCreate__FPP14IRadObjectListi
// @data 0x80205F64 __vt__9IRefCount
// @data 0x802668A4 __vt__23IRadTypeInfoDistributor

// ---------------------------------------------------------------------------------------------
// radTypeInfoDistributor
// ---------------------------------------------------------------------------------------------

// 0x801EA22C
// Calls vtable word (index + 1) of object with the int arguments in r4-r10 and the float arguments
// in f1-f8.
#ifndef PORT // the port calls methods through PortInvokeMethod (port/src/radcore_invoke.cpp)
#pragma push // keeps the asm function from changing the code generation of the C++ below
extern "C" asm int fn_801EA22C(void* object, unsigned int index, int* intArgs, float* floatArgs) {
    nofralloc
    mflr r0
    stw r0, 4(r1)
    stwu r1, -0x20(r1)
    stw r31, 0x1c(r1)
    stw r30, 0x18(r1)
    mr r31, r6
    mr r30, r5
    mr r11, r4
    mr r12, r3
    lwz r4, 0x0(r30)
    lwz r5, 0x4(r30)
    lwz r6, 0x8(r30)
    lwz r7, 0xc(r30)
    lwz r8, 0x10(r30)
    lwz r9, 0x14(r30)
    lwz r10, 0x18(r30)
    lfs f1, 0x0(r31)
    lfs f2, 0x4(r31)
    lfs f3, 0x8(r31)
    lfs f4, 0xc(r31)
    lfs f5, 0x10(r31)
    lfs f6, 0x14(r31)
    lfs f7, 0x18(r31)
    lfs f8, 0x1c(r31)
    lwz r12, 0(r3)
    slwi r11, r11, 2
    addi r11, r11, 4
    add r12, r12, r11
    lwz r12, 0(r12)
    mtlr r12
    blrl
    lwz r0, 0x24(r1)
    lwz r31, 0x1c(r1)
    lwz r30, 0x18(r1)
    addi r1, r1, 0x20
    mtlr r0
    blr
}
#pragma pop
#endif

// 0x801EA2C0
radTypeInfoDistributor* radTypeInfoDistributorCreate(radMemoryAllocator allocator) {
    return new (allocator) radTypeInfoDistributor(allocator);
}

// 0x801EA304
radTypeInfoDistributor::radTypeInfoDistributor(radMemoryAllocator allocator)
    : radRefCount(0), m_allocator(allocator) {
    radObjectListCreate(&m_methods, m_allocator);
}

// 0x801EA39C
void radTypeInfoDistributor::AddRef() {
    radRefCount::AddRef();
}

// 0x801EA3AC
void radTypeInfoDistributor::Release() {
    radRefCount::Release();
}

// 0x801EA408
void radTypeInfoDistributor::AddMethod(IRefCount* object, const char* methodName) {
    ref<IRadTypeInfoInstanceMethod> method;
    method = radTypeInfoInstanceMethodCreate(object, methodName, m_allocator);
    if (method != 0) {
        m_methods->AddObject(method);
    }
}

// 0x801EA4D8
void radTypeInfoDistributor::RemoveMethod(IRefCount* object, const char* methodName) {
    ref<IRadTypeInfoInstanceMethod> unused;
    char frame[8]; // FRAME-PAD: stands in for inline temporaries of the original (unused)
    IRadTypeInfoInstanceMethod* method;
    for (unsigned int i = 0; i < m_methods->GetSize(); i++) {
        method = (IRadTypeInfoInstanceMethod*)m_methods->GetAt(i);
        if (method->GetObject() == object) {
            unsigned int hash = radMakeKey(methodName);
            unsigned int methodHash = method->GetHashedName();
            if (methodHash == hash) {
                m_methods->RemoveObject(method);
                return;
            }
        }
    }
}

// 0x801EA628
void radTypeInfoDistributor::Distribute(radTypeInfoArg* args, unsigned int numArgs) {
    char frame[8]; // FRAME-PAD: stands in for inline temporaries of the original (unused)
    for (unsigned int i = 0; i < m_methods->GetSize(); i++) {
        ((IRadTypeInfoInstanceMethod*)m_methods->GetAt(i))->Invoke(args, numArgs);
    }
}

// 0x801EA6B0
radTypeInfoDistributor::~radTypeInfoDistributor() {
}
