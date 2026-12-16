#ifndef PURE3D_TFILEFTT_H
#define PURE3D_TFILEFTT_H

// pure3d tFileFTT: a tFile streamed from disc through radcore, double-buffered, with optional
// LZR block decompression. TU .text 0x801482F0-0x8014910C (provisional unit
// pure3d/tFileFTT_2.cpp), .data 0x8024E350-0x8024E450 (RTTI records, vtable 0x8024E3CC).
// The symbol map calls the ctor __ct__11tFileStreamFPCcb and many game TUs declare a
// "tFileStream" stand-in; the RTTI name is tFileFTT.
// The weak AddRef (0x80039868) and Release (0x8000E3F8) are first emitted by earlier TUs.
#include "pure3d/tFile.h"
#include "radcore/IRefCount.h"

#include "radcore/radfile.h" // IRadFile, IRadFileCompletionCallback

// vtable 0x8024E3CC (IRadFileCompletionCallback part at +0x3C), size 0x74
class tFileFTT : public tFile, public IRadFileCompletionCallback {
public:
    tFileFTT(const char* name, bool sync);       // 0x801482F0
    virtual ~tFileFTT();                         // 0x80148418
    virtual bool EndOfFile();                    // 0x801484B8
    virtual int GetSize();                       // 0x801484FC
    virtual int GetPosition();                   // 0x80148690
    virtual void SetPosition(int position);      // 0x8014852C
    virtual void Advance(int offset);            // 0x801485D8
    virtual bool GetData(void* buf, unsigned int count, int size); // 0x801486A4
    virtual void SetCompressed(bool compressed); // 0x801487C4
    virtual void SetSize(int size);              // 0x8014882C
    virtual void OnFileOperationsComplete(void* userData); // 0x80148698
    virtual void AddRef() { tRefCounted::AddRef(); }   // weak 0x80039868
    virtual void Release() { tRefCounted::Release(); } // weak 0x8000E3F8

    void Service(int bytes);                     // 0x8014883C
    void Swap(void* buf, unsigned int count, int size); // 0x80148894
    void ReadBlock(char* buf);                   // 0x80148A50
    void Refill();                               // 0x80148ACC
    void Open();                                 // 0x80148FA8
    inline void Wait();

    bool m_sync;           // 0x1C: synchronous reads (no load-manager servicing)
    IRadFile* m_file;      // 0x20
    int m_fileSize;        // 0x24
    int m_prevSize;        // 0x28
    int m_position;        // 0x2C
    int m_readPos;         // 0x30: file offset of the next block read
    int m_curBuffer;       // 0x34
    char* m_buffers[2];    // 0x38: 128-byte aligned views of m_raw
    char* m_raw[2];        // 0x40
    char* m_decompBuffer;  // 0x48
    char* m_data;          // 0x4C
    int m_dataPos;         // 0x50
    int m_dataSize;        // 0x54
    int m_sinceService;    // 0x58
    char* m_compData;      // 0x5C
    int m_compPos;         // 0x60
    int m_compSize;        // 0x64
    int m_lastRead;        // 0x68
    unsigned int m_bufferSize; // 0x6C
    bool m_done;           // 0x70
};

#endif
