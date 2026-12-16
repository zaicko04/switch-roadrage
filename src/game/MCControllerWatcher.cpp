// The MCControllerWatcher TU: .text 0x800C6BFC-0x800C6E3C, .data 0x80217CF0-0x80217E30
// (mapping table, name, vtable + RTTI), .sdata 0x802A3BB8-0x802A3BC8 (button names).
// UNIT-NOTE: the provisional units CMappable_4.cpp (this file, 0x800C6BFC, the constructor with
// the inline CMappable constructor) and MCControllerWatcher.cpp (0x800C6D14-0x800C6E3C: the
// destructor, OnButton, LoadMappings, the MI thunks and the weak in-class inline) are this one
// TU; MCControllerWatcher.cpp includes this file.
#include "game/MCControllerWatcher.h"
#include "game/BootCheck.h"

extern "C" BootCheck lbl_8027AD34;

// @data 0x80203194 __vt__15IButtonedObject
// @data 0x80203188 __vt__17IControllerLoader

// @data 0x80217CF0 s_mcMapping
static CMappableEntry s_mcMapping[] = {
    { "A", 0 },
    { "B", 1 },
    { "Done", -1 },
};

// 0x800C6BFC
MCControllerWatcher::MCControllerWatcher() {
    m_mapping = s_mcMapping;
}

// 0x800C6D14
MCControllerWatcher::~MCControllerWatcher() {}

// 0x800C6DA8
int MCControllerWatcher::OnButton(int controllerId, int buttonId, float value) {
    if (value > 0.5f) {
        if (buttonId == 0) {
            lbl_8027AD34.fn_800C6AB8();
        } else if (buttonId == 1) {
            lbl_8027AD34.fn_800C6AB4();
        }
    }
    return 0;
}

// 0x800C6E00
void MCControllerWatcher::LoadMappings(CUserController* controller, IButtonMapper* mapper) {
    CMappable::LoadMappings(controller, mapper);
}

// @rename 0x800C6E20 @16@OnButton__19MCControllerWatcherFiif
// @rename 0x800C6E28 @20@LoadMappings__19MCControllerWatcherFP15CUserControllerP13IButtonMapper
// @rename 0x800C6E30 fn_80006E7C__19MCControllerWatcherFv

// (merged from game/MCControllerWatcher.cpp)
// @rename 0x800C6D14 __dt__19MCControllerWatcherFv
// @rename 0x800C6DA8 OnButton__19MCControllerWatcherFiif
// @rename 0x800C6E00 LoadMappings__19MCControllerWatcherFP15CUserControllerP13IButtonMapper
// @rename 0x800C6E20 @16@OnButton__19MCControllerWatcherFiif
// @rename 0x800C6E28 @20@LoadMappings__19MCControllerWatcherFP15CUserControllerP13IButtonMapper
// @rename 0x800C6E30 fn_80006E7C__19MCControllerWatcherFv
// @rename 0x800C6AB4 fn_800C6AB4__9BootCheckFv
// @rename 0x800C6AB8 fn_800C6AB8__9BootCheckFv
