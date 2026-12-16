#ifndef PDDI_GC_GCMISKINBUFFER_H
#define PDDI_GC_GCMISKINBUFFER_H

// GameCube mem-image skinned geometry (pddi/gc): gcMISkinBuffer, the prim buffer that
// gcExtHardwareSkinning::NewPrimBuffer creates for mem-image skins, and gcMISkinBufferStream, the
// stream that loads its mem image. Implemented in src/game/gcMISkinBuffer.cpp
// (.text 0x80198EF4-0x8019971C plus the stream inlines 0x80199738-0x80199864).
//
// The mem image holds, in order: per-vertex skin records (8 bytes: matrix count - 1 in byte 0,
// up to three matrix indices in bytes 1-3, two quantized weights at +4; the last weight is
// 1 - the others), per-normal skin records (same format), the quantized bind-pose positions and
// one shared-normal-table index byte per skinned normal. Display skins them on the CPU through
// the write-gather pipe (redirected into gcExtHardwareSkinning's ring buffer) and draws the
// display list with positions / normals indexed from that output.
#include "pddi/gc/gcPrimBuffer.h"
#include "sdk/os.h"

class gcContext;
class gcExtHardwareSkinning;
class pddiShader;

class gcMISkinBuffer : public pddiPrimBuffer {
public:
    gcMISkinBuffer();          // 0x80198EF4
    virtual ~gcMISkinBuffer(); // 0x80198F58

    virtual void Create(int primType, unsigned int format, int unk, int numVertices,
                        int numIndices);                         // 0x18 (empty)
    virtual void SetMemImage(int size, void* data);              // 0x1C
    virtual void SetIndexImageSize(int size);                    // 0x20
    virtual pddiPrimBufferStream* GetStream();                   // 0x24
    virtual void CloseStream(pddiPrimBufferStream* stream);      // 0x28 (empty)
    virtual void* GetIndexImage();                               // 0x2C
    virtual void SetIndexCount(int count);                       // 0x30 flushes the display list
    virtual void SetIndices(unsigned short* indices, int count); // 0x34 (empty)

    // gcExtHardwareSkinning::DrawPrimBuffer (0x80197F18 is gcSkinBuffer's counterpart).
    void Display(gcContext* context, pddiShader* shader, rmt::Matrix* matrices,
                 gcExtHardwareSkinning* skinning); // 0x8019923C

    gcVertexArray* m_arrays;           // 0xC  [0] skin records, [1] positions, [2] normals if attr 10
    unsigned char* m_displayList;      // 0x10 32-byte aligned
    char* m_vertexData;                // 0x14 the mem image
    int m_displayListSize;             // 0x18
    unsigned short m_positionGQR;      // 0x1C GQR4 load setting of the positions (type | scale << 8)
    unsigned char m_arrayCount;        // 0x1E
    unsigned char m_positionStride;    // 0x1F bytes per stored position
    unsigned short m_numVertices;      // 0x20
    unsigned short m_numNormals;       // 0x22 skinned normals (0 = no normal array)
};

// The single static stream (.sbss 0x802A99E0) GetStream hands out; only the mem-image calls do
// anything.
class gcMISkinBufferStream : public pddiPrimBufferStream {
public:
    virtual void Coord(float x, float y, float z) {}
    virtual void Normal(float x, float y, float z) {}
    virtual void Colour(tColour colour) {}
    virtual void UV(float u, float v, int channel) {}
    virtual void vf18() {}
    virtual void MatrixIndices(int i0, int i1, int i2, int i3) {}
    virtual void Weights(float w0, float w1, float w2) {}
    virtual void Vertex(const rmt::Vector* position, tColour colour) {}
    virtual void Vertex(const rmt::Vector* position, const rmt::Vector* normal) {}
    virtual void Vertex(const rmt::Vector* position, const pddiVector2* uv) {}
    virtual void Vertex(const rmt::Vector* position, tColour colour, const pddiVector2* uv) {}
    virtual void Vertex(const rmt::Vector* position, const rmt::Vector* normal, const pddiVector2* uv) {}
    virtual void Next() {}
    virtual bool CheckMemImageVersion(unsigned int version) {
        if (version == 0x30002) {
            return true;
        }
        return false;
    }
    virtual void* GetMemImage() { return m_buffer->m_vertexData; }
    virtual int GetMemImageLength() { return 0; }
    // Allocates the mem image and turns the descriptors' offsets into pointers.
    virtual void SetMemImageParam(int length) {
        m_buffer->m_vertexData = new char[length];
        DCFlushRange(m_buffer->m_vertexData, length);
        char* base = m_buffer->m_vertexData;
        for (int i = 0; i < m_buffer->m_arrayCount; i++) {
            gcVertexArray* array = &m_buffer->m_arrays[i];
            if (array->type != 1 && array->data != lbl_80258618 && array->data != lbl_80259218) {
                array->data = base + (int)array->data;
            }
        }
    }

    gcMISkinBuffer* m_buffer; // 0x4
};

#endif
