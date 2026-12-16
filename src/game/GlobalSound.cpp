// GlobalSound TU: .text 0x800637DC-0x80065518, .data 0x8020DF10-0x8020E0E8,
// .sdata 0x802A1EF0-0x802A1F18, .sdata2 0x802AA2C8-0x802AA2F0 (no __sinit).

// @data 0x80205F64 __vt__9IRefCount
// @data 0x8020E0C0 __vt__29IRadSoundHalLoadQueueCallback
#include "game/GlobalSound.h"
#include "game/masterVolumeKnob.h" // IMasterVolumeKnob
#include "game/PlayerManager.h"
#include "game/LevelSound.h"

// TODO(header): object factories registered with the sound name space
extern "C" IRefCount* fn_8006A81C(radMemoryAllocator allocator); // soundPlayer
extern "C" IRefCount* fn_8007117C(radMemoryAllocator allocator); // voiceDialogManager
extern "C" IRefCount* fn_8006C80C(radMemoryAllocator allocator); // soundInfo
extern "C" IRefCount* fn_8006B9D8(radMemoryAllocator allocator); // ragePlayList
extern "C" IRefCount* fn_8006CEA8(radMemoryAllocator allocator); // masterVolumeKnob
// end TODO(header)

// TODO(header): CGameSettings (game/CGameSettings.h clashes with the GlobalSoundCallback block)
class CGameSettings {
public:
    int GetVolume0();
    int GetVolume1();
    int GetVolume2();

    char m_unk0[0x2FC];
};
extern "C" CGameSettings lbl_80269DA4;
// end TODO(header)

// 0x800637DC
GlobalSound::GlobalSound(GlobalSoundCallback* callback, radMemoryAllocator allocator)
    : m_allocator(allocator),
      m_numCallbacks(0),
      m_unk2C(127),
      m_unk34(127),
      m_loaded(false),
      m_unk3C(127),
      m_musicVolume(127),
      m_musicLibrary(0),
      m_unk4C(callback),
      m_unk54(-1),
      m_knob(0),
      m_musicCallback(0),
      m_streamPlayer(0),
      m_nameSpace(0),
      m_unk70(127),
      m_playerManager(0),
      m_scriptLoader(0),
      m_musicRegion(0),
      m_refCount(1),
      m_unk8C(127),
      m_unk90(true) {
    for (int i = 0; i < 8; i++) {
        m_callbacks[i] = 0;
    }
    AddCallback(callback);
    fn_801E41DC(0);
    fn_801F79A4(allocator);
    m_system = fn_801F799C();
    m_system->AddRef();
    m_system->Initialize(0xE00000, 2);
    fn_801E41DC(m_allocator);
    fn_801EC7F0();
    radTypeInfoSystemInitialize(m_allocator);
    fn_801E5A00(m_allocator);
    m_listener = fn_801EE980();
    m_listener->AddRef();
    fn_801E6CAC("soundPlayer", (radFactoryCreateFunction)fn_8006A81C);
    fn_801E6CAC("voiceDialogManager", (radFactoryCreateFunction)fn_8007117C);
    fn_801E6CAC("duckInfo", (radFactoryCreateFunction)fn_80063664);
    fn_801E6CAC("soundInfo", (radFactoryCreateFunction)fn_8006C80C);
    fn_801E6CAC("ragePlayList", (radFactoryCreateFunction)fn_8006B9D8);
    fn_801E6CAC("masterVolumeKnob", (radFactoryCreateFunction)fn_8006CEA8);
    fn_801DA9AC(&m_musicLibrary, "sound\\music\\music.rcf", 0, 0, 0);
    m_musicLibrary->WaitForCompletion();
    m_typeLoader = radTypeInfoSystemGet();
    m_typeLoader->AddRef();
    m_loadStage = 0;
    LoadNext();
}

// 0x80063A10
GlobalSound::~GlobalSound() {
    if (m_loaded) {
        fn_80064658();
    }
    if (m_scriptLoader) {
        m_scriptLoader->Release();
    }
    if (m_typeLoader) {
        m_typeLoader->Release();
    }
    m_musicLibrary->Release();
    m_musicLibrary = 0;
    if (m_playerManager) {
        m_playerManager->Release();
        m_playerManager = 0;
    }
    if (m_musicRegion) {
        m_musicRegion->Release();
        m_musicRegion = 0;
    }
    m_system->Release();
    m_system = 0;
    radTypeInfoSystemTerminate();
    fn_801E5D7C();
    fn_801E422C();
    fn_801F79D8();
    fn_801E422C();
    lbl_802A9028 = 0;
}

// 0x80063B50
void GlobalSound::AddRef() {
    m_refCount++;
}

// 0x80063B60
void GlobalSound::Release() {
    m_refCount--;
    if (m_refCount == 0) {
        delete this;
    }
}

// 0x80063BB0
void GlobalSound::AddCallback(GlobalSoundCallback* callback) {
    if (m_loaded) {
        callback->fn_slot0();
    } else {
        m_callbacks[m_numCallbacks] = callback;
        m_numCallbacks++;
    }
}

// 0x80063C0C
void GlobalSound::fn_80063C0C(const char* name, IRefCount* obj) {
    if (m_nameSpace) {
        m_nameSpace->AddInstance(name, obj);
    }
}

// 0x80063C44
unsigned int GlobalSound::FloatToVolume(float value) {
    float v = value;
    if (v > 1.0f) {
        v = 1.0f;
    } else if (v < 0.0f) {
        v = 0.0f;
    }
    unsigned int volume = 127.0f * v;
    return volume;
}
// 0x80063C90
unsigned int GlobalSound::fn_80063C90() {
    unsigned int volume = m_unk2C;
    if (m_knob) {
        float f = VolumeToFloat(volume) * VolumeToFloat(m_knob->fn_8006CB14());
        volume = FloatToVolume(f);
    }
    return volume;
}

// 0x80063D40
unsigned int GlobalSound::fn_80063D40() {
    unsigned int volume = m_unk34;
    if (m_knob) {
        volume = FloatToVolume(VolumeToFloat(volume) * VolumeToFloat(m_knob->fn_8006CC44()));
    }
    return volume;
}

// 0x80063DF0
void GlobalSound::fn_80063DF0(IRefCount** out) {
    FindObject(out, "MusicMasterTrimKnob");
}

// 0x80063E18
unsigned int GlobalSound::fn_80063E18() {
    unsigned int volume = m_musicVolume;
    if (m_knob) {
        float knob = VolumeToFloat(m_knob->fn_8006CD74());
        volume = FloatToVolume(knob * VolumeToFloat(m_musicVolume));
    }
    return volume;
}

// 0x80063EC0
unsigned int GlobalSound::fn_80063EC0() {
    unsigned int volume = m_unk70;
    if (m_knob) {
        volume = FloatToVolume(VolumeToFloat(volume) * VolumeToFloat(m_knob->fn_8006CCDC()));
    }
    return volume;
}

// 0x80063F70
void GlobalSound::FindObject(IRefCount** out, const char* name) {
    IRefCount* obj = 0;
    if (m_nameSpace) {
        obj = m_nameSpace->GetInstance(name);
        if (obj) {
            obj->AddRef();
        }
    }
    *out = obj;
}

// 0x80063FE4
unsigned int GlobalSound::fn_80063FE4() {
    unsigned int volume = m_unk8C;
    if (m_knob) {
        float knob = VolumeToFloat(m_knob->fn_8006CBAC());
        volume = FloatToVolume(knob * VolumeToFloat(m_unk8C));
    }
    return volume;
}

// 0x8006408C
void GlobalSound::fn_8006408C(IRefCount** out) {
    *out = m_musicRegion;
}

// fn_80064098 is also called from the LevelSound TU, where it is not inlined.
#pragma dont_inline on
// 0x80064098
void GlobalSound::fn_80064098(IRadNameSpace** nameSpace, const char* name, IRadScript** loader,
                              const char* fileName, radSoundCallbackFn fn, void* userData) {
    IRadNameSpace* ns = fn_801E5F70(0);
    ns->AddRef();
    *nameSpace = ns;
    ns->LinkNameSpace(m_nameSpace);
    fn_80064130(ns, name, loader, fileName, fn, userData);
}

// 0x80064130
void GlobalSound::fn_80064130(IRadNameSpace* nameSpace, const char* name, IRadScript** loader,
                              const char* fileName, radSoundCallbackFn fn, void* userData) {
    nameSpace->SetName(name);
    IRadScript* l = fn_801E40E8(0);
    l->AddRef();
    l->SetNameSpace(nameSpace);
    *loader = l;
    l->Load(fileName, 0);
    fn(userData);
}

#pragma dont_inline reset

// @stripped
// (string pool order: "TheListener" and the globals script come before "typ\\tibld.typ")
void GlobalSound::fn_stripped_LoadGlobals() {
    m_nameSpace->AddInstance("TheListener", m_listener);
    fn_80064130(m_nameSpace, "Globals", &m_scriptLoader, "sound\\scripts\\globals.spt", fn_80064CB8, this);
}

// 0x800641E4
void GlobalSound::LoadNext() {
    if (m_loadStage == 0) {
        m_typeLoader->LoadTypeInfo("typ\\tibld.typ", fn_80064BBC, this);
        m_loadStage++;
    } else {
        m_typeLoader->Release();
        m_typeLoader = 0;
        m_nameSpace = fn_801E5F70(0);
        m_nameSpace->AddRef();
        m_nameSpace->AddInstance("TheListener", m_listener);
        fn_80064130(m_nameSpace, "Globals", &m_scriptLoader, "sound\\scripts\\globals.spt", fn_80064CB8, this);
    }
}

// 0x800642D8
float GlobalSound::VolumeToFloat(unsigned int volume) {
    if (volume > 127) {
        volume = 127;
    }
    float v = volume;
    float f = v / 127.0f;
    return f;
}

// 0x80064310
void GlobalSound::fn_80064310(bool value) {
    if (m_duckFade) {
        fn_80064348(m_duckFade, 500, value);
    }
}

// 0x80064348
void GlobalSound::fn_80064348(IRadSoundFade* fader, unsigned int ms, bool value) {
    if (value) {
        value = true;
    }
    fader->Fade(value);
}

// 0x80064388
void GlobalSound::fn_80064388(void* userData, int event) {}

// 0x8006438C
void GlobalSound::fn_8006438C(void* userData, int event) {
    GlobalSound* self = (GlobalSound*)userData;
    switch (event) {
    case 0:
        break;
    case 2:
        break;
    case 1:
        if (self->m_musicCallback) {
            MusicCallback* cb = self->m_musicCallback;
            cb->vf10();
            IRadSoundFade* fader = self->m_masterFade;
            float a = 0.0f;
            float b = 0.0f;
            fader->GetRange(&a, &b);
            fader->SetValue(b);
            fader->Fade(true);
            IRadSoundMultiplier* obj = 0;
            self->FindObject((IRefCount**)&obj, "MusicMasterTrimMult");
            if (obj) {
                obj->SetValueA(b);
                obj->Release();
            }
        }
        break;
    }
}

// 0x800644CC
void GlobalSound::fn_800644CC(IRefCount* fileName) {
    m_streamPlayer->SetDataSource(0);
    m_streamPlayer->SetFile((const char*)fileName);
}

// 0x80064530
void GlobalSound::fn_80064530() {
    if (m_streamPlayer) {
        ApplySettings();
        m_streamPlayer->Play(false);
    }
}

// 0x80064584
void GlobalSound::fn_80064584() {
    if (m_streamPlayer) {
        m_streamPlayer->Stop();
    }
}

// 0x800645BC
void GlobalSound::fn_800645BC() {
    m_masterFade->Fade(false);
}

// 0x800645F0
void GlobalSound::fn_800645F0(void* userData, int event) {
    GlobalSound* self = (GlobalSound*)userData;
    MusicCallback* callback = self->m_musicCallback;
    if (callback) {
        switch (event) {
        case 0:
            callback->vf0C();
            break;
        case 5:
            callback->vf08();
            break;
        }
    }
}

// 0x80064658
void GlobalSound::fn_80064658() {
    if (m_duckFade) {
        m_duckFade->RemoveObject(m_streamPlayer, 0);
        m_duckFade->Release();
        m_masterFade->RemoveObject(m_streamPlayer, 0);
        m_masterFade->UnregisterCallback(fn_8006438C, this);
        m_masterFade->Release();
    }
    ReleaseStreamPlayer();
}

// @stripped
// (string pool order: the fader names come before "MusicStreamPlayer")
void GlobalSound::fn_stripped_FindFaders() {
    GetObject((IRefCount**)&m_masterFade, "MusicMasterFade");
    GetObject((IRefCount**)&m_duckFade, "MusicDuckFade");
}

// @stripped
// (auto-inlined into OnLoadQueueComplete; its FindObject calls are depth 2 there, so stay calls)
void GlobalSound::InitMusic() {
    if (m_streamPlayer) {
        m_streamPlayer->Stop();
        m_streamPlayer->UnregisterEventCallback(fn_800645F0, this);
        m_streamPlayer->Release();
        m_streamPlayer = 0;
    }
    GetObject((IRefCount**)&m_streamPlayer, "MusicStreamPlayer");
    m_streamPlayer->RegisterEventCallback(fn_800645F0, this);
    GetObject((IRefCount**)&m_masterFade, "MusicMasterFade");
    m_masterFade->RegisterCallback(fn_8006438C, this);
    GetObject((IRefCount**)&m_duckFade, "MusicDuckFade");
    m_duckFade->RegisterCallback(fn_80064388, this);
    m_streamPlayer->SetMemoryRegion(m_musicRegion);
}

// 0x80064760
void GlobalSound::SetMusicVolume(unsigned int volume) {
    if (volume > 127) {
        volume = 127;
    }
    m_musicVolume = volume;
    IRadSoundKnob* obj = 0;
    FindObject((IRefCount**)&obj, "MusicMasterVolumeKnob");
    if (obj) {
        obj->SetValue(VolumeToFloat(fn_80063E18()));
        obj->Release();
    }
}

// 0x800648D8
void GlobalSound::OnLoadQueueComplete() {
    IRadSoundHalMemoryRegion* factory = m_system->GetRootMemoryRegion();
    factory->AddRef();
    ISoundInfo* soundInfo = 0;
    FindObject((IRefCount**)&soundInfo, "SoundInfo");
    unsigned int size = soundInfo->fn_8006C6F0();
    soundInfo->Release();
    m_musicRegion = factory->CreateChildRegion(size);
    m_musicRegion->AddRef();
    factory->Release();
    InitMusic();
    PlayerManager::fn_8006785C(&m_playerManager, m_allocator);
    FindObject((IRefCount**)&m_knob, "MasterVolumeKnob");
    m_loaded = true;
    for (unsigned int i = 0; i < m_numCallbacks; i++) {
        GlobalSoundCallback* cb = m_callbacks[i];
        if (cb) {
            cb->fn_slot0();
            m_callbacks[i] = 0;
        }
    }
    m_system->RemoveFromLoadQueue(this);
}

// 0x80064BBC
void GlobalSound::fn_80064BBC(void* userData) {
    GlobalSound* self = (GlobalSound*)userData;
    if (self->m_loadStage == 0) {
        self->m_typeLoader->LoadTypeInfo("typ\\tibld.typ", fn_80064BBC, self);
        self->m_loadStage++;
    } else {
        self->m_typeLoader->Release();
        self->m_typeLoader = 0;
        self->m_nameSpace = fn_801E5F70(0);
        self->m_nameSpace->AddRef();
        self->m_nameSpace->AddInstance("TheListener", self->m_listener);
        self->fn_80064130(self->m_nameSpace, "Globals", &self->m_scriptLoader, "sound\\scripts\\globals.spt",
                          fn_80064CB8, self);
    }
}

// 0x80064CB0
void GlobalSound::SetMusicCallback(MusicCallback* callback) {
    m_musicCallback = callback;
}

// 0x80064CB8
void GlobalSound::fn_80064CB8(void* userData) {
    GlobalSound* self = (GlobalSound*)userData;
    self->m_scriptLoader->Run("*", "*");
    self->m_scriptLoader->Release();
    self->m_scriptLoader = 0;
    self->m_system->AddToLoadQueue(self);
}

// 0x80064D30
void GlobalSound::fn_80064D30() {
    m_system->Service();
    m_system->ServiceOncePerFrame();
    fn_801D469C();
}

// 0x80064D84
void GlobalSound::fn_80064D84(unsigned int volume) {
    if (volume > 127) {
        volume = 127;
    }
    m_unk34 = volume;
}

// 0x80064D98
void GlobalSound::SetListener(const radSoundVector& position, const radSoundVector& velocity,
                              const radSoundVector& front, const radSoundVector& up) {
    if (m_loaded) {
        radSoundVector p(position);
        m_listener->SetPosition(p);
        radSoundVector v(velocity);
        m_listener->SetVelocity(v);
        radSoundVector f(front);
        radSoundVector u(up);
        m_listener->SetOrientation(&f, &u);
    }
}

// 0x80064E9C
void GlobalSound::ClearMusicCallback() {
    m_musicCallback = 0;
}

// 0x80064EA8
// NONMATCHING: the original calls FindObject from the inlined SetMusicVolume (depth-2 inline
// is refused there); here it is inlined. Every fix found adds a stack slot (frame 0x50 vs 0x48),
// plus fmuls operand order (89.7%).
void GlobalSound::ApplySettings() {
    if (m_knob) {
        int setting = lbl_80269DA4.GetVolume0();
        unsigned int v = m_knob->fn_8006CBAC() / 9.0f * setting;
        if (v > 127) {
            v = 127;
        }
        m_unk8C = v;
        v = m_knob->fn_8006CB14() / 9.0f * setting;
        if (v > 127) {
            v = 127;
        }
        m_unk2C = v;
        setting = lbl_80269DA4.GetVolume1();
        SetMusicVolume(m_knob->fn_8006CD74() / 9.0f * setting);
        setting = lbl_80269DA4.GetVolume2();
        fn_80064D84(m_knob->fn_8006CC44() / 9.0f * setting);
        v = m_knob->fn_8006CCDC() / 9.0f * setting;
        if (v > 127) {
            v = 127;
        }
        m_unk70 = v;
    }
}

// 0x80065210
void GlobalSound::GetInstance(GlobalSound** out, GlobalSoundCallback* callback, radMemoryAllocator allocator) {
    if (lbl_802A9028 == 0) {
        lbl_802A9028 = new GlobalSound(callback, allocator);
    } else {
        lbl_802A9028->AddRef();
        lbl_802A9028->AddCallback(callback);
    }
    *out = lbl_802A9028;
}

// 0x800652EC
bool GlobalSound::fn_800652EC() {
    if (m_system->GetOutputMode() == radSoundOutputMode_Stereo) {
        return true;
    }
    return false;
}

// 0x80065330
void GlobalSound::fn_80065330(bool value) {
    if (value != fn_800652EC()) {
        if (value == true) {
            m_system->SetOutputMode(radSoundOutputMode_Stereo);
        } else {
            m_system->SetOutputMode(radSoundOutputMode_Mono);
        }
    }
}

// TODO(header): MSL ctype (tolower map, ctype.h inline)
extern "C" unsigned char lbl_801FE5F8[256]; // __lower_map
inline int msl_tolower(int c) {
    return c == -1 ? -1 : (int)lbl_801FE5F8[(unsigned char)c];
}
// end TODO(header)

// 0x800653D8
// Case-insensitive compare (radcore string helper; called from pure3d and TextureBuilder).
// NONMATCHING: r8/r9 swapped for the two tolower operands (99.06%).
extern "C" int fn_800653D8(const char* a, const char* b) {
    if (a == 0 && b == 0) {
        return 0;
    }
    if (a != 0 && b == 0) {
        return -1;
    }
    if (a == 0 && b != 0) {
        return 1;
    }
    while (*a != 0 && *b != 0) {
        if (msl_tolower(*a) < msl_tolower(*b)) {
            return -1;
        }
        if (msl_tolower(*a) > msl_tolower(*b)) {
            return 1;
        }
        a++;
        b++;
    }
    if (*a == *b) {
        return 0;
    }
    if (*a == 0) {
        return -1;
    }
    return 1;
}
