#ifndef GAME_CCARENGINESOUNDRENDER_H
#define GAME_CCARENGINESOUNDRENDER_H

// The CCarEngineSoundRender TU: .text 0x8007760C-0x800786F0, .data 0x80210240-0x80210450.
#include "game/Task.h"
#include "game/CSoundWrapper.h" // Task, EventListener, GlobalSound, rmt::Vector
#include "game/CarSound.h"      // CarSound, CarSoundCallback

class UnkCarEngine;
struct SoundView;

// Feeds one car's engine state (rpm, throttle, gear, position, velocity) to its CarSound every
// frame and plays the car's collision sounds. vtable 0x802103B8, size 0x34.
class CCarEngineSoundRender : public Task,
                              public EventListener,
                              public CarSoundCallback,
                              public GlobalSoundCallback {
public:
    CCarEngineSoundRender(UnkCarEngine* car);
    virtual ~CCarEngineSoundRender();
    virtual void OnUpdate(FlowServer* server, int id, unsigned int elapsed, unsigned int frame,
                          unsigned int mask, int userData);
    virtual void OnUpdate2(FlowServer* server, int id, unsigned int x, unsigned int y,
                           unsigned int a, unsigned int b, int userData);
    virtual void OnEnter(FlowServer* server, int id, unsigned int oldState, unsigned int newState,
                         int userData);
    virtual bool OnInput(FlowServer* server, int id, unsigned int oldState, unsigned int newState,
                         int userData);
    virtual void OnLeave(FlowServer* server, int id, unsigned int oldState, unsigned int newState,
                         int userData);
    virtual void HandleEvent(int id, void* data, unsigned int userData);
    virtual void OnCarSoundLoaded();
    virtual void fn_slot0();

    void fn_80077818();
    void UpdateNormal(FlowServer* server, int id, unsigned int elapsed, unsigned int frame,
                      unsigned int mask, int userData); // 0x8007781C
    void UpdateMode4(FlowServer* server, int id, unsigned int elapsed, unsigned int frame,
                     unsigned int mask, int userData);  // 0x80077A2C
    void LoadCarSound();                                // 0x80078570
    void Pause(bool pause);                             // 0x80078600

    // 0x0 Task, 0x4 EventListener, 0xC CarSoundCallback, 0x10 GlobalSoundCallback
    bool m_loaded;            // 0x14 the CarSound has finished loading
    bool m_loading;           // 0x15
    bool m_unk16;             // 0x16
    bool m_paused;            // 0x17
    bool m_unk18;             // 0x18
    SoundView* m_view;        // 0x1C the player's view (players 0/1 only)
    UnkCarEngine* m_car;      // 0x20
    CarSound* m_sound;        // 0x24
    int m_playerIndex;        // 0x28
    int m_timer;              // 0x2C
    GlobalSound* m_globalSound; // 0x30
};

#endif
