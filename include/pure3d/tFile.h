#ifndef PURE3D_TFILE_H
#define PURE3D_TFILE_H

// pure3d tFile: the abstract byte stream a tChunkFile reads from, and tFileMem, a stream over a
// memory buffer. TU .text 0x80147B10-0x801482F0 (provisional units pure3d/tFile.cpp tail and
// pure3d/tFileFTT_2.cpp head), .data 0x8024E290-0x8024E350 ("temp.p3d", "tFileMem", RTTI
// records, vtables tFileMem 0x8024E2D4 and tFile 0x8024E310).
// The weak inlines GetUChar (0x80039878), GetUWord (0x801307E8), GetLong (0x8005796C),
// SetCompressed (0x80142914) and vf38 (0x8014291C) are first emitted by earlier TUs; GetUInt64
// (0x801482B0) by this one. GetUChar and GetLong stay out of line here so that users (PhLoader)
// do not emit extra weak copies.
#include "pure3d/tRefCounted.h"

#ifndef PURE3D_TFILE_PH_TODO
#define PURE3D_TFILE_PH_TODO
// vtable 0x8024E310, size 0x18
class tFile : public tRefCounted {
public:
    tFile();                                   // 0x80147B10
    virtual ~tFile();                          // 0x80147B64
    virtual bool EndOfFile() = 0;              // 0x0C
    virtual int GetSize() = 0;                 // 0x10
    virtual int GetPosition() = 0;             // 0x14
    virtual void SetPosition(int position) = 0; // 0x18
    virtual void Advance(int offset) = 0;      // 0x1C
    virtual unsigned char GetUChar();          // 0x20 (weak 0x80039878)
    virtual unsigned short GetUWord() {        // 0x24 (weak 0x801307E8)
        unsigned short w;
        GetData(&w, 1, 2);
        return w;
    }
    virtual long GetLong();                    // 0x28 (weak 0x8005796C)
    virtual unsigned long long GetUInt64() {   // 0x2C (weak 0x801482B0)
        unsigned long long v;
        GetData(&v, 1, 8);
        return v;
    }
    virtual bool GetData(void* buf, unsigned int count, int size) = 0; // 0x30
    virtual void SetCompressed(bool compressed) { m_compressed = compressed; } // 0x34 (0x80142914)
    virtual void SetSize(int size) {}          // 0x38 (weak 0x8014291C)

    void SetFilename(const char* name);        // 0x80147BD0
    int Decompress(const void* src, int srcSize, void* dst, int dstSize); // 0x80147CE8 (LZR)
    const char* GetFilename() { return m_filename; }
    const char* GetName() { return m_name; }

    char* m_filename;   // 0x8
    char* m_name;       // 0xC: the part after the last path separator
    char* m_extension;  // 0x10: the part after the last '.'
    bool m_swap;        // 0x14: the data is little-endian (byte-swap words on read)
    bool m_compressed;  // 0x15
#ifdef PORT
    // 0x16-0x18 is tail padding: CodeWarrior never reuses it, GCC would.
    unsigned char port_tail16[2];
#endif
};
#endif

// vtable 0x8024E2D4, size 0x2C
class tFileMem : public tFile {
public:
    tFileMem(void* buffer, int size, bool owns); // 0x80147D18
    virtual ~tFileMem();                         // 0x80147DC4
    virtual bool EndOfFile();
    virtual int GetSize();
    virtual int GetPosition();
    virtual void SetPosition(int position);
    virtual void Advance(int offset);
    virtual unsigned char GetUChar();
    virtual unsigned short GetUWord();
    virtual long GetLong();
    virtual unsigned long long GetUInt64();
    virtual bool GetData(void* buf, unsigned int count, int size);
    virtual void SetCompressed(bool compressed);
    virtual void SetSize(int size);

    bool m_owns;             // 0x18: delete[] the buffer in the dtor
    int m_unk1C;             // 0x1C
    unsigned char* m_buffer; // 0x20
    unsigned char* m_cursor; // 0x24
    int m_size;              // 0x28
};

#endif
