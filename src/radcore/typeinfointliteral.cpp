// UNIT-NOTE: radcore radTypeInfoIntLiteral TU (typeinfointliteral.cpp): .text
// 0x801E9368-0x801E95D4 (ends with the dtor thunk 0x801E95CC).
#include "radcore/radtypeinfo.h"
#include "radcore/radmemory.h"

// @rename 0x801E9368 __ct__21radTypeInfoIntLiteralFv
// @rename 0x801E9560 AddRef__21radTypeInfoIntLiteralFv
// @rename 0x801E9570 Release__21radTypeInfoIntLiteralFv
// @rename 0x801E95CC @4@__dt__21radTypeInfoIntLiteralFv
// @rename 0x801E9E78 radTypeInfoSystemGet__Fv
// @data 0x80205F64 __vt__9IRefCount
// @data 0x802665F8 __vt__22IRadTypeInfoIntLiteral

// 0x801E9368
radTypeInfoIntLiteral::radTypeInfoIntLiteral() : radRefCount(0), m_hashedName(0), m_value(0) {
}

// 0x801E93C8
radTypeInfoIntLiteral::~radTypeInfoIntLiteral() {
}

// 0x801E9450
void radTypeInfoIntLiteral::Set(const char* name, int value) {
    m_hashedName = radMakeKey(name);
    radTypeInfoSystemGet()->AddString(m_hashedName, name);
    m_value = value;
}

// 0x801E94DC
const char* radTypeInfoIntLiteral::GetName() {
    return radTypeInfoSystemGet()->GetString(m_hashedName);
}

// 0x801E951C
unsigned int radTypeInfoIntLiteral::GetHashedName() {
    return m_hashedName;
}

// 0x801E9524
int radTypeInfoIntLiteral::GetValue() {
    return m_hashedName; // sic: the original returns the name hash, not m_value
}

// 0x801E952C
radTypeInfoIntLiteral* radTypeInfoIntLiteralCreate(radMemoryAllocator allocator) {
    return new (allocator) radTypeInfoIntLiteral();
}
