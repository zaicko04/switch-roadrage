// UNIT-NOTE: real TU .text 0x8006C500-0x8006CFDC (soundInfo + masterVolumeKnob):
// this unit from 0x8006C500 on, plus game/soundInfo_2.cpp (weak soundInfo AddRef/Release and
// dtor thunk) and game/masterVolumeKnob.cpp (the two masterVolumeKnob MI thunks), which include
// this file. The first two functions of this provisional unit (0x8006C488 ragePlayList dtor
// thunk, 0x8006C490 weak ref<IRadObjectList> dtor) are the tail of the ragePlayList TU
// (src/game/ragePlayList.cpp). .data 0x8020E938-0x8020EC60, .sdata2 0x802AA348-0x802AA368.
#include "game/masterVolumeKnob.h"
#include "game/soundInfo.h"

extern "C" char* strcpy(char* dst, const char* src);


// @data 0x80205F64 __vt__9IRefCount
// @data 0x80205BA0 __vt__19GlobalSoundCallback
// @data 0x8020EA70 __vt__17IMasterVolumeKnob
// @data 0x8020EBB8 __vt__10ISoundInfo

// 0x8006C500
soundInfo::soundInfo(radMemoryAllocator allocator) : radRefCount(0) {
    m_allocator = allocator;
    m_unk14 = 1.0f;
    m_unk18 = 360.0f;
    m_unk1C = 50.0f;
    m_unk20 = 10.0f;
    m_unk24 = 360.0f;
    m_unk28 = 1.0f;
    m_unk2C = 360.0f;
    m_unk30 = 50.0f;
    m_unk34 = 10.0f;
    m_unk38 = 360.0f;
    m_unk3C = 3;
    m_unk40 = false;
    m_unk41 = false;
    m_unk44 = 8;
    m_unk48 = true;
    m_unk4C = 50;
    m_unk50 = 1;
    m_unk54 = 0x31000;
    m_unk58 = 0x410000;
    m_unk9C = true;
    strcpy(m_directory, "sound\\dialog");
}

// 0x8006C618
soundInfo::~soundInfo() {}

// 0x8006C6A0
const char* soundInfo::GetDirectory() {
    return m_directory;
}

// 0x8006C6A8
unsigned int soundInfo::fn_8006C6A8() {
    return m_unk3C;
}

// 0x8006C6B0
bool soundInfo::fn_8006C6B0() {
    return m_unk40;
}

// 0x8006C6B8
bool soundInfo::fn_8006C6B8() {
    return m_unk41;
}

// 0x8006C6C0
unsigned int soundInfo::fn_8006C6C0() {
    return m_unk44;
}

// 0x8006C6C8
void soundInfo::fn_8006C6C8(bool value) {
    m_unk48 = value;
}

// 0x8006C6D0
bool soundInfo::fn_8006C6D0() {
    return m_unk48;
}

// 0x8006C6D8
unsigned int soundInfo::fn_8006C6D8() {
    return m_unk4C;
}

// 0x8006C6E0
unsigned int soundInfo::fn_8006C6E0() {
    return m_unk50;
}

// 0x8006C6E8
unsigned int soundInfo::fn_8006C6E8() {
    return m_unk54;
}

// 0x8006C6F0
unsigned int soundInfo::fn_8006C6F0() {
    return m_unk58;
}

// 0x8006C6F8
void soundInfo::SetDirectory(const char* dir) {
    strcpy(m_directory, dir);
}

// 0x8006C71C
void soundInfo::fn_8006C71C(bool value) {
    m_unk40 = value;
}

// 0x8006C724
void soundInfo::fn_8006C724(bool value) {
    m_unk41 = value;
}

// 0x8006C72C
void soundInfo::fn_8006C72C(unsigned int value) {}

// 0x8006C730
void soundInfo::fn_8006C730(unsigned int value) {}

// 0x8006C734
void soundInfo::fn_8006C734(unsigned int value) {}

// 0x8006C738
void soundInfo::fn_8006C738(unsigned int value) {
    m_unk54 = value;
}

// 0x8006C740
void soundInfo::fn_8006C740(unsigned int value) {
    m_unk58 = value;
}

// 0x8006C748
void soundInfo::fn_8006C748(bool value) {
    m_unk9C = value;
}

// 0x8006C750
bool soundInfo::fn_8006C750() {
    return m_unk9C;
}

// 0x8006C758
void soundInfo::fn_8006C758(unsigned int value) {
    if (value == 0) {
        value = 1;
    }
    m_unk44 = value;
}

// 0x8006C76C
void soundInfo::fn_8006C76C(float* a, float* b) {
    *a = m_unk34;
    *b = m_unk30;
}

// 0x8006C780
void soundInfo::fn_8006C780(float a, float b) {
    m_unk34 = a;
    m_unk30 = b;
}

// 0x8006C78C
float soundInfo::fn_8006C78C() {
    return m_unk28;
}

// 0x8006C794
void soundInfo::fn_8006C794(float value) {
    m_unk28 = value;
}

// 0x8006C79C
void soundInfo::fn_8006C79C(float* a, float* b) {
    *a = m_unk2C;
    *b = m_unk38;
}

// 0x8006C7B0
void soundInfo::fn_8006C7B0(float a, float b) {
    m_unk2C = a;
    m_unk38 = b;
}

// 0x8006C7BC
void soundInfo::fn_8006C7BC(float* a, float* b) {
    *a = m_unk20;
    *b = m_unk1C;
}

// 0x8006C7D0
void soundInfo::fn_8006C7D0(float a, float b) {
    m_unk20 = a;
    m_unk1C = b;
}

// 0x8006C7DC
float soundInfo::fn_8006C7DC() {
    return m_unk14;
}

// 0x8006C7E4
void soundInfo::fn_8006C7E4(float value) {
    m_unk14 = value;
}

// 0x8006C7EC
void soundInfo::fn_8006C7EC(float* a, float* b) {
    *a = m_unk18;
    *b = m_unk24;
}

// 0x8006C800
void soundInfo::fn_8006C800(float a, float b) {
    m_unk18 = a;
    m_unk24 = b;
}

// 0x8006C80C
extern "C" IRefCount* fn_8006C80C(radMemoryAllocator allocator) {
    return new (allocator) soundInfo(allocator);
}

static inline float VolumeToFloat(unsigned int volume) {
    if (volume > 127) {
        volume = 127;
    }
    float f = volume / 127.0f;
    return f;
}

static inline float Clamp01(float v) {
    if (v < 0.0f) {
        v = 0.0f;
    } else if (v > 1.0f) {
        v = 1.0f;
    }
    return v;
}

static inline unsigned int FloatToVolume(float v) {
    // Written with a local: CW emits a literal multiply operand first (fmuls f, k, v), the
    // original has (v, k).
    float scale = 127.0f;
    float f = v * scale;
    return f;
}

// 0x8006C850
masterVolumeKnob::masterVolumeKnob(radMemoryAllocator allocator)
    : radRefCount(0),
      m_allocator(allocator),
      m_unk18(127),
      m_unk1C(127),
      m_master(1.0f),
      m_unk24(false),
      m_masterVolume(127),
      m_unk2C(127),
      m_musicKnob(0),
      m_unk38(127),
      m_unk3C(127) {
    GlobalSound::GetInstance(&m_globalSound, this, allocator);
    m_globalSound->FindObject(&m_musicKnob, "MusicMasterVolumeKnob");
}

// 0x8006C94C
masterVolumeKnob::~masterVolumeKnob() {
    if (m_musicKnob) {
        m_musicKnob->Release();
        m_musicKnob = 0;
    }
    m_globalSound->Release();
    m_globalSound = 0;
}

// 0x8006CA28
unsigned int masterVolumeKnob::GetMasterVolume() {
    return m_masterVolume;
}

// 0x8006CA30
void masterVolumeKnob::SetMasterVolume(unsigned int v) {
    if (v > 127) {
        v = 127;
    }
    m_masterVolume = v;
    m_master = VolumeToFloat(m_masterVolume);
    fn_8006CB98(m_unk18);
    fn_8006CCC8(m_unk1C);
    fn_8006CD60(m_unk38);
    fn_8006CC30(m_unk3C);
    fn_8006CDF8(m_unk2C);
}

// 0x8006CB14
unsigned int masterVolumeKnob::fn_8006CB14() {
    return FloatToVolume(Clamp01(m_master * VolumeToFloat(m_unk18)));
}

// 0x8006CB98
void masterVolumeKnob::fn_8006CB98(unsigned int v) {
    if (v > 127) {
        v = 127;
    }
    m_unk18 = v;
}

// 0x8006CBAC
unsigned int masterVolumeKnob::fn_8006CBAC() {
    return FloatToVolume(Clamp01(m_master * VolumeToFloat(m_unk3C)));
}

// 0x8006CC30
void masterVolumeKnob::fn_8006CC30(unsigned int v) {
    if (v > 127) {
        v = 127;
    }
    m_unk3C = v;
}

// 0x8006CC44
unsigned int masterVolumeKnob::fn_8006CC44() {
    return FloatToVolume(Clamp01(m_master * VolumeToFloat(m_unk1C)));
}

// 0x8006CCC8
void masterVolumeKnob::fn_8006CCC8(unsigned int v) {
    if (v > 127) {
        v = 127;
    }
    m_unk1C = v;
}

// 0x8006CCDC
unsigned int masterVolumeKnob::fn_8006CCDC() {
    return FloatToVolume(Clamp01(m_master * VolumeToFloat(m_unk38)));
}

// 0x8006CD60
void masterVolumeKnob::fn_8006CD60(unsigned int v) {
    if (v > 127) {
        v = 127;
    }
    m_unk38 = v;
}

// 0x8006CD74
unsigned int masterVolumeKnob::fn_8006CD74() {
    return FloatToVolume(Clamp01(m_master * VolumeToFloat(m_unk2C)));
}

// 0x8006CDF8
void masterVolumeKnob::fn_8006CDF8(unsigned int v) {
    if (v > 127) {
        v = 127;
    }
    float f = v / 127.0f * m_master;
    if (f < 0.0f) {
        f = 0.0f;
    } else if (f > 1.0f) {
        f = 1.0f;
    }
    unsigned int volume = FloatToVolume(f);
    if (volume > 127) {
        volume = 127;
    }
    m_unk2C = volume;
    m_globalSound->ApplySettings();
}

// 0x8006CE9C
void masterVolumeKnob::fn_slot0() {
    m_unk24 = true;
}

// 0x8006CEA8
extern "C" IRefCount* fn_8006CEA8(radMemoryAllocator allocator) {
    return new (allocator) masterVolumeKnob(allocator);
}

// 0x8006CEEC
void masterVolumeKnob::AddRef() {
    radRefCount::AddRef();
}

// 0x8006CEFC
void masterVolumeKnob::Release() {
    radRefCount::Release();
}

// @rename 0x8006CF58 AddRef__9soundInfoFv
// @rename 0x8006CF68 Release__9soundInfoFv
// @rename 0x8006CFC4 @4@__dt__9soundInfoFv
// @rename 0x8006CFCC @4@__dt__16masterVolumeKnobFv
// @rename 0x8006CFD4 @16@fn_slot0__16masterVolumeKnobFv

// (merged from game/soundInfo_2.cpp)
// @rename 0x8006CF58 AddRef__9soundInfoFv
// @rename 0x8006CF68 Release__9soundInfoFv
// @rename 0x8006CFC4 @4@__dt__9soundInfoFv
// @rename 0x8006C618 __dt__9soundInfoFv
// (merged from game/masterVolumeKnob.cpp)
// @rename 0x8006CFCC @4@__dt__16masterVolumeKnobFv
// @rename 0x8006CFD4 @16@fn_slot0__16masterVolumeKnobFv
// @rename 0x8006C94C __dt__16masterVolumeKnobFv
// @rename 0x8006CE9C fn_slot0__16masterVolumeKnobFv
