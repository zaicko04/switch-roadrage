#ifndef GAME_SOUNDPLAYER_H
#define GAME_SOUNDPLAYER_H

// soundPlayer: the game's scriptable sound object ("soundPlayer" factory registered by
// GlobalSound). Plays one of up to five clips through a pooled clip player, or streams the
// clip file through a pooled stream player. A player can own child players (AddChild) that
// share its clips and mirror every setting.
// TU: game/soundPlayer.cpp .text 0x80067904-0x8006A870, .data 0x8020E3D0-0x8020E624.

#include "game/GlobalSound.h"   // GlobalSound, GlobalSoundCallback, radSoundVector
#include "game/PlayerManager.h" // PlayerManager

class IRadSoundClip;
class DialogQueue; // game/DialogQueue.h
class IRadSoundClipPlayer;
class IRadSoundStreamPlayer;

// radSoundVector whose default constructor zeroes it (radsoundhal.h's has an empty one; the
// real source form is unknown).
struct soundPlayerVector : public radSoundVector {
    soundPlayerVector() {
        x = 0.0f;
        y = 0.0f;
        z = 0.0f;
    }
    soundPlayerVector& operator=(const radSoundVector& v) {
        *(radSoundVector*)this = v;
        return *this;
    }
};

class ISoundPlayer : public IRefCount {
public:
    virtual void SetStreaming(bool streaming) = 0;                                  // 0x10
    virtual void SetClip(const char* name) = 0;                                     // 0x14
    virtual void SetClip(const char* name, unsigned int index) = 0;                 // 0x18
    virtual void SetLooping(bool looping) = 0;                                      // 0x1C
    virtual void SetPositional(bool positional) = 0;                                // 0x20
    virtual bool IsPlaying() = 0;                                                   // 0x24
    virtual void Play() = 0;                                                        // 0x28
    virtual void Stop() = 0;                                                        // 0x2C
    virtual void fn_800695EC(bool value) = 0;                                       // 0x30
    virtual void SetVolume(unsigned int volume) = 0;                                // 0x34
    virtual void SetPosition(const radSoundVector& position) = 0;                   // 0x38
    virtual void SetVelocity(const radSoundVector& velocity) = 0;                   // 0x3C
    virtual void SetOrientation(const radSoundVector& front, const radSoundVector& up) = 0; // 0x40
    virtual void SetMinMaxDistance(float min, float max) = 0;                       // 0x44
    virtual void fn_80069310(float value) = 0;                                      // 0x48
    virtual void fn_800691F4(float a, float b) = 0;                                 // 0x4C
    virtual void fn_80069138(unsigned int value) = 0;                                        // 0x50
    virtual void SetSoundClass(const char* name) = 0;                               // 0x54
    virtual void fn_80069BF4(bool value) = 0;                                       // 0x58
    virtual void SetEventCallback(radSoundEventFn fn, void* userData) = 0;          // 0x5C
    virtual void ClearEventCallback(radSoundEventFn fn) = 0;                        // 0x60
    virtual void fn_80069950(unsigned int a, unsigned int b) = 0;                   // 0x64
    virtual void AddChild(ISoundPlayer* child) = 0;                                 // 0x68
    virtual void fn_80069410(unsigned int volume) = 0;                              // 0x6C
    virtual IRadSoundClip* GetClip() = 0;                                           // 0x70
    virtual void fn_8006988C(bool value) = 0;                                       // 0x74
    virtual void SetMaxChildren(unsigned int count) = 0;                            // 0x78
    virtual unsigned int GetVolume() = 0;                                           // 0x7C
    virtual void fn_80069134() = 0;                                                 // 0x80
};

// Size 0xF8.
class soundPlayer : public ISoundPlayer, public radRefCount, public GlobalSoundCallback {
public:
    soundPlayer(radMemoryAllocator allocator);
    virtual ~soundPlayer();
    virtual void AddRef();
    virtual void Release();
    virtual void SetStreaming(bool streaming);
    virtual void SetClip(const char* name);
    virtual void SetClip(const char* name, unsigned int index);
    virtual void SetLooping(bool looping);
    virtual void SetPositional(bool positional);
    virtual bool IsPlaying();
    virtual void Play();
    virtual void Stop();
    virtual void fn_800695EC(bool value);
    virtual void SetVolume(unsigned int volume);
    virtual void SetPosition(const radSoundVector& position);
    virtual void SetVelocity(const radSoundVector& velocity);
    virtual void SetOrientation(const radSoundVector& front, const radSoundVector& up);
    virtual void SetMinMaxDistance(float min, float max);
    virtual void fn_80069310(float value);
    virtual void fn_800691F4(float a, float b);
    virtual void fn_80069138(unsigned int value);
    virtual void SetSoundClass(const char* name);
    virtual void fn_80069BF4(bool value);
    virtual void SetEventCallback(radSoundEventFn fn, void* userData);
    virtual void ClearEventCallback(radSoundEventFn fn);
    virtual void fn_80069950(unsigned int a, unsigned int b);
    virtual void AddChild(ISoundPlayer* child);
    virtual void fn_80069410(unsigned int volume);
    virtual IRadSoundClip* GetClip();
    virtual void fn_8006988C(bool value);
    virtual void SetMaxChildren(unsigned int count);
    virtual unsigned int GetVolume();
    virtual void fn_80069134();
    virtual void fn_slot0(); // GlobalSoundCallback

    static void EventCallback(void* userData, int event);
    void OnEvent(int event);
    soundPlayer** AllocChildren(unsigned int count);
    void CreateClip(unsigned int index);
    void AcquireClipPlayer();
    void AcquireStreamPlayer();
    void SetParent(soundPlayer* parent);
    void ReleaseClip(unsigned int index);
    void ReleaseClipPlayer();
    void ReleaseStreamPlayer();
    void ChooseClip();
    void UpdateVolume(float trim);
    void RemoveChild(soundPlayer* child);
    void ApplySettings();

    radMemoryAllocator m_allocator;       // 0x14
    bool m_clipChanged[5];                // 0x18
    IRadSoundClip* m_clips[5];            // 0x20
    char* m_clipNames[5];                 // 0x34
    float m_unk48;                        // 0x48
    unsigned int m_unk4C;                          // 0x4C
    bool m_ducking;                       // 0x50
    float m_unk54;                        // 0x54
    float m_unk58;                        // 0x58
    float m_unk5C;                        // 0x5C
    unsigned int m_clipIndex;             // 0x60
    unsigned int m_unk64;                 // 0x64 (volume override, 127 = none)
    soundPlayerVector m_front;               // 0x68
    float m_trim;                         // 0x74
    bool m_pending78;                     // 0x78 (fn_800691F4)
    bool m_pending79;                     // 0x79 (fn_80069310)
    bool m_pendingDistance;               // 0x7A
    bool m_pendingOrientation;            // 0x7B
    bool m_pendingPosition;               // 0x7C
    bool m_pendingVelocity;               // 0x7D
    bool m_looping;                       // 0x7E
    bool m_unk7F;                         // 0x7F
    bool m_positional;                    // 0x80
    bool m_streaming;                     // 0x81
    unsigned int m_volume;                // 0x84
    bool m_unk88;                         // 0x88
    float m_maxDistance;                  // 0x8C
    float m_minDistance;                  // 0x90
    unsigned int m_maxChildren;           // 0x94
    bool m_unk98;                         // 0x98
    soundPlayer** m_children;             // 0x9C
    IRadSoundClipPlayer* m_clipPlayer;    // 0xA0
    DialogQueue* m_dialogQueue;           // 0xA4 (paused while the dialog stream plays)
    GlobalSound* m_globalSound;           // 0xA8
    PlayerManager* m_playerManager;       // 0xAC
    unsigned int m_unkB0;                 // 0xB0
    unsigned int m_unkB4;                 // 0xB4
    soundPlayer* m_parent;                // 0xB8
    soundPlayerVector m_position;            // 0xBC
    radSoundEventFn m_callback;           // 0xC8
    IRadSoundStreamPlayer* m_streamPlayer;   // 0xCC
    void* m_callbackData;                 // 0xD0
    bool m_callbackSet;                   // 0xD4
    bool m_unkD5;                         // 0xD5
    char m_soundClass[10];                // 0xD6
    soundPlayerVector m_up;                  // 0xE0
    soundPlayerVector m_velocity;            // 0xEC
};

extern "C" soundPlayer* fn_8006A81C(radMemoryAllocator allocator);

#endif
