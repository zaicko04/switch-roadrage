#ifndef PDDI_GC_GCPRIMBUFFER_H
#define PDDI_GC_GCPRIMBUFFER_H

// GameCube retained-mode geometry (pddi/gc): gcPrimBuffer (a pddiPrimBuffer holding a GX display
// list plus vertex arrays) and gcPrimBufferStream (the pddiPrimBufferStream that fills it).
// Implemented in the gcContext TU, src/game/gcContext.cpp (.text 0x80194F7C-0x80195DF4) and the gcPrimBufferStream
// inlines emitted after that TU's __sinit (0x80195E68-0x801963DC). The TU also holds gcContext.
//
// Two storage layouts, chosen by Create's numIndices:
//   numIndices == 0: vertices are interleaved directly in the display list (direct GX attributes);
//   numIndices > 0:  vertex data lives in separate arrays in m_vertexData (positions, normals,
//                    colours, UV sets, each numVertices long) and the display list holds indices
//                    (8-bit below 255 vertices, 16-bit otherwise).
// A mem-image buffer (SetMemImage) instead carries a table of GX vertex-array descriptors.
#include "pddi/pddiPrimBuffer.h"
#include "pure3d/tColour.h"
#include "radmath/vector.hpp"

class gcContext;
class gcPrimBuffer;

// One GX vertex attribute of a mem-image prim buffer (SetMemImage copies these from the file).
struct gcVertexArray {
    void* data;              // 0x0 offset into the mem image (rebased by SetMemImageParam)
    unsigned char attr;      // 0x4 GXAttr
    unsigned char type;      // 0x5 GXAttrType (GX_DIRECT = 1 has no array)
    unsigned char compCount; // 0x6 GXCompCnt
    unsigned char compType;  // 0x7 GXCompType
    unsigned char frac;      // 0x8 0xFF in the file = use the shared normal / colour table
    unsigned char stride;    // 0x9
    unsigned short count;    // 0xA element count (gcMISkinBuffer: vertices / skinned normals)
};

// Shared tables for mem-image attributes flagged 0xFF (defined in the gcContext/gcPrimBuffer TU).
extern "C" float lbl_80258618[256][3];         // unit normals
extern "C" unsigned int lbl_80259218[255];     // grey ramp colours (RGBA)
extern "C" unsigned short lbl_8025860C[6];     // pddi primitive type -> GX primitive

class gcPrimBuffer : public pddiPrimBuffer {
public:
    gcPrimBuffer(gcContext* context);
    virtual ~gcPrimBuffer();

    virtual void Create(int primType, unsigned int format, int unk, int numVertices,
                        int numIndices);                     // 0x18
    virtual void SetMemImage(int size, void* data);          // 0x1C
    virtual void SetIndexImageSize(int size);                // 0x20
    virtual pddiPrimBufferStream* GetStream();               // 0x24
    virtual void CloseStream(pddiPrimBufferStream* stream);  // 0x28
    virtual void* GetIndexImage();                           // 0x2C
    virtual void SetIndexCount(int count);                   // 0x30
    virtual void SetIndices(unsigned short* indices, int count); // 0x34

    void Display(); // 0x80195828 (gcContext::DrawPrimBuffer)
    void fn_80195DD0(); // empty, unreferenced

    gcContext* m_context;         // 0xC
    int m_primType;               // 0x10 pddi primitive type (0 tris, 1 strip, 2 lines, 3 linestrip, 4 points)
    unsigned int m_format;        // 0x14 bit 4 normals, bit 5 colours, low nibble = UV sets
    int m_numVertices;            // 0x18
    int m_numIndices;             // 0x1C 0 = vertices inline in the display list
    unsigned char* m_displayList; // 0x20 32-byte aligned
    int m_displayListSize;        // 0x24
    char* m_vertexData;           // 0x28 separate vertex arrays / mem image
    int m_vertexDataSize;         // 0x2C
    int m_arrayCount;             // 0x30 mem image: number of gcVertexArray
    gcVertexArray* m_arrays;      // 0x34
#ifdef PORT
    // The port's renderer (port/src/pddi/gcContext.cpp): the buffer converted for the GPU, rebuilt
    // when a stream or the index data changed it.
    struct GfxMesh* m_mesh;
    bool m_meshDirty;
    bool m_prewarmQueued; // on the prewarm lists (gcDisplay.cpp)
    float m_portBounds[4]; // model-space bounding sphere of a static mesh (r < 0: none; draw distance)
#endif
};

class gcPrimBufferStream : public pddiPrimBufferStream {
public:
    gcPrimBufferStream() { m_buffer = 0; }

    virtual void Coord(float x, float y, float z) {
        m_coord[0] = x;
        m_coord[1] = y;
        m_coord[2] = z;
        Next();
    }
    virtual void Normal(float x, float y, float z) {
        m_normal[0] = x;
        m_normal[1] = y;
        m_normal[2] = z;
    }
    virtual void Colour(tColour colour) {
        m_colour[0] = colour.Red();
        m_colour[1] = colour.Green();
        m_colour[2] = colour.Blue();
        m_colour[3] = colour.Alpha();
    }
    virtual void UV(float u, float v, int channel) {
        m_uv[channel * 2] = u;
        m_uv[channel * 2 + 1] = v;
    }
    virtual void vf18() {}
    virtual void MatrixIndices(int i0, int i1, int i2, int i3) {}
    virtual void Weights(float w0, float w1, float w2) {}
    // The Vertex writers store the attributes in place (no virtual Colour/Normal/UV calls) and
    // end with the virtual Next().
    virtual void Vertex(const rmt::Vector* position, tColour colour) {
        m_colour[0] = colour.Red();
        m_colour[1] = colour.Green();
        m_colour[2] = colour.Blue();
        m_colour[3] = colour.Alpha();
        m_coord[0] = position->x;
        m_coord[1] = position->y;
        m_coord[2] = position->z;
        Next();
    }
    virtual void Vertex(const rmt::Vector* position, const rmt::Vector* normal) {
        m_normal[0] = normal->x;
        m_normal[1] = normal->y;
        m_normal[2] = normal->z;
        m_coord[0] = position->x;
        m_coord[1] = position->y;
        m_coord[2] = position->z;
        Next();
    }
    virtual void Vertex(const rmt::Vector* position, const pddiVector2* uv) {
        m_uv[0] = uv->u;
        m_uv[1] = uv->v;
        m_coord[0] = position->x;
        m_coord[1] = position->y;
        m_coord[2] = position->z;
        Next();
    }
    virtual void Vertex(const rmt::Vector* position, tColour colour, const pddiVector2* uv) {
        m_colour[0] = colour.Red();
        m_colour[1] = colour.Green();
        m_colour[2] = colour.Blue();
        m_colour[3] = colour.Alpha();
        m_uv[0] = uv->u;
        m_uv[1] = uv->v;
        m_coord[0] = position->x;
        m_coord[1] = position->y;
        m_coord[2] = position->z;
        Next();
    }
    virtual void Vertex(const rmt::Vector* position, const rmt::Vector* normal, const pddiVector2* uv) {
        m_normal[0] = normal->x;
        m_normal[1] = normal->y;
        m_normal[2] = normal->z;
        m_uv[0] = uv->u;
        m_uv[1] = uv->v;
        m_coord[0] = position->x;
        m_coord[1] = position->y;
        m_coord[2] = position->z;
        Next();
    }
    // Advance the write pointers to the next vertex.
    virtual void Next() {
        if (m_buffer->m_numIndices != 0) {
            if (m_coord) {
                m_coord += 3;
            }
            if (m_normal) {
                m_normal += 3;
            }
            if (m_uv) {
                m_uv += (m_buffer->m_format & 0xF) * 2;
            }
            if (m_colour) {
                m_colour += 4;
            }
        } else {
            m_coord += m_stride / sizeof(float);
            m_normal += m_stride / sizeof(float);
            m_uv += m_stride / sizeof(float);
            m_colour += m_stride;
        }
    }
    virtual bool CheckMemImageVersion(unsigned int version) {
        if (version == 0x30002) {
            return true;
        }
        return false;
    }
    virtual void* GetMemImage() { return m_buffer->m_vertexData; }
    virtual int GetMemImageLength() { return m_buffer->m_vertexDataSize; }
    // Allocates the mem image and turns the descriptors' offsets into pointers.
    virtual void SetMemImageParam(int length) {
        m_buffer->m_vertexDataSize = length;
        m_buffer->m_vertexData = new char[m_buffer->m_vertexDataSize];
        char* base = (char*)gcPrimBufferStream::GetMemImage();
        for (int i = 0; i < m_buffer->m_arrayCount; i++) {
            gcVertexArray* array = &m_buffer->m_arrays[i];
            if (array->type != 1 && array->data != lbl_80258618 && array->data != lbl_80259218) {
                array->data = base + (int)array->data;
            }
        }
    }

    gcPrimBuffer* m_buffer;  // 0x4 owning buffer (0 = free slot)
    float* m_coord;          // 0x8
    float* m_normal;         // 0xC
    float* m_uv;             // 0x10
    unsigned char* m_colour; // 0x14 RGBA
    int m_stride;            // 0x18 interleaved vertex size - 4 (0 for separate arrays)
};

#endif
