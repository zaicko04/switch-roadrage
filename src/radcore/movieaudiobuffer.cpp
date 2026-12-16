// UNIT-NOTE: radcore/movieaudiobuffer.cpp: .text 0x801FB800-0x801FC300, .data 0x80269A08-0x80269AF0,
// .sdata 0x802A8C08-0x802A8C18.
#include "radcore/movieaudiobuffer.h"

extern "C" void* memcpy(void* dst, const void* src, unsigned long n);
extern "C" void* memset(void* dst, int c, unsigned long n);

// 0x801FB800
MovieAudioBuffer::MovieAudioBuffer() : m_refCount(1), m_ring(0) {
    m_player = fn_801F51AC(m_thisAllocator);
    m_player->AddRef();
}

// 0x801FB8AC
MovieAudioBuffer::~MovieAudioBuffer() {
    m_player->Release();
}

// 0x801FB940
void MovieAudioBuffer::Initialize(unsigned int numRecords, unsigned int maxSamples,
                                  unsigned int channels, unsigned int sampleRate) {
    m_numRecords = numRecords;
    m_channels = channels;
    m_sampleRate = sampleRate;
    m_decodeSize = maxSamples * channels * 2;
    m_decodeBuffer = fn_801D1564(m_thisAllocator, m_decodeSize);
    m_ringSize = sampleRate * m_channels * 2;
    m_ring = (char*)fn_801D1564(m_thisAllocator, m_ringSize);
    fn_80100E74(m_header.m_id, "RSD2", 4);
    fn_80100E74(m_header.m_format, "PCMB", 4);
    m_header.m_channels = Swap(m_channels);
    m_header.m_bits = Swap(16);
    m_header.m_sampleRate = Swap(sampleRate);
    m_header.m_unk14 = 0;
    m_header.m_dataOffset = Swap(0x40);
    m_writePos = m_ring;
    m_readPos = m_ring;
    m_filled = 0;
    m_recordsLeft = m_numRecords;
    m_position = 0;
    m_pendingSize = 0;
    m_callback = 0;
    memset(m_decodeState, 0, sizeof(m_decodeState));
    m_player->SetBufferSize(0x2580);
    m_player->SetDataSource(this);
}

// 0x801FBA90
void MovieAudioBuffer::Uninitialize() {
    if (m_ring != 0) {
        m_player->Stop();
        m_player->SetDataSource(0);
        fn_801D1508(m_thisAllocator, m_ring);
        fn_801D1508(m_thisAllocator, m_decodeBuffer);
        m_ring = 0;
        if (m_callback != 0) {
            m_callback->OnFileOperationsComplete(m_userData);
            m_callback->Release();
            m_callback = 0;
        }
    }
}

// 0x801FBB48
void MovieAudioBuffer::Resume() {
    if (m_ring != 0) {
        m_player->Play(false);
    }
}

// 0x801FBB88
void MovieAudioBuffer::Pause() {
    if (m_ring != 0) {
        m_player->Stop();
    }
}

// 0x801FBBC4
unsigned int MovieAudioBuffer::GetPlaybackTime() {
    if (m_player != 0 && m_player->GetState() == radSoundStreamPlayerState_Playing) {
        return m_player->GetPlaybackTime();
    }
    return 0;
}

// 0x801FBC2C
bool MovieAudioBuffer::IsPlaying() {
    if (m_player->GetState() == radSoundStreamPlayerState_Stopped) {
        return true;
    }
    if (m_player->GetState() == radSoundStreamPlayerState_Playing) {
        return true;
    }
    if (m_player->GetState() == radSoundStreamPlayerState_PlayingEnd) {
        return true;
    }
    return false;
}

// 0x801FBCC4
bool MovieAudioBuffer::CanAddRecord() {
    if (m_player == 0) {
        return false;
    }
    if (m_decodeSize <= m_ringSize - m_filled && m_recordsLeft != 0) {
        return true;
    }
    return false;
}

// NONMATCHING: GC backend, regalloc/scheduling only (this / size registers swapped)
// 0x801FBD0C
void MovieAudioBuffer::AddRecord(void* data, unsigned int samples, unsigned short format) {
    unsigned int size = samples * m_channels * 2;
    fn_800EE3A8(data, m_decodeBuffer, m_channels, format, samples, m_decodeState);
    if ((unsigned int)(m_ring + m_ringSize - m_writePos) >= size) {
        memcpy(m_writePos, m_decodeBuffer, size);
        m_writePos += size;
        if (m_writePos == m_ring + m_ringSize) {
            m_writePos = m_ring;
        }
        m_filled += size;
    } else {
        unsigned int toEnd = m_ring + m_ringSize - m_writePos;
        memcpy(m_writePos, m_decodeBuffer, toEnd);
        size -= toEnd;
        m_writePos = m_ring;
        m_filled += toEnd;
        memcpy(m_writePos, (char*)m_decodeBuffer + toEnd, size);
        m_writePos += size;
        m_filled += size;
    }
    m_recordsLeft--;
    if (m_pendingSize != 0) {
        if (m_filled >= m_pendingSize) {
            ReadFromRing(m_pendingDst, m_pendingSize);
            m_position += m_pendingSize;
            m_pendingSize = 0;
            CompleteRead();
        } else if (m_recordsLeft == 0) {
            memset((char*)m_pendingDst + m_filled, 0, m_pendingSize - m_filled);
            ReadFromRing(m_pendingDst, m_filled);
            m_position += m_pendingSize;
            m_pendingSize = 0;
            CompleteRead();
        }
    }
}

// 0x801FBF24
void MovieAudioBuffer::SetVolume(float volume) {
    m_player->SetVolume(volume);
}

// 0x801FBF54
float MovieAudioBuffer::GetVolume() {
    return m_player->GetVolume();
}

// 0x801FBF84
void MovieAudioBuffer::AddRef() {
    m_refCount++;
}

// 0x801FBF94
void MovieAudioBuffer::Release() {
    m_refCount--;
    if (m_refCount == 0) {
        delete this;
    }
}

// 0x801FBFE4
void MovieAudioBuffer::ReadAsync(void* buffer, unsigned int size) {
    if (m_ring != 0) {
        if (m_position == 0) {
            memcpy(buffer, &m_header, size);
            m_position += size;
        } else if (m_filled >= size) {
            ReadFromRing(buffer, size);
            m_position += size;
        } else if (m_recordsLeft == 0) {
            if (m_filled != 0) {
                memset((char*)buffer + m_filled, 0, size - m_filled);
                ReadFromRing(buffer, m_filled);
            } else {
                memset(buffer, 0, size);
            }
            m_position += size;
        } else {
            m_pendingSize = size;
            m_pendingDst = buffer;
        }
    }
}

// 0x801FC0D8
void MovieAudioBuffer::AddCompletionCallback(IRadFileCompletionCallback* cb, void* userData) {
    if (m_ring == 0) {
        cb->OnFileOperationsComplete(userData);
    } else if (m_pendingSize == 0) {
        cb->OnFileOperationsComplete(userData);
    } else {
        m_callback = cb;
        m_callback->AddRef();
        m_userData = userData;
    }
}

// 0x801FC170
void MovieAudioBuffer::SetPositionAsync(unsigned int position) {}

// 0x801FC174
bool MovieAudioBuffer::CheckForCompletion() {
    return m_pendingSize == 0;
}

// 0x801FC188
unsigned int MovieAudioBuffer::GetSize() {
    return 0x7FFFFFFF;
}

// 0x801FC194
const char* MovieAudioBuffer::GetFilename() {
    return "MovieAudioStream";
}

// 0x801FC1A0
void MovieAudioBuffer::SetPriority(int priority) {}

// 0x801FC1A4
int MovieAudioBuffer::GetLastError() {
    return 0;
}

// 0x801FC1AC
void MovieAudioBuffer::GetSizeAsync(unsigned int* size) {}

// 0x801FC1B0
bool MovieAudioBuffer::IsOpen() {
    return false;
}

// 0x801FC1B8
void MovieAudioBuffer::CancelAsync() {}

// 0x801FC1BC
void MovieAudioBuffer::WriteAsync(const void* buffer, unsigned int size) {}

// 0x801FC1C0
void MovieAudioBuffer::GetPositionAsync(unsigned int* position) {}

// 0x801FC1C4
void MovieAudioBuffer::WaitForCompletion() {}

// 0x801FC1C8
void MovieAudioBuffer::vf44(void* handle) {}

// 0x801FC1CC
int MovieAudioBuffer::GetPriority() {
    return 1;
}

// NONMATCHING: GC backend, regalloc/scheduling only (this / size registers swapped)
// 0x801FC1D4
void MovieAudioBuffer::ReadFromRing(void* dst, unsigned int size) {
    if ((unsigned int)(m_ring + m_ringSize - m_readPos) >= size) {
        memcpy(dst, m_readPos, size);
        memset(m_readPos, 0, size);
        m_readPos += size;
        if (m_readPos == m_ring + m_ringSize) {
            m_readPos = m_ring;
        }
        m_filled -= size;
    } else {
        unsigned int toEnd = m_ring + m_ringSize - m_readPos;
        memcpy(dst, m_readPos, toEnd);
        memset(m_readPos, 0, toEnd);
        dst = (char*)dst + toEnd;
        size -= toEnd;
        m_readPos = m_ring;
        m_filled -= toEnd;
        memcpy(dst, m_readPos, size);
        memset(m_readPos, 0, size);
        m_readPos += size;
        m_filled -= size;
    }
}

// @rename 0x801FC2E8 @4@__dt__16MovieAudioBufferFv
// @rename 0x801FC2F0 @12@Release__16MovieAudioBufferFv
// @rename 0x801FC2F8 @12@AddRef__16MovieAudioBufferFv
// @data 0x80269A74 __vt__16MovieAudioBuffer
