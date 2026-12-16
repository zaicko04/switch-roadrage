// The __sinit of the CNameEntry TU.
// UNIT-NOTE: the CNameEntry TU is .text 0x8004B278-0x8004B7F8 (ctor, dtor, MoveLeft/Up/Down/Right,
// GetCursorPos, Select, fn_8004B770; .data 0x8020B0F8-0x8020B168). Its code currently sits in
// the provisional unit pure3d/tSafeEntityCaster_tCamera_.cpp (0x8004B278-0x8004B7BC; that unit's
// first 0x68 bytes, 0x8004B210-0x8004B278, belong to the CGuiSystem TU, see game/CGuiSystem.cpp).
// This unit (0x8004B7BC-0x8004B7F8) is only the TU's __sinit (.ctors 0x801FC3C4) constructing the
// usual header statics (bss 0x8027B748, sbss 0x802A8F50); when CNameEntry gets a source file
// this code moves to its end.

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

// @rename 0x8004B7BC __sinit_unk_8004B7BC_cpp
