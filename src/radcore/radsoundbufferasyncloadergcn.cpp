// UNIT-NOTE: radcore/radsoundbufferasyncloadergcn.cpp: .text 0x801F5998-0x801F6410,
// .data 0x80268880-0x80268A38 (vtable 0x802689CC), .sdata 0x802A89D8-0x802A8A38.
// GameCube-only backend: done bar is GC backend (regalloc/scheduling NONMATCHING allowed).
#include "radcore/radsoundbuffergcn.h"

// 0x801F5998
radSoundBufferAsyncLoaderGcn::radSoundBufferAsyncLoaderGcn(
    radSoundBufferGcn* buffer, IRadFile* file, unsigned int bufferStartFrame,
    unsigned int numberOfFrames, unsigned int fileStartFrame, int priority,
    IRadSoundHalBufferLoadCallback* callback)
    : radSoundBufferAsyncRequestGcn(buffer, priority), m_fileOffset(0), m_bufferOffset(0),
      m_totalBytes(0), m_channel(0), m_unk58(false), m_blockSize(0), m_bytesLoaded(0),
      m_xFile(file), m_xCallback(callback) {
    m_totalBytes = fn_801EF478(m_xBuffer.Get()->GetFormat(), numberOfFrames);
    m_fileOffset = fn_801EF478(m_xBuffer.Get()->GetFormat(), fileStartFrame);
    m_bufferOffset = fn_801EF478(m_xBuffer->GetFormat(), bufferStartFrame);
    m_bufferOffset /= m_xBuffer->GetFormat()->GetNumberOfChannels();
    AddRef();
    Queue();
}

// 0x801F5B28
void radSoundBufferAsyncLoaderGcn::AddRef() {
    radRefCount::AddRef();
}

// 0x801F5B38
radSoundBufferAsyncLoaderGcn::~radSoundBufferAsyncLoaderGcn() {}

// 0x801F5C00
void radSoundBufferAsyncLoaderGcn::Start() {
    ReadBlock();
}

// 0x801F5C20
void radSoundBufferAsyncLoaderGcn::ReadBlock() {
    m_blockSize = m_totalBytes - m_bytesLoaded;
    if (m_blockSize > s_transferSize) {
        m_blockSize = s_transferSize;
    }
    m_xFile.Get()->SetPositionAsync(m_fileOffset + m_bytesLoaded +
                                     m_xBuffer.Get()->GetFormat()->GetDataOffset());
    m_xFile.Get()->ReadAsync(s_pTransferBuffer, m_blockSize);
    m_xFile.Get()->AddCompletionCallback(this, 0);
}

// 0x801F5CE8
void radSoundBufferAsyncLoaderGcn::OnFileOperationsComplete(void* userData) {
    if (m_xBuffer->GetFormat()->GetNumberOfChannels() > 1 ||
        radSoundBufferGcnGetEncoding(m_xBuffer->GetFormat()) == radSoundEncoding_PCM) {
        Convert();
    }
    m_channel = 0;
    TransferChannel();
}

// 0x801F5E00
void radSoundBufferAsyncLoaderGcn::Convert() {
    char* destination = s_pConvertBuffer;
    unsigned int frames = fn_801EF780(m_xBuffer.Get()->GetFormat(), m_blockSize);
    unsigned int channels = m_xBuffer->GetFormat()->GetNumberOfChannels();
    if (radSoundBufferGcnGetEncoding(m_xBuffer->GetFormat()) == radSoundEncoding_PCM) {
        // Little endian, interleaved -> big endian, one block per channel.
        for (unsigned int channel = 0; channel < channels; channel++) {
            char* source = s_pTransferBuffer + channel * sizeof(short);
            destination = (char*)fn_801D1638((unsigned int)destination, 32);
            for (unsigned int i = 0; i < frames; i++) {
                *(short*)destination = (short)__lhbrx(source, 0);
                source += channels * sizeof(short);
                destination += sizeof(short);
            }
        }
    } else if (radSoundBufferGcnGetEncoding(m_xBuffer->GetFormat()) == radSoundEncoding_PCMB) {
        // Big endian, interleaved -> one block per channel.
        for (unsigned int channel = 0; channel < channels; channel++) {
            char* source = s_pTransferBuffer + channel * sizeof(short);
            destination = (char*)fn_801D1638((unsigned int)destination, 32);
            for (unsigned int i = 0; i < frames; i++) {
                *(short*)destination = *(short*)source;
                source += channels * sizeof(short);
                destination += sizeof(short);
            }
        }
    }
}

// 0x801F6090
void radSoundBufferAsyncLoaderGcn::OnTransferDone() {
    m_channel++;
    if (m_channel < m_xBuffer.Get()->GetFormat()->GetNumberOfChannels()) {
        TransferChannel();
    } else {
        m_bytesLoaded += m_blockSize;
        if (m_bytesLoaded < m_totalBytes) {
            ReadBlock();
        } else {
            m_xCallback->OnBufferLoadComplete();
            Release();
        }
    }
}

// 0x801F61DC
void radSoundBufferAsyncLoaderGcn::Release() {
    radRefCount::Release();
}

// 0x801F6238
void radSoundBufferAsyncLoaderGcn::TransferChannel() {
    unsigned int channelBytes = m_blockSize / m_xBuffer->GetFormat()->GetNumberOfChannels();
    unsigned int offset = fn_801D1638(m_channel * channelBytes, 32);
    char* source;
    if (m_xBuffer->GetFormat()->GetNumberOfChannels() > 1 ||
        radSoundBufferGcnGetEncoding(m_xBuffer->GetFormat()) == radSoundEncoding_PCM) {
        source = s_pConvertBuffer + offset;
    } else {
        source = s_pTransferBuffer + offset;
    }
    unsigned int position = m_bytesLoaded / m_xBuffer.Get()->GetFormat()->GetNumberOfChannels();
    unsigned int destination =
        m_bufferOffset + m_xBuffer.Get()->GetChannelAddress(m_channel) + position;
    DCFlushRange(source, channelBytes);
    Transfer(source, destination, fn_801D1638(channelBytes, 32));
}

// @rename 0x801F63F0 @8@__dt__28radSoundBufferAsyncLoaderGcnFv
// @rename 0x801F63F8 @4@OnTransferDone__28radSoundBufferAsyncLoaderGcnFv
// @rename 0x801F6400 @4@Start__28radSoundBufferAsyncLoaderGcnFv
// @rename 0x801F6408 @4@__dt__28radSoundBufferAsyncLoaderGcnFv
