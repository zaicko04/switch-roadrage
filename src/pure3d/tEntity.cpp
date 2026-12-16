// UNIT-NOTE: the tEntity / tName TU: .text 0x80146E40-0x80146FA4 (tEntity ctor, dtor, SetName,
// SetNameObject, tName::MakeUID); .data 0x8024E220-0x8024E248 (RTTI records, vtable tEntity
// 0x8024E238).
#include "pure3d/tEntity.h"

// tEntity is its own TU in the original; keep later code from auto-inlining its ctor/dtor.
#pragma auto_inline off
// 0x80146E40
tEntity::tEntity() {
    SetUID(0);
}

// 0x80146E88
tEntity::~tEntity() {
}

#pragma auto_inline reset
// 0x80146EEC
void tEntity::SetName(const char* name) {
    SetUID(tName::MakeUID(name));
}

// 0x80146F24
void tEntity::SetNameObject(const tName& name) {
    SetUID(name.GetUID());
}

// 0x80146F38
tUID tName::MakeUID(const char* name) {
    if (name == 0) {
        return 0;
    }
    tUID uid = 0;
    while (*name) {
        uid *= 65599;
        uid ^= *name;
        name++;
    }
    return uid;
}
