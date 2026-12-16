#ifndef GAME_CNISPLAYER_H
#define GAME_CNISPLAYER_H

// The CNisPlayer TU: .text 0x8004CD18-0x8004D8E0 (it also covers game/CNisPlayer_2.cpp, the
// thunks 0x8004D890-0x8004D8D8), .data 0x8020B420-0x8020B8C8.
// Plays one NIS (with its dialogue stream) through the NIS manager: waits for a delay, loads the
// NIS file, starts the dialogue stream, then plays the NIS; fires event 0x3F when it starts and
// 0x40 once both the NIS and the stream have finished.

#include "game/Task.h"
#include "game/CNisManager.h"

#include "radcore/radcementlibrary.h" // IRadCementLibrary
extern "C" void fn_801DA9AC(IRadCementLibrary** library, const char* fileName, int cacheSize, int unk1, int unk2);

#include "game/EventListener.h"
extern "C" EventManager lbl_80269D84;

#include "game/LevelSound.h" // LevelSound (the dialogue stream), DynaStreamCallback

// TODO(header): the sound wrapper (game/CSoundWrapper.h)
extern "C" unsigned char lbl_8026A0A0[]; // sound wrapper
extern "C" void fn_8006E384(void* soundWrapper, LevelSound** stream); // CSoundWrapper::GetLevelSound
// end TODO(header)

// TODO(header): misc
int fn_80018A7C(); // see game/CGameSettings.h
extern "C" void fn_800FF944(unsigned int seed); // srand
extern "C" int fn_800FF94C();                   // rand
extern "C" char* strcpy(char* dst, const char* src);
extern "C" int sprintf(char* dst, const char* format, ...);
// end TODO(header)

// NIS sets (m_type)
enum {
    kNisSetCharacter = 1, // index into the character NIS tables
    kNisSetBurns = 2      // rating (1-9) and Burns (12-21, 23) scenes
};

// NIS player states (m_state)
enum {
    kNisPlayerIdle = 0,
    kNisPlayerWaiting = 1, // waiting m_delay ms before loading
    kNisPlayerLoading = 2,
    kNisPlayerPlaying = 3,
    kNisPlayerDone = 4
};

// vtable 0x8020B7FC: { OnNisLoaded } + INisPlayCallback part + DynaStreamCallback part + Task
// part, then the relisted overrides. size 0x2C
class CNisPlayer : public INisLoadAsyncCallback, public INisPlayCallback, public DynaStreamCallback, public Task {
public:
    CNisPlayer();                                       // 0x8004CD18
    virtual ~CNisPlayer();                              // 0x8004CD98
    void Init();                                        // 0x8004CE60
    void SetDelay(unsigned int delay);                  // 0x8004CE64
    void Play(int index, bool unkA4);                   // 0x8004CE6C
    void Play(int index, int left, int top, int right, int bottom, bool unkA4); // 0x8004CEFC
    void PlayRandom(int min, int max, int left, int top, int right, int bottom, bool unkA4); // 0x8004CF98
    void Reset();                                       // 0x8004D060
    virtual void OnNisLoaded();                         // 0x8004D0F8
    virtual void OnNisDone();                           // 0x8004D1C0
    virtual void OnStreamQueued(bool failed);           // 0x8004D224
    virtual void OnStreamPlaying();                     // 0x8004D354
    virtual void OnStreamDone();                        // 0x8004D358
    virtual void OnUpdate(FlowServer* server, int id, unsigned int elapsedMs, unsigned int y, unsigned int mask, int userData); // 0x8004D39C
    virtual void OnUpdate2(FlowServer* server, int id, unsigned int x, unsigned int y, unsigned int a, unsigned int b, int userData);                         // 0x8004D44C
    virtual void OnEnter(FlowServer* server, int id, unsigned int oldState, unsigned int newState, int userData);                         // 0x8004D450
    virtual bool OnInput(FlowServer* server, int id, unsigned int newState, unsigned int oldState, int userData); // 0x8004D454
    virtual void OnLeave(FlowServer* server, int id, unsigned int newState, unsigned int oldState, int userData); // 0x8004D4C8
    void GetFileName(char* out);                        // 0x8004D524
    void GetStreamName(char* out);                      // 0x8004D6C4

    // 0x0 INisLoadAsyncCallback vptr, 0x4 INisPlayCallback vptr, 0x8 DynaStreamCallback vptr,
    // 0xC Task vptr
    int m_state;                  // 0x10
    bool m_nisDone;               // 0x14
    bool m_streamDone;            // 0x15
    int m_type;                   // 0x18
    int m_index;                  // 0x1C
    unsigned int m_timer;         // 0x20
    unsigned int m_delay;         // 0x24 (ms)
    IRadCementLibrary* m_library; // 0x28 (nis.rcf)
};

#endif
