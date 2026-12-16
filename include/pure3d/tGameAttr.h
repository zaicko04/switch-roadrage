#ifndef PURE3D_TGAMEATTR_H
#define PURE3D_TGAMEATTR_H

// pure3d tGameAttr (named game attributes: ints, floats, colours, vectors and matrices read from
// a 0x12000 chunk) and its loader.
// The gameattr TU is .text 0x8014A474-0x8014AED4 (the tGameAttr destructor is the last function of
// the provisional unit pure3d/tImageGlyphArray.cpp; then pure3d/tChunkHandler_10.cpp and
// tGameAttrLoader.cpp), .data 0x8024E5D0-0x8024E6D0 (vtables tGameAttrLoader 0x8024E670 and
// tGameAttr 0x8024E6C0), no .sdata2.
#include "pure3d/tChunkHandler.h"

// vtable 0x8024E6C0, size 0x30
class tGameAttr : public tEntity {
public:
    // One named attribute value. size 0x8
    struct Param {
        Param();  // 0x8014AD20
        ~Param(); // 0x8014AD30
        void SetName(const char* name);              // 0x8014AD9C
        void SetData(const void* data, int size);    // 0x8014ADF4

        void* m_data; // 0x0
        char* m_name; // 0x4
    };

    tGameAttr() {
        m_ints = 0;
        m_floats = 0;
        m_matrices = 0;
        m_vectors = 0;
        m_colours = 0;
    }
    virtual ~tGameAttr(); // 0x8014A474

    Param* m_ints;     // 0x10 chunk 0x12001
    Param* m_floats;   // 0x14 chunk 0x12002
    Param* m_colours;  // 0x18 chunk 0x12003 (4 bytes)
    Param* m_vectors;  // 0x1C chunk 0x12004
    Param* m_matrices; // 0x20 chunk 0x12005
    int m_version;     // 0x24
    int m_numParams;   // 0x28
    int m_unk2C;       // 0x2C
};

// vtable 0x8024E670, size 0x18
class tGameAttrLoader : public tSimpleChunkHandler {
public:
    tGameAttrLoader(); // 0x8014A550
    virtual ~tGameAttrLoader() {}
    virtual tEntity* LoadObject(tChunkFile* file, tEntityStore* store); // 0x8014A5B0
};

#endif
