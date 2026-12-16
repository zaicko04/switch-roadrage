#ifndef GAME_MASTERVOLUMEKNOB_H
#define GAME_MASTERVOLUMEKNOB_H

// masterVolumeKnob lives in the soundInfo TU (see game/soundInfo.h).

#include "game/duckInfo.h" // IRefCount, radObject, radRefCount, radMemoryAllocator

#include "game/GlobalSound.h" // GlobalSoundCallback, GlobalSound

// Volumes are 0..127. Each getter returns its volume scaled by the master volume.
class IMasterVolumeKnob : public IRefCount {
public:
    virtual unsigned int GetMasterVolume() = 0;         // 0x10 (0x28)
    virtual void SetMasterVolume(unsigned int v) = 0;   // 0x14
    virtual unsigned int fn_8006CB14() = 0;             // 0x18 (0x18)
    virtual void fn_8006CB98(unsigned int v) = 0;       // 0x1C
    virtual unsigned int fn_8006CBAC() = 0;             // 0x20 (0x3C)
    virtual void fn_8006CC30(unsigned int v) = 0;       // 0x24
    virtual unsigned int fn_8006CC44() = 0;             // 0x28 (0x1C)
    virtual void fn_8006CCC8(unsigned int v) = 0;       // 0x2C
    virtual unsigned int fn_8006CCDC() = 0;             // 0x30 (0x38)
    virtual void fn_8006CD60(unsigned int v) = 0;       // 0x34
    virtual unsigned int fn_8006CD74() = 0;             // 0x38 (0x2C)
    virtual void fn_8006CDF8(unsigned int v) = 0;       // 0x3C (music; applies GlobalSound settings)
};

class masterVolumeKnob : public IMasterVolumeKnob, public radRefCount, public GlobalSoundCallback {
public:
    masterVolumeKnob(radMemoryAllocator allocator);
    virtual ~masterVolumeKnob();
    virtual void AddRef();
    virtual void Release();
    virtual unsigned int GetMasterVolume();
    virtual void SetMasterVolume(unsigned int v);
    virtual unsigned int fn_8006CB14();
    virtual void fn_8006CB98(unsigned int v);
    virtual unsigned int fn_8006CBAC();
    virtual void fn_8006CC30(unsigned int v);
    virtual unsigned int fn_8006CC44();
    virtual void fn_8006CCC8(unsigned int v);
    virtual unsigned int fn_8006CCDC();
    virtual void fn_8006CD60(unsigned int v);
    virtual unsigned int fn_8006CD74();
    virtual void fn_8006CDF8(unsigned int v);
    virtual void fn_slot0();

    radMemoryAllocator m_allocator; // 0x14
    unsigned int m_unk18;           // 0x18
    unsigned int m_unk1C;           // 0x1C
    float m_master;                 // 0x20 (master volume / 127)
    bool m_unk24;                   // 0x24 (set by the GlobalSound callback)
    unsigned int m_masterVolume;    // 0x28
    unsigned int m_unk2C;           // 0x2C
    GlobalSound* m_globalSound;     // 0x30
    IRefCount* m_musicKnob;         // 0x34 ("MusicMasterVolumeKnob")
    unsigned int m_unk38;           // 0x38
    unsigned int m_unk3C;           // 0x3C
};

extern "C" IRefCount* fn_8006CEA8(radMemoryAllocator allocator);

#endif
