// UNIT-NOTE: radcore/radsoundvoicegcn.cpp: .text 0x801F7A7C-0x801F97B4, .ctors 0x801FC5C0-0x801FC5C4,
// .sdata 0x802A8B00-0x802A8B28 (aux gains, encoding names), .sdata2 0x802ABFA0-0x802ABFE0,
// .sbss 0x802A9B78 (silent buffer) / 0x802A9B7C (voice list head), .bss 0x802A01A8 (destructor
// chain entry).
// GameCube-only backend: done at the GC bar (regalloc / scheduling only).
#include "radcore/radsoundvoicegcn.h"
#include "sdk/os.h" // DCFlushRange
#include "sdk/ar.h" // ARQRequest, fn_800DDFD8 (ARQPostRequest)

extern "C" {
void* memset(void* dst, int value, unsigned long n);
float fn_801EA7BC(float value);                                 // radsound gain -> linear
void fn_801EA860(float pan, float* left, float* right);         // radsound pan -> left/right
}


// ARAM block of silence the non-looping voices loop on once their buffer ends.
static ref<IRadMemoryObject> s_xSilentBuffer = 0;

float radSoundVoiceGcn::s_effectAuxGain[2] = {0.0f, 0.0f};

// 0x801F7A7C
static void radSoundVoiceGcnArqCallback(u32 request) {
    ((ARQRequest*)request)->owner = 0xDDDD;
}

extern "C" {

// 0x801F7A8C
// NONMATCHING: GC backend, regalloc/scheduling only
void fn_801F7A8C() {
    fn_801F799C()->GetRootMemoryRegion()->CreateMemoryObject(&s_xSilentBuffer, 0x500);

    void* silence = fn_801D15B8(1, 0x500, 0x20);
    memset(silence, 0, 0x500);
    DCFlushRange(silence, 0x500);

    ARQRequest request;
    fn_800DDFD8(&request, 0, 0, 1, (u32)silence, (u32)s_xSilentBuffer->GetMemoryAddress(), 0x500,
                radSoundVoiceGcnArqCallback);
    while (request.owner != 0xDDDD) {
    }
}

// 0x801F7B54
void fn_801F7B54() {
    s_xSilentBuffer = 0;
}

} // extern "C"

// 0x801F7BC4
// NONMATCHING: GC backend, regalloc/scheduling only
radSoundVoiceGcn::radSoundVoiceGcn()
    : m_priority(0), m_pan(0.0f), m_unk24(1.0f), m_volume(1.0f), m_trim(1.0f), m_pitch(1.0f),
      m_muted(false), m_playbackPosition(0), m_pPositional(0) {
    m_voices[0] = 0;
    m_voices[1] = 0;
    m_auxMode[0] = radSoundAuxMode_Off;
    m_auxMode[1] = radSoundAuxMode_Off;
    m_auxGain[0] = 0.0f;
    m_auxGain[1] = 0.0f;
}

// 0x801F7D18
// NONMATCHING: GC backend, regalloc/scheduling only
radSoundVoiceGcn::~radSoundVoiceGcn() {
    Stop();
    if (m_pPositional != 0) {
        delete m_pPositional;
        fn_801EE978()->RemovePositionalSource(
            (IRadSoundSoftwarePositional*)static_cast<IRadSoundSoftwarePositionalEntity*>(this));
    }
}

// @rename 0x801F7E9C __dt__37radSoundSoftwarePositionalInformationFv

// 0x801F7F04
// NONMATCHING: GC backend, regalloc/scheduling only
void radSoundVoiceGcn::SetBuffer(IRadSoundHalBuffer* buffer) {
    Stop();
    m_playbackPosition = 0;
    m_xBuffer = buffer;
}

// 0x801F7F90
IRadSoundHalBuffer* radSoundVoiceGcn::GetBuffer() {
    return m_xBuffer;
}

// 0x801F7F98
// NONMATCHING: GC backend, regalloc/scheduling only
void radSoundVoiceGcn::Play() {
    if (m_xBuffer != 0) {
        AcquireVoices();
        if (m_voices[0] != 0) {
            radSoundSoftwarePositionalInformation* positional = m_pPositional;
            if (positional != 0) {
                fn_801EE978()->CalculatePositionalInfo((radSoundPositionalInfo*)positional);
            }
            UpdateMix();
            UpdateAddresses();
            UpdatePitch();
            StartVoices();
        }
    }
}

// 0x801F8024
// NONMATCHING: GC backend, regalloc/scheduling only
void radSoundVoiceGcn::StartVoices() {
    for (unsigned int i = 0; i < m_xBuffer->GetFormat()->m_pData->m_channels; i++) {
        fn_800D4C5C(m_voices[i], AX_PB_STATE_RUN);
    }
}

// 0x801F8094
// NONMATCHING: GC backend, regalloc/scheduling only
void radSoundVoiceGcn::UpdatePitch() {
    float pitch;
    if (m_pPositional == 0) {
        pitch = m_pitch;
    } else {
        pitch = m_pPositional->m_pitch * m_pitch;
    }

    pitch = (pitch * (float)m_xBuffer->GetFormat()->m_pData->m_sampleRate) / 32000.0f;
    if (m_pitch > 4.0f) {
        pitch = 4.0f;
    } else if (m_pitch < 0.0f) {
        pitch = 0.0f;
    }

    for (unsigned int i = 0; i < m_xBuffer->GetFormat()->m_pData->m_channels; i++) {
        fn_800D5114(m_voices[i], pitch);
    }
}

// TODO(header): MSL math.h sqrtf body (same as src/radcore/radSoundHalListener.cpp).
static inline float radSoundVoiceSqrtf(float x) {
    static const double _half = .5;
    static const double _three = 3.0;
    volatile float y;
    if (x > 0.0f) {
        double guess = __frsqrte((double)x);
        guess = _half * guess * (_three - guess * guess * x);
        guess = _half * guess * (_three - guess * guess * x);
        guess = _half * guess * (_three - guess * guess * x);
        y = (float)(x * guess);
        return y;
    }
    return x;
}
// end TODO(header)

// AX mixer volume (0x7FFF: unity) of a gain.
static inline u16 radSoundVoiceAxVolume(float scale, float gain) {
    return (int)(32767.0f * (scale * fn_801EA7BC(gain)));
}

// 0x801F8194
// NONMATCHING: GC backend, regalloc/scheduling only
void radSoundVoiceGcn::UpdateMix() {
    if (m_voices[0] == 0) {
        return;
    }

    AXPBMIX mix;
    memset(&mix, 0, sizeof(AXPBMIX));
    AXPBMIX mixRight;
    memset(&mixRight, 0, sizeof(AXPBMIX));

    float mute;
    if (m_muted) {
        mute = 0.0f;
    } else {
        mute = 1.0f;
    }

    float left;
    float right;
    float scale;
    if (m_pPositional == 0) {
        scale = 1.0f;
        fn_801EA860(m_pan, &left, &right);
    } else {
        scale = 0.58884364f * radSoundVoiceSqrtf(m_pPositional->m_volume);
        fn_801EA860(m_pPositional->m_pan, &left, &right);
    }

    float leftGain = mute * (left * m_trim);
    float rightGain = mute * (right * m_trim);
    float leftVolume = leftGain * m_volume;
    float rightVolume = rightGain * m_volume;

    if (m_xBuffer->GetFormat()->m_pData->m_channels == 1) {
        mix.vL = radSoundVoiceAxVolume(scale, leftVolume);
        mix.vR = radSoundVoiceAxVolume(scale, rightVolume);

        if (m_auxMode[0] == radSoundAuxMode_PreVolume) {
            mix.vAuxAL = radSoundVoiceAxVolume(scale, m_auxGain[0] * (leftGain * s_effectAuxGain[0]));
            mix.vAuxAR = radSoundVoiceAxVolume(scale, m_auxGain[0] * (rightGain * s_effectAuxGain[0]));
        } else if ((unsigned int)(m_auxMode[0] - 2) <= 1) {
            mix.vAuxAL = radSoundVoiceAxVolume(scale, m_auxGain[0] * (leftVolume * s_effectAuxGain[0]));
            mix.vAuxAR = radSoundVoiceAxVolume(scale, m_auxGain[0] * (rightVolume * s_effectAuxGain[0]));
        }

        if (m_auxMode[1] == radSoundAuxMode_PreVolume) {
            mix.vAuxBL = radSoundVoiceAxVolume(scale, m_auxGain[1] * (leftGain * s_effectAuxGain[0]));
            mix.vAuxBR = radSoundVoiceAxVolume(scale, m_auxGain[1] * (rightGain * s_effectAuxGain[0]));
        } else if ((unsigned int)(m_auxMode[1] - 2) <= 1) {
            mix.vAuxBL = radSoundVoiceAxVolume(scale, m_auxGain[1] * (leftVolume * s_effectAuxGain[0]));
            mix.vAuxBR = radSoundVoiceAxVolume(scale, m_auxGain[1] * (rightVolume * s_effectAuxGain[0]));
        }

        if (fn_801F799C()->GetOutputMode() == radSoundOutputMode_Mono) {
            mix.vL = (mix.vL + mix.vR) / 2;
            mix.vR = mix.vL;
            mix.vAuxAL = (mix.vAuxAL + mix.vAuxAR) / 2;
            mix.vAuxAR = mix.vAuxAL;
            mix.vAuxBL = (mix.vAuxBL + mix.vAuxBR) / 2;
            mix.vAuxBR = mix.vAuxBL;
        }

        fn_800D4CB8(m_voices[0], &mix);
    } else {
        mix.vL = radSoundVoiceAxVolume(scale, leftVolume);
        mix.vR = 0;
        mixRight.vL = 0;
        mixRight.vR = radSoundVoiceAxVolume(scale, rightVolume);

        if (m_auxMode[0] == radSoundAuxMode_PreVolume) {
            mix.vAuxAL = radSoundVoiceAxVolume(scale, m_auxGain[0] * (leftGain * s_effectAuxGain[0]));
            mix.vAuxAR = 0;
            mixRight.vAuxAL = 0;
            mixRight.vAuxAR = radSoundVoiceAxVolume(scale, m_auxGain[0] * (rightGain * s_effectAuxGain[0]));
        } else if ((unsigned int)(m_auxMode[0] - 2) <= 1) {
            mix.vAuxAL = radSoundVoiceAxVolume(scale, m_auxGain[0] * (leftVolume * s_effectAuxGain[0]));
            mix.vAuxAR = 0;
            mixRight.vAuxAL = 0;
            mixRight.vAuxAR = radSoundVoiceAxVolume(scale, m_auxGain[0] * (rightVolume * s_effectAuxGain[0]));
        }

        if (m_auxMode[1] == radSoundAuxMode_PreVolume) {
            mix.vAuxBL = radSoundVoiceAxVolume(scale, m_auxGain[1] * (leftGain * s_effectAuxGain[0]));
            mix.vAuxBR = 0;
            mixRight.vAuxBL = 0;
            mixRight.vAuxBR = radSoundVoiceAxVolume(scale, m_auxGain[1] * (rightGain * s_effectAuxGain[0]));
        } else if ((unsigned int)(m_auxMode[1] - 2) <= 1) {
            mix.vAuxBL = radSoundVoiceAxVolume(scale, m_auxGain[1] * (leftVolume * s_effectAuxGain[0]));
            mix.vAuxBR = 0;
            mixRight.vAuxBL = 0;
            mixRight.vAuxBR = radSoundVoiceAxVolume(scale, m_auxGain[1] * (rightVolume * s_effectAuxGain[0]));
        }

        if (fn_801F799C()->GetOutputMode() == radSoundOutputMode_Mono) {
            mix.vL = mix.vL / 2;
            mix.vR = mix.vL;
            mixRight.vR = mixRight.vR / 2;
            mixRight.vL = mixRight.vR;
            mix.vAuxAL = mix.vAuxAL / 2;
            mixRight.vAuxAR = mixRight.vAuxAR / 2;
            mixRight.vAuxAL = mixRight.vAuxAR;
            mix.vAuxBL = mix.vAuxBL / 2;
            mix.vAuxBR = mix.vAuxBL;
            mixRight.vAuxBR = mixRight.vAuxBR / 2;
            mixRight.vAuxBL = mixRight.vAuxBR;
        }

        fn_800D4CB8(m_voices[0], &mix);
        fn_800D4CB8(m_voices[1], &mixRight);
    }
}

static inline int radSoundVoiceGetEncoding(radSoundHeader* format) {
    if (fn_800FD8EC(format->m_pData->m_encoding, "VAG ", 4) == 0) {
        return radSoundEncoding_VAG;
    }
    if (fn_800FD8EC(format->m_pData->m_encoding, "PCM ", 4) == 0) {
        return radSoundEncoding_PCM;
    }
    if (fn_800FD8EC(format->m_pData->m_encoding, "PCMB", 4) == 0) {
        return radSoundEncoding_PCMB;
    }
    if (fn_800FD8EC(format->m_pData->m_encoding, "XADP", 4) == 0) {
        return radSoundEncoding_XADPCM;
    }
    return -1;
}

// 0x801F8884
// NONMATCHING: GC backend, regalloc/scheduling only
void radSoundVoiceGcn::UpdateAddresses() {
    AXPBADDR addr;
    for (unsigned int i = 0; i < m_xBuffer->GetFormat()->m_pData->m_channels; i++) {
        unsigned int start = static_cast<radSoundBufferGcn*>((IRadSoundHalBuffer*)m_xBuffer)->GetChannelSampleAddress(i);
        unsigned int end = start + (m_xBuffer->GetNumberOfFrames() - 1);
        unsigned int current = start + m_playbackPosition;

        if (radSoundVoiceGetEncoding(m_xBuffer->GetFormat()) == radSoundEncoding_PCM ||
            radSoundVoiceGetEncoding(m_xBuffer->GetFormat()) == radSoundEncoding_PCMB) {
            if (m_xBuffer->GetFormat()->m_pData->m_bitsPerSample == 8) {
                addr.format = AX_PB_FORMAT_PCM8;
            } else if (m_xBuffer->GetFormat()->m_pData->m_bitsPerSample == 16) {
                addr.format = AX_PB_FORMAT_PCM16;
            }
        }

        if (!m_xBuffer->IsLooping()) {
            radSoundHeader* format = m_xBuffer->GetFormat();
            unsigned int loop = (unsigned int)s_xSilentBuffer->GetMemoryAddress() /
                                (format->m_pData->m_bitsPerSample >> 3);
            addr.loopAddressHi = loop >> 16;
            addr.loopAddressLo = loop;
            addr.loopFlag = 0;
        } else {
            addr.loopFlag = 1;
            addr.loopAddressHi = start >> 16;
            addr.loopAddressLo = start;
        }
        addr.endAddressHi = end >> 16;
        addr.endAddressLo = end;
        addr.currentAddressHi = current >> 16;
        addr.currentAddressLo = current;
        fn_800D4F6C(m_voices[i], &addr);
    }
}

// 0x801F8B94
// NONMATCHING: GC backend, regalloc/scheduling only
void radSoundVoiceGcn::AcquireVoices() {
    if (m_xBuffer != 0) {
        unsigned int ratio = (unsigned int)(65535.0f * ((m_pitch *
            (float)m_xBuffer->GetFormat()->m_pData->m_sampleRate) / 32000.0f));
        AXPBSRC src;
        AXPBVE ve;
        src.ratioHi = ratio >> 16;
        ve.currentVolume = 0x7FFF;
        src.ratioLo = ratio;
        ve.currentDelta = 0;

        for (unsigned int i = 0; i < m_xBuffer->GetFormat()->m_pData->m_channels; i++) {
            m_voices[i] = fn_800D2B7C(AX_PRIORITY_NODROP, 0, (u32)this);
            if (m_voices == 0) {
                FreeVoices();
                return;
            }
            fn_800D4B98(m_voices[i], AX_SRC_TYPE_LINEAR);
            fn_800D507C(m_voices[i], &src);
            fn_800D4F14(m_voices[i], &ve);
        }
    }
}

// 0x801F8CB8
// NONMATCHING: GC backend, regalloc/scheduling only
void radSoundVoiceGcn::FreeVoices() {
    for (unsigned int i = 0; i < m_xBuffer->GetFormat()->m_pData->m_channels; i++) {
        if (m_voices[i] != 0) {
            fn_800D2AFC(m_voices[i]);
            m_voices[i] = 0;
        }
    }
}

// 0x801F8D38
// NONMATCHING: GC backend, regalloc/scheduling only
void radSoundVoiceGcn::Stop() {
    if (m_voices[0] != 0) {
        m_playbackPosition = GetPlaybackPosition();
        for (unsigned int i = 0; i < m_xBuffer->GetFormat()->m_pData->m_channels; i++) {
            fn_800D4C5C(m_voices[i], AX_PB_STATE_STOP);
        }
        FreeVoices();
    }
}

// 0x801F8E24
bool radSoundVoiceGcn::IsHardwarePlaying() {
    AXVPB* voice = m_voices[0];
    if (voice != 0) {
        return voice->pb.state == AX_PB_STATE_RUN;
    }
    return false;
}

// 0x801F8E4C
void radSoundVoiceGcn::SetPlaybackPosition(unsigned int frame) {
    if (m_voices[0] != 0) {
        m_playbackPosition = frame;
        UpdateAddresses();
    } else {
        m_playbackPosition = frame;
    }
}

// 0x801F8E84
// NONMATCHING: GC backend, regalloc/scheduling only
unsigned int radSoundVoiceGcn::GetPlaybackPosition() {
    AXVPB* voice = m_voices[0];
    if (voice != 0) {
        unsigned int position =
            (voice->pb.addr.currentAddressHi << 16) + voice->pb.addr.currentAddressLo;
        if (position < static_cast<radSoundBufferGcn*>((IRadSoundHalBuffer*)m_xBuffer)->GetChannelSampleAddress(0)) {
            position = m_xBuffer->GetNumberOfFrames() - 1;
        } else {
            position = position - static_cast<radSoundBufferGcn*>((IRadSoundHalBuffer*)m_xBuffer)->GetChannelSampleAddress(0);
        }
        return position;
    }
    return m_playbackPosition;
}

// 0x801F8F14
void radSoundVoiceGcn::SetPan(float pan) {
    if (m_pan != pan) {
        m_pan = pan;
        if (m_voices[0] != 0 && m_pPositional == 0) {
            UpdateMix();
        }
    }
}

// 0x801F8F5C
float radSoundVoiceGcn::GetPan() {
    return m_pan;
}

// 0x801F8F64
void radSoundVoiceGcn::SetAuxMode(unsigned int aux, int mode) {
    if (m_auxMode[aux] != mode && m_pPositional == 0) {
        m_auxMode[aux] = mode;
        UpdateMix();
    }
}

// 0x801F8FA8
int radSoundVoiceGcn::GetAuxMode(unsigned int aux) {
    return m_auxMode[aux];
}

// 0x801F8FB8
void radSoundVoiceGcn::SetAuxGain(unsigned int aux, float gain) {
    if (m_auxGain[aux] != gain && m_pPositional == 0) {
        m_auxGain[aux] = gain;
        UpdateMix();
    }
}

// 0x801F8FFC
float radSoundVoiceGcn::GetAuxGain(unsigned int aux) {
    return m_auxGain[aux];
}

// 0x801F900C
void radSoundVoiceGcn::SetPitch(float pitch) {
    if (m_pitch != pitch) {
        m_pitch = pitch;
        if (m_voices[0] != 0 && m_pPositional == 0) {
            UpdatePitch();
        }
    }
}

// 0x801F9054
float radSoundVoiceGcn::GetPitch() {
    return m_pitch;
}

// 0x801F905C
void radSoundVoiceGcn::SetVolume(float volume) {
    if (m_volume != volume) {
        m_volume = volume;
        if (m_voices[0] != 0 && m_pPositional == 0) {
            UpdateMix();
        }
    }
}

// 0x801F90A4
float radSoundVoiceGcn::GetVolume() {
    return m_volume;
}

// 0x801F90AC
void radSoundVoiceGcn::SetTrim(float trim) {
    if (m_trim != trim) {
        m_trim = trim;
        if (m_voices[0] != 0 && m_pPositional == 0) {
            UpdateMix();
        }
    }
}

// 0x801F90F4
float radSoundVoiceGcn::GetTrim() {
    return m_trim;
}

// 0x801F90FC
void radSoundVoiceGcn::SetMuted(bool muted) {
    if (m_muted != muted) {
        m_muted = muted;
        UpdateMix();
    }
}

// 0x801F9130
bool radSoundVoiceGcn::GetMuted() {
    return m_muted;
}

// 0x801F9138
// NONMATCHING: GC backend, regalloc/scheduling only
void radSoundVoiceGcn::SetPositional(bool positional) {
    if (m_pPositional != 0 && !positional) {
        delete m_pPositional;
        m_pPositional = 0;
        fn_801EE978()->RemovePositionalSource(
            (IRadSoundSoftwarePositional*)static_cast<IRadSoundSoftwarePositionalEntity*>(this));
        if (m_voices[0] != 0) {
            UpdateMix();
            UpdatePitch();
        }
    } else if (m_pPositional == 0 && positional == true) {
        m_pPositional = new (m_thisAllocator) radSoundSoftwarePositionalInformation;
        fn_801EE978()->AddPositionalSource(
            (IRadSoundSoftwarePositional*)static_cast<IRadSoundSoftwarePositionalEntity*>(this));
    }
}

// @rename 0x801F923C __ct__37radSoundSoftwarePositionalInformationFv

// 0x801F92C4
bool radSoundVoiceGcn::GetPositional() {
    return m_pPositional != 0;
}

// 0x801F92D8
void radSoundVoiceGcn::SetPosition(const radSoundVector& position) {
    if (m_pPositional != 0) {
        m_pPositional->m_position = position;
    }
}

// 0x801F9300
void radSoundVoiceGcn::GetPosition(radSoundVector* position) {
    if (m_pPositional != 0) {
        *position = m_pPositional->m_position;
    } else {
        position->x = 0.0f;
        position->y = 0.0f;
        position->z = 0.0f;
    }
}

// 0x801F933C
void radSoundVoiceGcn::SetVelocity(const radSoundVector& velocity) {
    if (m_pPositional != 0) {
        m_pPositional->m_velocity = velocity;
    }
}

// 0x801F9364
void radSoundVoiceGcn::GetVelocity(radSoundVector* velocity) {
    if (m_pPositional != 0) {
        *velocity = m_pPositional->m_velocity;
    } else {
        velocity->x = 0.0f;
        velocity->y = 0.0f;
        velocity->z = 0.0f;
    }
}

// 0x801F93A0
void radSoundVoiceGcn::SetOrientation(const radSoundVector& front, const radSoundVector& top) {
    if (m_pPositional != 0) {
        m_pPositional->m_front = front;
        m_pPositional->m_top = top;
    }
}

// 0x801F93E4
void radSoundVoiceGcn::GetOrientation(radSoundVector* front, radSoundVector* top) {
    if (m_pPositional != 0) {
        if (front != 0) {
            *front = m_pPositional->m_front;
        }
        if (top != 0) {
            *top = m_pPositional->m_top;
        }
    } else {
        if (front != 0) {
            front->x = 0.0f;
            front->y = 0.0f;
            front->z = 1.0f;
        }
        if (top != 0) {
            top->x = 0.0f;
            top->y = 1.0f;
            top->z = 0.0f;
        }
    }
}

// 0x801F9474
void radSoundVoiceGcn::SetMinMaxDistance(float min, float max) {
    if (m_pPositional != 0) {
        m_pPositional->m_minDistance = min;
        m_pPositional->m_maxDistance = max;
    }
}

// 0x801F9490
void radSoundVoiceGcn::GetMinMaxDistance(float* min, float* max) {
    if (m_pPositional != 0) {
        if (min != 0) {
            *min = m_pPositional->m_minDistance;
        }
        if (max != 0) {
            *max = m_pPositional->m_maxDistance;
        }
    } else {
        if (min != 0) {
            *min = 1.0f;
        }
        if (max != 0) {
            *max = 3.4028235e38f;
        }
    }
}

// 0x801F94E8
void radSoundVoiceGcn::SetConeOutsideVolume(float volume) {
    if (m_pPositional != 0) {
        m_pPositional->m_coneOutsideVolume = volume;
    }
}

// 0x801F94FC
float radSoundVoiceGcn::GetConeOutsideVolume() {
    if (m_pPositional != 0) {
        return m_pPositional->m_coneOutsideVolume;
    }
    return 1.0f;
}

// 0x801F9518
void radSoundVoiceGcn::SetConeAngles(float inside, float outside) {
    if (m_pPositional != 0) {
        m_pPositional->m_coneInsideAngle = inside;
        m_pPositional->m_coneOutsideAngle = outside;
    }
}

// 0x801F9534
void radSoundVoiceGcn::GetConeAngles(float* inside, float* outside) {
    if (m_pPositional != 0) {
        if (inside != 0) {
            *inside = m_pPositional->m_coneInsideAngle;
        }
        if (outside != 0) {
            *outside = m_pPositional->m_coneOutsideAngle;
        }
    } else {
        if (inside != 0) {
            *inside = 360.0f;
        }
        if (outside != 0) {
            *outside = 360.0f;
        }
    }
}

// 0x801F958C
radSoundSoftwarePositionalInformation* radSoundVoiceGcn::GetPositionalInfo() {
    if (IsHardwarePlaying()) {
        return m_pPositional;
    }
    return 0;
}

// 0x801F95D8
void radSoundVoiceGcn::OnPositionalInfoChanged() {
    if (m_voices[0] != 0) {
        UpdateMix();
        UpdatePitch();
    }
}

// 0x801F961C
// NONMATCHING: GC backend, regalloc/scheduling only
void radSoundVoiceGcn::SetEffectAuxGain(unsigned int aux, float gain) {
    float* auxGain = &s_effectAuxGain[aux];
    if (gain != *auxGain) {
        *auxGain = gain;
        radSoundVoiceGcn* voice = radLinkedClass<radSoundVoiceGcn>::s_pLinkedClassHead;
        while (voice != 0) {
            if (voice->m_pPositional == 0) {
                voice->UpdateMix();
            }
            voice = voice->m_pLinkedClassNext;
        }
    }
}

// 0x801F9684
void radSoundVoiceGcn::SetPriority(unsigned int priority) {
    m_priority = priority;
}

// 0x801F968C
unsigned int radSoundVoiceGcn::GetPriority() {
    return m_priority;
}

// 0x801F9694
IRadSoundHalVoice* fn_801F9694(radMemoryAllocator allocator) {
    return new (allocator) radSoundVoiceGcn;
}

// @rename 0x801F96C8 Release__16radSoundVoiceGcnFv
// @rename 0x801F9724 AddRef__16radSoundVoiceGcnFv

// @rename 0x801F9734 __sinit_radsoundvoicegcn_cpp
// @rename 0x801F978C @4@Release__16radSoundVoiceGcnFv
// @rename 0x801F9794 @4@AddRef__16radSoundVoiceGcnFv
// @rename 0x801F979C @4@OnPositionalInfoChanged__16radSoundVoiceGcnFv
// @rename 0x801F97A4 @4@GetPositionalInfo__16radSoundVoiceGcnFv
// @rename 0x801F97AC @16@__dt__16radSoundVoiceGcnFv
// @data 0x80205F64 __vt__9IRefCount
// @data 0x802691E4 __vt__17IRadSoundHalVoice
// @data 0x802691CC __vt__33IRadSoundSoftwarePositionalEntity
// @data 0x802A9B7C s_pLinkedClassHead__34radLinkedClass<16radSoundVoiceGcn>
