#ifndef GAME_GLOBALSOUND_H
#define GAME_GLOBALSOUND_H

// The GlobalSound TU: .text 0x800637DC-0x80065518 (inside the provisional unit
// game/LevelSound.cpp), .data 0x8020DF10-0x8020E0E8, .sdata 0x802A1EF0-0x802A1F18,
// .sdata2 0x802AA2C8-0x802AA2F0. Singleton lbl_802A9028 (.sbss).

// The game's radSoundVector copies (see radcore/radsoundhal.h).
#define RADSOUND_VECTOR_GAME_COPY

#include "game/duckInfo.h"               // IRefCount, radMemoryAllocator
#include "game/soundInfo.h"              // ISoundInfo
#include "radcore/radscript.h"           // IRadScript, IRadNameSpace

// TODO(header): GlobalSoundCallback (one pure slot; CGameSettings also derives from it)
#ifndef GAME_GLOBALSOUNDCALLBACK_TODO_DECLARED
#define GAME_GLOBALSOUNDCALLBACK_TODO_DECLARED
class GlobalSoundCallback {
public:
    virtual void fn_slot0() = 0;
};
#endif
// end TODO(header)

// TODO(header): MusicCallback (game; two slots called from the music stream callback)
class MusicCallback {
public:
    virtual void vf08() = 0; // stream event 5
    virtual void vf0C() = 0; // stream event 0
    virtual void vf10() = 0; // fade finished
};
// end TODO(header)

#include "radcore/radsoundhal.h"           // IRadSoundHalSystem, IRadSoundHalLoadQueueCallback, radSoundVector
#include "radcore/radsoundhallistener.h" // IRadSoundHalListener, fn_801EE980 (radSoundHalListenerGet)
#include "radcore/radsoundutil.h"        // IRadSoundFade
#include "radcore/radsoundstreamplayer.h" // IRadSoundStreamPlayer

// TODO(header): game classes / radcore pieces not yet in their own headers.
typedef void (*radSoundCallbackFn)(void* userData);

typedef void (*radSoundEventFn)(void* userData, int event);

#include "radcore/radcementlibrary.h" // IRadCementLibrary
extern "C" void fn_801DA9AC(IRadCementLibrary** library, const char* fileName, int cacheSize, int unk1, int unk2);

// end TODO(header)

class PlayerManager;
class IMasterVolumeKnob; // game/masterVolumeKnob.h

class GlobalSound : public IRadSoundHalLoadQueueCallback {
public:
    GlobalSound(GlobalSoundCallback* callback, radMemoryAllocator allocator);
    virtual ~GlobalSound();
    virtual void AddRef();
    virtual void Release();
    virtual void OnLoadQueueComplete();

    void AddCallback(GlobalSoundCallback* callback);
    void fn_80063C0C(const char* name, IRefCount* obj);
    unsigned int FloatToVolume(float value);
    unsigned int fn_80063C90();
    unsigned int fn_80063D40();
    void fn_80063DF0(IRefCount** out);
    unsigned int fn_80063E18();
    unsigned int fn_80063EC0();
    void FindObject(IRefCount** out, const char* name);
    void GetObject(IRefCount** out, const char* name) { FindObject(out, name); }
    unsigned int fn_80063FE4();
    void fn_8006408C(IRefCount** out);
    void fn_80064098(IRadNameSpace** nameSpace, const char* name, IRadScript** loader,
                     const char* fileName, radSoundCallbackFn fn, void* userData);
    void fn_80064130(IRadNameSpace* nameSpace, const char* name, IRadScript** loader, const char* fileName,
                     radSoundCallbackFn fn, void* userData);
    void fn_stripped_LoadGlobals();
    void LoadNext();
    float VolumeToFloat(unsigned int volume);
    void fn_80064310(bool value);
    void fn_80064348(IRadSoundFade* fader, unsigned int ms, bool value);
    static void fn_80064388(void* userData, int event);
    static void fn_8006438C(void* userData, int event);
    // Takes the song file name; symbols.txt has it as fn_800644CC__11GlobalSoundFP9IRefCount.
    void fn_800644CC(IRefCount* fileName);
    void fn_80064530();
    void fn_80064584();
    void fn_800645BC();
    static void fn_800645F0(void* userData, int event);
    void ReleaseStreamPlayer() {
        if (m_streamPlayer) {
                m_streamPlayer->Stop();
                m_streamPlayer->UnregisterEventCallback(fn_800645F0, this);
                m_streamPlayer->Release();
                m_streamPlayer = 0;
        }
    }
    void fn_80064658();
    void fn_stripped_FindFaders();
    void InitMusic();
    void SetMusicVolume(unsigned int volume);
    static void fn_80064BBC(void* userData);
    void SetMusicCallback(MusicCallback* callback);
    static void fn_80064CB8(void* userData);
    void fn_80064D30();
    void fn_80064D84(unsigned int volume);
    void SetListener(const radSoundVector& position, const radSoundVector& velocity,
                     const radSoundVector& front, const radSoundVector& up);
    void ClearMusicCallback();
    void ApplySettings();
    static void GetInstance(GlobalSound** out, GlobalSoundCallback* callback, radMemoryAllocator allocator);
    // Only needed because both TUs share one source file here: an explicit inline wrapper keeps
    // the LevelSound TU from auto-inlining GetInstance (it is a call in the original).
    static void GetInstanceNoInline(GlobalSound** out, GlobalSoundCallback* callback, radMemoryAllocator allocator) {
        GetInstance(out, callback, allocator);
    }
    bool fn_800652EC();
    void fn_80065330(bool value);

    radMemoryAllocator m_allocator;          // 0x04
    GlobalSoundCallback* m_callbacks[8];     // 0x08
    unsigned int m_numCallbacks;             // 0x28
    unsigned int m_unk2C;                    // 0x2C volume (knob slot 0x18)
    unsigned int m_loadStage;                // 0x30
    unsigned int m_unk34;                    // 0x34 volume (knob slot 0x28)
    bool m_loaded;                           // 0x38
    unsigned int m_unk3C;                    // 0x3C
    unsigned int m_musicVolume;              // 0x40 (knob slot 0x38)
    unsigned int m_unk44;                    // 0x44
    IRadCementLibrary* m_musicLibrary;       // 0x48
    GlobalSoundCallback* m_unk4C;            // 0x4C
    IRadSoundHalListener* m_listener;        // 0x50
    int m_unk54;                             // 0x54
    IMasterVolumeKnob* m_knob;               // 0x58
    MusicCallback* m_musicCallback;          // 0x5C
    IRadSoundFade* m_duckFade;              // 0x60
    IRadSoundFade* m_masterFade;            // 0x64
    IRadSoundStreamPlayer* m_streamPlayer;   // 0x68
    IRadNameSpace* m_nameSpace;              // 0x6C
    unsigned int m_unk70;                    // 0x70 volume (knob slot 0x30)
    PlayerManager* m_playerManager;          // 0x74
    IRadScript* m_scriptLoader;        // 0x78
    IRadSoundHalSystem* m_system;            // 0x7C
    IRadSoundHalMemoryRegion* m_musicRegion; // 0x80 (music stream memory)
    IRadTypeInfoSystem* m_typeLoader;        // 0x84
    unsigned int m_refCount;                 // 0x88
    unsigned int m_unk8C;                    // 0x8C volume (knob slot 0x20)
    bool m_unk90;                            // 0x90
};

extern "C" GlobalSound* lbl_802A9028; // GlobalSound::s_instance

#endif
