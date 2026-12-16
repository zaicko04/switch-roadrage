// UNIT-NOTE: the tRefCounted TU: .text 0x8015A45C-0x8015A510 (ctor, dtor, Release), .data
// 0x80250B30-0x80250B48 ("tRefCounted", vtable 0x80250B3C), .sdata 0x802A5C28-0x802A5C30.
#include "pure3d/tRefCounted.h"

// 0x8015A45C
tRefCounted::tRefCounted() {
    m_refCount = 0;
}

// 0x8015A474
tRefCounted::~tRefCounted() {}

// 0x8015A4C0
extern "C" void fn_8015A4C0(tRefCounted* obj) {
    if ((unsigned int)obj->m_refCount < 2) {
        delete obj;
    } else {
        obj->m_refCount--;
    }
}
