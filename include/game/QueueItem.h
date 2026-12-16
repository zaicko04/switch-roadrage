#ifndef GAME_QUEUEITEM_H
#define GAME_QUEUEITEM_H

// The QueueItem TU: .text 0x800749F4-0x80075560, .data 0x8020FDC8-0x8020FE58 ("SoundInfo",
// RTTI, the vtable), .sdata 0x802A24C0-0x802A24E0, .sdata2 0x802AA3D0-0x802AA3E8.
// One dialog line queued by a DialogQueue: streams "<sound dir>\<file>" for an IVoiceDialog.
// Size 0xBC (DialogQueue news it).

#include "game/GlobalSound.h"
#include "game/IVoiceDialog.h"
class DialogQueue; // game/DialogQueue.h

// TODO(header): radcore stream player (the slots QueueItem uses; GlobalSound.h's
// IRadSoundStreamPlayer stand-in types vf2C / vfB0 differently).
class QueueItemStreamPlayer : public IRefCount {
public:
    virtual void Play(int unk) = 0;                                     // 0x10
    virtual void Stop() = 0;                                            // 0x14
    virtual void vf18() = 0;
    virtual void vf1C() = 0;
    virtual void vf20() = 0;
    virtual void vf24() = 0;
    virtual void vf28() = 0;
    virtual void SetVolume(float volume) = 0;                           // 0x2C
    virtual void vf30() = 0;
    virtual void vf34() = 0;
    virtual void vf38() = 0;
    virtual void vf3C() = 0;
    virtual void vf40() = 0;
    virtual void vf44() = 0;
    virtual void vf48() = 0;
    virtual void vf4C() = 0;
    virtual void vf50() = 0;
    virtual void vf54() = 0;
    virtual void vf58() = 0;
    virtual void SetPositional(bool positional) = 0;                    // 0x5C
    virtual void vf60() = 0;
    virtual void vf64(const radSoundVector* v) = 0;                     // 0x64
    virtual void vf68() = 0;
    virtual void vf6C(const radSoundVector* v) = 0;                     // 0x6C
    virtual void vf70() = 0;
    virtual void vf74(const radSoundVector* a, const radSoundVector* b) = 0; // 0x74
    virtual void vf78() = 0;
    virtual void SetMinMaxDistance(float min, float max) = 0;           // 0x7C
    virtual void vf80() = 0;
    virtual void vf84(float value) = 0;                                 // 0x84
    virtual void vf88() = 0;
    virtual void vf8C(float a, float b) = 0;                            // 0x8C
    virtual void vf90() = 0;
    virtual void vf94() = 0;
    virtual void vf98() = 0;
    virtual void vf9C() = 0;
    virtual void vfA0() = 0;
    virtual void vfA4() = 0;
    virtual void vfA8() = 0;
    virtual void vfAC() = 0;
    virtual void SetFile(const char* file) = 0;                         // 0xB0
    virtual void vfB4() = 0;
    virtual void vfB8() = 0;
    virtual void vfBC() = 0;
    virtual void AddCallback(radSoundEventFn fn, void* userData) = 0;    // 0xC0
    virtual void RemoveCallback(radSoundEventFn fn, void* userData) = 0; // 0xC4
};
// end TODO(header)

class QueueItem : public IRefCount, public GlobalSoundCallback {
public:
    QueueItem(IVoiceDialog* dialog, int event, const char* file, int unk44, int index,
              unsigned int volume, radMemoryAllocator allocator, int unk48, unsigned int id);
    virtual void AddRef();
    virtual void Release();
    virtual ~QueueItem();
    virtual void fn_slot0();

    int GetEvent();
    int fn_80074D34();
    int fn_80074D3C();
    int fn_80074D44();
    int GetState();
    int fn_80074D54();
    int GetIndex();
    unsigned int GetId();
    IVoiceDialog* GetDialog();
    bool IsPlaying();
    void Prepare();
    bool fn_80074F48();
    void fn_80075010();
    void Play();
    void fn_80075150();
    void fn_8007515C();
    void SetPosition(float x, float y, float z);
    void fn_8007520C(int value);
    void SetVelocity(float x, float y, float z);
    void fn_8007527C(int value);
    void SetState(int state);
    void SetOrientation(float x, float y, float z);
    void SetUp(float x, float y, float z);
    void Stop();
    inline void Finish();
    static void StreamCallback(void* userData, int event);

    int m_unk8;                     // 0x8
    int m_event;                    // 0xC
    radSoundVector m_position;      // 0x10
    float m_volume;                 // 0x1C
    bool m_queued;                  // 0x20
    bool m_unk21;                   // 0x21
    bool m_unk22;                   // 0x22
    bool m_positional;              // 0x23
    DialogQueue* m_queue;           // 0x24
    GlobalSound* m_globalSound;     // 0x28
    bool m_unk2C;                   // 0x2C
    int m_unk30;                    // 0x30
    radSoundVector m_velocity;      // 0x34
    int m_unk40;                    // 0x40
    int m_unk44;                    // 0x44
    int m_unk48;                    // 0x48
    QueueItemStreamPlayer* m_player; // 0x4C
    IVoiceDialog* m_dialog;         // 0x50
    int m_state;                    // 0x54
    unsigned int m_refCount;        // 0x58
    int m_index;                    // 0x5C
    char m_file[64];                // 0x60
    radSoundVector m_orientation;   // 0xA0
    unsigned int m_id;              // 0xAC
    radSoundVector m_up;            // 0xB0
};

#endif
