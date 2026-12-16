// Weak inline members of the original pure3d headers that the decomp declares out of line, so
// that its TUs match without emitting extra weak copies (see include/pure3d/tFile.h). The GameCube
// build gets them from whichever TU emitted them first; the port defines them here.
#include "pure3d/tFile.h"

// 0x80039878
unsigned char tFile::GetUChar() {
    unsigned char c;
    GetData(&c, 1, 1);
    return c;
}

// 0x8005796C
long tFile::GetLong() {
    long v;
    GetData(&v, 1, 4);
    return v;
}

// 0x80087A30: rmt::Vector::MagnitudeSqr, emitted out of line in the Pedestrian TU; DriverAi, Lane
// and TrafficManager call it by address.
#include "radmath/radmath.hpp"
extern "C" float fn_80087A30(const rmt::Vector* v) {
    return v->x * v->x + v->y * v->y + v->z * v->z;
}
