// UNIT-NOTE: real TU .text 0x8006355C-0x800637DC: the ctor (0x8006355C, provisional unit
// radcore/radRefCount.cpp) through the weak radRefCount / radObject deleting dtors
// (0x8006371C radcore/radRefCount_2.cpp, 0x80063784 radcore/radObject.cpp) emitted here.
// .data 0x8020DE84-0x8020DF10 (type_info base lists, duckInfo / radRefCount / radObject /
// IDuckInfo vtables), .sdata 0x802A1EC8-0x802A1EF0 (RTTI copies).
#include "game/duckInfo.h"

// 0x8006355C
duckInfo::duckInfo(radMemoryAllocator allocator) : radRefCount(0) {
    m_unk10 = allocator;
    m_unk14 = 63;
}

// 0x800635C0
duckInfo::~duckInfo() {}

// 0x80063648
unsigned int duckInfo::fn_80063648() {
    return m_unk14;
}

// 0x80063650
void duckInfo::fn_80063650(unsigned int value) {
    if (value > 127) {
        value = 127;
    }
    m_unk14 = value;
}

// 0x80063664
IDuckInfo* fn_80063664(radMemoryAllocator allocator) {
    return new (allocator) duckInfo(allocator);
}

// @rename 0x800636A8 AddRef__8duckInfoFv
// @rename 0x800636B8 Release__8duckInfoFv
// @rename 0x80063714 @4@__dt__8duckInfoFv
// @rename 0x8006371C __dt__11radRefCountFv
// @rename 0x80063784 __dt__9radObjectFv
