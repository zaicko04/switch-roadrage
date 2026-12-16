// UNIT-NOTE: radcore radTypeInfoParam TU (typeinfoparam.cpp): .text 0x801E8FB4-0x801E9368 (ends
// with the dtor thunk 0x801E9360).
#include "radcore/radtypeinfo.h"
#include "radcore/radmemory.h"

// @rename 0x801E8FB4 __ct__16radTypeInfoParamFv
// @rename 0x801E926C __dt__16radTypeInfoParamFv
// @rename 0x801E92F4 AddRef__16radTypeInfoParamFv
// @rename 0x801E9304 Release__16radTypeInfoParamFv
// @rename 0x801E9360 @4@__dt__16radTypeInfoParamFv
// @rename 0x801E9E78 radTypeInfoSystemGet__Fv
// @data 0x80205F64 __vt__9IRefCount
// @data 0x802664E4 __vt__17IRadTypeInfoParam

// 0x801E8FB4
radTypeInfoParam::radTypeInfoParam() : radRefCount(0), m_hashedType(0), m_indirection(0) {
}

// 0x801E9014
void radTypeInfoParam::Set(const char* name, const char* typeName, int indirection) {
    m_hashedName = radMakeKey(name);
    radTypeInfoSystemGet()->AddString(m_hashedName, name);
    m_hashedType = radMakeKey(typeName);
    radTypeInfoSystemGet()->AddString(m_hashedType, typeName);
    m_indirection = indirection;
}

// 0x801E9100
const char* radTypeInfoParam::GetName() {
    return radTypeInfoSystemGet()->GetString(m_hashedName);
}

// 0x801E9140
unsigned int radTypeInfoParam::GetHashedName() {
    return m_hashedName;
}

// 0x801E9148
const char* radTypeInfoParam::GetTypeName() {
    return radTypeInfoSystemGet()->GetString(m_hashedType);
}

// 0x801E9188
unsigned int radTypeInfoParam::GetHashedType() {
    return m_hashedType;
}

// 0x801E9190
int radTypeInfoParam::GetIndirection() {
    return m_indirection;
}

// 0x801E9198
bool radTypeInfoParam::Equals(IRadTypeInfoParam* other) {
    unsigned int otherType = other->GetHashedType();
    unsigned int type = GetHashedType();
    if (type == otherType) {
        int otherIndirection = other->GetIndirection();
        int indirection = GetIndirection();
        if (indirection == otherIndirection) {
            return true;
        }
    }
    return false;
}

// 0x801E9238
radTypeInfoParam* radTypeInfoParamCreate(radMemoryAllocator allocator) {
    return new (allocator) radTypeInfoParam();
}
