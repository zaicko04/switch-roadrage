// UNIT-NOTE: the ClipInfo TU: .text 0x80078EF0-0x80079714, .data 0x80210558-0x802105A0,
// .sdata 0x802A25C8-0x802A25D8 (it has its own IRefCount RTTI).
// @data 0x80205F64 __vt__9IRefCount
#include "game/fCarPlayer.h"
#include "radcore/radsoundclip.h" // IRadSoundClip, IRadSoundClipPlayer, fn_801F1718
#include "game/soundPlayer.h" // ISoundPlayer
#include "game/DialogQueue.h"
#include "game/LevelSound.h"


#include "radcore/radsoundmath.h" // fn_801EA80C


// 0x80078EF0
ClipInfo::ClipInfo(fCarPlayer* owner, radMemoryAllocator allocator)
    : m_allocator(allocator),
      m_looping(true),
      m_owner(owner),
      m_settings(0),
      m_clip(0),
      m_player(0),
      m_positional(true),
      m_object(0),
      m_refCount(1),
      m_playerManager(0) {
    PlayerManager::fn_8006785C(&m_playerManager, m_allocator);
    if (m_positional) {
        m_positional = true;
    }
}

// 0x80078F88
ClipInfo::~ClipInfo() {
    if (m_player) {
        m_player->Stop();
        m_player->SetClip(0);
        m_playerManager->fn_8006700C(m_player);
        m_player = 0;
    }
    if (m_clip) {
        m_clip->Release();
        m_clip = 0;
    }
    if (m_object) {
        m_object->fn_80069BF4(false);
        m_object->Release();
        m_object = 0;
    }
    if (m_playerManager) {
        m_playerManager->Release();
        m_playerManager = 0;
    }
}

// 0x800790AC
void ClipInfo::AddRef() {
    m_refCount++;
}

// 0x800790BC
void ClipInfo::Release() {
    m_refCount--;
    if (m_refCount == 0) {
        delete this;
    }
}

// 0x8007910C
void ClipInfo::GetClip(IRadSoundClip** out) {
    if (m_clip) {
        m_clip->AddRef();
    }
    *out = m_clip;
}

// 0x80079164
void ClipInfo::GetPlayer(IRadSoundClipPlayer** out) {
    if (m_player) {
        m_player->AddRef();
    }
    *out = m_player;
}

// 0x800791BC
bool ClipInfo::IsLooping() {
    return m_looping;
}

// 0x800791C4
bool ClipInfo::HasClip() {
    if (m_clip == 0) {
        return false;
    }
    return true;
}

// 0x800791E0
bool ClipInfo::Load(const char* name, bool create, CarClipSettings* settings, LevelSound* level) {
    bool loaded = false;
    if (create) {
        if (m_clip == 0) {
            m_clip = fn_801F1718(0);
            m_clip->AddRef();
            m_clip->Load(name);
            m_clip->SetLooping(m_looping);
        }
    } else {
        level->AddRef();
        if (m_object) {
            m_object->Release();
            m_object = 0;
        }
        level->FindPlayer(name, (IRadSoundObject**)&m_object);
        if (m_object) {
            m_clip = m_object->GetClip();
            m_clip->AddRef();
            m_object->fn_80069BF4(true);
        }
        level->Release();
    }
    if (m_clip) {
        loaded = true;
        if (m_player == 0) {
            m_playerManager->fn_8006716C(&m_player);
            m_player->AddRef();
            m_player->SetPositional(m_positional);
        } else {
            m_player->SetClip(0);
        }
        m_player->SetClip(m_clip);
        m_settings = settings;
        if (settings) {
            Apply(true);
        }
    }
    return loaded;
}

// 0x800793C8
bool ClipInfo::IsPlaying() {
    bool playing = false;
    if (m_player) {
        if (m_player->GetState() == 3) {
            playing = true;
        }
    }
    return playing;
}

// 0x8007941C
void ClipInfo::Play() {
    if (m_player && m_clip) {
        m_player->Play(false);
    }
}

// 0x80079468
void ClipInfo::Apply(bool unused) {
    if (m_settings) {
        m_player->SetTrim(m_settings->volume / 127.0f);
        m_player->SetMinMaxDistance(m_settings->minDistance, m_settings->maxDistance);
        m_player->SetConeOutsideVolume(m_settings->unk0C);
        m_player->SetConeAngles(m_settings->unk10, m_settings->unk14);
    }
}

// 0x80079530
void ClipInfo::SetLooping(bool looping) {
    m_looping = looping;
}

// 0x80079538
void ClipInfo::SetPitch(float pitch) {
    if (m_player) {
        m_player->SetPitch(pitch);
    }
}

// 0x80079570
void ClipInfo::SetPosition(const radSoundVector& position) {
    if (m_player && m_clip) {
        m_player->SetPosition(position);
    }
}

// 0x800795B8
void ClipInfo::SetPositional(bool positional) {
    m_positional = positional;
}

// 0x800795C0
void ClipInfo::SetVelocity(const radSoundVector& velocity) {
    if (m_player && m_clip) {
        m_player->SetVelocity(velocity);
    }
}

// 0x80079608
void ClipInfo::SetVolume(float volume) {
    if (m_player) {
        m_owner->SetPlayerVolume(m_player, volume);
    }
}

// 0x80079638
void ClipInfo::SetClip(IRadSoundClip* clip) {
    if (m_clip) {
        m_clip->Release();
        m_clip = 0;
    }
    m_clip = clip;
    if (m_player) {
        m_player->SetClip(m_clip);
    }
}

// 0x800796B4
void ClipInfo::Stop() {
    if (m_player) {
        m_player->Stop();
    }
    if (m_object) {
        m_object->Stop();
    }
}
