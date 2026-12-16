// The LanguageSelectControllerWatcher TU: .text 0x800C8E14-0x800C9178, .data 0x8023A6A8-0x8023A800,
// .sdata 0x802A3CB8-0x802A3D00, .sdata2 0x802AB0F8-0x802AB108. No header statics, no __sinit.
// UNIT-NOTE: the provisional units CMappable_5.cpp (this file, 0x800C8E14, the constructor with
// the inline CMappable constructor) and the first part of LanguageSelectControllerWatcher.cpp
// (0x800C8F84-0x800C9178: the destructor, OnButton, LoadMappings, the MI thunks and the weak
// in-class fn_80006E7C) are this one TU. The rest of that provisional unit (0x800C9178-0x800C9730)
// is a separate TU, the text bible (src/game/TextBible.cpp).
#include "game/LanguageSelectControllerWatcher.h"
#include "game/LanguageSelect.h"

extern "C" LanguageSelect lbl_8027AD74;

static CMappableEntry s_languageSelectMapping[] = {
    { "A", 0 },
    { "DPadLeft", 1 },
    { "DPadRight", 2 },
    { "LeftStickX", 3 },
    { "Done", -1 },
};

// 0x800C8E14
LanguageSelectControllerWatcher::LanguageSelectControllerWatcher() {
    m_mapping = s_languageSelectMapping;
    for (int i = 0; i < 12; i++) {
        m_stickX[i] = 0.0f;
    }
}

// 0x800C8F84
LanguageSelectControllerWatcher::~LanguageSelectControllerWatcher() {}

// 0x800C9018
int LanguageSelectControllerWatcher::OnButton(int controllerId, int buttonId, float value) {
    switch (buttonId) {
    case 3:
        if (value > 0.5f && !(m_stickX[controllerId] >= 0.5f)) {
            lbl_8027AD74.Next();
        }
        if (value < -0.5f && !(m_stickX[controllerId] <= -0.5f)) {
            lbl_8027AD74.Previous();
        }
        m_stickX[controllerId] = value;
        break;
    case 2:
        if (value > 0.5f) {
            lbl_8027AD74.Next();
        }
        break;
    case 1:
        if (value > 0.5f) {
            lbl_8027AD74.Previous();
        }
        break;
    case 0:
        if (value > 0.5f) {
            lbl_8027AD74.Select();
        }
        break;
    }
    return 0;
}

// 0x800C9140
void LanguageSelectControllerWatcher::LoadMappings(CUserController* controller, IButtonMapper* mapper) {
    CMappable::LoadMappings(controller, mapper);
}

// (merged from game/LanguageSelectControllerWatcher.cpp)
// @rename 0x800C9160 @16@OnButton__31LanguageSelectControllerWatcherFiif
// @rename 0x800C9168 @20@LoadMappings__31LanguageSelectControllerWatcherFP15CUserControllerP13IButtonMapper
// @rename 0x800C9170 fn_80006E7C__31LanguageSelectControllerWatcherFv

// (merged from game/LanguageSelectControllerWatcher.cpp)
// @rename 0x800C8F84 __dt__31LanguageSelectControllerWatcherFv
// @rename 0x800C9018 OnButton__31LanguageSelectControllerWatcherFiif
// @rename 0x800C9140 LoadMappings__31LanguageSelectControllerWatcherFP15CUserControllerP13IButtonMapper
// @rename 0x800C9160 @16@OnButton__31LanguageSelectControllerWatcherFiif
// @rename 0x800C9168 @20@LoadMappings__31LanguageSelectControllerWatcherFP15CUserControllerP13IButtonMapper
// @rename 0x800C9170 fn_80006E7C__31LanguageSelectControllerWatcherFv
