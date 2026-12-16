#ifndef GAME_BOOTCHECK_H
#define GAME_BOOTCHECK_H

#include "game/Task.h"
#include "game/CMemoryCard.h"

// TODO(header): CMemoryCardInitializationCallback (vtable 0x80217B5C, emitted in the
// CMemoryCardManager TU: { RTTI, 0, pure slot })
#ifndef GAME_CMEMORYCARDINITIALIZATIONCALLBACK_DECLARED
#define GAME_CMEMORYCARDINITIALIZATIONCALLBACK_DECLARED
class CMemoryCardInitializationCallback {
public:
    virtual void OnMemoryCardInitialization(int result) = 0;
};
#endif
// end TODO(header)

// The boot-time memory card check task ("Boot Check"). The global instance is lbl_8027AD34
// (PedestrianManager TU). The MCControllerWatcher calls fn_800C6AB4 / fn_800C6AB8 on it.
// vtable __vt__9BootCheck 0x80217C7C. size 0x34
class BootCheck : public Task, public CMemoryCardInitializationCallback {
public:
    BootCheck();
    virtual ~BootCheck();
    virtual void OnUpdate(FlowServer* server, int id, unsigned int x, unsigned int y,
                          unsigned int mask, int userData);
    virtual void OnUpdate2(FlowServer* server, int id, unsigned int x, unsigned int y,
                           unsigned int a, unsigned int b, int userData) {}
    virtual void OnEnter(FlowServer* server, int id, unsigned int oldState, unsigned int newState,
                         int userData);
    virtual bool OnInput(FlowServer* server, int id, unsigned int oldState, unsigned int newState,
                         int userData);
    virtual void OnLeave(FlowServer* server, int id, unsigned int oldState, unsigned int newState,
                         int userData);
    virtual const char* GetName() { return "Boot Check"; }
    virtual void OnMemoryCardInitialization(int result);

    void fn_800C6AB4();
    void fn_800C6AB8();

    // 0x0 Task vptr, 0x4 CMemoryCardInitializationCallback vptr
    int m_unk8;            // 0x8
    int m_unkC;            // 0xC
    int m_unk10;           // 0x10
    int m_unk14;           // 0x14
    int m_unk18;           // 0x18
    int m_unk1C;           // 0x1C
    int m_unk20;           // 0x20
    int m_unk24;           // 0x24
    bool m_unk28;          // 0x28
    bool m_unk29;          // 0x29
    bool m_selecting;      // 0x2A
    bool m_unk2B;          // 0x2B
    bool m_unk2C;          // 0x2C
    short m_unk2E;         // 0x2E
    CMemoryCard* m_card;   // 0x30
};

#endif
