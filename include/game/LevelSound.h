#ifndef GAME_LEVELSOUND_H
#define GAME_LEVELSOUND_H

// LevelSound: the per-level sound front end (script name space, dialogue / music stream player,
// cement libraries). Real TU: game/LevelSound.cpp .text 0x80065518-0x80066D24 (the GlobalSound
// TU precedes it in the same provisional unit), .data 0x8020E0E8-0x8020E2B8,
// .sdata 0x802A1F18-0x802A1F60, .sdata2 0x802AA2F0-0x802AA2F8.
#include "game/GlobalSound.h"

// TODO(header): LevelSoundCallback (only LevelSound uses it)
class LevelSoundCallback {
public:
    virtual void OnLevelSoundLoaded() = 0; // 0x8
};
// end TODO(header)

// Dialogue stream notifications (LevelSound::QueueStream; CNisPlayer implements it).
class DynaStreamCallback {
public:
    virtual void OnStreamQueued(bool failed) = 0; // 0x8
    virtual void OnStreamPlaying() = 0;           // 0xC
    virtual void OnStreamDone() = 0;              // 0x10
};

// TODO(header): radcore sound objects looked up by name (players / emitters). Only the slots
// LevelSound uses are named.
class IRadSoundObject : public IRefCount {
public:
    virtual void vf10() = 0;
    virtual void vf14() = 0;
    virtual void vf18() = 0;
    virtual void vf1C() = 0;
    virtual void vf20() = 0;
    virtual void vf24() = 0;
    virtual void Play() = 0; // 0x28
    virtual void Stop() = 0; // 0x2C
    virtual void vf30() = 0;
    virtual void vf34() = 0;
    virtual void SetPosition(radSoundVector v) = 0; // 0x38
    virtual void SetVelocity(radSoundVector v) = 0; // 0x3C
    virtual void vf40() = 0;
    virtual void vf44() = 0;
    virtual void vf48() = 0;
    virtual void vf4C() = 0;
    virtual void vf50() = 0;
    virtual void SetClass(const char* name) = 0; // 0x54
    virtual void vf58() = 0;
    virtual void SetEventCallback(radSoundEventFn fn, void* userData) = 0; // 0x5C
    virtual void ClearEventCallback(radSoundEventFn fn) = 0;               // 0x60
    virtual void vf64() = 0;
    virtual void SetSource(void* source) = 0; // 0x68
};
// end TODO(header)

class DialogQueue; // game/DialogQueue.h

// Size 0x70. Singleton: lbl_802A9030.
class LevelSound : public GlobalSoundCallback,
                   public IRadSoundHalLoadQueueCallback,
                   public DynaStreamCallback {
public:
    LevelSound(const char* name, LevelSoundCallback* callback, radMemoryAllocator allocator);
    virtual ~LevelSound();
    virtual void AddRef();
    virtual void Release();
    virtual void OnStreamQueued(bool failed);
    virtual void OnStreamPlaying();
    virtual void OnStreamDone();
    virtual void OnLoadQueueComplete();
    virtual void fn_slot0(); // GlobalSoundCallback: GlobalSound is ready

    void AddCallback(LevelSoundCallback* callback);
    bool fn_80065950(void* source, const char* name);
    void CreateSoundPlayer(IRefCount** out);
    void OnStreamEvent(int event);
    static void StreamEventCallback(void* userData, int event);
    void StopStream();
    void fn_80065C6C();
    bool FindDuckInfo(const char* name, IRadSoundObject** out);
    bool FindPlayer(const char* name, IRadSoundObject** out);
    bool Find(const char* name, IRadSoundObject** out);
    bool GetPlayer(const char* name, IRadSoundObject** out) { return FindPlayer(name, out); }
    bool QueueDialog(const char* name);
    bool QueueStream(const char* name, DynaStreamCallback* callback);
    bool QueueStream2(const char* name, DynaStreamCallback* callback);
    void LoadScript();
    bool PlayPlayer(const char* name);
    bool PlayObject(const char* name);
    void PlayDialog();
    void PlayMusic();
    static void OnScriptLoaded(void* userData);
    bool SetPlayerPosition(const char* name, const radSoundVector& position);
    bool SetPlayerVelocity(const char* name, const radSoundVector& velocity);
    bool SetObjectPosition(const char* name, const radSoundVector& position);
    bool SetObjectVelocity(const char* name, const radSoundVector& velocity);
    bool StopPlayer(const char* name);
    bool StopObject(const char* name);
    void fn_80066BFC();
    static void GetInstance(LevelSound** out, const char* name, LevelSoundCallback* callback,
                            radMemoryAllocator allocator);

    radMemoryAllocator m_allocator;          // 0xC
    LevelSoundCallback* m_callbacks[4];      // 0x10
    unsigned int m_numCallbacks;             // 0x20
    bool m_dialogPlaying;                    // 0x24
    int m_streamState;                       // 0x28
    bool m_scriptRequested;                  // 0x2C
    bool m_unk2D;                            // 0x2D
    IRadCementLibrary* m_library;            // 0x30
    IRadCementLibrary* m_streamLibrary;      // 0x34
    DialogQueue* m_dialogQueue;              // 0x38
    DynaStreamCallback* m_streamCallback;    // 0x3C
    IRadSoundObject* m_streamPlayer;         // 0x40
    GlobalSound* m_globalSound;              // 0x44
    PlayerManager* m_playerManager;          // 0x48
    IRadNameSpace* m_nameSpace;              // 0x4C
    IRadScript* m_scriptLoader;        // 0x50
    IRadSoundHalSystem* m_system;            // 0x54
    unsigned int m_refCount;                 // 0x58
    bool m_loaded;                           // 0x5C (script loaded)
    bool m_queueComplete;                    // 0x5D
    char m_name[18];                         // 0x5E
};

#endif
