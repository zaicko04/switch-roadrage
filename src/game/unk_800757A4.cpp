// UNIT-NOTE: real TU .text 0x80075560-0x800757E0: the UnkFlags bit array (0x80075560-0x800757A4,
// inside the provisional unit game/QueueItem.cpp) and this unit, its __sinit (the header-level
// statics below). No .data; .sdata2 0x802AA3E8-0x802AA3F0 (its own 0.0f / 1.0f, not pooled
// with QueueItem's 0.0f at 0x802AA3D0, which is how the TU boundary shows).
#include "game/UnkFlags.h"

// TODO(header): rmt::Vector (radmath); same block as game/VehicleDB.h
#include "radmath/radmath.hpp"
// end TODO(header)

// Header-level statics seen in many game TUs (each TU has its own copy).
// TODO(header): unknown 8-byte type whose constructor sets its first word to -1
struct UnkHandle {
    UnkHandle() : m_id(-1) {}
    int m_id;     // 0x0
    int m_unk4;   // 0x4
};
// end TODO(header)
static rmt::Vector s_unkVector0(0.0f, 1.0f, 0.0f);
static UnkHandle s_unkHandle;
static rmt::Vector s_unkVector1(0.0f, 0.0f, 0.0f);
static rmt::Vector s_unkVector2(0.0f, 0.0f, 0.0f);

// 0x80075560
UnkFlags::UnkFlags(int count) {
    int words = count / 32;
    if (count % 32 > 0) {
        words++;
    }
    m_count = count;
    m_bits = new unsigned int[words];
    for (int i = 0; i < words; i++) {
        m_bits[i] = 0;
    }
}

// 0x80075694
UnkFlags::~UnkFlags() {
    delete[] m_bits;
}

// 0x800756E8
void UnkFlags::Set(int bit) {
    m_bits[bit / 32] |= 1 << (bit % 32);
}

// 0x80075720
void UnkFlags::Clear(int bit) {
    unsigned int mask = 1 << (bit % 32);
    mask ^= 0xFFFFFFFF;
    m_bits[bit / 32] &= mask;
}

// 0x80075760
bool UnkFlags::IsSet(int bit) {
    if (((1 << (bit % 32)) & m_bits[bit / 32]) == 0) {
        return false;
    }
    return true;
}

// 0x800757A4
// @rename 0x800757A4 __sinit_unk_800757A4_cpp
