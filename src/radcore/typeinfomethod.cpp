// UNIT-NOTE: radcore radTypeInfoMethod TU (typeinfomethod.cpp): .text 0x801E85D0-0x801E8AE8
// (ends with the dtor thunk 0x801E8AE0).
#include "radcore/radtypeinfo.h"
#include "radcore/radmemory.h"

// @rename 0x801E85D0 __ct__17radTypeInfoMethodFv
// @rename 0x801E8A74 AddRef__17radTypeInfoMethodFv
// @rename 0x801E8A84 Release__17radTypeInfoMethodFv
// @rename 0x801E8AE0 @4@__dt__17radTypeInfoMethodFv
// @rename 0x801E9E78 radTypeInfoSystemGet__Fv
// @rename 0x801EA22C fn_801EA22C
// @data 0x802A9B18 g_radScriptHashFloat
// @data 0x80205F64 __vt__9IRefCount
// @data 0x802662AC __vt__18IRadTypeInfoMethod
// @rename 0x801D2C80 radObjectListCreate__FPP14IRadObjectListi

// 0x801E85D0
radTypeInfoMethod::radTypeInfoMethod() : radRefCount(0), m_index(0xDEADBEEF) {
    radObjectListCreate(m_params.Address(), m_thisAllocator);
}

// 0x801E8674
radTypeInfoMethod::~radTypeInfoMethod() {
}

// 0x801E8758
void radTypeInfoMethod::Set(const char* name, unsigned int index, IRadTypeInfoParam* returnType) {
    m_hashedName = radMakeKey(name);
    radTypeInfoSystemGet()->AddString(m_hashedName, name);
    m_index = index;
    m_returnType = returnType;
}

// 0x801E8830
void radTypeInfoMethod::AddParam(IRadTypeInfoParam* param) {
    m_params->AddObject(param);
}

// 0x801E8860
const char* radTypeInfoMethod::GetName() {
    return radTypeInfoSystemGet()->GetString(m_hashedName);
}

// 0x801E88A0
unsigned int radTypeInfoMethod::GetHashedName() {
    return m_hashedName;
}

// 0x801E88A8
unsigned int radTypeInfoMethod::GetNumberOfParams() {
    return m_params->GetSize();
}

// 0x801E88D8
IRadTypeInfoParam* radTypeInfoMethod::GetParamAt(unsigned int index) {
    return (IRadTypeInfoParam*)m_params->GetAt(index);
}

// 0x801E8908
IRadTypeInfoParam* radTypeInfoMethod::GetReturnType() {
    return m_returnType;
}

// 0x801E8910
unsigned int radTypeInfoMethod::GetIndex() {
    return m_index;
}

// 0x801E8918
int radTypeInfoMethod::Invoke(void* object, radTypeInfoArg* args, unsigned int numArgs) {
    if (object != 0 && m_params->GetSize() == numArgs) {
        int ints[7];      // r4-r10 after `this`
        float floats[8];  // f1-f8
        int unused;       // (keeps the original stack layout)
        unsigned int numInts = 0;
        unsigned int numFloats = 0;
        for (unsigned int i = 0; i < numArgs; i++) {
            if (GetParamAt(i)->GetIndirection() > 0 ||
                GetParamAt(i)->GetHashedType() != g_radScriptHashFloat) {
                ints[numInts++] = args[i].m_int;
            } else {
                floats[numFloats++] = args[i].m_float;
            }
        }
#ifdef PORT
        // The port passes the arguments in declared order (no PowerPC register split).
        unsigned int floatMask = 0;
        for (unsigned int i = 0; i < numArgs; i++) {
            if (!(GetParamAt(i)->GetIndirection() > 0 ||
                  GetParamAt(i)->GetHashedType() != g_radScriptHashFloat)) {
                floatMask |= 1u << i;
            }
        }
        return PortInvokeMethod(object, m_index, args, numArgs, floatMask);
#else
        return fn_801EA22C(object, m_index + 1, ints, floats);
#endif
    }
    return 0;
}

// 0x801E8A40
radTypeInfoMethod* radTypeInfoMethodCreate(radMemoryAllocator allocator) {
    return new (allocator) radTypeInfoMethod();
}
