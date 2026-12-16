// The CAIMessageRouter TU: .text 0x8008010C-0x8008027C, .data 0x80210D18-0x80210D80 (the
// "CAIMessageRouter" name, Task RTTI and __vt__16CAIMessageRouter).
// UNIT-NOTE: the provisional units CAIMessageRouter_2.cpp (this file, 0x8008010C-0x80080230),
// CAIMessageRouter_3.cpp (0x80080230, this TU's __sinit) and CAIMessageRouter_4.cpp
// (0x8008026C-0x8008027C, the weak inline Task slots 1, 2 and 4 emitted after the __sinit) are one
// TU; _3 and _4 #include this file. game/CAIMessageRouter.cpp (0x800193DC) is unrelated: it is the
// weak ~CAIMessageRouter and other inlines at the tail of the CGameSettings TU.
#include "game/CAIMessageRouter.h"

// TODO(header): rmt::Vector (radmath)
#include "radmath/radmath.hpp"
// end TODO(header)

// TODO(header): game timer (CGameSettings TU)
int fn_80018A7C();
// end TODO(header)

// TODO(header): tAIMoveableObject (pure3d/tAIMoveableObject.cpp, vtable 0x80210EF0); only the
// message handler slot (0x68) and the state fields are used here.
class tAIMoveableObject {
public:
    virtual void vf08();
#ifdef PORT
    virtual void port_dtor_slot_vf08(); // GCC's second destructor slot
#endif
    virtual void vf0C();
    virtual void vf10();
    virtual void vf14();
    virtual void vf18();
    virtual void vf1C();
    virtual void vf20();
    virtual void vf24();
    virtual void vf28();
    virtual void vf2C();
    virtual void vf30();
    virtual void vf34();
    virtual void vf38();
    virtual void vf3C();
    virtual void vf40();
    virtual void vf44();
    virtual void vf48();
    virtual void vf4C();
    virtual void vf50();
    virtual void vf54();
    virtual void vf58();
    virtual void vf5C();
    virtual void vf60();
    virtual void vf64();
    virtual bool HandleMessage(int state, AIMessage* message, int unk); // 0x68

    unsigned char m_pad4[0xA4];
    int m_state;         // 0xA8
    int m_nextState;     // 0xAC
    unsigned char m_padB0[0x4];
    bool m_stateChanged; // 0xB4
};
extern "C" void fn_80080564(tAIMoveableObject* object, int state); // SetState
// end TODO(header)

// Header-level statics seen in many game TUs (each TU has its own copy).
// TODO(header): unknown 8-byte type whose constructor sets its first word to -1
struct UnkHandle {
    UnkHandle() : m_id(-1) {}
    int m_id;   // 0x0
    int m_unk4; // 0x4
};
// end TODO(header)
static rmt::Vector s_unkVector0(0.0f, 1.0f, 0.0f);
static UnkHandle s_unkHandle;
static rmt::Vector s_unkVector1(0.0f, 0.0f, 0.0f);
static rmt::Vector s_unkVector2(0.0f, 0.0f, 0.0f);

// 0x8008010C
void CAIMessageRouter::OnEnter(FlowServer* server, int id, unsigned int oldState,
                               unsigned int newState, int userData) {
    if (oldState & 0x13F0) {
        return;
    }
}

// 0x80080114
void CAIMessageRouter::OnLeave(FlowServer* server, int id, unsigned int oldState,
                               unsigned int newState, int userData) {
    if (oldState & 0x13F0) {
        return;
    }
}

// 0x8008011C
void CAIMessageRouter::fn_8008011C(AIMessage* message) {
    tAIMoveableObject* target = message->m_target;
    fn_80018A7C();
    AIMessage* m = message;
    if (!target->HandleMessage(target->m_state, m, 0)) {
        target->HandleMessage(0, message, 0);
    }
    while (target->m_stateChanged) {
        AIMessage msg;
        msg.m_target = target;
        msg.m_unk4 = 0;
        msg.m_time = 0;
        msg.m_type = 0x80000002;
        target->HandleMessage(target->m_state, &msg, 0);
        fn_80080564(target, target->m_nextState);
        target->m_stateChanged = false;
        msg.m_type = 0x80000001;
        target->HandleMessage(target->m_state, &msg, 0);
    }
}

// 0x80080230

// (merged from game/CAIMessageRouter_3.cpp)
// @rename 0x80080230 __sinit_CAIMessageRouter_2_cpp
// (merged from game/CAIMessageRouter_4.cpp)
// @rename 0x8008026C OnUpdate__16CAIMessageRouterFP10FlowServeriUiUiUii
// @rename 0x80080270 OnUpdate2__16CAIMessageRouterFP10FlowServeriUiUiUiUii
// @rename 0x80080274 OnInput__16CAIMessageRouterFP10FlowServeriUiUii
