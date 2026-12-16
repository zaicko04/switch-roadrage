// UNIT-NOTE: radcore/radsoundheader.cpp: .text 0x801EF478-0x801EFD84, .data 0x802677B0-0x80267858,
// .sdata 0x802A8800-0x802A8820.
#include "radcore/radsoundheader.h"

inline unsigned int radSoundSwapBytes(unsigned int value) {
#ifdef PORT
    return value; // the headers are little-endian, already the port's byte order
#endif
    unsigned int result;
    ((unsigned char*)&result)[0] = ((unsigned char*)&value)[3];
    ((unsigned char*)&result)[1] = ((unsigned char*)&value)[2];
    ((unsigned char*)&result)[2] = ((unsigned char*)&value)[1];
    ((unsigned char*)&result)[3] = ((unsigned char*)&value)[0];
    return result;
}

extern "C" {

// 0x801EF478
unsigned int fn_801EF478(radSoundHeader* header, unsigned int samples) {
    unsigned int bytes = 0;
    if (header->GetEncoding() == radSoundEncoding_VAG) {
        bytes = samples * header->GetBytesPerSampleFrame() * 10 / 35;
    } else if (header->GetEncoding() == radSoundEncoding_PCM ||
               header->GetEncoding() == radSoundEncoding_PCMB) {
        bytes = samples * header->GetBytesPerSampleFrame();
    } else if (header->GetEncoding() == radSoundEncoding_XADPCM) {
        bytes = samples * header->GetBytesPerSampleFrame() * 9 / 32;
    }
    return bytes;
}

// 0x801EF780
unsigned int fn_801EF780(radSoundHeader* header, unsigned int bytes) {
    unsigned int samples = 0;
    if (header->GetEncoding() == radSoundEncoding_VAG) {
        samples = bytes / header->GetBytesPerSampleFrame() * 35 / 10;
    } else if (header->GetEncoding() == radSoundEncoding_PCM ||
               header->GetEncoding() == radSoundEncoding_PCMB) {
        samples = bytes / header->GetBytesPerSampleFrame();
    } else if (header->GetEncoding() == radSoundEncoding_XADPCM) {
        bytes = bytes * 32 / 9;
        samples = bytes / header->GetBytesPerSampleFrame();
    }
    return samples;
}

// 0x801EFA8C
void fn_801EFA8C(radSoundHeader* header) {
    header->m_pData->m_channels = radSoundSwapBytes(header->m_pData->m_channels);
    header->m_pData->m_bitsPerSample = radSoundSwapBytes(header->m_pData->m_bitsPerSample);
    header->m_pData->m_sampleRate = radSoundSwapBytes(header->m_pData->m_sampleRate);
    header->m_pData->m_14 = radSoundSwapBytes(header->m_pData->m_14);
    header->m_pData->m_dataOffset = radSoundSwapBytes(header->m_pData->m_dataOffset);
}

// 0x801EFBB0
radSoundHeader* fn_801EFBB0(radMemoryAllocator allocator) {
    return new (allocator) radSoundHeader;
}

}

// 0x801EFBE4
radSoundHeader::radSoundHeader() : radRefCount(0) {
    m_pData = (radSoundHeaderData*)fn_801D15B8(m_thisAllocator, 0x40, 0x80);
}

// 0x801EFC70
void radSoundHeader::AddRef() {
    radRefCount::AddRef();
}

// 0x801EFC80
void radSoundHeader::Release() {
    radRefCount::Release();
}

// 0x801EFCDC
radSoundHeader::~radSoundHeader() {
    fn_801D1654(m_thisAllocator, m_pData);
    m_pData = 0;
}

// @rename 0x801EFD7C @4@__dt__14radSoundHeaderFv
