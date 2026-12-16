// CMappable TU: .text 0x80006E84-0x80006FA8, .data 0x802031A0-0x80203270
// (CMapper and CMappable RTTI, then __vt__9CMappable).
#include "game/CMappable.h"

// 0x80006E84
void CMappable::fn_80006E84() {}

// 0x80006E88
void CMappable::fn_80006E88() {}

// 0x80006E8C
void CMappable::fn_80006E8C() {}

// 0x80006E90
void CMappable::LoadMappings(CUserController* controller, IButtonMapper* mapper) {
    mapper->Reset();
    CMapper* m = dynamic_cast<CMapper*>(mapper);
    if (m) {
        m->m_unk1A8 = fn_80006E7C();
    }
    if (m_mapping) {
        for (int i = 0; m_mapping[i].id != -1; i++) {
            controller->fn_80009328(m_mapping[i].name, m_mapping[i].id, mapper);
        }
    } else {
        for (int i = 0; i < 26; i++) {
            mapper->AddMapping(i, i);
        }
    }
}

// @rename 0x80006FA0 @20@LoadMappings__9CMappableFP15CUserControllerP13IButtonMapper
