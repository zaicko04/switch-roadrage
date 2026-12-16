// UNIT-NOTE: real TU = pddi's memory-registration extension: .text 0x801A0D4C-0x801A0E9C
// (__sinit, then the weak members of _pddiExtMemRegistration and the weak
// ~pddiExtMemRegistration 0x801A0E38).
// .data 0x8025B4DC-0x8025B568 (class names, base lists, both vtables), .bss 0x8029FE68 (0x18:
// destructor-chain node + the static object), .sbss 0x802A99F0, .ctors 0x801FC5A8.
#include "pddi/pddiTypes.h"

// The extension interface: lets the application hand pddi its memory hooks. vtable 0x8025B548.
class pddiExtMemRegistration : public pddiObject {
public:
    virtual void fn_801A0DB8(void* hook) = 0; // 0x18
};

// The memory hook the extension was given (.sbss 0x802A99F0).
static void* s_memoryHook;

// The static implementation. vtable 0x8025B52C. Release does nothing (static object).
class _pddiExtMemRegistration : public pddiExtMemRegistration {
public:
    virtual void Release() {}
    virtual void fn_801A0DB8(void* hook) { s_memoryHook = hook; }
};

#ifdef PORT
// pddiBaseContext::GetExtension(0x100) returns this through its GameCube name (lbl_8029FE74).
_pddiExtMemRegistration s_memRegistration __asm__(PORT_SYM("lbl_8029FE74"));
#else
static _pddiExtMemRegistration s_memRegistration;
#endif

// @rename 0x801A0D4C __sinit_pddiExtMemRegistration_cpp
// @rename 0x801A0DB8 fn_801A0DB8__23_pddiExtMemRegistrationFPv
// @rename 0x801A0DC0 Release__23_pddiExtMemRegistrationFv
// @rename 0x801A0DC4 __dt__23_pddiExtMemRegistrationFv
// @rename 0x801A0E38 __dt__22pddiExtMemRegistrationFv
