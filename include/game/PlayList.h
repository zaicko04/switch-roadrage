#ifndef GAME_PLAYLIST_H
#define GAME_PLAYLIST_H

// PlayList: the music player singleton. Loads a sound script ("sound\scripts\<name>.spt") whose
// name space holds a "PlayList" object (an IRagePlayList), then streams its songs through
// GlobalSound's music stream. Ducks the music while dialog plays.
// TU: game/PlayList.cpp .text 0x8006A870-0x8006B9D8, .data 0x8020E624-0x8020E7B8,
// .sbss lbl_802A9040 (s_instance).

#include "game/GlobalSound.h"   // GlobalSound, GlobalSoundCallback, MusicCallback, IRadSoundHalLoadQueueCallback
#include "game/PlayerManager.h" // DuckVolumeCallback, SoundClassCallback
#include "game/ragePlayList.h"  // IRagePlayList

// TODO(header): PlayListFadeCallback (one pure slot; CSoundWrapper.h declares the same class)
#ifndef GAME_PLAYLISTFADECALLBACK_TODO_DECLARED
#define GAME_PLAYLISTFADECALLBACK_TODO_DECLARED
class PlayListFadeCallback {
public:
    virtual void OnFadeDone() = 0;
};
#endif
// end TODO(header)

// Size 0x284.
class PlayList : public GlobalSoundCallback,
                 public IRadSoundHalLoadQueueCallback,
                 public DuckVolumeCallback,
                 public MusicCallback {
public:
    enum State {
        STATE_STOPPED = 0,
        STATE_READY = 1,
        STATE_PLAYING = 2,
        STATE_PAUSED = 3,
        STATE_FADING = 4
    };

    PlayList(radMemoryAllocator allocator);
    virtual ~PlayList();
    virtual void AddRef();
    virtual void Release();
    virtual void DuckVolume();
    virtual void UnduckVolume();
    virtual void vf08(); // MusicCallback: stream ready
    virtual void vf0C(); // MusicCallback: song finished
    virtual void vf10(); // MusicCallback: fade finished
    virtual void OnLoadQueueComplete();
    virtual void fn_slot0(); // GlobalSoundCallback: GlobalSound initialised

    void NotifyFadeDone();
    void ReleaseScript();
    const char* GetTrackName();
    void Pause();
    void Play();
    void LoadScript();
    void Stop();
    static void LoadCallback(void* userData);
    void SetPlayList(const char* name, SoundClassCallback* callback);
    void SelectTrack(int track);
    void SetVolume(unsigned int volume);
    void Next();
    void Prev();
    void FadeOut(PlayListFadeCallback* callback, float ms);
    static void GetInstance(PlayList** out, radMemoryAllocator allocator);
    void fn_stripped_LoadInGame();

    radMemoryAllocator m_allocator;         // 0x10
    SoundClassCallback* m_pending[4];       // 0x14 (told when the script has loaded)
    unsigned int m_pendingCount;            // 0x24
    int m_track;                            // 0x28
    int m_unk2C;                            // 0x2C
    bool m_globalSoundReady;                // 0x30
    bool m_ducked;                          // 0x31
    DialogQueue* m_ducker;                  // 0x34
    bool m_scriptPending;                   // 0x38
    PlayListFadeCallback* m_fadeCallback;   // 0x3C
    GlobalSound* m_globalSound;             // 0x40
    int m_state;                            // 0x44
    IRadNameSpace* m_nameSpace;             // 0x48
    PlayListFadeCallback* m_unk4C;          // 0x4C
    IRagePlayList* m_playList;              // 0x50
    IRadScript* m_scriptLoader;       // 0x54
    IRadSoundHalSystem* m_system;           // 0x58
    bool m_unk5C;                           // 0x5C
    unsigned int m_refCount;                // 0x60
    bool m_loaded;                          // 0x64
    int m_unk68;                            // 0x68
    int m_unk6C;                            // 0x6C
    char m_name[16];                        // 0x70
    char m_song[512];                       // 0x80
    unsigned int m_volume;                  // 0x280

    static PlayList* s_instance;
};

#endif
