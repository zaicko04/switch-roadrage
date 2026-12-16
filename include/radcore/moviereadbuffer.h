#ifndef RADCORE_MOVIEREADBUFFER_H
#define RADCORE_MOVIEREADBUFFER_H

// radMovie GameCube read buffer: a ring buffer kept filled from the movie file with async reads.
// TU radcore/movieReadBuffer (src/game/MovieReadBuffer.cpp): .text 0x801F9E1C-0x801FA34C,
// .data 0x80269518-0x802695E0. size 0x3C.

#include "radcore/radfile.h"   // IRadFile, IRadFileCompletionCallback, fn_801DA96C
#include "radcore/radmemory.h" // fn_801D15B8 / fn_801D1654

// vtable: [IRadFileCompletionCallback 0x8-0x10][radObject 0x14-0x1C][IRefCount 0x20-0x2C][~ 0x30]
class MovieReadBuffer : public IRadFileCompletionCallback, public radObject, public IRefCount {
public:
    // Opens the file and starts filling a bufferSize ring; refills whenever no more than
    // threshold bytes are buffered.
    MovieReadBuffer(const char* fileName, unsigned int bufferSize, unsigned int threshold);

    virtual void AddRef();
    virtual void Release();
    virtual void OnFileOperationsComplete(void* userData);
    virtual ~MovieReadBuffer();

    bool Read(void* dst, unsigned int size); // false (nothing copied) when not enough is buffered
    void Reset();                            // rewind to the start of the file
    bool IsReading();

    int m_refCount;            // 0x10
    bool m_reading;            // 0x14 an async read is outstanding
    unsigned int m_size;       // 0x18
    unsigned int m_threshold;  // 0x1C
    char* m_buffer;            // 0x20
    char* m_readPos;           // 0x24
    char* m_writePos;          // 0x28
    unsigned int m_available;  // 0x2C buffered bytes
    unsigned int m_filePos;    // 0x30
    unsigned int m_pending;    // 0x34 size of the outstanding read
    IRadFile* m_file;          // 0x38
};

#endif
