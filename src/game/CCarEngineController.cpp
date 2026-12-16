// The CCarEngineController TU: .text 0x80076E80-0x8007760C, .data 0x8020FFE0-0x80210240
// (button-name strings, the two mapping tables, the OnButton jump table, RTTI, the vtable),
// .sdata 0x802A2518-0x802A2570, .sdata2 0x802AA478-0x802AA4A8. No header statics, no __sinit.
#include "game/CCarEngineController.h"
#include "game/EventListener.h"

// TODO(header): UnkCarEngine (the car class implemented in game/unk_800757E0.cpp,
// 0x800757E0-0x80076E80; no RTTI). Only the fields used here.
class UnkCarEngine {
public:
    void ClearUnkF5() {
        m_unkF5 = 0;
        m_unkF8 = 0.0f;
    }

    unsigned char m_pad0[0x34];
    int m_unk34;            // 0x34
    unsigned char m_pad38[0xD4 - 0x38];
    float m_unkD4;          // 0xD4
    unsigned char m_padD8[0xEC - 0xD8];
    float m_unkEC;          // 0xEC
    unsigned char m_padF0[0xF5 - 0xF0];
    unsigned char m_unkF5;  // 0xF5
    unsigned char m_padF6[2];
    float m_unkF8;          // 0xF8
    unsigned char m_padFC[4];
    float m_unk100;         // 0x100
};
// end TODO(header)

struct UnkPlayerInfo {
    unsigned char m_pad0[0x114];
    int m_controllerIndex; // 0x114
};

extern "C" void fn_80075D68(UnkCarEngine* self, int on);
extern "C" void fn_80076298(UnkCarEngine* self);
extern "C" void fn_80076A88(UnkCarEngine* self, bool on);
extern "C" void fn_80076C9C(UnkCarEngine* self);
extern "C" void fn_80076CB0(UnkCarEngine* self);
extern "C" void fn_80076CD0(UnkCarEngine* self);
extern "C" void fn_80076CE8(UnkCarEngine* self);
extern "C" UnkPlayerInfo* fn_80076E3C(UnkCarEngine* self);

// TODO(header): CGameControllerSystem (include/game/CGameControllerSystem.h has its own
// CUserController stand-in that clashes with CMappable.h's)
class CGameControllerSystem {
public:
    void fn_800063F0(int x);

    unsigned char m_pad0[0x50]; // real size not needed here; keeps it out of .sbss addressing
};
// end TODO(header)
extern "C" CGameControllerSystem lbl_8026A11C;

// TODO(header): TripManager (lbl_8026A434)
struct UnkTripManager {
    unsigned char m_pad0[0x18];
    int m_unk18; // 0x18
};
// end TODO(header)
extern "C" UnkTripManager lbl_8026A434;
extern "C" EventManager lbl_80269D84;

inline float Fabs(float f) {
    int i = *(int*)&f & 0x7FFFFFFF;
    return *(float*)&i;
}

inline bool Epsilon(float v, float c, float e) {
    bool r = v >= -e + c && v <= c + e;
    return r;
}

// The two button layouts (selected by fn_80006E84).
// @data 0x80210034 s_engineMappings
static CMappableEntry s_engineMappings[2][13] = {
    {
        { "LeftStickX", 0 },
        { "RightStickY", 3 },
        { "DPadLeft", 1 },
        { "DPadRight", 2 },
        { "A", 4 },
        { "B", 10 },
        { "X", 5 },
        { "Y", 10 },
        { "TriggerL", 12 },
        { "TriggerR", 6 },
        { "Menu", 9 },
        { "TriggerZ", 8 },
        { "Done", -1 },
    },
    {
        { "LeftStickX", 0 },
        { "RightStickY", 3 },
        { "DPadLeft", 1 },
        { "DPadRight", 2 },
        { "A", 10 },
        { "B", 12 },
        { "X", 5 },
        { "Y", 6 },
        { "TriggerL", 10 },
        { "TriggerR", 4 },
        { "Menu", 9 },
        { "TriggerZ", 8 },
        { "Done", -1 },
    },
};

// 0x80076E80
CCarEngineController::CCarEngineController(UnkCarEngine* engine) : m_engine(0) {
    m_engine = engine;
    m_mapping = s_engineMappings[0];
}

// 0x80076FB0
void CCarEngineController::fn_80006E84(int mappingIndex) {
    if (mappingIndex < 2) {
        m_mapping = s_engineMappings[mappingIndex];
    }
}

// 0x80076FD0
CCarEngineController::~CCarEngineController() {}

// 0x80077064
// NONMATCHING: code identical; frame 0x20 smaller: the first inlined Fabs temporaries sit at
// 0x38/0x3C instead of 0x5C/0x60 (the target has 0x28 bytes of inline locals between the first and
// second Fabs, i.e. from the first two Epsilon calls; the second Fabs and everything below match)
int CCarEngineController::OnButton(int controllerId, int buttonId, float value) {
    if (m_engine == 0) {
        return 1;
    }
    float deadZone = 0.09f;
    m_buttons[buttonId] = (Fabs(value) > deadZone) ? true : false;
    if (buttonId == 1 || buttonId == 2) {
        if (!Epsilon(value, 0.0f, deadZone)) {
            if (buttonId == 0) {
            } else if (buttonId == 1) {
                value = -1.0f;
            } else {
                value = 1.0f;
            }
            m_engine->m_unk34 = 1;
            fn_80076C9C(m_engine);
            m_engine->m_unk100 = -value;
        } else if (!m_buttons[1] && !m_buttons[2]) {
            fn_80076C9C(m_engine);
        }
        return 0;
    }
    switch (buttonId) {
    case 3:
        if (value > 0.68f) {
            value = 1.0f;
        }
        if (Epsilon(value, 0.0f, deadZone)) {
            if (!m_buttons[4]) {
                fn_80076CB0(m_engine);
            }
            if (!m_buttons[5]) {
                fn_80076CD0(m_engine);
            }
        } else if (value > 0.0f) {
            if (!m_buttons[5]) {
                fn_80076CD0(m_engine);
            }
            m_engine->m_unkD4 = value;
        } else {
            if (!m_buttons[4]) {
                fn_80076CB0(m_engine);
            }
            m_engine->m_unkEC = Fabs(value);
        }
        break;
    case 0:
        if (!m_buttons[1] && !m_buttons[2]) {
            m_engine->m_unk34 = 0;
            fn_80076C9C(m_engine);
            if (value > 0.25) {
                value = 1.0f;
            }
            if (value < -0.25) {
                value = -1.0f;
            }
            m_engine->m_unk100 = -value;
        }
        break;
    case 4:
        if (Epsilon(value, 0.0f, deadZone)) {
            if (!m_buttons[3]) {
                fn_80076CB0(m_engine);
            }
        } else {
            m_engine->m_unkD4 = 1.0f;
        }
        break;
    case 5:
        if (Epsilon(value, 0.0f, deadZone)) {
            fn_80076CD0(m_engine);
        } else {
            m_engine->m_unkEC = value;
        }
        break;
    case 6:
        if (value > deadZone) {
            if (lbl_8026A434.m_unk18 != 4) {
                fn_80076A88(m_engine, true);
            }
        } else {
            fn_80076A88(m_engine, false);
        }
        break;
    case 7:
        if (value > deadZone) {
            fn_80076298(m_engine);
        }
        break;
    case 8:
        if (value > 0.7f) {
            fn_80075D68(m_engine, 1);
        }
        break;
    case 9:
        if (value > deadZone) {
            fn_8007755C();
        }
        break;
    case 10:
        if (Epsilon(value, 0.0f, deadZone)) {
            m_engine->ClearUnkF5();
        } else {
            fn_80076CE8(m_engine);
        }
        break;
    case 11:
        if (Epsilon(value, 0.0f, deadZone)) {
            if (!m_buttons[4]) {
                fn_80076CB0(m_engine);
            }
            if (!m_buttons[10]) {
                m_engine->ClearUnkF5();
            }
        } else {
            m_engine->m_unkD4 = 1.0f;
            fn_80076CE8(m_engine);
        }
        break;
    case 12:
        if (m_buttons[12]) {
            lbl_80269D84.TriggerEvent(0x37, (void*)controllerId);
        } else {
            lbl_80269D84.TriggerEvent(0x38, (void*)controllerId);
        }
        break;
    }
    return 0;
}

// 0x80077538
void CCarEngineController::fn_80006E88() {
    fn_8007755C();
}

// 0x80077558
void CCarEngineController::fn_80006E8C() {}

// 0x8007755C
void CCarEngineController::fn_8007755C() {
    int index = fn_80076E3C(m_engine)->m_controllerIndex;
    lbl_8026A11C.fn_800063F0(index);
}

// 0x80077590
void CCarEngineController::LoadMappings(CUserController* controller, IButtonMapper* mapper) {
    mapper->Reset();
    CMappable::LoadMappings(controller, mapper);
}

// @rename 0x800775F4 @16@OnButton__20CCarEngineControllerFiif
// @rename 0x800775FC @20@LoadMappings__20CCarEngineControllerFP15CUserControllerP13IButtonMapper
// @rename 0x80077604 fn_80006E7C__20CCarEngineControllerFv
