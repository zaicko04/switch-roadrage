#ifndef PURE3D_TVERTEXLIST_H
#define PURE3D_TVERTEXLIST_H

// pure3d tVertexList: per-vertex arrays (coords, optional normals, colours and up to four UV sets)
// that can be streamed into a pddi prim stream. TU .text 0x80163758-0x8016443C (ctor, the weak
// UV ctor, dtor, the two stream writers, tVertexListLoader::LoadObject); vtable 0x80251844,
// size 0x2C. The format word: bit 4 normals, bit 5 colours, low nibble = number of UV sets.
#include "pure3d/tRefCounted.h"
#include "radmath/radmath.hpp"

class tColour;
class pddiVector2;
class gcPrimStream;
class pddiPrimStream;
class tChunkFile;

class tVertexList : public tRefCounted {
public:
    tVertexList(int count, unsigned int format); // 0x80163758
    virtual ~tVertexList();                      // 0x801638C4

    // value-returning accessors (called through a pointer they add a frame slot, as in the target)
    unsigned int GetVertexFormat() { return m_format; }
    int GetNumVertices() { return m_count; }

    void fn_8016397C(gcPrimStream* stream, int start, int count);   // writes straight into the GC stream
    void fn_80163EE4(pddiPrimStream* stream, int start, int count); // through the pddi interface

    unsigned int m_format;  // 0x8
    int m_count;            // 0xC
    rmt::Vector* m_coords;  // 0x10
    rmt::Vector* m_normals; // 0x14
    pddiVector2* m_uv[4];   // 0x18
    tColour* m_colours;     // 0x28
};

// Reads a vertex-list chunk (0x3101). vtable 0x80251814 { LoadObject }.
class tVertexListLoader {
public:
    virtual tVertexList* LoadObject(tChunkFile* file, unsigned int format); // 0x80164298
};

#endif
