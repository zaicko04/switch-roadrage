#ifndef GAME_PLAYERMANAGER_H
#define GAME_PLAYERMANAGER_H

#include "game/duckInfo.h" // IRefCount, radMemoryAllocator (radcore TODO block)

class GlobalSound;
class DialogQueue; // game/DialogQueue.h
class IRadSoundClipPlayer;
class IRadSoundStreamPlayer;

// TODO(header): GlobalSoundCallback (one pure slot; CGameSettings also derives from it)
#ifndef GAME_GLOBALSOUNDCALLBACK_TODO_DECLARED
#define GAME_GLOBALSOUNDCALLBACK_TODO_DECLARED
class GlobalSoundCallback {
public:
    virtual void fn_slot0() = 0;
};
#endif
// end TODO(header)

// TODO(header): DuckVolumeCallback (slot 0 ducks, slot 1 restores the volume)
#ifndef GAME_DUCKVOLUMECALLBACK_TODO_DECLARED
#define GAME_DUCKVOLUMECALLBACK_TODO_DECLARED
class DuckVolumeCallback {
public:
    virtual void DuckVolume() = 0;
    virtual void UnduckVolume() = 0;
};
#endif
// end TODO(header)

// TODO(header): SoundClassCallback (one pure slot)
#ifndef GAME_SOUNDCLASSCALLBACK_TODO_DECLARED
#define GAME_SOUNDCLASSCALLBACK_TODO_DECLARED
class SoundClassCallback {
public:
    virtual void OnSoundClassLoaded() = 0;
};
#endif
// end TODO(header)

// Pool of clip players (m_clipPlayers) and stream players (m_streamPlayers). Size 0x38.
// Singleton: lbl_802A9038.
class PlayerManager : public IRefCount,
                      public GlobalSoundCallback,
                      public DuckVolumeCallback,
                      public SoundClassCallback {
public:
    struct ClipEntry {
        IRadSoundClipPlayer* m_player; // 0x0
        bool m_inUse;                  // 0x4
    };
    struct StreamEntry {
        IRadSoundStreamPlayer* m_player; // 0x0
        bool m_inUse;                    // 0x4
        unsigned int m_type;             // 0x8 (0 = any, 1, 2)
    };

    virtual void AddRef();
    virtual void Release();
    virtual ~PlayerManager();
    virtual void DuckVolume();
    virtual void UnduckVolume();
    virtual void fn_slot0(); // GlobalSoundCallback
    virtual void OnSoundClassLoaded();  // SoundClassCallback

    PlayerManager(radMemoryAllocator allocator);
    void fn_8006700C(IRadSoundClipPlayer* player);
    void fn_800670B0(IRadSoundStreamPlayer* player);
    void fn_8006716C(IRadSoundClipPlayer** out);
    void fn_80067238();
    void fn_8006744C(IRadSoundStreamPlayer** out, unsigned int type);
    void fn_80067754();
    static void fn_8006785C(PlayerManager** out, radMemoryAllocator allocator);

    radMemoryAllocator m_allocator; // 0x10
    bool m_unk14;                   // 0x14
    unsigned int m_numClipPlayers;  // 0x18
    unsigned int m_numStreamPlayers; // 0x1C
    ClipEntry* m_clipPlayers;       // 0x20
    StreamEntry* m_streamPlayers;   // 0x24
    DialogQueue* m_dialogQueue;     // 0x28 (ducks the players while dialog plays)
    GlobalSound* m_globalSound;     // 0x2C
    bool m_unk30;                   // 0x30
    unsigned int m_refCount;        // 0x34
};

#endif
