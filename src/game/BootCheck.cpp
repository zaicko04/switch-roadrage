// The BootCheck TU: .text 0x800C69AC-0x800C6BFC, .data 0x80217C7C-0x80217CBB (vtable, "Boot
// Check"), .sbss 0x802A93B8 (s_unkHandle), .bss 0x8027D2A8 (header-level vectors).
#include "game/BootCheck.h"
#include "game/GameLoopInfo.h"
#include "radmath/radmath.hpp"

extern "C" GameLoop lbl_80269D14;

// Header-level statics seen in many game TUs (each TU has its own copy).
// TODO(header): unknown 8-byte type whose constructor sets its first word to -1
struct UnkHandle {
    UnkHandle() : m_id(-1) {}
    int m_id;   // 0x0
    int m_unk4; // 0x4
};
// end TODO(header)
static rmt::Vector s_unkVector0(0.0f, 1.0f, 0.0f);
// @data 0x802A93B8 s_unkHandle
static UnkHandle s_unkHandle;
static rmt::Vector s_unkVector1(0.0f, 0.0f, 0.0f);
static rmt::Vector s_unkVector2(0.0f, 0.0f, 0.0f);

// @data 0x80217B5C __vt__33CMemoryCardInitializationCallback

// 0x800C69AC
BootCheck::BootCheck()
    : m_unk8(0), m_unkC(0), m_unk20(0), m_unk24(0), m_unk28(true), m_unk29(false),
      m_selecting(false), m_unk2B(false), m_unk2C(false), m_unk2E(1), m_card(0) {
}

// 0x800C6A10
BootCheck::~BootCheck() {
}

// 0x800C6A74
void BootCheck::OnUpdate(FlowServer* server, int id, unsigned int x, unsigned int y,
                         unsigned int mask, int userData) {
    lbl_80269D14.ResetState(0x2000, false);
}

// 0x800C6AA4
void BootCheck::OnEnter(FlowServer* server, int id, unsigned int oldState, unsigned int newState,
                        int userData) {
}

// 0x800C6AA8
bool BootCheck::OnInput(FlowServer* server, int id, unsigned int oldState, unsigned int newState,
                        int userData) {
    return true;
}

// 0x800C6AB0
void BootCheck::OnLeave(FlowServer* server, int id, unsigned int oldState, unsigned int newState,
                        int userData) {
}

// 0x800C6AB4
void BootCheck::fn_800C6AB4() {
}

// 0x800C6AB8
void BootCheck::fn_800C6AB8() {
    m_unk29 = true;
}

// 0x800C6AC4
void BootCheck::OnMemoryCardInitialization(int result) {
    bool noCard = false;
    if (result == 0) {
        if (!m_card->CanSave(&noCard)) {
            m_selecting = false;
            m_unk2C = true;
            m_unk28 = false;
        }
        m_unk2B = true;
    } else if (result == 3 || result == 4) {
        m_selecting = false;
        m_unk2C = true;
        m_unk29 = false;
        m_unk28 = false;
        m_unk2B = true;
    } else {
        m_unk2B = false;
    }
    if (m_selecting) {
        if (!m_card->SelectNextCard(
                (CMemoryCardSelectCardCallback*)(CMemoryCardInitializationCallback*)this)) {
            m_selecting = false;
            m_unk2C = true;
            m_unk29 = true;
        }
        m_unk2E = 2;
    }
}

// 0x800C6BA8
// (__sinit_BootCheck_cpp: the header-level statics above)

// @rename 0x800C6BE4 @4@OnMemoryCardInitialization__9BootCheckFi
// @rename 0x800C6BEC OnUpdate2__9BootCheckFP10FlowServeriUiUiUiUii
// @rename 0x800C6BF0 GetName__9BootCheckFv

// (merged from game/BootCheck_3.cpp)
// @rename 0x800C6BE4 @4@OnMemoryCardInitialization__9BootCheckFi
// @rename 0x800C6BEC OnUpdate2__9BootCheckFP10FlowServeriUiUiUiUii
// @rename 0x800C6BF0 GetName__9BootCheckFv
// @rename 0x800C6AC4 OnMemoryCardInitialization__9BootCheckFi
