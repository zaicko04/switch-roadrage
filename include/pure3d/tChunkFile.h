#ifndef PURE3D_TCHUNKFILE_H
#define PURE3D_TCHUNKFILE_H

// pure3d tChunkFile: reads the nested chunk structure of a Pure3D file from a tFile stream.
// The tChunkFile TU is .text 0x80142780-0x80142CA8 (provisional unit pure3d/tCameraLoader.cpp):
// ctor 0x80142780, weak tFile inlines 0x80142914/0x8014291C, dtor 0x80142920, ChunksRemaining
// 0x80142984, BeginChunk 0x80142A00, BeginChunk(id) 0x80142B3C, EndChunk 0x80142C04,
// GetCurrentID 0x80142C8C, GetFile 0x80142C9C, EndInset 0x80142CA4. No vtable; size 0x208.
#include "pure3d/tFile.h"

#ifndef PURE3D_TCHUNKFILE_PH_TODO
#define PURE3D_TCHUNKFILE_PH_TODO
class tChunkFile;

class tChunkFile {
public:
    // One open chunk. size 0x10
    struct Chunk {
        unsigned int id;          // 0x0
        unsigned int dataLength;  // 0x4 header + own data
        unsigned int chunkLength; // 0x8 including sub-chunks
        unsigned int start;       // 0xC stream position of the chunk header
    };

    tChunkFile(tFile* file);
    ~tChunkFile();
    bool ChunksRemaining();         // 0x80142984
    unsigned int BeginChunk();      // 0x80142A00
    void EndChunk();                // 0x80142C04
    unsigned int GetCurrentID();    // 0x80142C8C
    unsigned int BeginChunk(unsigned int id);
    // GetFile / EndInset bracket reading an embedded sub-file (image data) straight from the
    // stream: GetFile hands out the stream (probably pure3d's BeginInset), EndInset (empty in
    // release builds) takes it back.
    tFile* GetFile();               // 0x80142C9C
    void EndInset(tFile* file);     // 0x80142CA4

    unsigned char GetUChar() { return m_stream->GetUChar(); }
    unsigned short GetUWord() {
        unsigned short w = m_stream->GetUWord();
        return w;
    }
    short GetWord() {
        short w = m_stream->GetUWord();
        return w;
    }
    long GetLong() { return m_stream->GetLong(); }
    float GetFloat() {
        long value = m_stream->GetLong();
        return *(float*)&value;
    }
    void GetData(void* buf, unsigned int count, int size) { m_stream->GetData(buf, count, size); }
    char* GetPString(char* buf) {
        unsigned char len = GetUChar();
        GetData(buf, len, 1);
        buf[len] = 0;
        return buf;
    }
    // Same as GetPString, but reads the length straight from the stream: the inline shape the
    // animation loaders (tFrameControllerLoader, tCameraAnimationLoader) were built with; it
    // leaves no extra stack slot. Real name unknown.
    char* GetString(char* buf) {
        unsigned char len = m_stream->GetUChar();
        GetData(buf, len, 1);
        buf[len] = 0;
        return buf;
    }

    Chunk m_stack[32]; // 0x0
    int m_depth;       // 0x200 index of the innermost open chunk, -1 when none
    tFile* m_stream;   // 0x204
};
#endif

#endif
