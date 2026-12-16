// UNIT-NOTE: TU = the pddi GameCube mem-image skin buffer file: .text 0x80198EF4-0x80199864 (the
// gcMISkinBuffer ctor 0x80198EF4, the class's functions, two hand-written paired-single
// transform loops, the __sinit 0x8019971C that constructs the static stream, then the weak
// gcMISkinBufferStream inlines 0x80199738-0x80199864). .data 0x80259F90-0x8025A140 (RTTI names,
// gcMISkinBuffer and gcMISkinBufferStream vtables), .ctors 0x801FC594, .sbss 0x802A99E0 (the
// static stream, 8 bytes). GameCube-only backend (DECOMP.md).
#include "pure3d/tColour.h"
#include "pddi/gc/gcMISkinBuffer.h"
#include "pddi/gc/gcSkinBuffer.h"
#include "pddi/gc/gcContext.h"
#include "pddi/pddiBaseShader.h"
#include "radmath/matrix.hpp"
#include "sdk/gx.h"
#include "sdk/os.h"


// TODO(header): pddi memory (pddiObject TU)
// end TODO(header)


// pddi shader state shared by every GameCube shader (defined in the gcContext TU).

extern "C" void* memcpy(void* dst, const void* src, unsigned long n);

static gcMISkinBufferStream s_stream; // .sbss 0x802A99E0

// The pddiPrimBuffer dtor is inlined into ~gcMISkinBuffer here (out of line in the gcContext TU).
inline pddiPrimBuffer::~pddiPrimBuffer() {}

// 0x80198EF4
gcMISkinBuffer::gcMISkinBuffer() {
    m_arrays = 0;
    m_displayList = 0;
    m_vertexData = 0;
    m_displayListSize = 0;
    m_positionGQR = 0;
    m_arrayCount = 0;
}

// 0x80198F58
gcMISkinBuffer::~gcMISkinBuffer() {
    delete[] m_vertexData;
    delete[] m_arrays;
    fn_801A1EC8(m_displayList);
}

// 0x80198FE8
void gcMISkinBuffer::Create(int primType, unsigned int format, int unk, int numVertices,
                            int numIndices) {}

// 0x80198FEC
// Copies the vertex-array descriptors; positions are skinned to floats and normals to s8 (scale
// 6) before drawing, so their formats are rewritten for the skinned output.
void gcMISkinBuffer::SetMemImage(int size, void* data) {
    gcVertexArray* src = (gcVertexArray*)data;
    m_arrayCount = size / sizeof(gcVertexArray);
    m_arrays = new gcVertexArray[m_arrayCount];
    for (int i = 0; i < m_arrayCount; i++) {
        memcpy(&m_arrays[i], &src[i], sizeof(gcVertexArray));
        if (m_arrays[i].frac == 0xFF) {
            if (m_arrays[i].attr == 10) {
                m_arrays[i].data = lbl_80258618;
            }
            if (m_arrays[i].attr == 11) {
                m_arrays[i].data = lbl_80259218;
            }
            m_arrays[i].frac = 0;
        }
    }
    // GQR load type of the stored positions' GXCompType (u8 4, s8 6, u16 5, s16 7)
    int scale = m_arrays[1].frac << 8;
    int type = 0;
    unsigned char compType = src[1].compType;
    if (compType == 3) {
        type = 7;
    }
    if (compType == 2) {
        type = 5;
    }
    if (compType == 1) {
        type = 6;
    }
    if (compType == 0) {
        type = 4;
    }
    m_positionGQR = scale | type;
    m_positionStride = m_arrays[1].stride;
    m_numVertices = src[1].count;
    m_numNormals = m_arrays[2].attr == 10 ? src[2].count : 0;
    m_arrays[1].frac = 0;
    m_arrays[1].compType = 4;
    m_arrays[1].stride = 12;
    if (m_arrays[2].attr == 10) {
        m_arrays[2].frac = 6;
        m_arrays[2].compType = 1;
        m_arrays[2].stride = 3;
    }
}

// 0x801991A8
pddiPrimBufferStream* gcMISkinBuffer::GetStream() {
    s_stream.m_buffer = this;
    return &s_stream;
}

// 0x801991B8
void gcMISkinBuffer::CloseStream(pddiPrimBufferStream* stream) {}

// 0x801991BC
void gcMISkinBuffer::SetIndexImageSize(int size) {
    m_displayListSize = size;
    m_displayList = (unsigned char*)fn_801A1E68(m_displayListSize, 32);
    DCFlushRange(m_displayList, m_displayListSize);
}

// 0x80199204
void* gcMISkinBuffer::GetIndexImage() {
    return m_displayList;
}

// 0x8019920C
void gcMISkinBuffer::SetIndexCount(int count) {
    DCFlushRange(m_displayList, m_displayListSize);
}

// 0x80199238
void gcMISkinBuffer::SetIndices(unsigned short* indices, int count) {}

static void SkinPositions(gcMISkinBuffer* buffer, rmt::Matrix* matrices, const char* skin,
                          const char* positions);
static void SkinNormals(gcMISkinBuffer* buffer, rmt::Matrix* matrices, const char* skin,
                        const unsigned char* normalIndices, float (*normals)[3]);

static inline void SelectShader(pddiBaseShader* shader) {
    if (shader->m_id != lbl_802A70A0) {
        if (lbl_802A99FC != 0) {
            lbl_802A99FC->EndShader();
        }
        lbl_802A70A0 = shader->m_id;
        shader->SetupShader();
        shader->SetPass(0);
        lbl_802A99FC = shader;
    } else if (shader->GetPasses() != 1) {
        shader->SetPass(0);
    }
}

// 0x8019923C
// NONMATCHING: GC backend, regalloc/scheduling only
void gcMISkinBuffer::Display(gcContext* context, pddiShader* shader, rmt::Matrix* matrices,
                             gcExtHardwareSkinning* skinning) {
    void* out;
    int size = m_numVertices * 12 + m_numNormals * 3;
    unsigned short token = skinning->Alloc(&out, 0, size);
    char* positionsOut = (char*)out;
    char* normalsOut = positionsOut + m_numVertices * 12;

    register unsigned int gqr = m_positionGQR;
    asm {
        rlwimi gqr, gqr, 16, 0, 15
        mtspr GQR4, gqr
    }

    char* skin = m_vertexData;
    char* normalSkin = skin + m_numVertices * 8;
    char* positions = normalSkin + m_numNormals * 8;
    unsigned char* normalIndices = (unsigned char*)positions + m_positionStride * m_numVertices;
    SkinPositions(this, matrices, skin, positions);
    if (m_numNormals != 0) {
        SkinNormals(this, matrices, normalSkin, normalIndices, lbl_80258618);
    }
    skinning->EndAlloc();

    fn_800E7404();
    for (int i = 1; i < m_arrayCount; i++) {
        gcVertexArray* array = &m_arrays[i];
        fn_800E7450(0, array->attr, array->compCount, array->compType, array->frac);
        fn_800E6F3C(array->attr, array->type);
        if (array->type != 1) {
            if (array->attr == 9) {
                fn_800E7848(array->attr, positionsOut, 12);
            } else if (array->attr == 10) {
                fn_800E7848(array->attr, normalsOut, 3);
            } else {
                fn_800E7848(array->attr, array->data, array->stride);
            }
        }
    }

    pddiShader* current = shader;
    SelectShader((pddiBaseShader*)current);
    context->LoadMatrices();
    fn_800EBADC(m_displayList, m_displayListSize);
    fn_800E7C58(token);
}

// 0x80199474
// Blends each vertex's position by up to three matrices and writes it (3 floats) to the
// write-gather pipe. Skin record: byte 0 = matrices - 1, bytes 1-3 = matrix indices, +4 = two
// GQR7 weights (the last weight is 1 - their sum); positions are loaded with GQR4.
static asm void SkinPositions(gcMISkinBuffer* buffer, rmt::Matrix* matrices, const char* skin,
                              const char* positions) {
    nofralloc
    lhz r7, 0x20(r3)
    lis r12, 0xcc00
    ori r12, r12, 0x8000
    mtctr r7
@vertex:
    lbz r8, 0x0(r5)
    ps_sub f2, f2, f2
    psq_l f0, 0x0(r6), 0, 4
    ps_sub f3, f3, f3
    psq_l f1, 0x4(r6), 1, 4
    cmplwi cr1, r8, 0x1
    lbzx r9, r5, r8
    cmplwi cr2, r8, 0x2
    slwi r9, r9, 6
    psq_l f4, 0x4(r5), 0, 7
    addi r6, r6, 0x6
    mr r7, r4
    dcbt r9, r4
    beq cr1, @one
    beq cr2, @two
    psq_lux f5, r7, r9, 0, 0
    ps_sum1 f9, f4, f4, f4
    lfs f6, 0x8(r7)
    ps_sub f9, f1, f9
    lbz r9, 0x2(r5)
    ps_merge11 f9, f9, f9
    ps_muls0 f7, f5, f0
    psq_l f5, 0x10(r7), 0, 0
    ps_muls0 f8, f6, f0
    lfs f6, 0x18(r7)
    ps_madds1 f7, f5, f0, f7
    psq_l f5, 0x20(r7), 0, 0
    ps_madds1 f8, f6, f0, f8
    lfs f6, 0x28(r7)
    ps_madds0 f7, f5, f1, f7
    psq_l f5, 0x30(r7), 0, 0
    ps_madds0 f8, f6, f1, f8
    lfs f6, 0x38(r7)
    ps_add f7, f5, f7
    slwi r9, r9, 6
    ps_add f8, f6, f8
    mr r7, r4
    ps_madd f2, f7, f9, f2
    ps_madd f3, f8, f9, f3
@two:
    psq_lux f5, r7, r9, 0, 0
    ps_merge11 f9, f4, f4
    lfs f6, 0x8(r7)
    lbz r9, 0x1(r5)
    ps_muls0 f7, f5, f0
    psq_l f5, 0x10(r7), 0, 0
    ps_muls0 f8, f6, f0
    lfs f6, 0x18(r7)
    ps_madds1 f7, f5, f0, f7
    psq_l f5, 0x20(r7), 0, 0
    ps_madds1 f8, f6, f0, f8
    lfs f6, 0x28(r7)
    ps_madds0 f7, f5, f1, f7
    psq_l f5, 0x30(r7), 0, 0
    ps_madds0 f8, f6, f1, f8
    lfs f6, 0x38(r7)
    ps_add f7, f5, f7
    mr r7, r4
    ps_add f8, f6, f8
    slwi r9, r9, 6
    ps_madd f2, f7, f9, f2
    ps_madd f3, f8, f9, f3
@one:
    psq_lux f5, r7, r9, 0, 0
    addi r5, r5, 0x8
    ps_merge00 f9, f4, f4
    lfs f6, 0x8(r7)
    ps_muls0 f7, f5, f0
    psq_l f5, 0x10(r7), 0, 0
    ps_muls0 f8, f6, f0
    lfs f6, 0x18(r7)
    ps_madds1 f7, f5, f0, f7
    psq_l f5, 0x20(r7), 0, 0
    ps_madds1 f8, f6, f0, f8
    lfs f6, 0x28(r7)
    ps_madds0 f7, f5, f1, f7
    psq_l f5, 0x30(r7), 0, 0
    ps_madds0 f8, f6, f1, f8
    lfs f6, 0x38(r7)
    ps_add f7, f5, f7
    dcbt r0, r5
    ps_add f8, f6, f8
    ps_madd f2, f7, f9, f2
    ps_madd f3, f8, f9, f3
    psq_st f2, 0x0(r12), 0, 0
    stfs f3, 0x0(r12)
    bdnz @vertex
    blr
}

// 0x801995DC
// Blends each skinned normal (a shared-table normal picked by an index byte) by its matrices
// (rotation only) and writes it to the write-gather pipe as three s8 (GQR5).
static asm void SkinNormals(gcMISkinBuffer* buffer, rmt::Matrix* matrices, const char* skin,
                            const unsigned char* normalIndices, float (*normals)[3]) {
    nofralloc
    mr r10, r7
    lhz r7, 0x22(r3)
    lis r12, 0xcc00
    ori r12, r12, 0x8000
    mtctr r7
@normal:
    lbz r8, 0x0(r5)
    ps_sub f2, f2, f2
    lbz r9, 0x0(r6)
    ps_sub f3, f3, f3
    mulli r9, r9, 0xc
    addi r6, r6, 0x1
    psq_lux f0, r9, r10, 0, 0
    cmplwi cr1, r8, 0x1
    psq_l f1, 0x8(r9), 1, 0
    cmplwi cr2, r8, 0x2
    lbzx r9, r5, r8
    slwi r9, r9, 6
    mr r7, r4
    psq_l f4, 0x4(r5), 0, 7
    beq cr1, @one
    beq cr2, @two
    psq_lux f5, r7, r9, 0, 0
    ps_sum1 f9, f4, f4, f4
    psq_l f6, 0x8(r7), 0, 0
    ps_sub f9, f1, f9
    lbz r9, 0x2(r5)
    ps_merge11 f9, f9, f9
    ps_muls0 f7, f5, f0
    psq_l f5, 0x10(r7), 0, 0
    ps_muls0 f8, f6, f0
    psq_l f6, 0x18(r7), 0, 0
    ps_madds1 f7, f5, f0, f7
    psq_l f5, 0x20(r7), 0, 0
    ps_madds1 f8, f6, f0, f8
    psq_l f6, 0x28(r7), 0, 0
    ps_madds0 f7, f5, f1, f7
    mr r7, r4
    ps_madds0 f8, f6, f1, f8
    slwi r9, r9, 6
    ps_madd f2, f7, f9, f2
    ps_madd f3, f8, f9, f3
@two:
    psq_lux f5, r7, r9, 0, 0
    psq_l f6, 0x8(r7), 0, 0
    ps_muls0 f7, f5, f0
    psq_l f5, 0x10(r7), 0, 0
    ps_muls0 f8, f6, f0
    psq_l f6, 0x18(r7), 0, 0
    ps_madds1 f7, f5, f0, f7
    psq_l f5, 0x20(r7), 0, 0
    ps_madds1 f8, f6, f0, f8
    psq_l f6, 0x28(r7), 0, 0
    ps_madds0 f7, f5, f1, f7
    lbz r9, 0x1(r5)
    ps_merge11 f9, f4, f4
    mr r7, r4
    ps_madds0 f8, f6, f1, f8
    slwi r9, r9, 6
    ps_madd f2, f7, f9, f2
    ps_madd f3, f8, f9, f3
@one:
    psq_lux f5, r7, r9, 0, 0
    addi r5, r5, 0x8
    lfs f6, 0x8(r7)
    ps_merge00 f9, f4, f4
    ps_muls0 f7, f5, f0
    psq_l f5, 0x10(r7), 0, 0
    ps_muls0 f8, f6, f0
    lfs f6, 0x18(r7)
    ps_madds1 f7, f5, f0, f7
    psq_l f5, 0x20(r7), 0, 0
    ps_madds1 f8, f6, f0, f8
    lfs f6, 0x28(r7)
    ps_madds0 f7, f5, f1, f7
    dcbt r0, r5
    ps_madds0 f8, f6, f1, f8
    ps_madd f2, f7, f9, f2
    ps_madd f3, f8, f9, f3
    psq_st f2, 0x0(r12), 0, 5
    psq_st f3, 0x0(r12), 1, 5
    bdnz @normal
    blr
}

// @rename 0x8019971C __sinit_gcMISkinBuffer_cpp
// @rename 0x80199738 Coord__20gcMISkinBufferStreamFfff
// @rename 0x8019973C Normal__20gcMISkinBufferStreamFfff
// @rename 0x80199740 Colour__20gcMISkinBufferStreamF7tColour
// @rename 0x80199744 UV__20gcMISkinBufferStreamFffi
// @rename 0x80199748 vf18__20gcMISkinBufferStreamFv
// @rename 0x8019974C MatrixIndices__20gcMISkinBufferStreamFiiii
// @rename 0x80199750 Weights__20gcMISkinBufferStreamFfff
// @rename 0x80199754 Vertex__20gcMISkinBufferStreamFPCQ23rmt6VectorPCQ23rmt6VectorPC11pddiVector2
// @rename 0x80199758 Vertex__20gcMISkinBufferStreamFPCQ23rmt6Vector7tColourPC11pddiVector2
// @rename 0x8019975C Vertex__20gcMISkinBufferStreamFPCQ23rmt6VectorPC11pddiVector2
// @rename 0x80199760 Vertex__20gcMISkinBufferStreamFPCQ23rmt6VectorPCQ23rmt6Vector
// @rename 0x80199764 Vertex__20gcMISkinBufferStreamFPCQ23rmt6Vector7tColour
// @rename 0x80199768 Next__20gcMISkinBufferStreamFv
// @rename 0x8019976C CheckMemImageVersion__20gcMISkinBufferStreamFUi
// @rename 0x80199788 GetMemImage__20gcMISkinBufferStreamFv
// @rename 0x80199794 GetMemImageLength__20gcMISkinBufferStreamFv
// @rename 0x8019979C SetMemImageParam__20gcMISkinBufferStreamFi
// @rename 0x801A1D94 __ct__10pddiObjectFv
// @rename 0x801A1DB4 __dt__10pddiObjectFv
