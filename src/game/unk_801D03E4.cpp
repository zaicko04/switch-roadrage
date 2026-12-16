// UNIT-NOTE: a TU whose only surviving code is its __sinit (0x801D03E4-0x801D0420): a file-scope
// ref<IRadObjectList> (sbss 0x802A9A08) set to 0 and registered for destruction (dtor-chain node in
// bss 0x8029FE80). The functions using it were dead-stripped. No game-TU header statics, so this is
// most likely a radcore TU. The weak ref<IRadObjectList> dtor the linker kept is ragePlayList's
// copy (0x8006C490).

#include "radcore/ref.hpp"        // ref<T>
#include "radcore/radobjectlist.h" // IRadObjectList

// @data 0x802A9A08 lbl_802A9A08
// @data 0x8029FE80 @18
static ref<IRadObjectList> lbl_802A9A08;

// @rename 0x801D03E4 __sinit_unk_801D03E4_cpp
