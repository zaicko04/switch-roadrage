// The PlayerManager TU: .text 0x80066D24-0x80067904.
#include "game/PlayerManager.h"
#include "game/GlobalSound.h"
#include "game/soundInfo.h"                // ISoundInfo
#include "radcore/radsoundclip.h"         // IRadSoundClipPlayer, fn_801F2BC4
#include "radcore/radsoundstreamplayer.h" // IRadSoundStreamPlayer, fn_801F51AC

#include "game/DialogQueue.h"

static PlayerManager* lbl_802A9038;

// @data 0x80205F64 __vt__9IRefCount
// @data 0x80205BA0 __vt__19GlobalSoundCallback
// @data 0x8020E3A4 __vt__18DuckVolumeCallback
// @data 0x8020E398 __vt__18SoundClassCallback

// 0x80066D24
PlayerManager::PlayerManager(radMemoryAllocator allocator) {
    m_allocator = allocator;
    m_unk14 = false;
    m_numClipPlayers = 0;
    m_numStreamPlayers = 0;
    m_clipPlayers = 0;
    m_streamPlayers = 0;
    m_unk30 = false;
    m_refCount = 1;
    GlobalSound::GetInstance(&m_globalSound, this, m_allocator);
    fn_80067238();
}

// 0x80066DF0
PlayerManager::~PlayerManager() {
    if (m_clipPlayers != 0) {
        for (unsigned int i = 0; i < m_numClipPlayers; i++) {
            m_clipPlayers[i].m_player->Stop();
            m_clipPlayers[i].m_player->Release();
            m_clipPlayers[i].m_player = 0;
        }
        fn_801D1654(0, m_clipPlayers);
        m_clipPlayers = 0;
    }
    if (m_streamPlayers != 0) {
        for (unsigned int j = 0; j < m_numStreamPlayers; j++) {
            m_streamPlayers[j].m_player->Stop();
            m_streamPlayers[j].m_player->Release();
            m_streamPlayers[j].m_player = 0;
        }
        fn_801D1654(0, m_streamPlayers);
        m_streamPlayers = 0;
    }
    if (m_dialogQueue != 0) {
        m_dialogQueue->RemoveDuckCallback(this);
        m_dialogQueue->Release();
        m_dialogQueue = 0;
    }
    ((IRefCount*)m_globalSound)->Release();
    m_globalSound = 0;
    lbl_802A9038 = 0;
}

// 0x80066FAC
void PlayerManager::AddRef() {
    m_refCount++;
}

// 0x80066FBC
void PlayerManager::Release() {
    m_refCount--;
    if (m_refCount == 0) {
        delete this;
    }
}

// 0x8006700C
void PlayerManager::fn_8006700C(IRadSoundClipPlayer* player) {
    for (unsigned int i = 0; i < m_numClipPlayers; i++) {
        if (m_clipPlayers[i].m_inUse && m_clipPlayers[i].m_player == player) {
            player->SetClip(0);
            m_clipPlayers[i].m_inUse = false;
            break;
        }
    }
}

// 0x800670B0
void PlayerManager::fn_800670B0(IRadSoundStreamPlayer* player) {
    player->Stop();
    player->SetFile(0);
    unsigned int i = 0;
    bool found = false;
    for (; i < m_numStreamPlayers && !found; i++) {
        if (m_streamPlayers[i].m_inUse && m_streamPlayers[i].m_player == player) {
            m_streamPlayers[i].m_inUse = false;
            found = true;
        }
    }
}

// 0x8006716C
void PlayerManager::fn_8006716C(IRadSoundClipPlayer** out) {
    if (!m_unk30) {
        m_dialogQueue->AddDuckCallback(this);
        m_unk30 = true;
    }
    if (m_clipPlayers == 0) {
        fn_80067238();
    }
    for (unsigned int i = 0; i < m_numClipPlayers; i++) {
        if (!m_clipPlayers[i].m_inUse) {
            m_clipPlayers[i].m_inUse = true;
            *out = m_clipPlayers[i].m_player;
            break;
        }
    }
}

// 0x80067238
void PlayerManager::fn_80067238() {
    ISoundInfo* info = 0;
    m_globalSound->FindObject((IRefCount**)&info, "SoundInfo");
    m_numClipPlayers = info->fn_8006C6D8();
    m_clipPlayers = (ClipEntry*)fn_801D15B8(0, m_numClipPlayers * sizeof(ClipEntry), 0x80);
    for (unsigned int i = 0; i < m_numClipPlayers; i++) {
        m_clipPlayers[i].m_player = fn_801F2BC4(m_allocator);
        m_clipPlayers[i].m_player->AddRef();
        m_clipPlayers[i].m_inUse = false;
    }
    unsigned int numType2 = info->fn_8006C6E0();
    m_numStreamPlayers = numType2 + info->fn_8006C6A8();
    info->Release();
    m_streamPlayers = (StreamEntry*)fn_801D15B8(0, m_numStreamPlayers * sizeof(StreamEntry), 0x80);
    IRefCount* unk = 0;
    m_globalSound->fn_8006408C(&unk);
    for (unsigned int j = 0; j < m_numStreamPlayers; j++) {
        IRadSoundStreamPlayer* player = fn_801F51AC(m_allocator);
        player->AddRef();
        player->SetBufferSize(0x31000);
        player->SetMemoryRegion((IRadSoundHalMemoryRegion*)unk);
        m_streamPlayers[j].m_player = player;
        m_streamPlayers[j].m_inUse = false;
        if (numType2 != 0) {
            m_streamPlayers[j].m_type = 2;
            numType2--;
        } else {
            m_streamPlayers[j].m_type = 1;
        }
    }
    unk->Release();
    DialogQueue::GetInstance(&m_dialogQueue, m_allocator);
}

// 0x8006744C
void PlayerManager::fn_8006744C(IRadSoundStreamPlayer** out, unsigned int type) {
    *out = 0;
    if (m_streamPlayers == 0) {
        fn_80067238();
    }
    unsigned int i = 0;
    bool found = false;
    for (; i < m_numStreamPlayers && !found; i++) {
        if (!m_streamPlayers[i].m_inUse
            && (type == m_streamPlayers[i].m_type || m_streamPlayers[i].m_type == 0)) {
            m_streamPlayers[i].m_inUse = true;
            found = true;
            m_streamPlayers[i].m_type = type;
            *out = m_streamPlayers[i].m_player;
        }
    }
}

// 0x80067524
void PlayerManager::UnduckVolume() {
    for (unsigned int i = 0; i < m_numClipPlayers; i++) {
        IRadSoundClipPlayer* player = m_clipPlayers[i].m_player;
        player->AddRef();
        IRadSoundClip* p = player->GetClip();
        if (p) {
            p->AddRef();
            p->SetTrim(1.0f);
            p->Release();
        }
        player->Release();
    }
}

// 0x800675F8
void PlayerManager::DuckVolume() {
    float volume = 0.5f;
    IDuckInfo* duck = 0;
    m_globalSound->FindObject((IRefCount**)&duck, "SfxDuckInfo");
    if (duck != 0) {
        volume = (float)duck->fn_80063648() / 127.0f;
        duck->Release();
    }
    for (unsigned int i = 0; i < m_numClipPlayers; i++) {
        IRadSoundClipPlayer* player = m_clipPlayers[i].m_player;
        player->AddRef();
        IRadSoundClip* p = player->GetClip();
        if (p) {
            p->AddRef();
            p->SetTrim(volume);
            p->Release();
        }
        player->Release();
    }
}

// 0x80067744
void PlayerManager::fn_slot0() {
    m_unk14 = true;
}

// 0x80067750
void PlayerManager::OnSoundClassLoaded() {}

// 0x80067754
void PlayerManager::fn_80067754() {
    for (unsigned int i = 0; i < m_numClipPlayers; i++) {
        IRadSoundClipPlayer* player = m_clipPlayers[i].m_player;
        player->AddRef();
        player->Stop();
        player->Release();
    }
    for (unsigned int j = 0; j < m_numStreamPlayers; j++) {
        IRadSoundStreamPlayer* player = m_streamPlayers[j].m_player;
        player->AddRef();
        player->Stop();
        player->Release();
    }
}

// 0x8006785C
void PlayerManager::fn_8006785C(PlayerManager** out, radMemoryAllocator allocator) {
    if (lbl_802A9038 == 0) {
        lbl_802A9038 = new PlayerManager(allocator);
    } else {
        lbl_802A9038->AddRef();
    }
    *out = lbl_802A9038;
}

// @rename 0x800678E4 @4@fn_slot0__13PlayerManagerFv
// @rename 0x800678EC @8@UnduckVolume__13PlayerManagerFv
// @rename 0x800678F4 @8@DuckVolume__13PlayerManagerFv
// @rename 0x800678FC @12@OnSoundClassLoaded__13PlayerManagerFv
