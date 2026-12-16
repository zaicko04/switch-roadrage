// UNIT-NOTE: the tChunkFile TU: .text 0x80142780-0x80142CA8 (no .data/.sdata2 of its own).
#include "pure3d/tChunkFile.h"
#include "pure3d/tRefCounted.h"


// 0x80142780
tChunkFile::tChunkFile(tFile* file) {
    m_depth = -1;
    m_stream = 0;
    if (file) {
        file->AddRef();
    }
    if (m_stream) {
        m_stream->Release();
    }
    m_stream = file;

    unsigned int id;
    unsigned int size;
    unsigned int unused[8]; // frame filler: the original frame has 0x20 more bytes of locals
    GetData(&id, 4, 1);
    switch (id) {
    case 0x5033445A: // "P3DZ": compressed, other byte order
        m_stream->m_swap = !m_stream->m_swap;
    case 0x5A443350: // "ZD3P": compressed
        GetData(&size, 1, 4);
        m_stream->SetSize(size);
        m_stream->SetCompressed(true);
        GetData(&id, 1, 4);
    }
    switch (id) {
    case 0x503344FF: // "P3D\xFF": other byte order
        m_stream->m_swap = !m_stream->m_swap;
        id = 0xFF443350;
        break;
    case 0xFF443350:
        break;
    }
    BeginChunk(id);
}

// @rename 0x80142914 SetCompressed__5tFileFb
// @rename 0x8014291C SetSize__5tFileFi

// 0x80142920
tChunkFile::~tChunkFile() {
    if (m_stream) {
        m_stream->Release();
        m_stream = 0;
    }
}

// 0x80142984
bool tChunkFile::ChunksRemaining() {
    bool result = false;
    Chunk* chunk = &m_stack[m_depth];
    if (chunk->chunkLength > chunk->dataLength) {
        if (m_stream->GetPosition() < chunk->start + chunk->chunkLength) {
            result = true;
        }
    }
    return result;
}

// 0x80142A00
unsigned int tChunkFile::BeginChunk() {
    m_depth++;
    if (m_depth != 0) {
        unsigned int end = m_stack[m_depth - 1].start + m_stack[m_depth - 1].dataLength;
        if (m_stream->GetPosition() < end) {
            m_stream->Advance(end - m_stream->GetPosition());
        }
    }
    m_stack[m_depth].start = m_stream->GetPosition();
    m_stack[m_depth].id = m_stream->GetLong();
    m_stack[m_depth].dataLength = m_stream->GetLong();
    m_stack[m_depth].chunkLength = m_stream->GetLong();
    return m_stack[m_depth].id;
}

// 0x80142B3C
unsigned int tChunkFile::BeginChunk(unsigned int id) {
    m_depth++;
    m_stack[m_depth].start = m_stream->GetPosition() - 4;
    m_stack[m_depth].id = id;
    m_stack[m_depth].dataLength = m_stream->GetLong();
    m_stack[m_depth].chunkLength = m_stream->GetLong();
    return m_stack[m_depth].id;
}

// 0x80142C04
void tChunkFile::EndChunk() {
    unsigned int start = m_stack[m_depth].start;
    unsigned int length = m_stack[m_depth].chunkLength;
    m_stream->Advance(start + length - m_stream->GetPosition());
    m_depth--;
}

// 0x80142C8C
unsigned int tChunkFile::GetCurrentID() {
    return m_stack[m_depth].id;
}

// 0x80142C9C
tFile* tChunkFile::GetFile() {
    return m_stream;
}

// 0x80142CA4
// @rename 0x80142CA4 EndInset__10tChunkFileFP5tFile
void tChunkFile::EndInset(tFile* file) {}
