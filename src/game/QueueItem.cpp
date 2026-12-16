// UNIT-NOTE: real TU .text 0x800749F4-0x80075560 (.data 0x8020FDC8-0x8020FE58). The rest of this
// provisional unit, 0x80075560-0x800757A4 (the UnkFlags bit array), belongs to the next TU,
// whose code is in src/game/unk_800757A4.cpp (with its __sinit at 0x800757A4).
#include "game/QueueItem.h"
#include "game/CGameSettings.h"
#include "game/soundInfo.h"
#include "game/DialogQueue.h"

extern "C" int sprintf(char* s, const char* format, ...);

// @data 0x80205BA0 __vt__19GlobalSoundCallback
// @data 0x80205F64 __vt__9IRefCount


// 0x800749F4
QueueItem::QueueItem(IVoiceDialog* dialog, int event, const char* file, int unk44, int index,
                     unsigned int volume, radMemoryAllocator allocator, int unk48,
                     unsigned int id) {
    m_event = event;
    m_position.x = 0.0f;
    m_position.y = 0.0f;
    m_position.z = 0.0f;
    m_queued = false;
    m_unk21 = false;
    m_unk22 = false;
    m_unk2C = false;
    m_unk30 = 0;
    m_velocity.x = 0.0f;
    m_velocity.y = 0.0f;
    m_velocity.z = 0.0f;
    m_unk40 = 0;
    m_unk44 = unk44;
    m_unk48 = unk48;
    m_player = 0;
    m_dialog = dialog;
    m_refCount = 1;
    m_index = index;
    m_orientation.x = 0.0f;
    m_orientation.y = 0.0f;
    m_orientation.z = 0.0f;
    m_id = id;
    m_up.x = 0.0f;
    m_up.y = 0.0f;
    m_up.z = 0.0f;
    m_dialog->AddRef();
    GlobalSound::GetInstance(&m_globalSound, this, allocator);
    ISoundInfo* info = 0;
    m_globalSound->FindObject((IRefCount**)&info, "SoundInfo");
    const char* dir = info->GetDirectory();
    info->Release();
    sprintf(m_file, "%s\\%s", dir, file);
    m_positional = fn_80074F48();
    if (volume > 127) {
        volume = 127;
    }
    m_volume = m_globalSound->VolumeToFloat(volume);
    DialogQueue::GetInstance(&m_queue, allocator);
    SetState(0);
    if (m_queue->Find(dialog) == 0) {
        Prepare();
    }
}

// 0x80074BC8
QueueItem::~QueueItem() {
    if (m_player != 0) {
        m_player->Stop();
        m_player->RemoveCallback(StreamCallback, this);
        m_queue->ReleaseStreamPlayer((IRadSoundStreamPlayer*)m_player);
        m_player = 0;
    }
    m_queue->Release();
    m_queue = 0;
    m_globalSound->Release();
    m_globalSound = 0;
    m_dialog->Release();
    m_dialog = 0;
}

// 0x80074CCC
void QueueItem::AddRef() {
    m_refCount++;
}

// 0x80074CDC
void QueueItem::Release() {
    m_refCount--;
    if (m_refCount == 0) {
        delete this;
    }
}

// 0x80074D2C
int QueueItem::GetEvent() {
    return m_event;
}

// 0x80074D34
int QueueItem::fn_80074D34() {
    return m_unk30;
}

// 0x80074D3C
int QueueItem::fn_80074D3C() {
    return m_unk40;
}

// 0x80074D44
int QueueItem::fn_80074D44() {
    return m_unk44;
}

// 0x80074D4C
int QueueItem::GetState() {
    return m_state;
}

// 0x80074D54
int QueueItem::fn_80074D54() {
    return m_unk48;
}

// 0x80074D5C
int QueueItem::GetIndex() {
    return m_index;
}

// 0x80074D64
unsigned int QueueItem::GetId() {
    return m_id;
}

// 0x80074D6C
IVoiceDialog* QueueItem::GetDialog() {
    return m_dialog;
}

// 0x80074D74
bool QueueItem::IsPlaying() {
    return m_state == 4;
}

// 0x80074D88
void QueueItem::Prepare() {
    if (m_queue->GetStreamPlayer((IRadSoundStreamPlayer**)&m_player)) {
        SetState(1);
        m_player->SetFile(0);
        m_player->SetPositional(m_positional);
        if (m_positional) {
            float minDist = 30.0f;
            float maxDist = 50.0f;
            float c = 360.0f;
            float d = 360.0f;
            float e = 1.0f;
            ISoundInfo* info = 0;
            m_globalSound->FindObject((IRefCount**)&info, "SoundInfo");
            if (info != 0) {
                info->fn_8006C76C(&minDist, &maxDist);
                e = info->fn_8006C78C();
                info->fn_8006C79C(&c, &d);
                info->Release();
            }
            m_player->SetMinMaxDistance(minDist, maxDist);
            m_player->vf84(e);
            m_player->vf8C(c, d);
        }
        m_player->AddCallback(StreamCallback, this);
        m_player->SetFile(m_file);
    }
}

// 0x80074F44
void QueueItem::fn_slot0() {}

// 0x80074F48
bool QueueItem::fn_80074F48() {
    bool positional = true;
    CGameSettings* settings = &lbl_80269DA4;
    if (settings->m_unk4 == 4) {
        return false;
    }
    switch (m_dialog->GetType()) {
    case 2:
        switch (m_event) {
        case 1:
        case 24:
        default:
            positional = false;
            break;
        case 15:
            positional = true;
            break;
        }
        break;
    case 1:
        positional = false;
        break;
    case 3:
        positional = true;
        break;
    }
    return positional;
}

// 0x80075010
void QueueItem::fn_80075010() {
    if (m_state == 4) {
        fn_8007515C();
        SetState(6);
        Stop();
    }
}

// 0x80075060
void QueueItem::Play() {
    SetState(4);
    DialogCallback* callback = 0;
    m_dialog->GetCallback(&callback);
    if (callback != 0) {
        callback->vf0C(m_event);
    }
    if (!m_queued) {
        m_queued = true;
        m_queue->DuckVolume();
    }
    unsigned int volume;
    if (m_positional) {
        volume = m_globalSound->fn_80063EC0();
    } else {
        volume = m_globalSound->fn_80063D40();
    }
    float scale = m_globalSound->VolumeToFloat(volume);
    m_player->SetVolume(scale * m_volume);
    m_player->Play(0);
}

// 0x80075150
void QueueItem::fn_80075150() {
    m_unk2C = true;
}

// 0x8007515C
void QueueItem::fn_8007515C() {
    if (m_queued) {
        m_queue->UnduckVolume();
        m_queued = false;
    }
}

// 0x800751A0
void QueueItem::SetPosition(float x, float y, float z) {
    if (m_positional) {
        m_position.x = x;
        m_position.y = y;
        m_position.z = z;
        switch (m_state) {
        case 0:
        case 6:
            break;
        default:
            m_player->vf74(&m_position, &m_orientation);
            break;
        }
    }
}

// 0x8007520C
void QueueItem::fn_8007520C(int value) {
    m_unk30 = value;
}

// 0x80075214
void QueueItem::SetVelocity(float x, float y, float z) {
    if (m_positional) {
        m_velocity.x = x;
        m_velocity.y = y;
        m_velocity.z = z;
        switch (m_state) {
        case 0:
        case 6:
            break;
        default:
            m_player->vf64(&m_velocity);
            break;
        }
    }
}

// 0x8007527C
void QueueItem::fn_8007527C(int value) {
    m_unk40 = value;
}

// 0x80075284
void QueueItem::SetState(int state) {
    m_state = state;
}

// 0x8007528C
void QueueItem::SetOrientation(float x, float y, float z) {
    if (m_positional) {
        m_orientation.x = x;
        m_orientation.y = y;
        m_orientation.z = z;
        switch (m_state) {
        case 0:
        case 6:
            break;
        default:
            m_player->vf74(&m_position, &m_orientation);
            break;
        }
    }
}

// 0x800752F8
void QueueItem::SetUp(float x, float y, float z) {
    if (m_positional) {
        m_up.x = x;
        m_up.y = y;
        m_up.z = z;
        switch (m_state) {
        case 0:
        case 6:
            break;
        default:
            m_player->vf6C(&m_up);
            break;
        }
    }
}

// 0x80075360
void QueueItem::Stop() {
    SetState(6);
    m_player->Stop();
}

inline void QueueItem::Finish() {
    fn_8007515C();
    if (m_state == 4) {
        DialogCallback* callback = 0;
        m_dialog->GetCallback(&callback);
        if (callback != 0) {
            callback->vf10(m_event);
        }
        Stop();
        m_queue->Service();
    }
}

// 0x80075398
// NONMATCHING: switch trees differ (outer: the original has an extra dead `bge` after the case-5
// test; inner: the original tests >=0 then ==1 for the low range; case lists 0/2/3 tried in many
// orders) and the original frame is 0x48 (each inlined Finish copy has 0x10 bytes of slots, ours 4).
void QueueItem::StreamCallback(void* userData, int event) {
    QueueItem* item = (QueueItem*)userData;
    switch (event) {
    case 0:
        item->Finish();
        break;
    case 3:
    case 4:
        break;
    case 5:
        switch (item->m_state) {
        case 1:
            item->m_state = 2;
            if (item->m_unk2C) {
                item->m_queue->OnLoaded(item->m_dialog, item->m_event);
            }
            break;
        case 4:
        case 5:
        case 6:
            item->Finish();
            break;
        }
        break;
    }
}

// @rename 0x80075558 @4@fn_slot0__9QueueItemFv
