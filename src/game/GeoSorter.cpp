// The GeoSorter TU: .text 0x8005460C-0x8005479C, .data 0x8020C788-0x8020C7D8 (with the
// list::insert / allocator strings of the stripped weak list::insert).
// UNIT-NOTE: the first 0x14 bytes of this provisional unit (0x800545F8-0x8005460C) are three
// weak inline virtuals of TriggerLocator emitted after the DrawTrigger TU's __sinit; they belong
// to the DrawTrigger TU (see DrawTrigger.cpp). unk_800546B8.cpp (0x800546B8) is this TU's
// __sinit, and the first 0xA8 bytes of cGridCell.cpp (0x800546F4 list::clear, 0x8005476C the
// list ctor) are this TU's weak std::list instantiations, emitted after the __sinit.
#include "game/GeoSorter.h"

// TODO(header): rmt::Vector (radmath)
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

// 0x8005460C
GeoSorter::GeoSorter() {}

// 0x80054650
GeoSorter::~GeoSorter() {}

// @rename 0x800546B8 __sinit_GeoSorter_cpp
// Weak std::list<unsigned int> members emitted after the __sinit (in cGridCell.cpp's provisional range):
// @rename 0x800546F4 clear__Q23std30list<Ui,Q23std13allocator<Ui>>Fv
// @rename 0x8005476C __ct__Q23std30list<Ui,Q23std13allocator<Ui>>FRCQ23std13allocator<Ui>

// (merged from game/unk_800546B8.cpp)
// @rename 0x800546B8 __sinit_GeoSorter_cpp
