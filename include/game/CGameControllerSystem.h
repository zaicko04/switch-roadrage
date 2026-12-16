#ifndef GAME_CGAMECONTROLLERSYSTEM_H
#define GAME_CGAMECONTROLLERSYSTEM_H

#include "msl/vector"
#include "game/EventListener.h"

#include "radcore/ref.hpp"
#include "radcore/radcontroller.h" // IRadController, IRadControllerSystem, radControllerSystemGet

#include "game/Task.h"

// TODO(header): CUserController
class CUserController {
public:
    CUserController(unsigned int index); // 0x80007454
    virtual void vf0x08();
#ifndef PORT // CodeWarrior's embedded secondary vtable groups (not in GCC's layout)
    virtual void vf0x0c();
    virtual void vf0x10();
    virtual void vf0x14();
    virtual void vf0x18();
#endif
    virtual void vf0x1c();
#ifdef PORT
    virtual void port_dtor_slot_vf0x1c(); // GCC's second destructor slot
#endif
    virtual void vf0x20(IRadController* controller);
    virtual void vf0x24();
    virtual void vf0x28();
    virtual void vf0x2c();
    virtual void vf0x30();
    virtual void vf0x34();
    virtual bool vf0x38();
    virtual void vf0x3c(float dt);
    virtual void vf0x40();
    virtual void vf0x44();
    virtual void vf0x48();
    virtual void vf0x4c(int x);
    virtual int vf0x50();

    ref<IRadController> GetController() { return m_controller; }

    unsigned char m_pad4[0x18];      // 0x4
    IRadController* m_controller;    // 0x1c
    unsigned char m_pad20[0x14];     // 0x20
    unsigned char m_unk34;           // 0x34
};

class CGameControllerSystem : public Task, public EventListener, public IRadControllerConnectionChangeCallback {
public:
    CGameControllerSystem();
    virtual ~CGameControllerSystem();

    void fn_80005AA0();
    virtual void OnUpdate(FlowServer* server, int id, unsigned int elapsedMs, unsigned int y, unsigned int state, int userData);
    virtual void OnUpdate2(FlowServer* server, int id, unsigned int x, unsigned int y, unsigned int a, unsigned int b, int userData) {}
    virtual void OnEnter(FlowServer* server, int id, unsigned int oldState, unsigned int newState, int userData);
    void fn_80005E50(unsigned int index);
    virtual bool OnInput(FlowServer* server, int id, unsigned int oldState, unsigned int newState, int userData) { return true; }
    virtual void OnLeave(FlowServer* server, int id, unsigned int oldState, unsigned int newState, int userData);
    virtual const char* GetName() { return "Game Controller System"; }
    virtual void HandleEvent(int id, void* data, unsigned int userData);
    void fn_80005F68(unsigned int index, int x);
    void fn_80005FA8(unsigned int index, void* mapper);
    void fn_80005FF0(unsigned int index, void* mapper);
    int fn_80006038();
    virtual void OnControllerConnectionStatusChange(IRadController* pController);
    void fn_8000610C();
    void fn_800063F0(int x);
    void fn_80006464(int index, int x);
    int fn_800064B8(int index);
    void fn_800064FC(unsigned int index, int x);
    int fn_80006548(unsigned int index);

    unsigned int m_unk10;                            // 0x10
    ref<IRadControllerSystem> m_controllerSystem;   // 0x14
    unsigned int m_unk18;                            // 0x18
    std::vector<CUserController*> m_controllers;     // 0x1c
    unsigned int m_unk28;                            // 0x28
    unsigned int m_unk2c;                            // 0x2c
    unsigned int m_unk30;                            // 0x30
    unsigned int m_unk34;                            // 0x34
    unsigned int m_idleTime;                         // 0x38
    unsigned int m_idleTimeout;                      // 0x3c
    bool m_idle;                                     // 0x40
    int m_numConnected;                              // 0x44
};

#endif
