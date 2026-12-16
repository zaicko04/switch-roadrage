// The CarSound TU: .text 0x800786F0-0x80078EF0, .data 0x80210450-0x80210558,
// .sdata 0x802A25A8-0x802A25C8.
// UNIT-NOTE: the provisional unit starts at 0x800786AC, but 0x800786AC-0x800786F0 (the
// CCarEngineSoundRender MI thunks and the weak PhRgdBody/PhObj inlines it calls) belong to the
// CCarEngineSoundRender TU; this TU starts with the CarSound constructor at 0x800786F0.
#include "game/CarSound.h"
#include "game/fCarPlayer.h"

// TODO(header): MSL stdio / radcore
extern "C" int sprintf(char* buf, const char* fmt, ...);
extern "C" void fn_801DA96C(IRadFile** file, const char* name, int, int, int, int, int, int); // radFileOpen
extern "C" void* fn_801D15B8(radMemoryAllocator allocator, unsigned int size, unsigned int align);
extern "C" void fn_801D1654(radMemoryAllocator allocator, void* p);
// end TODO(header)

inline float Fabs(float f) {
    int i = *(int*)&f & 0x7FFFFFFF;
    return *(float*)&i;
}

// 0x800786F0
CarSound::CarSound(const char* name, CarSoundCallback* callback, int unk)
    : m_loadState(0), m_loaded(false), m_callback(callback), m_refCount(1) {
    const char* format = "sound\\soundfx\\car\\%s.car";
    sprintf(m_fileName, format, name);
    m_callback = callback;
    fn_801DA96C(&m_file, m_fileName, 0, 0, 1, 0, 1, 0);
    m_file->GetSizeAsync(&m_fileSize);
    m_file->AddCompletionCallback(this, this);
}

// 0x800787F4
CarSound::~CarSound() {
    Unload();
    if (m_data) {
        fn_801D1654(0, m_data);
        m_data = 0;
    }
    if (m_file) {
        m_file->Release();
        m_file = 0;
    }
}

// 0x8007889C
void CarSound::AddRef() {
    m_refCount++;
}

// 0x800788AC
void CarSound::Release() {
    m_refCount--;
    if (m_refCount == 0) {
        delete this;
    }
}

// 0x800788FC
void CarSound::fn_800788FC() {
    if (m_loaded) {
        m_player->Start();
    }
}

// 0x8007892C
void CarSound::fn_8007892C() {
    if (m_loaded) {
        m_player->Stop();
    }
}

// 0x8007895C
void CarSound::Unload() {
    if (m_loaded) {
        fn_8007892C();
        m_player->Release();
        m_player = 0;
        m_loaded = false;
    }
}

// 0x800789BC
void CarSound::OnFileLoaded() {
    switch (m_loadState) {
    case 0:
        m_data = (char*)fn_801D15B8(0, m_fileSize, 0x80);
        m_file->ReadAsync(m_data, m_fileSize);
        m_file->AddCompletionCallback(this, this);
        m_loadState++;
        break;
    case 1: {
        m_file->Release();
        m_file = 0;
#ifdef PORT
        // The file is big-endian: 0xD4 bytes of 32-bit numbers (CarSoundData), then the five
        // name offsets; the names follow.
        port_swap32_array(m_data, 0xE8 / 4);
#endif
        Relocate((void**)(m_data + 0xD4));
        Relocate((void**)(m_data + 0xD8));
        Relocate((void**)(m_data + 0xDC));
        Relocate((void**)(m_data + 0xE0));
        Relocate((void**)(m_data + 0xE4));
        m_player = new fCarPlayer(0);
        m_player->Load(m_fileName, (CarSoundFile*)m_data);
        fn_801D1654(0, m_data);
        m_data = 0;
        IRadSoundHalSystem* system = fn_801F799C();
        system->AddRef();
        system->AddToLoadQueue(this);
        system->Release();
        break;
    }
    }
}

// 0x80078B64
void CarSound::OnLoadQueueComplete() {
    IRadSoundHalSystem* system = fn_801F799C();
    system->AddRef();
    system->RemoveFromLoadQueue(this);
    system->Release();
    m_callback->OnCarSoundLoaded();
    m_loaded = true;
}

// 0x80078C00
void CarSound::Relocate(void** p) {
    if (*p) {
        *p = (char*)*p + (int)m_data;
    }
}

// 0x80078C1C
void CarSound::fn_80078C1C() {
    if (m_loaded) {
        m_player->PlayIdle();
    }
}

// 0x80078C4C
void CarSound::fn_80078C4C() {
    if (m_loaded) {
        m_player->StopIdle();
    }
}

// 0x80078C7C
void CarSound::fn_80078C7C() {
    if (m_loaded) {
        m_player->PlayLand();
    }
}

// 0x80078CAC
void CarSound::OnFileOperationsComplete(void* userData) {
    ((CarSound*)userData)->OnFileLoaded();
}

// 0x80078CD0
void CarSound::fn_80078CD0(int frame) {
    if (m_loaded) {
        m_player->Update(frame);
    }
}

// 0x80078D00
void CarSound::fn_80078D00(int value) {
    if (m_loaded) {
        m_player->SetGear(value);
    }
}

// 0x80078D30
void CarSound::fn_80078D30(float value) {
    if (m_loaded) {
        m_player->SetSurfaceSpeed(Fabs(value));
    }
}

// 0x80078D88
void CarSound::fn_80078D88(float value) {
    if (m_loaded) {
        m_player->SetPeelOut(value);
    }
}

// 0x80078DB8
void CarSound::fn_80078DB8(float x, float y, float z) {
    if (m_loaded) {
        m_player->SetPosition(x, y, z);
    }
}

// 0x80078DE8
void CarSound::fn_80078DE8(int value) {
    if (m_loaded) {
        m_player->SetRpm(value);
    }
}

// 0x80078E18
void CarSound::fn_80078E18(float value) {
    if (m_loaded) {
        m_player->SetSkid(value);
    }
}

// 0x80078E48
void CarSound::fn_80078E48(float value) {
    if (m_loaded) {
        m_player->SetSqueal(value);
    }
}

// 0x80078E78
void CarSound::fn_80078E78(int value) {
    if (m_loaded) {
        m_player->SetSurface(value);
    }
}

// 0x80078EA8
void CarSound::fn_80078EA8(float x, float y, float z) {
    if (m_loaded) {
        m_player->SetVelocity(x, y, z);
    }
}

// @rename 0x80078ED8 @4@Release__8CarSoundFv
// @rename 0x80078EE0 @4@AddRef__8CarSoundFv
// @rename 0x80078EE8 @4@OnLoadQueueComplete__8CarSoundFv
