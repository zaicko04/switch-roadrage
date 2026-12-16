#ifndef GAME_CSOUNDWRAPPER_H
#define GAME_CSOUNDWRAPPER_H

// The CSoundWrapper TU: .text 0x8006CFDC-0x8006F370 (its __sinit is 0x8006E6D8; the MI thunks, the
// std::queue / deque instances and GetName follow it), .data 0x8020EC60-0x8020F158.
// The global instance is lbl_8026A0A0 (constructed by the globals TU, see PedestrianManager.cpp).
#include "game/LevelSound.h"
#include "game/EventListener.h"
#include "msl/queue"

class FlowServer;

#include "game/Task.h"

// TODO(header): rmt::Vector (radmath)
#include "radmath/radmath.hpp"
// end TODO(header)

#include "game/PlayList.h" // PlayList, PlayListFadeCallback, SoundClassCallback

#include "game/tWorldObjectCollisionSound.h" // CollisionSoundPlayer

// TODO(header): game/CCarEngineSoundRender.cpp still calls CollisionSoundPlayer::PlayPrimary by
// address; drop this once it calls the member.
extern "C" void fn_8006FAD0(CollisionSoundPlayer* self, unsigned long long uid, float volume,
                            const rmt::Vector* pos);
// end TODO(header)

extern "C" char* fn_800757E0(const char* str); // copies a string into a new[] buffer

// A queued LevelSound / PlayList load (size 0x1C).
struct SoundLoadRequest {
    enum { kLevelSound = 0, kPlayList = 1 };

    SoundLoadRequest(const char* name, LevelSound** levelSound, PlayList** playList,
                     SoundClassCallback* callback, int type)
        : m_unk4(-2), m_levelSound(levelSound), m_playList(playList), m_unk10(-1),
          m_callback(callback), m_type(type) {
        m_name = fn_800757E0(name);
    }
    ~SoundLoadRequest() {
        if (m_name)
            delete[] m_name;
    }

    char* m_name;                   // 0x0
    int m_unk4;                     // 0x4
    LevelSound** m_levelSound;      // 0x8
    PlayList** m_playList;      // 0xC
    int m_unk10;                    // 0x10
    SoundClassCallback* m_callback; // 0x14
    int m_type;                     // 0x18
};

// The game's sound front end: owns the GlobalSound / LevelSound instances and the music
// playlists, loads them one at a time through a request queue and plays the sounds the game
// events ask for. vtable 0x8020EFAC.
class CSoundWrapper : public Task,
                      public EventListener,
                      public GlobalSoundCallback,
                      public SoundClassCallback,
                      public PlayListFadeCallback,
                      public DynaStreamCallback {
public:
    CSoundWrapper();
    virtual ~CSoundWrapper();
    virtual void OnSoundClassLoaded();
    virtual void fn_slot0();
    virtual void OnFadeDone();
    virtual void OnStreamQueued(bool failed);
    virtual void OnStreamPlaying();
    virtual void OnStreamDone();
    virtual void HandleEvent(int id, void* data, unsigned int userData);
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
    virtual const char* GetName() { return "Sound Wrapper"; }

    void Init();
    void Shutdown();
    void Load(SoundLoadRequest* request);
    // Two forwarding levels: the original inlines four levels deep from OnInput, so
    // std::queue::push stays out of line (0x8006EA6C) there.
    void PushRequest(SoundLoadRequest* request) { m_requests.push(request); }
    void AddRequest(SoundLoadRequest* request) { PushRequest(request); }
    void Queue(SoundLoadRequest* request) {
        if (m_pending > 0)
            AddRequest(request);
        else
            Load(request);
        m_pending++;
    }
    void LoadPlayList(const char* name, PlayList** out);
    void LoadLevelSound(const char* name, LevelSound** out);
    void PlayPlayer(const char* name);
    void StopPlayer(const char* name);
    void SetPlayerPosition(const char* name, const radSoundVector& position);
    void SetPlayerVelocity(const char* name, const radSoundVector& velocity);
    void PlayObject(const char* name);
    void StopObject(const char* name);
    void SetObjectPosition(const char* name, const radSoundVector& position);
    void SetObjectVelocity(const char* name, const radSoundVector& velocity);
    void ResumeMusic();
    void PauseMusic();
    void GetLevelSound(LevelSound** out);
    void Pause(bool pause);

    // 0x0 Task, 0x4 EventListener, 0xC GlobalSoundCallback, 0x10 SoundClassCallback,
    // 0x14 PlayListFadeCallback, 0x18 DynaStreamCallback
    bool m_globalSoundRequested;               // 0x1C
    float m_unk20;                             // 0x20
    float m_unk24;                             // 0x24
    float m_unk28;                             // 0x28
    bool m_streamQueued;                       // 0x2C
    bool m_musicPlaying;                       // 0x2D
    int m_pending;                             // 0x30 loads in flight
    bool m_fadeDone;                           // 0x34
    GlobalSound* m_globalSound;                // 0x38
    CollisionSoundPlayer* m_collisionSounds;   // 0x3C
    std::queue<SoundLoadRequest*> m_requests;  // 0x40
    LevelSound* m_levelSound;                  // 0x5C
    PlayList* m_frontEndPlayList;          // 0x60
    PlayList* m_inGamePlayList;            // 0x64
    PlayList* m_playList;                  // 0x68 the active one
    bool m_musicWasPaused;                     // 0x6C
    bool m_pausedEngines;                      // 0x6D
    bool m_loading;                            // 0x6E
};

#endif
