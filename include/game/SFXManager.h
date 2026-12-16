#ifndef GAME_SFXMANAGER_H
#define GAME_SFXMANAGER_H

// The SFXManager TU: .text 0x80062D34-0x8006355C (game/SFXManager.cpp, its __sinit in
// game/SFXManager_2.cpp and the MI thunks / weak inlines in game/SFXManager_3.cpp),
// .data 0x8020DD98-0x8020DE0C. The global instance is lbl_8026AD44.
#include "game/EventListener.h"

class FlowServer;

#include "game/Task.h"

class TireSFX;
class SkidMark;
class Horizon;
class ParticleEffects;
class ShadowRenderable;
struct tWorldObject;
namespace rmt {
class Vector;
}

// Owns the in-game special effects (skid marks, tyre effects, sky, splashes and the shadow
// renderer) and adds them to the player views while the game is running.
// vtable 0x8020DDC8, size 0x4C
class SFXManager : public Task, public EventListener {
public:
    SFXManager();
    virtual ~SFXManager();
    virtual void HandleEvent(int id, void* data, unsigned int userData);
    virtual void OnUpdate(FlowServer* server, int id, unsigned int elapsed, unsigned int frame,
                          unsigned int mask, int userData);
    virtual void OnUpdate2(FlowServer* server, int id, unsigned int x, unsigned int y,
                           unsigned int a, unsigned int b, int userData) {}
    virtual void OnEnter(FlowServer* server, int id, unsigned int oldState, unsigned int newState,
                         int userData);
    virtual bool OnInput(FlowServer* server, int id, unsigned int oldState, unsigned int newState,
                         int userData);
    virtual void OnLeave(FlowServer* server, int id, unsigned int oldState, unsigned int newState,
                         int userData);
    virtual const char* GetName() { return "SFX Manager"; }
    void Init();
    void OnHit(tWorldObject* object, const rmt::Vector& pos);

    // 0x0 Task vptr, 0x4 EventListener
    unsigned int m_elapsed;           // 0xC
    TireSFX* m_tireSFX;               // 0x10
    SkidMark* m_skidMarks;            // 0x14
    Horizon* m_horizon;               // 0x18
    ParticleEffects* m_particles;     // 0x1C
    int m_skidMarkHandles[2];         // 0x20 render handles, one per player view
    int m_tireSFXHandles[2];          // 0x28
    int m_horizonHandles[2];          // 0x30
    int m_particleHandles[2];         // 0x38
    ShadowRenderable* m_shadows;       // 0x40
    int m_shadowHandles[2];           // 0x44
};

#endif
