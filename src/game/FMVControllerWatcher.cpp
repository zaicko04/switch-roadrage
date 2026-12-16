// The FMVControllerWatcher TU: .text 0x8004ED28-0x8004EF4C, .data 0x8020BDD0-0x8020BEF0,
// .sdata 0x802A1850-0x802A18A0.
// UNIT-NOTE: the provisional units CMappable_3.cpp (0x8004ED28, the constructor with the inline
// CMappable constructor) and FMVControllerWatcher.cpp (0x8004EE40-0x8004EF4C: the destructor,
// OnButton, LoadMappings, the MI thunks and the weak in-class inline) are this one
// TU (merged into this file).
#include "game/FMVControllerWatcher.h"
#include "game/FMVPlayer.h"

// @data 0x8020BDD0 s_fmvMapping
static CMappableEntry s_fmvMapping[] = {
    { "Menu", 1 },
    { "B", 0 },
    { "Done", -1 },
};

// 0x8004ED28
FMVControllerWatcher::FMVControllerWatcher() {
    m_mapping = s_fmvMapping;
}

// 0x8004EE40
FMVControllerWatcher::~FMVControllerWatcher() {}

// 0x8004EED4
int FMVControllerWatcher::OnButton(int controllerId, int buttonId, float value) {
    if (value > 0.5f && (unsigned int)buttonId <= 1) {
        lbl_8026ADCC.Skip();
    }
    return 0;
}

// 0x8004EF14
void FMVControllerWatcher::LoadMappings(CUserController* controller, IButtonMapper* mapper) {
    CMappable::LoadMappings(controller, mapper);
}

// (merged from game/FMVControllerWatcher.cpp)
// @rename 0x8004EE40 __dt__20FMVControllerWatcherFv
// @rename 0x8004EED4 OnButton__20FMVControllerWatcherFiif
// @rename 0x8004EF14 LoadMappings__20FMVControllerWatcherFP15CUserControllerP13IButtonMapper
// @rename 0x8004EF34 @16@OnButton__20FMVControllerWatcherFiif
// @rename 0x8004EF3C @20@LoadMappings__20FMVControllerWatcherFP15CUserControllerP13IButtonMapper
// @rename 0x8004EF44 fn_80006E7C__20FMVControllerWatcherFv
