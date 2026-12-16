#ifndef PURE3D_TPRIMGROUP_H
#define PURE3D_TPRIMGROUP_H

// pure3d prim groups: one shader + one primitive list of a tGeometry, and their chunk loaders.
// TU pure3d/tPrimGroup.cpp: .text 0x80155D3C-0x8015A268, .data 0x8024FAA8-0x80250A00
// (compressed-normal table, "p3d_default", jumptables, RTTI, vtables tPrimGroupLoaderV13
// 0x802507C4, tPrimGroupLoader 0x8025083C, tPrimGroupSkinnedOptimised 0x802508DC,
// tPrimGroupSkinnedStreamed 0x80250938, tPrimGroupSkinned 0x8025095C, tPrimGroupStreamed
// 0x802509A8, tPrimGroupOptimised 0x802509E0, tPrimGroup 0x802509F0).
//
// game/SimpsonGeometry.h and pure3d/tGeometry.h still carry an older TODO copy of tPrimGroup under
// the guard PURE3D_TGEOMETRY_SGEO_TODO; don't include them together with this header.
#include "pure3d/tRefCounted.h"
#include "radmath/radmath.hpp"

class tShader;
class tVertexList;
class tChunkFile;
class tEntityStore;
class gcPrimStream;
class pddiPrimBuffer;

// vtable { dtor, Display (pure) }. size 0x14
class tPrimGroup : public tRefCounted {
public:
    tPrimGroup() : m_shader(0), m_primType(0) {}
    virtual ~tPrimGroup();     // 0x80155D3C
    virtual void Display() = 0; // 0x0C
    void SetShader(tShader* shader); // 0x80155DB8

    tShader* m_shader;           // 0x8
    int m_primType;              // 0xC
    unsigned int m_vertexFormat; // 0x10
};

// A pddi prim buffer built once at load time. size 0x18
class tPrimGroupOptimised : public tPrimGroup {
public:
    tPrimGroupOptimised(pddiPrimBuffer* buffer); // inline, defined in the TU
    virtual ~tPrimGroupOptimised(); // 0x80155E10
    virtual void Display();         // 0x80155EC4

    pddiPrimBuffer* m_buffer; // 0x14
};

// A tVertexList (+ optional index list) streamed to the pipe on every Display. size 0x34
class tPrimGroupStreamed : public tPrimGroup {
public:
    tPrimGroupStreamed(unsigned int format, int numVertices, int numIndices); // inline, in the TU
    virtual ~tPrimGroupStreamed(); // 0x80155F20
    virtual void Display();        // 0x80155FD0
    int GetVertexCount();          // 0x80156080
    int GetIndexCount() { return m_numIndices; }
    void Stream(gcPrimStream* stream);        // 0x8015609C
    void StreamIndexed(gcPrimStream* stream); // 0x801572FC
    void StreamDirect(gcPrimStream* stream);  // 0x80157858

    int m_numVertices;         // 0x14
    int m_numIndices;          // 0x18
    unsigned short* m_indices; // 0x1C
    tVertexList* m_vertices;   // 0x20
    int m_unk24;               // 0x24 never touched in tPrimGroup.cpp (new allocates 0x34)
    int m_unk28;               // 0x28
    int m_unk2C;               // 0x2C
    int m_unk30;               // 0x30
};

// vtable { dtor, Display, GetPositions, SetPositions, FreePositions, HasMatrixGroups,
// DisplayInstance }. size 0x30
class tPrimGroupSkinned : public tPrimGroup {
public:
    // size 0x10 (ctor weak 0x80158834)
    struct MatrixWeight {
        MatrixWeight() {}
        int m_matrix;      // 0x0
        float m_weight[3]; // 0x4
    };
    // size 0xC
    struct MatrixGroup {
        int m_count;             // 0x0
        int m_unk4;              // 0x4
        MatrixWeight* m_weights; // 0x8
    };

    tPrimGroupSkinned(int numVertices); // inline, in the TU
    virtual ~tPrimGroupSkinned(); // 0x801560D0
    virtual void Display() = 0;
    virtual bool GetPositions(unsigned int start, unsigned int count, rmt::Vector* out) = 0;      // 0x10
    virtual bool SetPositions(unsigned int start, unsigned int count, const rmt::Vector* in) = 0; // 0x14
    virtual void FreePositions() {}                       // 0x18 (weak 0x8015A264)
    virtual bool HasMatrixGroups() { return m_hasGroups; } // 0x1C (weak 0x8015A25C)
    virtual void DisplayInstance(int instance) = 0;       // 0x20
    MatrixGroup* GetMatrixGroup(int i); // 0x801561B8

    unsigned int m_numVertices; // 0x14
    int m_unk18;              // 0x18
    int m_instanceStride;     // 0x1C vertices per instance
    unsigned int m_numGroups; // 0x20
    int m_unk24;              // 0x24
    MatrixGroup** m_groups;   // 0x28 (new[0x20 pointers])
    bool m_hasGroups;         // 0x2C
#ifdef PORT
    // 0x2D-0x30 is tail padding: CodeWarrior never reuses it, GCC would.
    unsigned char port_tail2D[3];
#endif
};

// CPU-skinned: the skin vertices are kept and re-transformed into the prim buffer on Display.
// size 0x40
class tPrimGroupSkinnedStreamed : public tPrimGroupSkinned {
public:
    // size 0x28 (ctor 0x801561C8)
    struct SkinVertex {
        SkinVertex();
        float m_weight[3];            // 0x0
        unsigned char m_matrix[4];    // 0xC
        rmt::Vector m_normal;         // 0x10
        rmt::Vector m_position;       // 0x1C
    };

    tPrimGroupSkinnedStreamed(int numVertices); // inline, in the TU
    virtual ~tPrimGroupSkinnedStreamed(); // 0x801561CC
    virtual void Display();               // 0x801562F8
    virtual bool GetPositions(unsigned int start, unsigned int count, rmt::Vector* out);      // 0x80156B74
    virtual bool SetPositions(unsigned int start, unsigned int count, const rmt::Vector* in); // 0x80156D74
    virtual void DisplayInstance(int instance); // 0x80156B00

    pddiPrimBuffer* m_buffer;  // 0x30
    int m_numMatrices;         // 0x34
    rmt::Matrix** m_matrices;  // 0x38
    SkinVertex* m_skinVertices; // 0x3C
};

// Hardware-skinned through the pddi skinning extension. size 0x44
class tPrimGroupSkinnedOptimised : public tPrimGroupSkinned {
public:
    tPrimGroupSkinnedOptimised(int numVertices); // inline, in the TU
    virtual ~tPrimGroupSkinnedOptimised(); // 0x80156F74
    virtual void Display();                // 0x801570A4
    virtual bool GetPositions(unsigned int start, unsigned int count, rmt::Vector* out);      // 0x801571D8
    virtual bool SetPositions(unsigned int start, unsigned int count, const rmt::Vector* in); // 0x80157220
    virtual void FreePositions();               // 0x801572C4
    virtual void DisplayInstance(int instance); // 0x80157160
    pddiPrimBuffer* GetBuffer();                // 0x801571D0

    pddiPrimBuffer* m_buffer;     // 0x30
    rmt::Vector* m_positions;     // 0x34 (pure3d temp allocation, kept only with matrix groups)
    unsigned int m_numMatrices;   // 0x38
    rmt::Matrix** m_matrices;     // 0x3C
    bool m_singleWeight;          // 0x40 (not initialised by the ctor)
};

// Reads a prim group chunk (0x10002) and its sub-chunks. vtable 0x8025083C. size 0x20
class tPrimGroupLoader {
public:
    tPrimGroupLoader();          // 0x80157884
    virtual ~tPrimGroupLoader(); // 0x8015789C
    virtual tPrimGroup* LoadStreamed(tChunkFile* file, tEntityStore* store); // 0x0C 0x801578E8
    virtual tPrimGroup* Load(tChunkFile* file, tEntityStore* store);         // 0x10 0x8015960C
    virtual tPrimGroup* LoadSkinned(tChunkFile* file, tEntityStore* store, rmt::Matrix* matrices,
                                    bool hardware);                          // 0x14 0x80158838
    virtual tPrimGroup* LoadSkinnedStreamed(tChunkFile* file, tEntityStore* store,
                                            rmt::Matrix* matrices);          // 0x18 0x80157E08

    bool ReadHeader(tChunkFile* file, tEntityStore* store); // inline, in the TU

    tShader* m_shader;           // 0x4
    int m_primType;              // 0x8
    unsigned int m_vertexFormat; // 0xC
    int m_numVertices;           // 0x10
    int m_numIndices;            // 0x14
    int m_numMatrices;           // 0x18
    unsigned int m_formatMask;   // 0x1C
};

// Loader of the old (v13) prim group chunk 0x3107, which indexes a shared tVertexList.
// vtable 0x802507C4 { Load } (no dtor slot).
class tPrimGroupLoaderV13 {
public:
    tPrimGroupLoaderV13() {}
    virtual tPrimGroup* Load(tChunkFile* file, tEntityStore* store, tVertexList* vertexList,
                             bool owned); // 0x80159F54
};

#endif
