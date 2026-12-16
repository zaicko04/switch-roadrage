// UNIT-NOTE: real TU = the pddi GameCube hardware-skinning file (gcExtHardwareSkinning,
// gcSkinBuffer, gcSkinBufferStream): .text 0x80196FF0-0x80198EF4, .ctors 0x801FC590,
// .data 0x80259CC8-0x80259F90 (RTTI names, transform PTMFs, vtables), .bss 0x8029BD40 (the
// stream), .sbss 0x802A99C8-0x802A99E0 (the ring buffer), .sdata2 0x802ABC78-0x802ABC90.
#include "pddi/gc/gcSkinBuffer.h"
#include "pddi/gc/gcMISkinBuffer.h"
#include "pddi/gc/gcContext.h"
#include "pddi/pddiBaseShader.h"
#include "sdk/gx.h"
#include "sdk/os.h"

// @rename 0x801A1D94 __ct__10pddiObjectFv
// @rename 0x801A1DB4 __dt__10pddiObjectFv
// @rename 0x801971EC __dt__23pddiExtHardwareSkinningFv
// @rename 0x8019899C Coord__18gcSkinBufferStreamFfff
// @rename 0x801989D8 Normal__18gcSkinBufferStreamFfff
// @rename 0x80198A30 Colour__18gcSkinBufferStreamF7tColour
// @rename 0x80198A80 UV__18gcSkinBufferStreamFffi
// @rename 0x80198A9C vf18__18gcSkinBufferStreamFv
// @rename 0x80198AA0 MatrixIndices__18gcSkinBufferStreamFiiii
// @rename 0x80198AD4 Weights__18gcSkinBufferStreamFfff
// @rename 0x80198C18 Vertex__18gcSkinBufferStreamFPCQ23rmt6VectorPCQ23rmt6VectorPC11pddiVector2
// @rename 0x80198CB8 Vertex__18gcSkinBufferStreamFPCQ23rmt6Vector7tColourPC11pddiVector2
// @rename 0x80198D58 Vertex__18gcSkinBufferStreamFPCQ23rmt6VectorPC11pddiVector2
// @rename 0x80198DCC Vertex__18gcSkinBufferStreamFPCQ23rmt6VectorPCQ23rmt6Vector
// @rename 0x80198E40 Vertex__18gcSkinBufferStreamFPCQ23rmt6Vector7tColour
// @rename 0x80198EB4 Next__18gcSkinBufferStreamFv
// @rename 0x80198EDC CheckMemImageVersion__18gcSkinBufferStreamFUi
// @rename 0x80198EE4 GetMemImage__18gcSkinBufferStreamFv
// @rename 0x80198EEC GetMemImageLength__18gcSkinBufferStreamFv



// pddi primitive type -> GX primitive (gcContext TU); the u16 copy is the display-list command.
extern "C" int lbl_802585F8[5];
// pddi shader state shared by every GameCube shader (defined in the gcContext TU).

// The vertex ring buffer that indexed skinned buffers write into (units of 16 bytes).
static volatile int s_consumed;  // .sbss 0x802A99C8 entries the GPU has finished with
static int s_lastToken;          // 0x802A99CC last draw-sync token seen
static unsigned char* s_buffer;  // 0x802A99D0
static int s_writePos;           // 0x802A99D4 entries handed out
static int s_bufferSize;         // 0x802A99D8

static gcSkinBufferStream s_stream; // .bss 0x8029BD40

// The pddiPrimBuffer dtor is inlined into ~gcSkinBuffer here (out of line in the gcContext TU).
inline pddiPrimBuffer::~pddiPrimBuffer() {}

// 0x80196FF0
// NONMATCHING: GC backend, regalloc/scheduling only
gcExtHardwareSkinning::gcExtHardwareSkinning(gcContext* context) {
    m_context = context;
    m_offsetX = 0.0f;
    m_offsetY = 0.0f;
    m_offsetZ = 0.0f;
    m_matrices = (rmt::Matrix*)fn_801A1E68(64 * sizeof(rmt::Matrix), 32);
    for (int i = 0; i < 64; i++) {
        rmt::Matrix& m = m_matrices[i];
        m.m[0][0] = 1.0f;
        m.m[0][1] = 0.0f;
        m.m[0][2] = 0.0f;
        m.m[0][3] = 0.0f;
        m.m[1][0] = 0.0f;
        m.m[1][1] = 1.0f;
        m.m[1][2] = 0.0f;
        m.m[1][3] = 0.0f;
        m.m[2][0] = 0.0f;
        m.m[2][1] = 0.0f;
        m.m[2][2] = 1.0f;
        m.m[2][3] = 0.0f;
        m.m[3][0] = 0.0f;
        m.m[3][1] = 0.0f;
        m.m[3][2] = 0.0f;
        m.m[3][3] = 1.0f;
    }
    s_buffer = 0;
    fn_800E7EF4(DrawSyncCallback);
    s_lastToken = 0;
    InitBuffer(0x2000);
    fn_800E7C58(0);
    fn_800E7C58(0);
}

// 0x80197250
gcExtHardwareSkinning::~gcExtHardwareSkinning() {
    fn_801A1EC8(s_buffer);
    fn_801A1EC8(m_matrices);
}

// 0x801972D8
pddiPrimBuffer* gcExtHardwareSkinning::NewPrimBuffer(unsigned int format, int memImage) {
    if (memImage == 1) {
        return new gcMISkinBuffer;
    }
    return new gcSkinBuffer;
}

// 0x80197340
int gcExtHardwareSkinning::GetMaxMatrices() {
    return 64;
}

// 0x80197348
// Bone 0's translation is taken out of every bone and applied as the world matrix instead.
void gcExtHardwareSkinning::SetMatrix(int index, rmt::Matrix* matrix) {
    if ((unsigned int)index == 0) {
        m_offsetX = matrix->m[3][0];
        m_offsetY = matrix->m[3][1];
        m_offsetZ = matrix->m[3][2];
    }
    m_matrices[index] = *matrix;
    m_matrices[index].m[3][0] -= m_offsetX;
    m_matrices[index].m[3][1] -= m_offsetY;
    m_matrices[index].m[3][2] -= m_offsetZ;
}

#define SET_GQR(spr, type, scale)                                                             \
    {                                                                                         \
        register int s = scale;                                                               \
        register unsigned int v = ((s & 0x3F) << 24) | (type << 16) | ((s & 0x3F) << 8) | type; \
        asm { mtspr spr, v }                                                                  \
    }

// 0x80197440
// Paired-single load formats for the transform routines: GQR5 s8 / 6 (normal output), GQR6
// s16 / 15 (normals), GQR7 u16 / 16 (weights).
void gcExtHardwareSkinning::Begin() {
    SET_GQR(GQR5, 6, 6);
    SET_GQR(GQR6, 7, 15);
    SET_GQR(GQR7, 5, 16);
}

// 0x80197498
void gcExtHardwareSkinning::End() {}

static inline void SetTranslation(rmt::Matrix& m, float x, float y, float z) {
    m.m[3][0] = x;
    m.m[3][1] = y;
    m.m[3][2] = z;
    m.m[3][3] = 1.0f;
}

// 0x8019749C
void gcExtHardwareSkinning::DrawPrimBuffer(pddiShader* shader, pddiPrimBuffer* buffer) {
    rmt::Matrix world;
    world.m[0][0] = 1.0f;
    world.m[0][1] = 0.0f;
    world.m[0][2] = 0.0f;
    world.m[0][3] = 0.0f;
    world.m[1][0] = 0.0f;
    world.m[1][1] = 1.0f;
    world.m[1][2] = 0.0f;
    world.m[1][3] = 0.0f;
    world.m[2][0] = 0.0f;
    world.m[2][1] = 0.0f;
    world.m[2][2] = 1.0f;
    world.m[2][3] = 0.0f;
    world.m[3][0] = 0.0f;
    world.m[3][1] = 0.0f;
    world.m[3][2] = 0.0f;
    world.m[3][3] = 1.0f;
    SetTranslation(world, m_offsetX, m_offsetY, m_offsetZ);
    m_context->PushMatrix(0);
    m_context->MultMatrix(0, world);
    m_context->LoadMatrices();
    if (dynamic_cast<gcSkinBuffer*>(buffer)) {
        ((gcSkinBuffer*)buffer)->Display(m_context, shader, m_matrices, this);
    } else {
        ((gcMISkinBuffer*)buffer)->Display(m_context, shader, m_matrices, this);
    }
    m_context->PopMatrix(0);
}

// 0x801975E8
void gcExtHardwareSkinning::InitBuffer(int size) {
    s_bufferSize = (size + 1) & ~1;
    if (s_buffer) {
        fn_801A1EC8(s_buffer);
    }
    s_buffer = (unsigned char*)fn_801A1E68(s_bufferSize * 16, 32);
    s_consumed = 0;
    s_writePos = 0;
    s_lastToken = 0;
    fn_800E7C58(0);
    DCInvalidateRange(s_buffer, s_bufferSize * 16);
}

// 0x8019765C
void gcExtHardwareSkinning::ResetBuffer() {
    s_consumed = 0;
    s_writePos = 0;
    s_lastToken = 0;
    fn_800E7C58(0);
    fn_800E78D4();
}

// 0x80197694
// NONMATCHING: GC backend, regalloc/scheduling only (frame is 8 bytes larger in the target)
unsigned short gcExtHardwareSkinning::Alloc(void** out, int count, int bytes) {
    if (bytes != 0) {
        count = (unsigned int)(bytes + 15) >> 4;
    }
    count = (count + 1) & ~1;
    int pos = s_writePos % s_bufferSize;
    if (pos + count >= s_bufferSize) {
        count += s_bufferSize - pos;
        pos = 0;
        fn_800E78D4();
    }
    unsigned int spins = 0;
    do {
        spins++;
        if (s_bufferSize - (s_writePos - s_consumed) >= count) {
            break;
        }
    } while (spins < 10000000);
    *out = s_buffer + pos * 16;
    s_writePos += count;
    fn_800E6B2C(*out);
    return pos;
}

// 0x80197778
void gcExtHardwareSkinning::EndAlloc() {
    fn_800E6C30();
}

// 0x80197798
// NONMATCHING: GC backend, regalloc/scheduling only
void gcExtHardwareSkinning::DrawSyncCallback(unsigned short token) {
    int delta = token - s_lastToken;
    s_consumed += delta;
    if (delta < 0) {
        s_consumed += s_bufferSize;
    }
    s_lastToken = token;
}

// 0x801977CC
gcSkinBuffer::gcSkinBuffer() {
    m_numIndices = 0;
    m_displayList = 0;
    m_numVertices = 0;
    m_vertices = 0;
    m_displayListSize = 0;
}

// 0x8019782C
gcSkinBuffer::~gcSkinBuffer() {
    fn_801A1EC8(m_vertices);
    if (m_displayList) {
        fn_801A1EC8(m_displayList);
    }
}

// 0x801978BC
// NONMATCHING: GC backend, regalloc/scheduling only
void gcSkinBuffer::Create(int primType, unsigned int format, int unk, int numVertices,
                          int numIndices) {
    m_primType = lbl_802585F8[primType];
    m_format = format;
    m_numIndices = numIndices;
    m_numVertices = numVertices;
    if (m_numIndices > 0) {
        int components = 2;
        if (m_format & 0xF) {
            components = 3;
        }
        int indexSize = 2;
        if (m_numVertices < 255) {
            indexSize = 1;
        }
        m_displayListSize = m_numIndices * (indexSize * components) + 4;
        m_displayListSize = (m_displayListSize + 31) & ~31;
        m_displayList = (unsigned char*)fn_801A1E68(m_displayListSize, 32);
        for (int i = 0; i < m_displayListSize; i++) {
            m_displayList[i] = 0;
        }
        m_displayList[1] = (signed char)lbl_8025860C[primType];
        *(unsigned short*)&m_displayList[2] = m_numIndices;
    }
    m_vertices = (gcSkinVertex*)fn_801A1E68((m_numVertices + 1) * sizeof(gcSkinVertex), 32);
    float weights[4] = {1.0f, 0.0f, 0.0f, 0.0f};
    for (int i = 0; i < m_numVertices; i++) {
        m_vertices[i].weights[0] = 0.5f + 65535.0f * weights[0];
        m_vertices[i].weights[1] = 0.5f + 65535.0f * weights[1];
        m_vertices[i].weights[2] = 0.5f + 65535.0f * weights[2];
        m_vertices[i].weights[3] = 0.5f + 65535.0f * weights[3];
        m_vertices[i].weightCount = 1;
    }
    m_maxWeights = 1;
    m_totalWeights = m_maxWeights * m_numVertices;
    m_transform = &gcSkinBuffer::TransformNormal;
}

// 0x80197B08
void gcSkinBuffer::SetMemImage(int size, void* data) {}

// 0x80197B0C
pddiPrimBufferStream* gcSkinBuffer::GetStream() {
    s_stream.Begin(this);
    return &s_stream;
}

// 0x80197B40
void gcSkinBuffer::CloseStream(pddiPrimBufferStream* stream) {
    bool normals = false;
    if (m_format & 0x10) {
        normals = true;
    }
    bool uv = false;
    if (m_format & 0xF) {
        uv = true;
    }
    if (m_numIndices == 0) {
        if (uv) {
            if (normals) {
                m_transform = &gcSkinBuffer::TransformNormalUV;
            } else {
                m_transform = &gcSkinBuffer::TransformColourUV;
            }
        } else if (normals) {
            m_transform = &gcSkinBuffer::TransformNormal;
        } else {
            m_transform = &gcSkinBuffer::TransformColour;
        }
    } else if (normals) {
        if (m_maxWeights < 2) {
            m_transform = &gcSkinBuffer::TransformIndexedNormal1;
        } else {
            m_transform = &gcSkinBuffer::TransformIndexedNormal;
        }
    } else if (m_maxWeights < 2) {
        m_transform = &gcSkinBuffer::TransformIndexed1;
    } else {
        m_transform = &gcSkinBuffer::TransformIndexed;
    }
    DCFlushRange(m_vertices, m_numVertices * sizeof(gcSkinVertex));
}

// 0x80197CB8
void gcSkinBuffer::SetIndexImageSize(int size) {}

// 0x80197CBC
void* gcSkinBuffer::GetIndexImage() {
    return 0;
}

// 0x80197CC4
void gcSkinBuffer::SetIndexCount(int count) {}

// 0x80197CC8
// NONMATCHING: GC backend; the target has one extra unreachable branch after the unrolled loops
// Each index is repeated once per attribute (position + normal/colour, + UV).
void gcSkinBuffer::SetIndices(unsigned short* indices, int count) {
    int components = 2;
    if (m_format & 0xF) {
        components = 3;
    }
    int indexSize = 2;
    if (m_numVertices < 255) {
        indexSize = 1;
    }
    if (indexSize == 2) {
        unsigned short* list = (unsigned short*)m_displayList;
        int pos = 2;
        for (int i = 0; i < count; i++) {
            for (int j = 0; j < components; j++) {
                list[pos] = *indices;
                pos++;
            }
            indices++;
        }
    } else {
        unsigned char* list = m_displayList;
        int pos = 4;
        for (int i = 0; i < count; i++) {
            for (int j = 0; j < components; j++) {
                list[pos] = *indices;
                pos++;
            }
            indices++;
        }
    }
    DCFlushRange(m_displayList, m_displayListSize);
    m_numIndices = count;
}

// 0x80197F18
// NONMATCHING: GC backend, regalloc/scheduling only
void gcSkinBuffer::Display(gcContext* context, pddiShader* shader, rmt::Matrix* matrices,
                           gcExtHardwareSkinning* ext) {
    pddiBaseShader* base = (pddiBaseShader*)shader;
    if (base->m_id != lbl_802A70A0) {
        if (lbl_802A99FC) {
            lbl_802A99FC->EndShader();
        }
        lbl_802A70A0 = base->m_id;
        base->SetupShader();
        base->SetPass(0);
        lbl_802A99FC = base;
    } else if (base->GetPasses() != 1) {
        base->SetPass(0);
    }
    fn_800E7404();
    if (m_numIndices == 0) {
        fn_800E7450(0, 9, 1, 4, 0);
        fn_800E6F3C(9, 1);
        if (m_format & 0x10) {
            fn_800E7450(0, 10, 0, 4, 0);
            fn_800E6F3C(10, 1);
        } else if (m_format & 0x20) {
            fn_800E7450(0, 11, 1, 5, 0);
            fn_800E6F3C(11, 1);
        }
        if (m_format & 0xF) {
            fn_800E7450(0, 13, 1, 4, 0);
            fn_800E6F3C(13, 1);
        }
        fn_800E8150(m_primType, 0, m_numVertices);
        (this->*m_transform)(matrices);
    } else {
        void* out;
        unsigned short token = ext->Alloc(&out, m_numVertices, 0);
        char* skinned = (char*)out;
        (this->*m_transform)(matrices);
        fn_800E6C30();
        int indexType = 3;
        if (m_numVertices < 255) {
            indexType = 2;
        }
        fn_800E7450(0, 9, 1, 4, 0);
        fn_800E6F3C(9, indexType);
        fn_800E7848(9, skinned, 16);
        if (m_format & 0x10) {
            fn_800E7450(0, 10, 0, 1, 6);
            fn_800E6F3C(10, indexType);
            fn_800E7848(10, skinned + 12, 16);
        } else if (m_format & 0x20) {
            fn_800E7450(0, 11, 1, 5, 0);
            fn_800E6F3C(11, indexType);
            fn_800E7848(11, m_vertices->colour, sizeof(gcSkinVertex));
        }
        if (m_format & 0xF) {
            fn_800E7450(0, 13, 1, 4, 0);
            fn_800E6F3C(13, indexType);
            fn_800E7848(13, m_vertices->uv, sizeof(gcSkinVertex));
        }
        fn_800EBADC(m_displayList, m_displayListSize);
        fn_800E7C58(token);
    }
}

// 0x80198248
asm void gcSkinBuffer::TransformIndexedNormal(register rmt::Matrix* matrices) {
    nofralloc
    stwu       r1, -0x20(r1)
    stfd       f14, 0x8(r1)
    stfd       f15, 0x10(r1)
    stfd       f16, 0x18(r1)
    lis        r5, 0xcc00
    ori        r5, r5, 0x8000
    lwz        r6, 0x14(r3)
    li         r7, 0x8
    lwz        r9, 0x18(r3)
    mtctr      r6
L_80198270:
    lhz        r12, 0x16(r9)
    addi       r11, r12, 0xb
    psq_l      f0, 0x0(r9), 0, 0
    psq_l      f1, 0x8(r9), 1, 0
    mulli      r12, r12, 0x2
    psq_l      f2, 0x10(r9), 0, 6
    psq_l      f3, 0x14(r9), 1, 6
    lbzx       r10, r11, r9
    addi       r12, r12, 0x16
    ps_sub     f13, f13, f13
    ps_sub     f14, f14, f14
    mulli      r10, r10, 0x40
    ps_sub     f15, f15, f15
    ps_sub     f16, f16, f16
L_801982A8:
    psq_lux    f5, r10, r4, 0, 0
    psq_l      f6, 0x8(r10), 0, 0
    subi       r11, r11, 0x1
    psq_lx     f4, r9, r12, 1, 7
    subi       r12, r12, 0x2
    cmplwi     cr1, r11, 0xb
    ps_merge00 f4, f4, f4
    lbzx       r3, r11, r9
    mulli      r3, r3, 0x40
    ps_muls0   f9, f5, f0
    ps_muls0   f11, f5, f2
    psq_l      f5, 0x10(r10), 0, 0
    ps_muls0   f10, f6, f0
    ps_muls0   f12, f6, f2
    psq_l      f6, 0x18(r10), 0, 0
    ps_madds1  f9, f5, f0, f9
    ps_madds1  f11, f5, f2, f11
    psq_l      f5, 0x20(r10), 0, 0
    ps_madds1  f10, f6, f0, f10
    ps_madds1  f12, f6, f2, f12
    psq_l      f6, 0x28(r10), 0, 0
    ps_madds0  f9, f5, f1, f9
    ps_madds0  f11, f5, f3, f11
    psq_l      f5, 0x30(r10), 0, 0
    ps_madds0  f10, f6, f1, f10
    ps_madds0  f12, f6, f3, f12
    psq_l      f6, 0x38(r10), 0, 0
    ps_add     f9, f5, f9
    ps_add     f10, f6, f10
    addi       r10, r3, 0x0
    ps_madd    f13, f9, f4, f13
    ps_madd    f14, f10, f4, f14
    ps_madd    f15, f11, f4, f15
    ps_madd    f16, f12, f4, f16
    bne        cr1, L_801982A8
    addi       r9, r9, 0x28
    dcbt       r7, r9
    psq_st     f13, 0x0(r5), 0, 0
    psq_st     f14, 0x0(r5), 1, 0
    psq_st     f15, 0x0(r5), 0, 5
    psq_st     f16, 0x0(r5), 0, 5
    bdnz       L_80198270
    lfd        f14, 0x8(r1)
    lfd        f15, 0x10(r1)
    lfd        f16, 0x18(r1)
    addi       r1, r1, 0x20
    blr
}

// 0x80198364
asm void gcSkinBuffer::TransformIndexedNormal1(register rmt::Matrix* matrices) {
    nofralloc
    lis        r5, 0xcc00
    ori        r5, r5, 0x8000
    lwz        r6, 0x14(r3)
    li         r7, 0x8
    lwz        r9, 0x18(r3)
    mtctr      r6
L_8019837C:
    psq_l      f0, 0x0(r9), 0, 0
    psq_l      f1, 0x8(r9), 1, 0
    lbz        r10, 0xc(r9)
    psq_l      f2, 0x10(r9), 0, 6
    psq_l      f3, 0x14(r9), 1, 6
    mulli      r10, r10, 0x40
    psq_lux    f5, r10, r4, 0, 0
    psq_l      f6, 0x8(r10), 0, 0
    ps_muls0   f9, f5, f0
    ps_muls0   f11, f5, f2
    psq_l      f5, 0x10(r10), 0, 0
    ps_muls0   f10, f6, f0
    ps_muls0   f12, f6, f2
    psq_l      f6, 0x18(r10), 0, 0
    ps_madds1  f9, f5, f0, f9
    ps_madds1  f11, f5, f2, f11
    psq_l      f5, 0x20(r10), 0, 0
    ps_madds1  f10, f6, f0, f10
    ps_madds1  f12, f6, f2, f12
    psq_l      f6, 0x28(r10), 0, 0
    ps_madds0  f9, f5, f1, f9
    ps_madds0  f11, f5, f3, f11
    psq_l      f5, 0x30(r10), 0, 0
    ps_madds0  f10, f6, f1, f10
    ps_madds0  f12, f6, f3, f12
    psq_l      f6, 0x38(r10), 0, 0
    ps_add     f9, f5, f9
    ps_add     f10, f6, f10
    addi       r9, r9, 0x28
    dcbt       r7, r9
    psq_st     f9, 0x0(r5), 0, 0
    psq_st     f10, 0x0(r5), 1, 0
    psq_st     f11, 0x0(r5), 0, 5
    psq_st     f12, 0x0(r5), 0, 5
    bdnz       L_8019837C
    blr
}

// 0x8019840C
asm void gcSkinBuffer::TransformIndexed(register rmt::Matrix* matrices) {
    nofralloc
    stwu       r1, -0x10(r1)
    stfd       f14, 0x8(r1)
    lis        r5, 0xcc00
    ori        r5, r5, 0x8000
    lwz        r6, 0x14(r3)
    li         r7, 0x8
    lwz        r9, 0x18(r3)
    mtctr      r6
L_8019842C:
    lhz        r12, 0x16(r9)
    addi       r11, r12, 0xb
    psq_l      f0, 0x0(r9), 0, 0
    psq_l      f1, 0x8(r9), 1, 0
    mulli      r12, r12, 0x2
    lbzx       r10, r11, r9
    addi       r12, r12, 0x16
    ps_sub     f13, f13, f13
    ps_sub     f14, f14, f14
    mulli      r10, r10, 0x40
    ps_sub     f15, f15, f15
    ps_sub     f16, f16, f16
L_8019845C:
    psq_lux    f5, r10, r4, 0, 0
    psq_l      f6, 0x8(r10), 0, 0
    subi       r11, r11, 0x1
    psq_lx     f4, r9, r12, 1, 7
    subi       r12, r12, 0x2
    cmplwi     cr1, r11, 0xb
    ps_merge00 f4, f4, f4
    lbzx       r3, r11, r9
    mulli      r3, r3, 0x40
    ps_muls0   f9, f5, f0
    psq_l      f5, 0x10(r10), 0, 0
    ps_muls0   f10, f6, f0
    psq_l      f6, 0x18(r10), 0, 0
    ps_madds1  f9, f5, f0, f9
    psq_l      f5, 0x20(r10), 0, 0
    ps_madds1  f10, f6, f0, f10
    psq_l      f6, 0x28(r10), 0, 0
    ps_madds0  f9, f5, f1, f9
    psq_l      f5, 0x30(r10), 0, 0
    ps_madds0  f10, f6, f1, f10
    psq_l      f6, 0x38(r10), 0, 0
    ps_add     f9, f5, f9
    ps_add     f10, f6, f10
    addi       r10, r3, 0x0
    ps_madd    f13, f9, f4, f13
    ps_madd    f14, f10, f4, f14
    bne        cr1, L_8019845C
    addi       r9, r9, 0x28
    dcbt       r7, r9
    psq_st     f13, 0x0(r5), 0, 0
    psq_st     f14, 0x0(r5), 0, 0
    bdnz       L_8019842C
    lfd        f14, 0x8(r1)
    addi       r1, r1, 0x10
    blr
}

// 0x801984E8
asm void gcSkinBuffer::TransformIndexed1(register rmt::Matrix* matrices) {
    nofralloc
    lis        r5, 0xcc00
    ori        r5, r5, 0x8000
    lwz        r6, 0x14(r3)
    li         r7, 0x8
    lwz        r9, 0x18(r3)
    mtctr      r6
L_80198500:
    psq_l      f0, 0x0(r9), 0, 0
    psq_l      f1, 0x8(r9), 1, 0
    lbz        r10, 0xc(r9)
    mulli      r10, r10, 0x40
    psq_lux    f5, r10, r4, 0, 0
    psq_l      f6, 0x8(r10), 0, 0
    ps_muls0   f9, f5, f0
    psq_l      f5, 0x10(r10), 0, 0
    ps_muls0   f10, f6, f0
    psq_l      f6, 0x18(r10), 0, 0
    ps_madds1  f9, f5, f0, f9
    psq_l      f5, 0x20(r10), 0, 0
    ps_madds1  f10, f6, f0, f10
    psq_l      f6, 0x28(r10), 0, 0
    ps_madds0  f9, f5, f1, f9
    psq_l      f5, 0x30(r10), 0, 0
    ps_madds0  f10, f6, f1, f10
    psq_l      f6, 0x38(r10), 0, 0
    ps_add     f9, f5, f9
    ps_add     f10, f6, f10
    addi       r9, r9, 0x28
    dcbt       r7, r9
    psq_st     f9, 0x0(r5), 0, 0
    psq_st     f10, 0x0(r5), 0, 0
    bdnz       L_80198500
    blr
}

// 0x80198568
asm void gcSkinBuffer::TransformNormalUV(register rmt::Matrix* matrices) {
    nofralloc
    stwu       r1, -0x28(r1)
    stfd       f14, 0x8(r1)
    stfd       f15, 0x10(r1)
    stfd       f16, 0x18(r1)
    stfd       f17, 0x20(r1)
    lis        r5, 0xcc00
    ori        r5, r5, 0x8000
    lwz        r6, 0x14(r3)
    li         r7, 0x8
    lwz        r9, 0x18(r3)
    mtctr      r6
L_80198594:
    lhz        r12, 0x16(r9)
    addi       r11, r12, 0xb
    psq_l      f0, 0x0(r9), 0, 0
    psq_l      f1, 0x8(r9), 1, 0
    mulli      r12, r12, 0x2
    psq_l      f2, 0x10(r9), 0, 6
    psq_l      f3, 0x14(r9), 1, 6
    psq_l      f17, 0x20(r9), 0, 0
    lbzx       r10, r11, r9
    addi       r12, r12, 0x16
    ps_sub     f13, f13, f13
    ps_sub     f14, f14, f14
    mulli      r10, r10, 0x40
    ps_sub     f15, f15, f15
    ps_sub     f16, f16, f16
L_801985D0:
    psq_lux    f5, r10, r4, 0, 0
    psq_l      f6, 0x8(r10), 0, 0
    subi       r11, r11, 0x1
    psq_lx     f4, r9, r12, 1, 7
    subi       r12, r12, 0x2
    cmplwi     cr1, r11, 0xb
    ps_merge00 f4, f4, f4
    lbzx       r3, r11, r9
    mulli      r3, r3, 0x40
    ps_muls0   f9, f5, f0
    ps_muls0   f11, f5, f2
    psq_l      f5, 0x10(r10), 0, 0
    ps_muls0   f10, f6, f0
    ps_muls0   f12, f6, f2
    psq_l      f6, 0x18(r10), 0, 0
    ps_madds1  f9, f5, f0, f9
    ps_madds1  f11, f5, f2, f11
    psq_l      f5, 0x20(r10), 0, 0
    ps_madds1  f10, f6, f0, f10
    ps_madds1  f12, f6, f2, f12
    psq_l      f6, 0x28(r10), 0, 0
    ps_madds0  f9, f5, f1, f9
    ps_madds0  f11, f5, f3, f11
    psq_l      f5, 0x30(r10), 0, 0
    ps_madds0  f10, f6, f1, f10
    ps_madds0  f12, f6, f3, f12
    psq_l      f6, 0x38(r10), 0, 0
    ps_add     f9, f5, f9
    ps_add     f10, f6, f10
    addi       r10, r3, 0x0
    ps_madd    f13, f9, f4, f13
    ps_madd    f14, f10, f4, f14
    ps_madd    f15, f11, f4, f15
    ps_madd    f16, f12, f4, f16
    bne        cr1, L_801985D0
    addi       r9, r9, 0x28
    dcbt       r7, r9
    psq_st     f13, 0x0(r5), 0, 0
    psq_st     f14, 0x0(r5), 1, 0
    psq_st     f15, 0x0(r5), 0, 0
    psq_st     f16, 0x0(r5), 1, 0
    psq_st     f17, 0x0(r5), 0, 0
    bdnz       L_80198594
    lfd        f14, 0x8(r1)
    lfd        f15, 0x10(r1)
    lfd        f16, 0x18(r1)
    lfd        f17, 0x20(r1)
    addi       r1, r1, 0x28
    blr
}

// 0x80198694
asm void gcSkinBuffer::TransformColourUV(register rmt::Matrix* matrices) {
    nofralloc
    stwu       r1, -0x18(r1)
    stfd       f14, 0x8(r1)
    stfd       f17, 0x10(r1)
    lis        r5, 0xcc00
    ori        r5, r5, 0x8000
    lwz        r6, 0x14(r3)
    li         r7, 0x8
    lwz        r9, 0x18(r3)
    mtctr      r6
L_801986B8:
    lhz        r12, 0x16(r9)
    addi       r11, r12, 0xb
    psq_l      f0, 0x0(r9), 0, 0
    psq_l      f1, 0x8(r9), 1, 0
    mulli      r12, r12, 0x2
    lwz        r8, 0x10(r9)
    psq_l      f17, 0x20(r9), 0, 0
    lbzx       r10, r11, r9
    addi       r12, r12, 0x16
    ps_sub     f13, f13, f13
    ps_sub     f14, f14, f14
    mulli      r10, r10, 0x40
L_801986E8:
    psq_lux    f5, r10, r4, 0, 0
    psq_l      f6, 0x8(r10), 0, 0
    subi       r11, r11, 0x1
    psq_lx     f4, r9, r12, 1, 7
    subi       r12, r12, 0x2
    cmplwi     cr1, r11, 0xb
    ps_merge00 f4, f4, f4
    lbzx       r3, r11, r9
    mulli      r3, r3, 0x40
    ps_muls0   f9, f5, f0
    psq_l      f5, 0x10(r10), 0, 0
    ps_muls0   f10, f6, f0
    psq_l      f6, 0x18(r10), 0, 0
    ps_madds1  f9, f5, f0, f9
    psq_l      f5, 0x20(r10), 0, 0
    ps_madds1  f10, f6, f0, f10
    psq_l      f6, 0x28(r10), 0, 0
    ps_madds0  f9, f5, f1, f9
    psq_l      f5, 0x30(r10), 0, 0
    ps_madds0  f10, f6, f1, f10
    psq_l      f6, 0x38(r10), 0, 0
    ps_add     f9, f5, f9
    ps_add     f10, f6, f10
    addi       r10, r3, 0x0
    ps_madd    f13, f9, f4, f13
    ps_madd    f14, f10, f4, f14
    bne        cr1, L_801986E8
    addi       r9, r9, 0x28
    dcbt       r7, r9
    psq_st     f13, 0x0(r5), 0, 0
    psq_st     f14, 0x0(r5), 1, 0
    stw        r8, 0x0(r5)
    psq_st     f17, 0x0(r5), 0, 0
    bdnz       L_801986B8
    lfd        f14, 0x8(r1)
    lfd        f17, 0x10(r1)
    addi       r1, r1, 0x18
    blr
}

// 0x80198780
asm void gcSkinBuffer::TransformNormal(register rmt::Matrix* matrices) {
    nofralloc
    stwu       r1, -0x20(r1)
    stfd       f14, 0x8(r1)
    stfd       f15, 0x10(r1)
    stfd       f16, 0x18(r1)
    lis        r5, 0xcc00
    ori        r5, r5, 0x8000
    lwz        r6, 0x14(r3)
    li         r7, 0x8
    lwz        r9, 0x18(r3)
    mtctr      r6
L_801987A8:
    lhz        r12, 0x16(r9)
    addi       r11, r12, 0xb
    psq_l      f0, 0x0(r9), 0, 0
    psq_l      f1, 0x8(r9), 1, 0
    mulli      r12, r12, 0x2
    psq_l      f2, 0x10(r9), 0, 6
    psq_l      f3, 0x14(r9), 1, 6
    lbzx       r10, r11, r9
    addi       r12, r12, 0x16
    ps_sub     f13, f13, f13
    ps_sub     f14, f14, f14
    mulli      r10, r10, 0x40
    ps_sub     f15, f15, f15
    ps_sub     f16, f16, f16
L_801987E0:
    psq_lux    f5, r10, r4, 0, 0
    psq_l      f6, 0x8(r10), 0, 0
    subi       r11, r11, 0x1
    psq_lx     f4, r9, r12, 1, 7
    subi       r12, r12, 0x2
    cmplwi     cr1, r11, 0xb
    ps_merge00 f4, f4, f4
    lbzx       r3, r11, r9
    mulli      r3, r3, 0x40
    ps_muls0   f9, f5, f0
    ps_muls0   f11, f5, f2
    psq_l      f5, 0x10(r10), 0, 0
    ps_muls0   f10, f6, f0
    ps_muls0   f12, f6, f2
    psq_l      f6, 0x18(r10), 0, 0
    ps_madds1  f9, f5, f0, f9
    ps_madds1  f11, f5, f2, f11
    psq_l      f5, 0x20(r10), 0, 0
    ps_madds1  f10, f6, f0, f10
    ps_madds1  f12, f6, f2, f12
    psq_l      f6, 0x28(r10), 0, 0
    ps_madds0  f9, f5, f1, f9
    ps_madds0  f11, f5, f3, f11
    psq_l      f5, 0x30(r10), 0, 0
    ps_madds0  f10, f6, f1, f10
    ps_madds0  f12, f6, f3, f12
    psq_l      f6, 0x38(r10), 0, 0
    ps_add     f9, f5, f9
    ps_add     f10, f6, f10
    addi       r10, r3, 0x0
    ps_madd    f13, f9, f4, f13
    ps_madd    f14, f10, f4, f14
    ps_madd    f15, f11, f4, f15
    ps_madd    f16, f12, f4, f16
    bne        cr1, L_801987E0
    addi       r9, r9, 0x28
    dcbt       r7, r9
    psq_st     f13, 0x0(r5), 0, 0
    psq_st     f14, 0x0(r5), 1, 0
    psq_st     f15, 0x0(r5), 0, 0
    psq_st     f16, 0x0(r5), 1, 0
    bdnz       L_801987A8
    lfd        f14, 0x8(r1)
    lfd        f15, 0x10(r1)
    lfd        f16, 0x18(r1)
    addi       r1, r1, 0x20
    blr
}

// 0x8019889C
asm void gcSkinBuffer::TransformColour(register rmt::Matrix* matrices) {
    nofralloc
    stwu       r1, -0x10(r1)
    stfd       f14, 0x8(r1)
    lis        r5, 0xcc00
    ori        r5, r5, 0x8000
    lwz        r6, 0x14(r3)
    li         r7, 0x8
    lwz        r9, 0x18(r3)
    mtctr      r6
L_801988BC:
    lhz        r12, 0x16(r9)
    addi       r11, r12, 0xb
    psq_l      f0, 0x0(r9), 0, 0
    psq_l      f1, 0x8(r9), 1, 0
    lwz        r8, 0x10(r9)
    mulli      r12, r12, 0x2
    lbzx       r10, r11, r9
    addi       r12, r12, 0x16
    ps_sub     f13, f13, f13
    ps_sub     f14, f14, f14
    mulli      r10, r10, 0x40
L_801988E8:
    psq_lux    f5, r10, r4, 0, 0
    psq_l      f6, 0x8(r10), 0, 0
    subi       r11, r11, 0x1
    psq_lx     f4, r9, r12, 1, 7
    subi       r12, r12, 0x2
    cmplwi     cr1, r11, 0xb
    ps_merge00 f4, f4, f4
    lbzx       r3, r11, r9
    mulli      r3, r3, 0x40
    ps_muls0   f9, f5, f0
    psq_l      f5, 0x10(r10), 0, 0
    ps_muls0   f10, f6, f0
    psq_l      f6, 0x18(r10), 0, 0
    ps_madds1  f9, f5, f0, f9
    psq_l      f5, 0x20(r10), 0, 0
    ps_madds1  f10, f6, f0, f10
    psq_l      f6, 0x28(r10), 0, 0
    ps_madds0  f9, f5, f1, f9
    psq_l      f5, 0x30(r10), 0, 0
    ps_madds0  f10, f6, f1, f10
    psq_l      f6, 0x38(r10), 0, 0
    ps_add     f9, f5, f9
    ps_add     f10, f6, f10
    addi       r10, r3, 0x0
    ps_madd    f13, f9, f4, f13
    ps_madd    f14, f10, f4, f14
    bne        cr1, L_801988E8
    addi       r9, r9, 0x28
    dcbt       r7, r9
    psq_st     f13, 0x0(r5), 0, 0
    psq_st     f14, 0x0(r5), 1, 0
    stw        r8, 0x0(r5)
    bdnz       L_801988BC
    lfd        f14, 0x8(r1)
    addi       r1, r1, 0x10
    blr
}

// 0x80198978
// (__sinit: constructs s_stream)
