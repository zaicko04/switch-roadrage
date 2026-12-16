#ifndef GAME_CUSERCONTROLLER_H
#define GAME_CUSERCONTROLLER_H

#include "game/IButtonedObject.h"
#include "game/EventListener.h"
#include "msl/vector"

#include "radcore/ref.hpp"        // IRefCount, ref<T>
#include "radcore/radcontroller.h" // IRadController, IRadControllerInputPoint/OutputPoint

class CMapper;
class CMappable;
class IButtonMapper;
class CUserInputButton;
class HapticRender;


// Per-player game controller: owns the input buttons of one physical controller, the
// button mappers feeding CMappable targets and the force-feedback (HapticRender).
// size 0x38
class CUserController : public IButtonedObject, public EventListener {
public:
    CUserController(int index);
    virtual ~CUserController();
    virtual void SetController(IRadController* controller); // 0x20
    virtual void Init();                                     // 0x24
    virtual void ReleaseController();                        // 0x28
    virtual void fn_8000731C(int unk);                       // 0x2C
    virtual void fn_8000739C(int unk);                       // 0x30
    virtual void HandleEvent(int id, void* data, unsigned int userData); // 0x34
    virtual bool Poll();                                     // 0x38
    virtual void Update(float dt);                           // 0x3C
    virtual void ForceUpdate();                              // 0x40
    virtual bool AddMapping(const char* name, int to, IButtonMapper* mapper); // 0x44
    virtual int FindButton(const char* name);                // 0x48
    virtual void EnableHaptics(bool enable);                 // 0x4C
    virtual bool HapticsEnabled();                           // 0x50
    virtual int OnButton(int controllerId, int buttonId, float value);

    void fn_8000741C(int mask);
    void Pause();
    void Resume();
    void SetConnected(bool connected);
    void RegisterEvents(int index);
    void AddMapper(CMappable* target);
    void LoadMappings();
    void RemoveMapper(CMappable* target);

    ref<IRadController> GetController() { return m_controller; }

    // 0x00 IButtonedObject vptr, 0x04 EventListener
    int m_unkC;                                  // 0x0C
    std::vector<CUserInputButton*> m_buttons;    // 0x10
    ref<IRadController> m_controller;            // 0x1C
    CMapper* m_mappers;                          // 0x20
    int m_index;                                 // 0x24
    bool m_unk28;                                // 0x28
    HapticRender* m_haptic;                      // 0x2C
    unsigned int m_numInputs;                    // 0x30
    bool m_paused;                               // 0x34
    bool m_pauseChanged;                         // 0x35
};

#endif
