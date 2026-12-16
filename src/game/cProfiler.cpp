// The cProfiler TU: .text 0x80050E40-0x80050EFC, .data 0x8020C368-0x8020C3B0,
// .sdata 0x802A1950-0x802A1960, .sdata2 0x802AA0B8-0x802AA0C0.
// UNIT-NOTE: the provisional units cProfiler.cpp (0x80050E40-0x80050EC0) and unk_80050EC0.cpp
// (0x80050EC0-0x80050EFC, this TU's __sinit: the header-level statics below) are this one TU.
// unk_80050EC0.cpp includes this file so the tool can check its range.
#include "game/cProfiler.h"

// TODO(header): rmt::Vector (radmath)
#include "radmath/radmath.hpp"

// Header-level statics seen in many game TUs (each TU has its own copy).
struct UnkHandle {
    UnkHandle() : m_id(-1) {}
    int m_id;     // 0x0
    int m_unk4;   // 0x4
};
static rmt::Vector s_unkVector0(0.0f, 1.0f, 0.0f);
static UnkHandle s_unkHandle;
static rmt::Vector s_unkVector1(0.0f, 0.0f, 0.0f);
static rmt::Vector s_unkVector2(0.0f, 0.0f, 0.0f);

// 0x80050E40
cProfiler::cProfiler() {}

// 0x80050E5C
cProfiler::~cProfiler() {}

// 0x80050EB8
void cProfiler::Update() {}

// 0x80050EBC
void cProfiler::Display() {}

// (0x80050EC0: the __sinit, checked via unk_80050EC0.cpp)
// @rename 0x80050EC0 __sinit_cProfiler_cpp

// (merged from game/unk_80050EC0.cpp)
// @rename 0x80050EC0 __sinit_cProfiler_cpp
