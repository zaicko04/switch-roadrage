#ifndef GAME_FCARPLAYER_H
#define GAME_FCARPLAYER_H

#include "game/PlayerManager.h" // IRefCount, GlobalSoundCallback, SoundClassCallback, DuckVolumeCallback
#include "game/GlobalSound.h"   // GlobalSound, radSoundVector

class IRadSoundClip;
class IRadSoundClipPlayer;
class ISoundPlayer;
class IDuckInfo;
class LevelSound;
class DialogQueue;
class fCarPlayer;

// Per-clip 3D settings read from the car sound file (0x18 bytes).
struct CarClipSettings {
    unsigned int volume; // 0x0 (0-127)
    float minDistance;   // 0x4
    float maxDistance;   // 0x8
    float unk0C;         // 0xC
    float unk10;         // 0x10
    float unk14;         // 0x14
};

// One pitched effect (peel out / skid / squeal / surface) of the car sound file (0x24 bytes).
struct CarSoundEffect {
    unsigned int volume;      // 0x0
    unsigned int pitchDown;   // 0x4 cents below 0.5
    unsigned int pitchUp;     // 0x8 cents above 0.5
    CarClipSettings settings; // 0xC
};

// The numeric part of a loaded car sound file (0xD4 bytes). It is followed in the file by the
// clip names (CarSoundFile).
struct CarSoundData {
    unsigned int unk00;            // 0x00
    unsigned int minRpm;           // 0x04
    unsigned int maxRpm;           // 0x08
    unsigned int midRpm;           // 0x0C
    unsigned int pitchLow;         // 0x10
    unsigned int pitchHigh;        // 0x14
    unsigned int volume;           // 0x18
    unsigned int fadeOutTime;      // 0x1C
    unsigned int gearDelay;        // 0x20
    unsigned int fadeInTime;       // 0x24
    CarClipSettings engine;        // 0x28
    CarClipSettings idle;          // 0x40
    unsigned int idleLooping;      // 0x58
    unsigned int surfaceMinSpeed;  // 0x5C
    unsigned int surfaceMaxSpeed;  // 0x60
    unsigned int surfaceVolume;    // 0x64
    CarSoundEffect peelOut;        // 0x68
    CarSoundEffect skid;           // 0x8C
    CarSoundEffect squeal;         // 0xB0
};

struct CarSoundFile {
    CarSoundData data;      // 0x00
    const char* names[5];   // 0xD4 engine, idle, peel out, skid, squeal
};

struct fCarVector : public radSoundVector {
    fCarVector(float fx, float fy, float fz) {
        x = fx;
        y = fy;
        z = fz;
    }
};

// One clip + pooled clip player of an fCarPlayer. Its own TU: .text 0x80078EF0-0x80079714.
// vtable 0x8021057C, size 0x2C.
class ClipInfo : public IRefCount {
public:
    ClipInfo(fCarPlayer* owner, radMemoryAllocator allocator);
    virtual void AddRef();
    virtual void Release();
    virtual ~ClipInfo();

    void GetClip(IRadSoundClip** out);
    void GetPlayer(IRadSoundClipPlayer** out);
    bool IsLooping();
    bool HasClip();
    bool Load(const char* name, bool create, CarClipSettings* settings, LevelSound* level);
    bool IsPlaying();
    void Play();
    void Apply(bool unused);
    void SetLooping(bool looping);
    void SetPitch(float pitch);
    void SetPosition(const radSoundVector& position);
    void SetPositional(bool positional);
    void SetVelocity(const radSoundVector& velocity);
    void SetVolume(float volume);
    void SetClip(IRadSoundClip* clip);
    void Stop();

    radMemoryAllocator m_allocator;   // 0x4
    bool m_looping;                   // 0x8
    fCarPlayer* m_owner;              // 0xC
    CarClipSettings* m_settings;      // 0x10
    IRadSoundClip* m_clip;            // 0x14
    IRadSoundClipPlayer* m_player;    // 0x18
    bool m_positional;                // 0x1C
    ISoundPlayer* m_object;           // 0x20 the script sound object the clip came from
    unsigned int m_refCount;          // 0x24
    PlayerManager* m_playerManager;   // 0x28
};

// Plays one car's engine/skid sounds (the clips listed in its .car sound file).
// The TU is 0x80079714-0x8007B550. vtable 0x80210660, size 0x1C8.
class fCarPlayer : public IRefCount,
                   public SoundClassCallback,
                   public GlobalSoundCallback,
                   public DuckVolumeCallback {
public:
    fCarPlayer(radMemoryAllocator allocator);
    virtual ~fCarPlayer();
    virtual void AddRef();
    virtual void Release();
    virtual void DuckVolume();         // 0x8007A240
    virtual void UnduckVolume();       // 0x8007A204
    virtual void fn_slot0();           // 0x8007A27C GlobalSound ready: loads the "ingame" level sound
    virtual void OnSoundClassLoaded(); // 0x8007A2C4

    void UpdateVolume(float* volume, ClipInfo* clip, unsigned int maxVolume);
    float GetEnginePitch(unsigned int rpm, unsigned int gear);
    void Start();
    void Stop();
    void StopSurface2();
    void ClampVolume(float* volume);
    void PlayIdle();
    void StopIdle();
    void PlayLand();
    void Load(const char* name, CarSoundFile* file);
    void SetEngineClips(unsigned int which);
    void Update(unsigned int elapsed);
    void SetPlayerVolume(IRadSoundClipPlayer* player, float volume);
    void UpdateEngineVolume();
    void UpdateGearVolume();
    void SetClipVolume(ClipInfo* clip, float volume);
    void SetGear(unsigned int gear);
    void SetSurfaceSpeed(unsigned int speed);
    void SetPeelOut(float value);
    void SetPosition(float x, float y, float z);
    void SetRpm(unsigned int rpm);
    void SetSkid(float value);
    void SetSqueal(float value);
    void SetSurface(int surface);
    void SetEffectPitch(CarSoundEffect* effect, float value, ClipInfo* clip);
    void SetVelocity(float x, float y, float z);
    void StopEngine();
    void StopSurface();
    void ShiftGear(unsigned int oldGear, unsigned int newGear);

    radMemoryAllocator m_allocator;   // 0x10
    bool m_loaded;                    // 0x14
    bool m_playing;                   // 0x15
    unsigned char m_pad16[0x30 - 0x16];
    CarSoundData m_data;              // 0x30
    unsigned int m_duckVolume;        // 0x104
    float m_fadeOutRate;              // 0x108
    int m_fadeOutState;               // 0x10C
    float m_gearVolume;               // 0x110
    bool m_unk114;                    // 0x114
    float m_unk118;                   // 0x118
    float m_fadeInRate;               // 0x11C
    int m_fadeInState;                // 0x120
    float m_engineVolume;             // 0x124
    unsigned int m_engineClips;       // 0x128
    unsigned int m_gear;              // 0x12C
    unsigned int m_oldGear;           // 0x130
    unsigned int m_newGear;           // 0x134
    unsigned int m_surfaceSpeed;      // 0x138
    bool m_ducked;                    // 0x13C
    fCarVector m_position;            // 0x140
    bool m_soundClassLoaded;          // 0x14C
    float m_unk150;                   // 0x150
    DialogQueue* m_ducker;            // 0x154
    IDuckInfo* m_duckInfo;            // 0x158
    unsigned int m_unk15C;            // 0x15C
    float m_peelOut;                  // 0x160
    unsigned int m_gearDelay;         // 0x164
    ClipInfo* m_engine;               // 0x168
    ClipInfo* m_engine2;              // 0x16C
    ClipInfo* m_gearClip;             // 0x170
    ClipInfo* m_engineClip;           // 0x174
    GlobalSound* m_globalSound;       // 0x178
    ClipInfo* m_idle;                 // 0x17C
    ISoundPlayer* m_land;             // 0x180
    LevelSound* m_levelSound;         // 0x184
    ClipInfo* m_peelOutClip;          // 0x188
    bool m_wasPlaying;                // 0x18C
    ClipInfo* m_skidClip;             // 0x190
    ClipInfo* m_squealClip;           // 0x194
    ClipInfo* m_surfaceClip;          // 0x198
    const char* m_surfaceName;        // 0x19C
    unsigned int m_refCount;          // 0x1A0
    unsigned int m_rpm;               // 0x1A4
    float m_skidPitch;                // 0x1A8
    float m_skid;                     // 0x1AC
    unsigned int m_unk1B0;            // 0x1B0
    float m_squeal;                   // 0x1B4
    int m_surface;                    // 0x1B8
    float m_surfaceVolume;            // 0x1BC
    float m_effectScale;              // 0x1C0
    float m_unk1C4;                   // 0x1C4
};

#endif
