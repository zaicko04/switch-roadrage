// UNIT-NOTE: radcore radTypeInfoEnum TU (typeinfoenum.cpp): .text 0x801E8AE8-0x801E8FB4 (ends
// with the dtor thunk 0x801E8FAC).
#include "radcore/radtypeinfo.h"
#include "radcore/radmemory.h"

// @rename 0x801E8AE8 __ct__15radTypeInfoEnumFv
// @rename 0x801E8F40 AddRef__15radTypeInfoEnumFv
// @rename 0x801E8F50 Release__15radTypeInfoEnumFv
// @rename 0x801E8FAC @4@__dt__15radTypeInfoEnumFv
// @rename 0x801E9E78 radTypeInfoSystemGet__Fv
// @data 0x80205F64 __vt__9IRefCount
// @data 0x802663C8 __vt__16IRadTypeInfoEnum
// @rename 0x801D2C80 radObjectListCreate__FPP14IRadObjectListi

// 0x801E8AE8
radTypeInfoEnum::radTypeInfoEnum() : radRefCount(0) {
    radObjectListCreate(m_values.Address(), m_thisAllocator);
}

// 0x801E8B7C
radTypeInfoEnum::~radTypeInfoEnum() {
}

// 0x801E8C34
void radTypeInfoEnum::SetName(const char* name) {
    m_hashedName = radMakeKey(name);
    radTypeInfoSystemGet()->AddString(m_hashedName, name);
}

// 0x801E8CB8
void radTypeInfoEnum::AddValue(IRadTypeInfoIntLiteral* value) {
    m_values->AddObject(value);
}

// 0x801E8CE8
const char* radTypeInfoEnum::GetName() {
    return radTypeInfoSystemGet()->GetString(m_hashedName);
}

// 0x801E8D28
unsigned int radTypeInfoEnum::GetHashedName() {
    return m_hashedName;
}

// 0x801E8D30
unsigned int radTypeInfoEnum::GetNumberOfValues() {
    return m_values->GetSize();
}

// 0x801E8D60
IRadTypeInfoIntLiteral* radTypeInfoEnum::GetValueAt(unsigned int index) {
    return (IRadTypeInfoIntLiteral*)m_values->GetAt(index);
}

// 0x801E8D90
int radTypeInfoEnum::FindValue(const char* name) {
    unsigned int hash = radMakeKey(name);
    ref<IRadTypeInfoIntLiteral> literal;
    char frame[16]; // FRAME-PAD: stands in for inline temporaries of the original (unused)
    for (unsigned int i = 0; i < m_values->GetSize(); i++) {
        literal = (IRadTypeInfoIntLiteral*)m_values->GetAt(i);
        if (hash == literal->GetHashedName()) {
            return literal->GetValue();
        }
    }
    return 0;
}

// 0x801E8F0C
radTypeInfoEnum* radTypeInfoEnumCreate(radMemoryAllocator allocator) {
    return new (allocator) radTypeInfoEnum();
}
