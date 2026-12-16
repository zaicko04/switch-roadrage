#ifndef RADCORE_MOVIEAUDIOBUFFER_H
#define RADCORE_MOVIEAUDIOBUFFER_H

// radMovie GameCube audio: decodes the movie's audio records into a one-second ring buffer and
// plays it through a radSound stream player, as an IRadFile ("MovieAudioStream") that serves an
// RSD2 / PCMB header followed by the decoded 16-bit PCM.
// TU radcore/movieAudioBuffer (src/game/MovieAudioBuffer.cpp): .text 0x801FB800-0x801FC300,
// .data 0x80269A08-0x80269AF0, .sdata 0x802A8C08-0x802A8C18. size 0xC8.

#include "radcore/radsoundstreamplayer.h" // IRadSoundStreamPlayer, fn_801F51AC, IRadFile
#include "radcore/radmemory.h"
#include "sdk/hvqm4.h"                    // fn_800EE3A8


extern "C" char* fn_80100E74(char* dst, const char* src, unsigned long n); // strncpy

// RSD file header as served to the stream player (little-endian fields). 0x40 bytes.
struct MovieRsdHeader {
    char m_id[4];               // 0x0 "RSD2"
    char m_format[4];           // 0x4 "PCMB"
    unsigned int m_channels;    // 0x8
    unsigned int m_bits;        // 0xC
    unsigned int m_sampleRate;  // 0x10
    unsigned int m_unk14;       // 0x14
    unsigned int m_dataOffset;  // 0x18
    char m_pad1C[0x24];         // 0x1C
};

// vtable: [IRadFile 0x8-0x4C][radObject 0x50-0x58][IRefCount 0x5C-0x68][~ 0x6C]
class MovieAudioBuffer : public IRadFile, public radObject, public IRefCount {
public:
    MovieAudioBuffer();

    virtual void AddRef();
    virtual void Release();
    virtual void ReadAsync(void* buffer, unsigned int size);
    virtual void WriteAsync(const void* buffer, unsigned int size);
    virtual void SetPositionAsync(unsigned int position);
    virtual void GetPositionAsync(unsigned int* position);
    virtual void GetSizeAsync(unsigned int* size);
    virtual unsigned int GetSize();
    virtual void CancelAsync();
    virtual void AddCompletionCallback(IRadFileCompletionCallback* cb, void* userData);
    virtual bool CheckForCompletion();
    virtual void WaitForCompletion();
    virtual int GetLastError();
    virtual bool IsOpen();
    virtual const char* GetFilename();
    virtual void vf44(void* handle);
    virtual void SetPriority(int priority);
    virtual int GetPriority();
    virtual ~MovieAudioBuffer();

    void Initialize(unsigned int numRecords, unsigned int maxSamples, unsigned int channels,
                    unsigned int sampleRate);
    void Uninitialize();
    void Resume();
    void Pause();
    unsigned int GetPlaybackTime(); // ms
    bool IsPlaying();
    bool CanAddRecord();
    void AddRecord(void* data, unsigned int samples, unsigned short format);
    void SetVolume(float volume);
    float GetVolume();
    void ReadFromRing(void* dst, unsigned int size);

    static unsigned int Swap(unsigned int value) { return __lwbrx(&value, 0); }

    void CompleteRead() {
        IRadFileCompletionCallback* callback = m_callback;
        if (callback != 0) {
            m_callback = 0;
            callback->OnFileOperationsComplete(m_userData);
            callback->Release();
        }
    }

    int m_refCount;                 // 0x10
    unsigned int m_numRecords;      // 0x14
    unsigned int m_channels;        // 0x18
    unsigned int m_sampleRate;      // 0x1C
    unsigned int m_decodeSize;      // 0x20
    void* m_decodeBuffer;           // 0x24
    unsigned int m_recordsLeft;     // 0x28
    unsigned int m_ringSize;        // 0x2C
    char* m_ring;                   // 0x30
    char* m_writePos;               // 0x34
    char* m_readPos;                // 0x38
    unsigned int m_filled;          // 0x3C
    MovieRsdHeader m_header;        // 0x40
    IRadSoundStreamPlayer* m_player;      // 0x80
    char m_decodeState[0x30];       // 0x84
    unsigned int m_position;        // 0xB4
    unsigned int m_pendingSize;     // 0xB8
    void* m_pendingDst;             // 0xBC
    IRadFileCompletionCallback* m_callback; // 0xC0
    void* m_userData;               // 0xC4
};

#endif
