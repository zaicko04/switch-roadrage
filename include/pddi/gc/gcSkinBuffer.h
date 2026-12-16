#ifndef PDDI_GC_GCSKINBUFFER_H
#define PDDI_GC_GCSKINBUFFER_H

// GameCube hardware skinning (pddi/gc): gcExtHardwareSkinning (the pddiExtHardwareSkinning
// extension, vtable 0x80259E60, size 0x20), gcSkinBuffer (a skinned pddiPrimBuffer, vtable
// 0x80259D80, size 0x40) and gcSkinBufferStream (its fill stream; one static instance, .bss
// 0x8029BD40). TU game/gcSkinBuffer.cpp (.text 0x80196FF0-0x80198EF4).
//
// A skinned buffer keeps its vertices in system memory (gcSkinVertex, up to 4 bone weights) and
// transforms them on the CPU with paired-single routines (m_transform) each draw:
//   non-indexed buffers stream the skinned vertices straight into the GX FIFO after GXBegin;
//   indexed buffers redirect the write-gather pipe into a ring buffer (gcExtHardwareSkinning::Alloc)
//   and draw the index display list against it; a GX draw-sync token per draw tells the ring
//   buffer how far the GPU has read.
// The mem-image variant, gcMISkinBuffer, is in pddi/gc/gcMISkinBuffer.h.
#include "pddi/pddiPrimBuffer.h"
#include "pure3d/tColour.h"
#include "radmath/matrix.hpp"
#include "radmath/vector.hpp"

class gcContext;
class gcExtHardwareSkinning;
class gcSkinBufferStream;

// One skinned vertex (0x28 bytes). The transform routines read it with psq loads: position as
// f32, normal as s16 (GQR6, scale 15), weights as u16 (GQR7, scale 16 = 1/65536).
struct gcSkinVertex {
    float x, y, z;               // 0x0
    unsigned char matrices[4];   // 0xC bone indices (read last to first)
    union {
        short normal[3];         // 0x10 x 32767
        unsigned char colour[4]; // 0x10 RGBA
    };
    unsigned short weightCount;  // 0x16
    unsigned short weights[4];   // 0x18 x 65535
    float uv[2];                 // 0x20 (one UV set)
};

class gcSkinBuffer : public pddiPrimBuffer {
public:
    gcSkinBuffer();
    virtual ~gcSkinBuffer();                                       // 0x14
    virtual void Create(int primType, unsigned int format, int unk, int numVertices,
                        int numIndices);                           // 0x18
    virtual void SetMemImage(int size, void* data);                // 0x1C (unsupported)
    virtual void SetIndexImageSize(int size);                      // 0x20 (no-op)
    virtual pddiPrimBufferStream* GetStream();                     // 0x24
    virtual void CloseStream(pddiPrimBufferStream* stream);        // 0x28 picks m_transform
    virtual void* GetIndexImage();                                 // 0x2C (0)
    virtual void SetIndexCount(int count);                         // 0x30 (no-op)
    virtual void SetIndices(unsigned short* indices, int count);   // 0x34

    // 0x80197F18 (gcExtHardwareSkinning::DrawPrimBuffer)
    void Display(gcContext* context, pddiShader* shader, rmt::Matrix* matrices,
                 gcExtHardwareSkinning* ext);

    // Paired-single skinning routines (hand-written asm): transform every vertex by its bones
    // and write the result to the GX FIFO. "Indexed" = 16-byte position/normal entries for the
    // ring buffer; "1" = single bone (matrices[0], no weights).
    void TransformIndexedNormal(rmt::Matrix* matrices);   // 0x80198248
    void TransformIndexedNormal1(rmt::Matrix* matrices);  // 0x80198364
    void TransformIndexed(rmt::Matrix* matrices);         // 0x8019840C
    void TransformIndexed1(rmt::Matrix* matrices);        // 0x801984E8
    void TransformNormalUV(rmt::Matrix* matrices);        // 0x80198568
    void TransformColourUV(rmt::Matrix* matrices);        // 0x80198694
    void TransformNormal(rmt::Matrix* matrices);          // 0x80198780
    void TransformColour(rmt::Matrix* matrices);          // 0x8019889C

    int m_numIndices;             // 0xC 0 = vertices sent directly with GXBegin
    unsigned char* m_displayList; // 0x10 indexed: GX draw command + indices, 32-byte aligned
    int m_numVertices;            // 0x14
    gcSkinVertex* m_vertices;     // 0x18 numVertices + 1
    int m_primType;               // 0x1C GX primitive
    unsigned int m_format;        // 0x20 bit 4 normals, bit 5 colours, low nibble = UV sets
    unsigned int m_maxWeights;    // 0x24 most bones on one vertex
    int m_displayListSize;        // 0x28
    int m_totalWeights;           // 0x2C sum of the vertices' weight counts
    int m_unk30;                  // 0x30
    void (gcSkinBuffer::*m_transform)(rmt::Matrix* matrices); // 0x34
};

class gcSkinBufferStream : public pddiPrimBufferStream {
public:
    gcSkinBufferStream() {}

    void Begin(gcSkinBuffer* buffer) {
        m_buffer = buffer;
        m_index = 0;
        m_vertex = &m_buffer->m_vertices[m_index];
    }

    virtual void Coord(float x, float y, float z) {
        gcSkinVertex* vertex = m_vertex;
        vertex->x = x;
        vertex->y = y;
        vertex->z = z;
        Next();
    }
    virtual void Normal(float x, float y, float z) {
        m_vertex->normal[0] = 32767.0f * x;
        m_vertex->normal[1] = 32767.0f * y;
        m_vertex->normal[2] = 32767.0f * z;
    }
    virtual void Colour(tColour colour) {
        unsigned char* c = m_vertex->colour;
        c[0] = (colour.c & 0x00FF0000) >> 16;
        c[1] = (colour.c & 0x0000FF00) >> 8;
        c[2] = colour.c & 0x000000FF;
        c[3] = (colour.c & 0xFF000000) >> 24;
    }
    virtual void UV(float u, float v, int channel) {
        if (channel == 0) {
            float* uv = m_vertex->uv;
            uv[0] = u;
            uv[1] = v;
        }
    }
    virtual void vf18() {}
    virtual void MatrixIndices(int i0, int i1, int i2, int i3) {
        m_vertex->matrices[0] = i0;
        m_vertex->matrices[1] = i1;
        m_vertex->matrices[2] = i2;
        m_vertex->matrices[3] = i3;
    }
    // NONMATCHING (0x80198AD4): GC backend, regalloc only
    virtual void Weights(float w0, float w1, float w2) {
        float sum = w2 + (w0 + w1);
        m_buffer->m_totalWeights -= m_vertex->weightCount;
        m_vertex->weights[0] = 0.5f + 65535.0f * w0;
        m_vertex->weights[1] = 0.5f + 65535.0f * w1;
        m_vertex->weights[2] = 0.5f + 65535.0f * w2;
        m_vertex->weights[3] = 0.5f + 65535.0f * (1.0f - sum);
        m_vertex->weightCount = 1;
        if (m_vertex->weights[1] != 0) {
            m_vertex->weightCount++;
        }
        if (m_vertex->weights[2] != 0) {
            m_vertex->weightCount++;
        }
        if (m_vertex->weights[3] != 0) {
            m_vertex->weightCount++;
        }
        unsigned int* maxWeights = &m_buffer->m_maxWeights;
        if (m_vertex->weightCount > *maxWeights) {
            *maxWeights = m_vertex->weightCount;
        }
        m_buffer->m_totalWeights += m_vertex->weightCount;
    }
    virtual void Vertex(const rmt::Vector* position, tColour colour) {
        Colour(colour);
        Coord(position->x, position->y, position->z);
    }
    virtual void Vertex(const rmt::Vector* position, const rmt::Vector* normal) {
        Normal(normal->x, normal->y, normal->z);
        Coord(position->x, position->y, position->z);
    }
    // (passes v for both coordinates)
    virtual void Vertex(const rmt::Vector* position, const pddiVector2* uv) {
        UV(uv->v, uv->v, 0);
        Coord(position->x, position->y, position->z);
    }
    virtual void Vertex(const rmt::Vector* position, tColour colour, const pddiVector2* uv) {
        Colour(colour);
        UV(uv->v, uv->v, 0);
        Coord(position->x, position->y, position->z);
    }
    virtual void Vertex(const rmt::Vector* position, const rmt::Vector* normal,
                        const pddiVector2* uv) {
        Normal(normal->x, normal->y, normal->z);
        UV(uv->v, uv->v, 0);
        Coord(position->x, position->y, position->z);
    }
    virtual void Next() {
        m_index++;
        m_vertex = &m_buffer->m_vertices[m_index];
    }
    virtual bool CheckMemImageVersion(unsigned int version) { return false; }
    virtual void* GetMemImage() { return 0; }
    virtual int GetMemImageLength() { return 0; }

    int m_index;            // 0x4
    gcSkinBuffer* m_buffer; // 0x8
    gcSkinVertex* m_vertex; // 0xC
};

class gcExtHardwareSkinning : public pddiExtHardwareSkinning {
public:
    gcExtHardwareSkinning(gcContext* context);
    virtual ~gcExtHardwareSkinning();                                         // 0x14
    virtual pddiPrimBuffer* NewPrimBuffer(unsigned int format, int memImage); // 0x18
    virtual int GetMaxMatrices();                                             // 0x1C (64)
    virtual void Begin();                                                     // 0x20 (GQR setup)
    virtual void End();                                                       // 0x24
    virtual void SetMatrix(int index, rmt::Matrix* matrix);                   // 0x28
    virtual void DrawPrimBuffer(pddiShader* shader, pddiPrimBuffer* buffer);  // 0x2C

    // The vertex ring buffer (sizes in 16-byte units).
    void InitBuffer(int size);                                  // 0x801975E8
    static void ResetBuffer();                                  // 0x8019765C (gcDisplay::SwapBuffers)
    unsigned short Alloc(void** out, int count, int bytes);     // 0x80197694 (returns the sync token)
    void EndAlloc();                                            // 0x80197778 (restores the pipe)
    static void DrawSyncCallback(unsigned short token);         // 0x80197798

    gcContext* m_context;    // 0xC
    float m_offsetX;         // 0x10 bone 0's translation (taken out of every bone matrix and
    float m_offsetY;         // 0x14 applied as a world matrix instead)
    float m_offsetZ;         // 0x18
    rmt::Matrix* m_matrices; // 0x1C 64 bone matrices
};

#endif
