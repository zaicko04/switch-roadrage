// The CGameControllerWatcher TU: 0x80006990-0x80006E84 (.data 0x80203010-0x802031A0).
// UNIT-NOTE: the provisional units CMappable.cpp (0x80006990-0x80006B64), this file
// (0x80006B64-0x80006E4C), CGameControllerWatcher_2.cpp (0x80006E4C, the __sinit) and the first
// 0x18 bytes of CGameControllerWatcher_3.cpp are all this one TU. The other unit files #include
// this one so the tool can check their ranges. 0x80006AF0 is the weak out-of-line CMappable dtor;
// 0x80006DB4 is the implicit (compiler-generated, weak) dtor: it is emitted after the vtable is
// laid out, hence its .data-pool-relative vtable address.
#include "game/CGameControllerWatcher.h"

// TODO(header): rmt::Vector (radmath)
#include "radmath/radmath.hpp"
// end TODO(header)

// Header-level static seen in many game TUs (same 4.3/1.4/-9.08 initializer everywhere).
static rmt::Vector s_unkVector(4.3f, 1.4f, -9.08f);

extern "C" unsigned int fn_800142AC(void*);
extern "C" void fn_80010F80(void*, int, int);
extern "C" unsigned char lbl_80269D14[];
extern "C" unsigned char lbl_80269D84[];

static CMappableEntry s_watcherMapping[] = {
    { "TriggerR", 7 },
    { "TriggerL", 8 },
    { "TriggerR", 5 },
    { "TriggerL", 6 },
    { "RightStickX", 1 },
    { "RightStickY", 2 },
    { "TriggerZ", 3 },
    { "TriggerL", 0 },
    { "Menu", 4 },
    { "Done", -1 },
};

// 0x80006990
CGameControllerWatcher::CGameControllerWatcher() {
    for (int i = 0; i < 9; i++) {
        m_buttons[i] = 0;
    }
    m_mapping = s_watcherMapping;
}

// @rename 0x80006AF0 __dt__9CMappableFv

// 0x80006B64
int CGameControllerWatcher::OnButton(int controllerId, int buttonId, float value) {
    float deadZone = 0.07f;
    if (buttonId >= 1 && buttonId <= 3) {
        switch (buttonId) {
        case 1:
            if (fn_800142AC(lbl_80269D14) & 0x20) {
                if (value > deadZone) {
                    fn_80010F80(lbl_80269D84, 0x36, controllerId | 0x100);
                } else if (value < -deadZone) {
                    fn_80010F80(lbl_80269D84, 0x36, controllerId | 0x800);
                } else {
                    fn_80010F80(lbl_80269D84, 0x36, controllerId | 0x4000);
                }
            }
            break;
        case 2:
            if (fn_800142AC(lbl_80269D14) & 0x20) {
                if (m_buttons[3]) {
                    if (value > deadZone) {
                        fn_80010F80(lbl_80269D84, 0x36, controllerId | 0x400);
                    } else if (value < -deadZone) {
                        fn_80010F80(lbl_80269D84, 0x36, controllerId | 0x2000);
                    } else {
                        fn_80010F80(lbl_80269D84, 0x36, controllerId | 0x4000);
                    }
                } else {
                    if (value > deadZone) {
                        fn_80010F80(lbl_80269D84, 0x36, controllerId | 0x200);
                    } else if (value < -deadZone) {
                        fn_80010F80(lbl_80269D84, 0x36, controllerId | 0x1000);
                    } else {
                        fn_80010F80(lbl_80269D84, 0x36, controllerId | 0x4000);
                    }
                }
            }
            break;
        }
    }

    bool pressed = value > 0.5f || value < 0.0f;
    if (pressed != m_buttons[buttonId]) {
        switch (buttonId) {
        case 0:
            if (m_buttons[0] && (fn_800142AC(lbl_80269D14) & 0x20)) {
                fn_80010F80(lbl_80269D84, 0x35, controllerId);
            }
            break;
        }
    }
    m_buttons[buttonId] = pressed;
    return 0;
}

// (callee in the CMappable TU, renamed for the reloc check only)
// 0x80006D94
void CGameControllerWatcher::LoadMappings(CUserController* controller, IButtonMapper* mapper) {
    CMappable::LoadMappings(controller, mapper);
}

// @rename 0x80006DB4 __dt__22CGameControllerWatcherFv
// @rename 0x80006E4C __sinit_CGameControllerWatcher_cpp
// MI thunks and weak inline emitted at the end of the TU
// @rename 0x80006E6C @16@OnButton__22CGameControllerWatcherFiif
// @rename 0x80006E74 @20@LoadMappings__22CGameControllerWatcherFP15CUserControllerP13IButtonMapper
// @rename 0x80006E7C fn_80006E7C__22CGameControllerWatcherFv
