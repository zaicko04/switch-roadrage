// UNIT-NOTE: the prim group TU: .text 0x80155D3C-0x8015A268, .data 0x8024FAA8-0x80250A00
// (compressed-normal table, "p3d_default", three jumptables, RTTI, the eight vtables).
#define PURE3D_TCHUNKFILE_IMPL
#include "pure3d/tPrimGroup.h"
#include "pure3d/tChunkFile.h"
#include "pure3d/tEntityStore.h"
#include "pure3d/tShader.h"
#include "pure3d/tVertexList.h"

// No pure3d TU uses fused multiply-add (no fmadds anywhere in the pure3d asm).
#pragma fp_contract off

extern "C" void* memset(void* dst, int c, unsigned long n);
extern "C" void* memcpy(void* dst, const void* src, unsigned long n);
#include "sdk/os.h"
#include "pure3d/utility.h"

#ifdef PORT
// port/src/pddi/gcContext.cpp: skins straight into the buffer's GPU-side stream (0: stream).
int PortSkinPrimBuffer(pddiPrimBuffer* buffer, const void* skinVerts, int count, const float* const* matrices,
                       int numMatrices, int normals);
// Runs or waits for deferred skinning that reads these skin vertices (before they are freed).
void PortSkinRelease(const void* skinVerts);
#endif

#ifndef PURE3D_TCOLOUR_TODO
#define PURE3D_TCOLOUR_TODO
// pure3d tColour (packed ARGB, passed by value)
struct tColour {
    tColour() {}
    tColour(unsigned int v) : c(v) {}
    int Red() const { return (c >> 16) & 0xFF; }
    int Green() const { return (c >> 8) & 0xFF; }
    int Blue() const { return c & 0xFF; }
    int Alpha() const { return c >> 24; }
    unsigned int c; // 0x0
};
#endif

#include "pddi/pddiRenderContext.h"
#include "pddi/pddiDevice.h"
#include "pddi/pddiPrimBuffer.h"
#include "pddi/pddiPrimStream.h"

// What tContext::GetDefaultShader() (0x8014358C, returns tContext+0xF4) hands back is used here as
// the pddi hardware-skinning extension, not as a shader.
inline pddiExtHardwareSkinning* p3dSkinExt() {
    pddiExtHardwareSkinning* ext = (pddiExtHardwareSkinning*)p3dContext()->GetDefaultShader();
    return ext;
}

inline pddiRenderContext* p3dPddi() {
    pddiRenderContext* pddi = p3dContext()->GetRenderContext();
    return pddi;
}
inline pddiDevice* p3dDevice() {
    return p3dContext()->m_device;
}

// Unit normals indexed by the compressed-normal chunk (0x10010).
static float sNormalTable[256][3] = {
    {0.0f, 0.0f, -1.0f},
    {0.0f, 0.0f, 1.0f},
    {0.0f, -1.0f, 0.0f},
    {0.0f, 1.0f, 0.0f},
    {-1.0f, 0.0f, 0.0f},
    {1.0f, 0.0f, 0.0f},
    {0.894427f, 0.0f, 0.447214f},
    {0.276393f, 0.850651f, 0.447214f},
    {-0.723607f, 0.525731f, 0.447214f},
    {-0.723607f, -0.525731f, 0.447214f},
    {0.276393f, -0.850651f, 0.447214f},
    {0.723607f, 0.525731f, -0.447214f},
    {-0.276393f, 0.850651f, -0.447214f},
    {-0.894427f, -0.0f, -0.447214f},
    {-0.276393f, -0.850651f, -0.447214f},
    {0.723607f, -0.525731f, -0.447214f},
    {0.219625f, 0.0f, 0.975585f},
    {0.428525f, 0.0f, 0.90353f},
    {0.6165f, 0.0f, 0.787355f},
    {0.77437f, 0.0f, 0.632733f},
    {0.067868f, 0.208875f, 0.975585f},
    {0.132421f, 0.407551f, 0.90353f},
    {0.190509f, 0.586326f, 0.787355f},
    {0.239294f, 0.73647f, 0.632733f},
    {-0.17768f, 0.129092f, 0.975585f},
    {-0.346684f, 0.251881f, 0.90353f},
    {-0.498759f, 0.362369f, 0.787355f},
    {-0.626479f, 0.455163f, 0.632733f},
    {-0.17768f, -0.129092f, 0.975585f},
    {-0.346684f, -0.251881f, 0.90353f},
    {-0.498759f, -0.362369f, 0.787355f},
    {-0.626479f, -0.455163f, 0.632733f},
    {0.067868f, -0.208875f, 0.975585f},
    {0.132422f, -0.407551f, 0.90353f},
    {0.190509f, -0.586326f, 0.787355f},
    {0.239294f, -0.73647f, 0.632733f},
    {0.842238f, 0.208875f, 0.496997f},
    {0.748921f, 0.407551f, 0.522512f},
    {0.619034f, 0.586326f, 0.522512f},
    {0.458918f, 0.73647f, 0.496997f},
    {0.061613f, 0.865562f, 0.496997f},
    {-0.156175f, 0.838207f, 0.522512f},
    {-0.366337f, 0.769921f, 0.522512f},
    {-0.558611f, 0.664039f, 0.496997f},
    {-0.804159f, 0.326071f, 0.496997f},
    {-0.845443f, 0.110489f, 0.522512f},
    {-0.845443f, -0.110489f, 0.522512f},
    {-0.804159f, -0.326071f, 0.496997f},
    {-0.558611f, -0.664039f, 0.496997f},
    {-0.366337f, -0.769921f, 0.522512f},
    {-0.156175f, -0.838207f, 0.522512f},
    {0.061614f, -0.865562f, 0.496997f},
    {0.458918f, -0.73647f, 0.496997f},
    {0.619034f, -0.586326f, 0.522512f},
    {0.748921f, -0.407551f, 0.522512f},
    {0.842238f, -0.208875f, 0.496997f},
    {0.95205f, 0.129092f, 0.277373f},
    {0.963184f, 0.251881f, 0.093987f},
    {0.927284f, 0.362369f, -0.093987f},
    {0.846103f, 0.455163f, -0.277373f},
    {0.171426f, 0.945345f, 0.277373f},
    {0.058087f, 0.993877f, 0.093987f},
    {-0.058087f, 0.993877f, -0.093987f},
    {-0.171426f, 0.945345f, -0.277373f},
    {-0.846103f, 0.455163f, 0.277373f},
    {-0.927284f, 0.362369f, 0.093987f},
    {-0.963184f, 0.25188f, -0.093987f},
    {-0.95205f, 0.129092f, -0.277373f},
    {-0.694346f, -0.664039f, 0.277373f},
    {-0.63118f, -0.769921f, 0.093987f},
    {-0.537193f, -0.838207f, -0.093987f},
    {-0.416973f, -0.865562f, -0.277373f},
    {0.416974f, -0.865562f, 0.277373f},
    {0.537193f, -0.838207f, 0.093987f},
    {0.63118f, -0.769921f, -0.093987f},
    {0.694346f, -0.664039f, -0.277373f},
    {0.95205f, -0.129092f, 0.277373f},
    {0.963184f, -0.251881f, 0.093987f},
    {0.927284f, -0.362369f, -0.093987f},
    {0.846103f, -0.455163f, -0.277373f},
    {0.416974f, 0.865562f, 0.277373f},
    {0.537193f, 0.838207f, 0.093987f},
    {0.63118f, 0.769921f, -0.093987f},
    {0.694346f, 0.664039f, -0.277373f},
    {-0.694346f, 0.664039f, 0.277373f},
    {-0.63118f, 0.769921f, 0.093987f},
    {-0.537193f, 0.838207f, -0.093987f},
    {-0.416974f, 0.865562f, -0.277373f},
    {-0.846103f, -0.455163f, 0.277373f},
    {-0.927284f, -0.36237f, 0.093987f},
    {-0.963184f, -0.251881f, -0.093987f},
    {-0.95205f, -0.129092f, -0.277373f},
    {0.171426f, -0.945345f, 0.277373f},
    {0.058088f, -0.993877f, 0.093987f},
    {-0.058087f, -0.993877f, -0.093987f},
    {-0.171426f, -0.945345f, -0.277373f},
    {0.558611f, 0.664039f, -0.496997f},
    {0.366337f, 0.769921f, -0.522512f},
    {0.156175f, 0.838207f, -0.522512f},
    {-0.061613f, 0.865562f, -0.496997f},
    {-0.458918f, 0.73647f, -0.496997f},
    {-0.619034f, 0.586326f, -0.522512f},
    {-0.748921f, 0.407551f, -0.522512f},
    {-0.842238f, 0.208875f, -0.496997f},
    {-0.842238f, -0.208876f, -0.496997f},
    {-0.748921f, -0.407551f, -0.522512f},
    {-0.619034f, -0.586326f, -0.522512f},
    {-0.458918f, -0.73647f, -0.496997f},
    {-0.061613f, -0.865562f, -0.496997f},
    {0.156175f, -0.838207f, -0.522512f},
    {0.366337f, -0.769921f, -0.522512f},
    {0.558611f, -0.664039f, -0.496997f},
    {0.804159f, -0.326071f, -0.496997f},
    {0.845443f, -0.110489f, -0.522512f},
    {0.845443f, 0.110489f, -0.522512f},
    {0.804159f, 0.326071f, -0.496997f},
    {0.17768f, 0.129092f, -0.975585f},
    {0.346684f, 0.251881f, -0.90353f},
    {0.498759f, 0.362369f, -0.787355f},
    {0.626479f, 0.455163f, -0.632733f},
    {-0.067868f, 0.208875f, -0.975585f},
    {-0.132421f, 0.407551f, -0.90353f},
    {-0.190509f, 0.586326f, -0.787355f},
    {-0.239294f, 0.73647f, -0.632733f},
    {-0.219625f, -0.0f, -0.975585f},
    {-0.428525f, -0.0f, -0.90353f},
    {-0.6165f, -0.0f, -0.787355f},
    {-0.77437f, -0.0f, -0.632733f},
    {-0.067868f, -0.208876f, -0.975585f},
    {-0.132421f, -0.407551f, -0.90353f},
    {-0.190509f, -0.586326f, -0.787355f},
    {-0.239293f, -0.73647f, -0.632733f},
    {0.17768f, -0.129092f, -0.975585f},
    {0.346684f, -0.251881f, -0.90353f},
    {0.498759f, -0.362369f, -0.787355f},
    {0.626479f, -0.455163f, -0.632733f},
    {0.289817f, 0.210565f, 0.933632f},
    {0.502093f, 0.212399f, 0.838326f},
    {0.357158f, 0.411884f, 0.838326f},
    {0.69099f, 0.212688f, 0.690867f},
    {0.569213f, 0.413557f, 0.71061f},
    {0.415806f, 0.591446f, 0.690867f},
    {-0.1107f, 0.340701f, 0.933632f},
    {-0.046848f, 0.543153f, 0.838326f},
    {-0.281357f, 0.466957f, 0.838326f},
    {0.011249f, 0.722895f, 0.690867f},
    {-0.21742f, 0.66915f, 0.71061f},
    {-0.434008f, 0.578222f, 0.690867f},
    {-0.358234f, -0.0f, 0.933632f},
    {-0.531046f, 0.123288f, 0.838326f},
    {-0.531046f, -0.123289f, 0.838326f},
    {-0.684038f, 0.234085f, 0.690867f},
    {-0.703586f, -0.0f, 0.71061f},
    {-0.684038f, -0.234086f, 0.690867f},
    {-0.1107f, -0.340701f, 0.933632f},
    {-0.281357f, -0.466957f, 0.838326f},
    {-0.046848f, -0.543153f, 0.838326f},
    {-0.434008f, -0.578222f, 0.690867f},
    {-0.21742f, -0.66915f, 0.71061f},
    {0.011249f, -0.722895f, 0.690867f},
    {0.289817f, -0.210565f, 0.933632f},
    {0.357159f, -0.411884f, 0.838326f},
    {0.502093f, -0.212399f, 0.838326f},
    {0.415806f, -0.591446f, 0.690867f},
    {0.569213f, -0.413557f, 0.71061f},
    {0.69099f, -0.212688f, 0.690867f},
    {0.995273f, 0.0f, 0.097119f},
    {0.987312f, -0.123288f, -0.100072f},
    {0.987312f, 0.123289f, -0.100072f},
    {0.923841f, -0.234085f, -0.302857f},
    {0.950242f, 0.0f, -0.311512f},
    {0.923841f, 0.234086f, -0.302857f},
    {0.307556f, 0.946561f, 0.097119f},
    {0.422351f, 0.900892f, -0.100072f},
    {0.187842f, 0.977088f, -0.100072f},
    {0.508111f, 0.806288f, -0.302857f},
    {0.293641f, 0.903734f, -0.311512f},
    {0.062854f, 0.950961f, -0.302857f},
    {-0.805193f, 0.585007f, 0.097119f},
    {-0.726285f, 0.68007f, -0.100072f},
    {-0.87122f, 0.480585f, -0.100072f},
    {-0.609811f, 0.732399f, -0.302857f},
    {-0.768762f, 0.558538f, -0.311512f},
    {-0.884995f, 0.353641f, -0.302857f},
    {-0.805192f, -0.585007f, 0.097119f},
    {-0.87122f, -0.480585f, -0.100072f},
    {-0.726285f, -0.68007f, -0.100072f},
    {-0.884995f, -0.353641f, -0.302857f},
    {-0.768762f, -0.558538f, -0.311512f},
    {-0.609811f, -0.732399f, -0.302857f},
    {0.307556f, -0.946561f, 0.097119f},
    {0.187842f, -0.977088f, -0.100072f},
    {0.422351f, -0.900892f, -0.100072f},
    {0.062854f, -0.950961f, -0.302857f},
    {0.293641f, -0.903734f, -0.311512f},
    {0.508111f, -0.806288f, -0.302857f},
    {0.805193f, 0.585007f, -0.097119f},
    {0.726285f, 0.68007f, 0.100072f},
    {0.87122f, 0.480585f, 0.100072f},
    {0.609811f, 0.732399f, 0.302857f},
    {0.768762f, 0.558538f, 0.311512f},
    {0.884995f, 0.353641f, 0.302857f},
    {-0.307556f, 0.946561f, -0.097119f},
    {-0.422351f, 0.900892f, 0.100072f},
    {-0.187842f, 0.977088f, 0.100072f},
    {-0.508111f, 0.806288f, 0.302857f},
    {-0.293641f, 0.903734f, 0.311512f},
    {-0.062854f, 0.950961f, 0.302857f},
    {-0.995273f, -0.0f, -0.097119f},
    {-0.987312f, -0.123289f, 0.100072f},
    {-0.987312f, 0.123288f, 0.100072f},
    {-0.923841f, -0.234086f, 0.302857f},
    {-0.950242f, -0.0f, 0.311512f},
    {-0.923841f, 0.234085f, 0.302857f},
    {-0.307556f, -0.946561f, -0.097119f},
    {-0.187842f, -0.977088f, 0.100072f},
    {-0.42235f, -0.900892f, 0.100072f},
    {-0.062854f, -0.950961f, 0.302857f},
    {-0.293641f, -0.903734f, 0.311512f},
    {-0.508111f, -0.806288f, 0.302857f},
    {0.805193f, -0.585007f, -0.097119f},
    {0.87122f, -0.480585f, 0.100072f},
    {0.726285f, -0.68007f, 0.100072f},
    {0.884995f, -0.353641f, 0.302857f},
    {0.768762f, -0.558538f, 0.311512f},
    {0.609811f, -0.732399f, 0.302857f},
    {0.1107f, 0.340701f, -0.933632f},
    {0.046848f, 0.543153f, -0.838326f},
    {0.281357f, 0.466957f, -0.838326f},
    {-0.011249f, 0.722895f, -0.690867f},
    {0.21742f, 0.66915f, -0.71061f},
    {0.434008f, 0.578222f, -0.690867f},
    {-0.289817f, 0.210565f, -0.933632f},
    {-0.502093f, 0.212399f, -0.838326f},
    {-0.357158f, 0.411884f, -0.838326f},
    {-0.69099f, 0.212688f, -0.690867f},
    {-0.569213f, 0.413557f, -0.71061f},
    {-0.415806f, 0.591446f, -0.690867f},
    {-0.289817f, -0.210565f, -0.933632f},
    {-0.357158f, -0.411884f, -0.838326f},
    {-0.502093f, -0.212399f, -0.838326f},
    {-0.415806f, -0.591446f, -0.690867f},
    {-0.569213f, -0.413558f, -0.71061f},
    {-0.69099f, -0.212688f, -0.690867f},
    {0.1107f, -0.340701f, -0.933632f},
    {0.281357f, -0.466957f, -0.838326f},
    {0.046848f, -0.543153f, -0.838326f},
    {0.434008f, -0.578222f, -0.690867f},
    {0.21742f, -0.66915f, -0.71061f},
    {-0.011249f, -0.722895f, -0.690867f},
    {0.358234f, 0.0f, -0.933632f},
    {0.531046f, 0.123289f, -0.838326f},
    {0.531046f, -0.123288f, -0.838326f},
    {0.684038f, 0.234086f, -0.690867f},
    {0.703586f, 0.0f, -0.71061f},
    {0.684038f, -0.234085f, -0.690867f},
};

// ---------------------------------------------------------------------------------------------
// tPrimGroup / tPrimGroupOptimised

// 0x80155D3C
tPrimGroup::~tPrimGroup() {
    if (m_shader) {
        m_shader->Release();
        m_shader = 0;
    }
}

// TODO(header): pure3d tRefCounted::Assign (the `T* const&` source parameter costs the 8-byte
// frame slot the target has; same shape as tRefAssign in pure3d/scenegraph.h)
template <class T> inline void PrimGroupAssign(T*& dst, T* const& src) {
    if (src) {
        src->AddRef();
    }
    if (dst) {
        dst->Release();
    }
    dst = src;
}
// end TODO(header)

// 0x80155DB8
void tPrimGroup::SetShader(tShader* shader) {
    PrimGroupAssign(m_shader, shader);
}

inline tPrimGroupOptimised::tPrimGroupOptimised(pddiPrimBuffer* buffer) {
    m_buffer = buffer;
    if (m_buffer) {
        m_buffer->AddRef();
    }
}

// 0x80155E10
tPrimGroupOptimised::~tPrimGroupOptimised() {
    if (m_buffer) {
        m_buffer->Release();
        m_buffer = 0;
    }
}

// 0x80155EC4
void tPrimGroupOptimised::Display() {
    p3dPddi()->DrawPrimBuffer(m_shader->GetShader(), m_buffer);
}

// ---------------------------------------------------------------------------------------------
// tPrimGroupStreamed

inline tPrimGroupStreamed::tPrimGroupStreamed(unsigned int format, int numVertices, int numIndices)
    : m_numVertices(numVertices), m_numIndices(numIndices), m_indices(0), m_vertices(0) {
    m_vertexFormat = format;
    m_vertices = new tVertexList(numVertices, m_vertexFormat);
    if (m_numIndices > 0) {
        m_indices = new unsigned short[m_numIndices];
        memset(m_indices, 0, m_numIndices * 2);
    }
}

// 0x80155F20
tPrimGroupStreamed::~tPrimGroupStreamed() {
    if (m_vertices) {
        m_vertices->Release();
        m_vertices = 0;
    }
    delete[] m_indices;
}

// 0x80155FD0
void tPrimGroupStreamed::Display() {
    gcPrimStream* stream = p3dPddi()->BeginPrims(m_shader->GetShader(), m_primType,
                                                 m_vertices->GetVertexFormat(), m_vertices->GetNumVertices());
    Stream(stream);
    p3dPddi()->EndPrims(stream);
}

// 0x80156080
int tPrimGroupStreamed::GetVertexCount() {
    if (m_vertices) {
        return m_vertices->m_count;
    }
    return 0;
}

// 0x8015609C
void tPrimGroupStreamed::Stream(gcPrimStream* stream) {
    if (m_numIndices > 0) {
        StreamIndexed(stream);
    } else {
        StreamDirect(stream);
    }
}

// ---------------------------------------------------------------------------------------------
// tPrimGroupSkinned

inline tPrimGroupSkinned::tPrimGroupSkinned(int numVertices)
    : m_numVertices(numVertices), m_unk18(0), m_instanceStride(0), m_numGroups(0), m_unk24(0),
      m_groups(0), m_hasGroups(false) {}

// 0x801560D0
tPrimGroupSkinned::~tPrimGroupSkinned() {
    for (unsigned int i = 0; i < m_numGroups; i++) {
        delete[] m_groups[i]->m_weights;
        delete m_groups[i];
    }
    delete[] m_groups;
}

// 0x801561B8
tPrimGroupSkinned::MatrixGroup* tPrimGroupSkinned::GetMatrixGroup(int i) {
    return m_groups[i];
}

// 0x801561C8
tPrimGroupSkinnedStreamed::SkinVertex::SkinVertex() {}

// ---------------------------------------------------------------------------------------------
// tPrimGroupSkinnedStreamed

inline tPrimGroupSkinnedStreamed::tPrimGroupSkinnedStreamed(int numVertices)
    : tPrimGroupSkinned(numVertices), m_buffer(0), m_matrices(0), m_skinVertices(0) {
    if (m_numVertices) {
        m_skinVertices = new SkinVertex[m_numVertices];
    }
}

// The derived skinned dtors inline the whole base dtor chain (smart inlining stops one level short).
#pragma inline_depth(2)
// 0x801561CC
tPrimGroupSkinnedStreamed::~tPrimGroupSkinnedStreamed() {
#ifdef PORT
    PortSkinRelease(m_skinVertices);
#endif
    delete[] m_skinVertices;
    delete[] m_matrices;
    if (m_buffer) {
        m_buffer->Release();
    }
}

// 0x801562F8
// NONMATCHING: CPU skinning; the scheduling of the two transform loops differs
void tPrimGroupSkinnedStreamed::Display() {
#ifdef PORT
    // The port has no hardware skinning (the GameCube's gcSkinBuffer path), so every skinned model
    // comes here each frame. Once the buffer's mesh exists, skin straight into its vertices: the
    // same arithmetic in the same order (PortSkinPrimBuffer), without the stream / layout
    // conversion.
    if (PortSkinPrimBuffer(m_buffer, m_skinVertices, m_numVertices, (const float* const*)m_matrices, m_numMatrices,
                           (m_vertexFormat & 0x10) != 0)) {
        p3dPddi()->DrawPrimBuffer(m_shader->GetShader(), m_buffer);
        return;
    }
#endif
    pddiPrimBufferStream* stream = m_buffer->GetStream();
    int count = m_numVertices;
    SkinVertex* v = m_skinVertices;
    if (m_vertexFormat & 0x10) {
        for (int i = 0; i < count; i++, v++) {
            rmt::Vector p;
            rmt::Vector n;
            rmt::Matrix* m = m_matrices[v->m_matrix[0]];
            n.x = m->m[0][0] * v->m_normal.x + m->m[1][0] * v->m_normal.y + m->m[2][0] * v->m_normal.z;
            n.y = m->m[0][1] * v->m_normal.x + m->m[1][1] * v->m_normal.y + m->m[2][1] * v->m_normal.z;
            n.z = m->m[0][2] * v->m_normal.x + m->m[1][2] * v->m_normal.y + m->m[2][2] * v->m_normal.z;
            float w = v->m_weight[0];
            p.x = w * (m->m[0][0] * v->m_position.x + m->m[1][0] * v->m_position.y +
                       m->m[2][0] * v->m_position.z + m->m[3][0]);
            p.y = w * (m->m[0][1] * v->m_position.x + m->m[1][1] * v->m_position.y +
                       m->m[2][1] * v->m_position.z + m->m[3][1]);
            p.z = w * (m->m[0][2] * v->m_position.x + m->m[1][2] * v->m_position.y +
                       m->m[2][2] * v->m_position.z + m->m[3][2]);
            m = m_matrices[v->m_matrix[1]];
            w = v->m_weight[1];
            p.x += w * (m->m[0][0] * v->m_position.x + m->m[1][0] * v->m_position.y +
                        m->m[2][0] * v->m_position.z + m->m[3][0]);
            p.y += w * (m->m[0][1] * v->m_position.x + m->m[1][1] * v->m_position.y +
                        m->m[2][1] * v->m_position.z + m->m[3][1]);
            p.z += w * (m->m[0][2] * v->m_position.x + m->m[1][2] * v->m_position.y +
                        m->m[2][2] * v->m_position.z + m->m[3][2]);
            m = m_matrices[v->m_matrix[2]];
            w = v->m_weight[2];
            p.x += w * (m->m[0][0] * v->m_position.x + m->m[1][0] * v->m_position.y +
                        m->m[2][0] * v->m_position.z + m->m[3][0]);
            p.y += w * (m->m[0][1] * v->m_position.x + m->m[1][1] * v->m_position.y +
                        m->m[2][1] * v->m_position.z + m->m[3][1]);
            p.z += w * (m->m[0][2] * v->m_position.x + m->m[1][2] * v->m_position.y +
                        m->m[2][2] * v->m_position.z + m->m[3][2]);
            m = m_matrices[v->m_matrix[3]];
            w = 1.0f - (v->m_weight[0] + v->m_weight[1] + v->m_weight[2]);
            p.x += w * (m->m[0][0] * v->m_position.x + m->m[1][0] * v->m_position.y +
                        m->m[2][0] * v->m_position.z + m->m[3][0]);
            p.y += w * (m->m[0][1] * v->m_position.x + m->m[1][1] * v->m_position.y +
                        m->m[2][1] * v->m_position.z + m->m[3][1]);
            p.z += w * (m->m[0][2] * v->m_position.x + m->m[1][2] * v->m_position.y +
                        m->m[2][2] * v->m_position.z + m->m[3][2]);
            stream->Vertex(&p, &n);
        }
    } else {
        for (int i = 0; i < count; i++, v++) {
            rmt::Matrix* m0 = m_matrices[v->m_matrix[0]];
            rmt::Matrix* m1 = m_matrices[v->m_matrix[1]];
            rmt::Matrix* m2 = m_matrices[v->m_matrix[2]];
            float x = v->m_position.x;
            float y = v->m_position.y;
            float z = v->m_position.z;
            float w0 = v->m_weight[0];
            float w1 = v->m_weight[1];
            float w2 = v->m_weight[2];
            float px = w0 * (m0->m[0][0] * x + m0->m[1][0] * y + m0->m[2][0] * z + m0->m[3][0]) +
                       w1 * (m1->m[0][0] * x + m1->m[1][0] * y + m1->m[2][0] * z + m1->m[3][0]) +
                       w2 * (m2->m[0][0] * x + m2->m[1][0] * y + m2->m[2][0] * z + m2->m[3][0]);
            float py = w0 * (m0->m[0][1] * x + m0->m[1][1] * y + m0->m[2][1] * z + m0->m[3][1]) +
                       w1 * (m1->m[0][1] * x + m1->m[1][1] * y + m1->m[2][1] * z + m1->m[3][1]) +
                       w2 * (m2->m[0][1] * x + m2->m[1][1] * y + m2->m[2][1] * z + m2->m[3][1]);
            float pz = w0 * (m0->m[0][2] * x + m0->m[1][2] * y + m0->m[2][2] * z + m0->m[3][2]) +
                       w1 * (m1->m[0][2] * x + m1->m[1][2] * y + m1->m[2][2] * z + m1->m[3][2]) +
                       w2 * (m2->m[0][2] * x + m2->m[1][2] * y + m2->m[2][2] * z + m2->m[3][2]);
            rmt::Matrix* m3 = m_matrices[v->m_matrix[3]];
            float w3 = 1.0f - (w0 + w1 + w2);
            px += w3 * (m3->m[0][0] * x + m3->m[1][0] * y + m3->m[2][0] * z + m3->m[3][0]);
            py += w3 * (m3->m[0][1] * x + m3->m[1][1] * y + m3->m[2][1] * z + m3->m[3][1]);
            pz += w3 * (m3->m[0][2] * x + m3->m[1][2] * y + m3->m[2][2] * z + m3->m[3][2]);
            stream->Coord(px, py, pz);
        }
    }
    m_buffer->CloseStream(stream);
    p3dPddi()->DrawPrimBuffer(m_shader->GetShader(), m_buffer);
}

// 0x80156B00
void tPrimGroupSkinnedStreamed::DisplayInstance(int instance) {
    m_buffer->SetOffset(instance * m_instanceStride);
    Display();
    m_buffer->SetOffset(0);
}

// 0x80156B74
// NONMATCHING: 93% (register allocation in the 8x-unrolled copy loop)
bool tPrimGroupSkinnedStreamed::GetPositions(unsigned int start, unsigned int count, rmt::Vector* out) {
    for (unsigned int i = start; i < start + count; i++) {
        const rmt::Vector& src = m_skinVertices[i].m_position;
        rmt::Vector* dst = out++;
        dst->x = src.x;
        dst->y = src.y;
        dst->z = src.z;
    }
    return true;
}

// 0x80156D74
// NONMATCHING: 99% (register allocation in the 8x-unrolled copy loop)
bool tPrimGroupSkinnedStreamed::SetPositions(unsigned int start, unsigned int count, const rmt::Vector* in) {
    for (unsigned int i = start; i < start + count; i++) {
        const rmt::Vector* src = in++;
        rmt::Vector* dst = &m_skinVertices[i].m_position;
        dst->x = src->x;
        dst->y = src->y;
        dst->z = src->z;
    }
    return true;
}

// ---------------------------------------------------------------------------------------------
// tPrimGroupSkinnedOptimised

inline tPrimGroupSkinnedOptimised::tPrimGroupSkinnedOptimised(int numVertices)
    : tPrimGroupSkinned(numVertices), m_buffer(0), m_positions(0), m_numMatrices(0), m_matrices(0) {}

// 0x80156F74
tPrimGroupSkinnedOptimised::~tPrimGroupSkinnedOptimised() {
    if (m_buffer) {
        m_buffer->Release();
        m_buffer = 0;
    }
    delete[] m_matrices;
    fn_80163500(m_positions);
}
#pragma inline_depth(smart)

// 0x801570A4
void tPrimGroupSkinnedOptimised::Display() {
    pddiExtHardwareSkinning* ext = p3dSkinExt();
    for (unsigned int i = 0; i < m_numMatrices; i++) {
        ext->SetMatrix(i, m_matrices[i]);
    }
    ext->DrawPrimBuffer(m_shader->GetShader(), GetBuffer());
}

// 0x80157160
void tPrimGroupSkinnedOptimised::DisplayInstance(int instance) {
    m_buffer->SetOffset(instance * m_instanceStride);
    Display();
    m_buffer->SetOffset(0);
}

// 0x801571D0
pddiPrimBuffer* tPrimGroupSkinnedOptimised::GetBuffer() {
    return m_buffer;
}

// 0x801571D8
bool tPrimGroupSkinnedOptimised::GetPositions(unsigned int start, unsigned int count, rmt::Vector* out) {
    if (!m_positions) {
        return false;
    }
    memcpy(out, m_positions + start, count * sizeof(rmt::Vector));
    return true;
}

// 0x80157220
bool tPrimGroupSkinnedOptimised::SetPositions(unsigned int start, unsigned int count, const rmt::Vector* in) {
    pddiPrimBufferStream* stream = m_buffer->GetStream();
    for (unsigned int i = 0; i < count; i++) {
        stream->Coord(in[i].x, in[i].y, in[i].z);
    }
    m_buffer->CloseStream(stream);
    return true;
}

// 0x801572C4
void tPrimGroupSkinnedOptimised::FreePositions() {
    fn_80163500(m_positions);
    m_positions = 0;
}

// ---------------------------------------------------------------------------------------------
// tPrimGroupStreamed vertex writers

// 0x801572FC
// NONMATCHING: frame 0xd0 vs 0xb0 (target colour temps 0x20 higher) and register assignment (stream r30 vs r26, indices r24 vs r30) (98%)
void tPrimGroupStreamed::StreamIndexed(gcPrimStream* stream) {
    tVertexList* vertices = m_vertices;
    int count = m_numIndices;
    unsigned short* indices = m_indices;
    rmt::Vector* coords = vertices->m_coords;
    rmt::Vector* normals = vertices->m_normals;
    tColour* colours = vertices->m_colours;
    pddiVector2* uv0 = vertices->m_uv[0];
    pddiVector2* uv1 = vertices->m_uv[1];
    pddiVector2* uv2 = vertices->m_uv[2];
    pddiVector2* uv3 = vertices->m_uv[3];
    int i;

    switch (vertices->m_format) {
    case 0x20:
        for (i = 0; i < count; i++) {
            stream->Vertex(coords[*indices], colours[*indices]);
            indices++;
        }
        break;
    case 0x10:
        for (i = 0; i < count; i++) {
            stream->Vertex(coords[*indices], normals[*indices]);
            indices++;
        }
        break;
    case 0x1:
        for (i = 0; i < count; i++) {
            stream->Vertex(coords[*indices], uv0[*indices]);
            indices++;
        }
        break;
    case 0x21:
        for (i = 0; i < count; i++) {
            stream->Vertex(coords[*indices], colours[*indices], uv0[*indices]);
            indices++;
        }
        break;
    case 0x11:
        for (i = 0; i < count; i++) {
            stream->Vertex(coords[*indices], normals[*indices], uv0[*indices]);
            indices++;
        }
        break;
    default:
        for (i = 0; i < count; i++) {
            if (normals) {
                rmt::Vector& n = normals[*indices];
                stream->Normal(n.x, n.y, n.z);
            }
            if (colours) {
                stream->Colour(colours[*indices]);
            }
            if (uv0) {
                pddiVector2& uv = uv0[*indices];
                stream->UV(uv.u, uv.v, 0);
            }
            if (uv1) {
                pddiVector2& uv = uv1[*indices];
                stream->UV(uv.u, uv.v, 1);
            }
            if (uv2) {
                pddiVector2& uv = uv2[*indices];
                stream->UV(uv.u, uv.v, 2);
            }
            if (uv3) {
                pddiVector2& uv = uv3[*indices];
                stream->UV(uv.u, uv.v, 3);
            }
            rmt::Vector& p = coords[*indices];
            stream->Coord(p.x, p.y, p.z);
            stream->Next();
            indices++;
        }
        break;
    }
}

// 0x80157858
void tPrimGroupStreamed::StreamDirect(gcPrimStream* stream) {
    m_vertices->fn_8016397C(stream, 0, m_vertices->m_count);
}

// ---------------------------------------------------------------------------------------------
// tPrimGroupLoader

// 0x80157884
tPrimGroupLoader::tPrimGroupLoader() {
    m_formatMask = 0xFFFFFFFF;
}

// 0x8015789C
tPrimGroupLoader::~tPrimGroupLoader() {}

inline bool tPrimGroupLoader::ReadHeader(tChunkFile* file, tEntityStore* store) {
    if (file->GetCurrentID() != 0x10002) {
        return false;
    }
    file->GetLong();
    char name[256];
    file->GetPString(name);
    m_shader = store->Find<tShader>(name);
    if (m_shader == 0) {
        m_shader = store->Find<tShader>("p3d_default");
    }
    m_primType = file->GetLong();
    m_vertexFormat = file->GetLong() & m_formatMask;
    m_numVertices = file->GetLong();
    m_numIndices = file->GetLong();
    m_numMatrices = file->GetLong();
    return true;
}

// 0x801578E8
// NONMATCHING: frame 0x1a0 vs 0x178 (inlined ReadHeader temps 0x28 lower) and format/numVertices
// registers swapped (r28/r27) (97%)
tPrimGroup* tPrimGroupLoader::LoadStreamed(tChunkFile* file, tEntityStore* store) {
    if (!ReadHeader(file, store)) {
        return 0;
    }
    tPrimGroupStreamed* group = new tPrimGroupStreamed(m_vertexFormat, m_numVertices, m_numIndices);
    int numUVs = m_vertexFormat & 0xF;
    group->SetShader(m_shader);
    group->m_primType = m_primType;
    group->m_vertexFormat = m_vertexFormat;
    tVertexList* vertices = group->m_vertices;
    while (file->ChunksRemaining()) {
        file->BeginChunk();
        switch (file->GetCurrentID()) {
        case 0x10005: {
            int count = file->GetLong();
            for (int i = 0; i < count; i++) {
                file->GetData(&vertices->m_coords[i], 3, 4);
            }
            break;
        }
        case 0x10006:
            if (m_vertexFormat & 0x10) {
                int count = file->GetLong();
                for (int i = 0; i < count; i++) {
                    file->GetData(&vertices->m_normals[i], 3, 4);
                }
            }
            break;
        case 0x10008:
            if (m_vertexFormat & 0x20) {
                int count = file->GetLong();
                for (int i = 0; i < count; i++) {
                    file->GetData(&vertices->m_colours[i], 1, 4);
                }
            }
            break;
        case 0x10007: {
            int count = file->GetLong();
            int channel = file->GetLong();
            if (channel < numUVs) {
                for (int i = 0; i < count; i++) {
                    file->GetData(&vertices->m_uv[channel][i], 2, 4);
                }
            }
            break;
        }
        case 0x1000A: {
            int count = file->GetLong();
            for (int i = 0; i < count; i++) {
                group->m_indices[i] = file->GetLong();
            }
            break;
        }
        case 0x10014:
            break;
        }
        file->EndChunk();
    }
    return group;
}

#ifdef PORT
// GameCube mem-image skins (chunks 0x10014 descriptors, 0x10012 image, 0x10013 display list) are
// only understood by the hardware-skinning extension (pddi/gc gcExtHardwareSkinning +
// gcMISkinBuffer), which the port does not have: LoadSkinned then comes here and, without this,
// skipped those chunks and left every vertex at the origin (all race characters invisible: the
// drivers in the cars, pedestrians, ...). Convert such a group into the streamed form instead:
// one skin vertex per distinct display-list vertex, the rest of the attributes streamed into the
// prim buffer, and an indexed triangle list. The skinning arithmetic is gcMISkinBuffer's:
// skin record = byte 0 matrix count (1-3), bytes 1-3 matrix indices into the group's palette,
// +4 two u16 / 65536 weights (the third is 1 - their sum); positions quantized by the
// descriptor's component type and fraction; skinned normals are shared-table normals.
int PortGXToList(int gxPrim, int n, unsigned short** indices, int* numIndices); // gx_state.cpp
extern "C" int memcmp(const void* a, const void* b, unsigned long n);
extern "C" float lbl_80258618[256][3];     // shared unit normal table (host floats)
extern "C" unsigned int lbl_80259218[255]; // shared grey colour table (host 0xRRGGBBAA)

struct PortMIArray {
    unsigned int offset; // into the image
    unsigned char attr, type, compCount, compType, frac, stride;
    unsigned short count;
};

static inline unsigned int PortMI16(const unsigned char* p) { return ((unsigned int)p[0] << 8) | p[1]; }
static inline unsigned int PortMI32(const unsigned char* p) {
    return ((unsigned int)p[0] << 24) | ((unsigned int)p[1] << 16) | ((unsigned int)p[2] << 8) | p[3];
}

static float PortMIComp(const unsigned char* p, int type) {
    switch (type) {
    case 0: return (float)p[0];                       // GX_U8
    case 1: return (float)(signed char)p[0];          // GX_S8
    case 2: return (float)PortMI16(p);                // GX_U16
    case 3: return (float)(short)PortMI16(p);         // GX_S16
    default: {                                        // GX_F32
        unsigned int w = PortMI32(p);
        float f;
        memcpy(&f, &w, 4);
        return f;
    }
    }
}

static int PortMICompSize(int type) { return type <= 1 ? 1 : type <= 3 ? 2 : 4; }

// Size of one attribute's data in the display list (an index, or the direct value).
static int PortMIDLSize(const PortMIArray& a) {
    if (a.type == 2) {
        return 1;
    }
    if (a.type == 3) {
        return 2;
    }
    if (a.attr <= 8) {
        return 1; // matrix indices
    }
    if (a.attr == 11 || a.attr == 12) {
        return a.compType == 0 || a.compType == 3 ? 2 : a.compType == 1 || a.compType == 4 ? 3 : 4;
    }
    int comps = a.attr == 9 ? (a.compCount ? 3 : 2) : a.attr == 10 ? 3 : (a.compCount ? 2 : 1);
    return comps * PortMICompSize(a.compType);
}

// ARGB (tColour) of a GX colour.
static unsigned int PortMIColour(const unsigned char* p, int type) {
    unsigned int r, g, b, a = 255;
    switch (type) {
    case 0: { // RGB565
        unsigned int v = PortMI16(p);
        r = ((v >> 11) & 0x1F) * 255 / 31;
        g = ((v >> 5) & 0x3F) * 255 / 63;
        b = (v & 0x1F) * 255 / 31;
        break;
    }
    case 1: // RGB8
    case 2: // RGBX8
        r = p[0];
        g = p[1];
        b = p[2];
        break;
    case 3: { // RGBA4
        unsigned int v = PortMI16(p);
        r = ((v >> 12) & 0xF) * 17;
        g = ((v >> 8) & 0xF) * 17;
        b = ((v >> 4) & 0xF) * 17;
        a = (v & 0xF) * 17;
        break;
    }
    case 4: { // RGBA6
        unsigned int v = (p[0] << 16) | (p[1] << 8) | p[2];
        r = ((v >> 18) & 0x3F) * 255 / 63;
        g = ((v >> 12) & 0x3F) * 255 / 63;
        b = ((v >> 6) & 0x3F) * 255 / 63;
        a = (v & 0x3F) * 255 / 63;
        break;
    }
    default: // RGBA8
        r = p[0];
        g = p[1];
        b = p[2];
        a = p[3];
        break;
    }
    return (a << 24) | (r << 16) | (g << 8) | b;
}

static void PortMISkinRecord(const unsigned char* rec, tPrimGroupSkinnedStreamed::SkinVertex* v) {
    int n = rec[0];
    if (n < 1) {
        n = 1;
    }
    if (n > 3) {
        n = 3;
    }
    float w0 = PortMI16(rec + 4) / 65536.0f;
    float w1 = PortMI16(rec + 6) / 65536.0f;
    // Unused slots repeat the last matrix, so the streamed skinning's remainder weight
    // (1 - w0 - w1 - w2) lands on a real bone.
    unsigned char last = rec[n];
    v->m_matrix[0] = rec[1];
    v->m_matrix[1] = n >= 2 ? rec[2] : last;
    v->m_matrix[2] = n >= 3 ? rec[3] : last;
    v->m_matrix[3] = last;
    v->m_weight[0] = w0;
    v->m_weight[1] = n >= 2 ? w1 : 0.0f;
    v->m_weight[2] = n >= 3 ? 1.0f - (w0 + w1) : 0.0f;
}

static bool PortConvertMISkin(tPrimGroupSkinnedStreamed* group, unsigned int format, const unsigned char* desc,
                              int descSize, const unsigned char* image, int imageSize, const unsigned char* dl,
                              int dlSize) {
    int numArrays = descSize / 12;
    if (numArrays < 2 || numArrays > 16 || !image || !dl) {
        return false;
    }
    PortMIArray arrays[16];
    for (int i = 0; i < numArrays; i++) {
        const unsigned char* d = desc + i * 12;
        arrays[i].offset = PortMI32(d);
        arrays[i].attr = d[4];
        arrays[i].type = d[5];
        arrays[i].compCount = d[6];
        arrays[i].compType = d[7];
        arrays[i].frac = d[8];
        arrays[i].stride = d[9];
        arrays[i].count = (unsigned short)PortMI16(d + 10);
    }
    // gcMISkinBuffer::SetMemImage / Display: [0] skin records, [1] positions, [2] normals.
    const PortMIArray& posArray = arrays[1];
    int numPositions = posArray.count;
    int numNormals = arrays[2].attr == 10 ? arrays[2].count : 0;
    int posStride = posArray.stride;
    const unsigned char* skin = image;
    const unsigned char* normalSkin = skin + numPositions * 8;
    const unsigned char* positions = normalSkin + numNormals * 8;
    const unsigned char* normalIndices = positions + posStride * numPositions;
    if (normalIndices + numNormals > image + imageSize) {
        return false;
    }
    // The display list's attributes (arrays 1.., GX order = by attribute id).
    int order[16];
    int numOrder = 0;
    for (int attr = 0; attr <= 20; attr++) {
        for (int i = 1; i < numArrays; i++) {
            if (arrays[i].attr == attr && arrays[i].type != 0) {
                order[numOrder++] = i;
            }
        }
    }
    int vtxSize = 0;
    for (int i = 0; i < numOrder; i++) {
        vtxSize += PortMIDLSize(arrays[order[i]]);
    }
    int total = 0;
    const unsigned char* p = dl;
    const unsigned char* end = dl + dlSize;
    while (p + 3 <= end && (p[0] & 0x80)) {
        int n = PortMI16(p + 1);
        total += n;
        p += 3 + n * vtxSize;
    }
    if (total == 0 || vtxSize == 0 || p > end) {
        return false;
    }

    // Distinct display-list vertices (same bytes = same vertex), triangle-list indices.
    const unsigned char** unique = new const unsigned char*[total];
    unsigned short* indices = new unsigned short[total * 3 + 3];
    int hashSize = 1;
    while (hashSize < total * 2) {
        hashSize <<= 1;
    }
    int* hash = new int[hashSize];
    for (int i = 0; i < hashSize; i++) {
        hash[i] = -1;
    }
    unsigned short* stripIdx = new unsigned short[total];
    int numUnique = 0;
    int numIndices = 0;
    p = dl;
    while (p + 3 <= end && (p[0] & 0x80)) {
        int prim = p[0] & 0xF8;
        int n = PortMI16(p + 1);
        p += 3;
        for (int k = 0; k < n; k++, p += vtxSize) {
            unsigned int h = 2166136261u;
            for (int b = 0; b < vtxSize; b++) {
                h = (h ^ p[b]) * 16777619u;
            }
            int slot = (int)(h & (hashSize - 1));
            while (hash[slot] >= 0 && memcmp(unique[hash[slot]], p, vtxSize) != 0) {
                slot = (slot + 1) & (hashSize - 1);
            }
            if (hash[slot] < 0) {
                hash[slot] = numUnique;
                unique[numUnique++] = p;
            }
            stripIdx[k] = (unsigned short)hash[slot];
        }
        unsigned short* list;
        int listCount;
        PortGXToList(prim, n, &list, &listCount);
        if (!list) {
            for (int k = 0; k < n; k++) {
                indices[numIndices++] = stripIdx[k];
            }
        } else {
            for (int k = 0; k < listCount; k++) {
                indices[numIndices++] = stripIdx[list[k]];
            }
            delete[] list;
        }
    }
    delete[] hash;
    delete[] stripIdx;
    if (numUnique > 0xFFFF || numIndices == 0) {
        delete[] unique;
        delete[] indices;
        return false;
    }

    // Skin vertices and the static attributes.
    PortSkinRelease(group->m_skinVertices);
    delete[] group->m_skinVertices;
    group->m_skinVertices = new tPrimGroupSkinnedStreamed::SkinVertex[numUnique];
    group->m_numVertices = numUnique;
    group->m_primType = 0; // PDDI_PRIM_TRIANGLES
    pddiPrimBuffer* buffer = group->m_buffer;
    buffer->Create(0, format, 0, numUnique, numIndices);
    pddiPrimBufferStream* stream = buffer->GetStream();
    int numUVs = format & 0xF;
    for (int u = 0; u < numUnique; u++) {
        tPrimGroupSkinnedStreamed::SkinVertex* v = &group->m_skinVertices[u];
        v->m_position.x = v->m_position.y = v->m_position.z = 0.0f;
        v->m_normal.x = 0.0f;
        v->m_normal.y = 1.0f;
        v->m_normal.z = 0.0f;
        v->m_matrix[0] = v->m_matrix[1] = v->m_matrix[2] = v->m_matrix[3] = 0;
        v->m_weight[0] = 1.0f;
        v->m_weight[1] = v->m_weight[2] = 0.0f;
        unsigned int colour = 0xFFFFFFFF;
        const unsigned char* q = unique[u];
        for (int i = 0; i < numOrder; i++) {
            const PortMIArray& a = arrays[order[i]];
            int size = PortMIDLSize(a);
            int index = a.type == 2 ? q[0] : a.type == 3 ? (int)PortMI16(q) : -1;
            const unsigned char* direct = q;
            q += size;
            if (a.attr == 9) { // position: the record and bind pose of that skinned vertex
                if (index < 0 || index >= numPositions) {
                    continue;
                }
                PortMISkinRecord(skin + index * 8, v);
                const unsigned char* src = positions + index * posStride;
                int cs = PortMICompSize(a.compType);
                float scale = a.compType == 4 ? 1.0f : 1.0f / (float)(1 << a.frac);
                v->m_position.x = PortMIComp(src, a.compType) * scale;
                v->m_position.y = PortMIComp(src + cs, a.compType) * scale;
                v->m_position.z = PortMIComp(src + cs * 2, a.compType) * scale;
            } else if (a.attr == 10) { // skinned normal: a shared-table normal
                if (index < 0 || index >= numNormals) {
                    continue;
                }
                const float* n = lbl_80258618[normalIndices[index]];
                v->m_normal.x = n[0];
                v->m_normal.y = n[1];
                v->m_normal.z = n[2];
            } else if (a.attr == 11) {
                if (a.frac == 0xFF) {
                    unsigned int c = lbl_80259218[index < 0 ? 0 : index];
                    colour = ((c & 0xFF) << 24) | (c >> 8);
                } else {
                    const unsigned char* src = index < 0 ? direct : image + a.offset + index * a.stride;
                    colour = PortMIColour(src, a.compType);
                }
            } else if (a.attr >= 13 && a.attr < 13 + numUVs) {
                const unsigned char* src = index < 0 ? direct : image + a.offset + index * a.stride;
                int cs = PortMICompSize(a.compType);
                float scale = a.compType == 4 ? 1.0f : 1.0f / (float)(1 << a.frac);
                float s = PortMIComp(src, a.compType) * scale;
                float t = a.compCount ? PortMIComp(src + cs, a.compType) * scale : 0.0f;
                stream->UV(s, t, a.attr - 13);
            }
        }
        if (format & 0x10) {
            stream->Normal(v->m_normal.x, v->m_normal.y, v->m_normal.z);
        }
        if (format & 0x20) {
            tColour c;
            c.c = colour;
            stream->Colour(c);
        }
        stream->Coord(v->m_position.x, v->m_position.y, v->m_position.z); // and Next
    }
    buffer->CloseStream(stream);
    buffer->SetIndices(indices, numIndices);
    delete[] unique;
    delete[] indices;
    return true;
}
#endif

// 0x80157E08
// NONMATCHING: frame/stack offsets (inlined ReadHeader temps) and loop counter registers (97%)
tPrimGroup* tPrimGroupLoader::LoadSkinnedStreamed(tChunkFile* file, tEntityStore* store,
                                                  rmt::Matrix* matrices) {
    if (!ReadHeader(file, store)) {
        return 0;
    }
    tPrimGroupSkinnedStreamed* group = new tPrimGroupSkinnedStreamed(m_numVertices);
    int i;
    for (i = 0; i < m_numVertices; i++) {
        group->m_skinVertices[i].m_weight[0] = 1.0f;
        group->m_skinVertices[i].m_weight[1] = 0.0f;
        group->m_skinVertices[i].m_weight[2] = 0.0f;
    }
    pddiPrimBuffer* buffer = p3dDevice()->NewPrimBuffer(p3dContext()->GetRenderContext());
    m_vertexFormat &= ~0x180;
    buffer->Create(m_primType, m_vertexFormat, 0, m_numVertices, m_numIndices);
    if (buffer) {
        buffer->AddRef();
    }
    if (group->m_buffer) {
        group->m_buffer->Release();
    }
    group->m_buffer = buffer;
    group->SetShader(m_shader);
    group->m_primType = m_primType;
    group->m_vertexFormat = m_vertexFormat;
    int numUVs = m_vertexFormat & 0xF;
    tColour colour;
#ifdef PORT
    unsigned char miDesc[256];
    int miDescSize = 0;
    unsigned char* miImage = 0;
    int miImageSize = 0;
    unsigned char* miList = 0;
    int miListSize = 0;
#endif
    while (file->ChunksRemaining()) {
        file->BeginChunk();
        pddiPrimBufferStream* stream = buffer->GetStream();
        switch (file->GetCurrentID()) {
        case 0x10005: {
            int count = file->GetLong();
            for (i = 0; i < count; i++) {
                rmt::Vector p;
                file->GetData(&p, 3, 4);
                rmt::Vector& dst = group->m_skinVertices[i].m_position;
                dst.x = p.x;
                dst.y = p.y;
                dst.z = p.z;
                stream->Coord(p.x, p.y, p.z);
            }
            break;
        }
        case 0x10006:
            if (m_vertexFormat & 0x10) {
                int count = file->GetLong();
                for (i = 0; i < count; i++) {
                    rmt::Vector n;
                    file->GetData(&n, 3, 4);
                    rmt::Vector& dst = group->m_skinVertices[i].m_normal;
                    dst.x = n.x;
                    dst.y = n.y;
                    dst.z = n.z;
                    stream->Normal(n.x, n.y, n.z);
                    stream->Next();
                }
            }
            break;
        case 0x10008:
            if (m_vertexFormat & 0x20) {
                int count = file->GetLong();
                for (i = 0; i < count; i++) {
                    unsigned int c;
                    file->GetData(&c, 1, 4);
                    colour.c = c;
                    stream->Colour(colour);
                    stream->Next();
                }
            }
            break;
        case 0x10007: {
            int count = file->GetLong();
            int channel = file->GetLong();
            if (channel < numUVs) {
                for (i = 0; i < count; i++) {
                    float uv[2];
                    file->GetData(uv, 2, 4);
                    stream->UV(uv[0], uv[1], channel);
                    stream->Next();
                }
            }
            break;
        }
        case 0x1000A: {
            int count = file->GetLong();
            unsigned short* indices = (unsigned short*)fn_801634D8(count * 2);
            unsigned short* p = indices;
            for (i = 0; i < count; i++) {
                *p++ = file->GetLong();
            }
            buffer->SetIndices(indices, count);
            fn_80163500(indices);
            break;
        }
        case 0x1000C: {
            int count = file->GetLong();
            for (i = 0; i < count; i++) {
                file->GetData(group->m_skinVertices[i].m_weight, 3, 4);
            }
            break;
        }
        case 0x1000B: {
            int count = file->GetLong();
            for (i = 0; i < count; i++) {
                unsigned char m[4];
                file->GetData(m, 4, 1);
                group->m_skinVertices[i].m_matrix[0] = m[3];
                group->m_skinVertices[i].m_matrix[1] = m[2];
                group->m_skinVertices[i].m_matrix[2] = m[1];
                group->m_skinVertices[i].m_matrix[3] = m[0];
            }
            break;
        }
        case 0x1000D: {
            int count = file->GetLong();
            group->m_numMatrices = count;
            group->m_matrices = new rmt::Matrix*[count];
            for (i = 0; i < count; i++) {
                int index;
                file->GetData(&index, 1, 4);
                group->m_matrices[i] = &matrices[index];
            }
            break;
        }
        case 0x1000F: {
            group->m_unk18 = file->GetLong();
            int a = file->GetLong();
            int b = file->GetLong();
            group->m_instanceStride = m_numIndices > 0 ? b : a;
            break;
        }
        case 0x1000E: {
            group->m_hasGroups = true;
            tPrimGroupSkinned::MatrixGroup* mg = new tPrimGroupSkinned::MatrixGroup;
            int count = file->GetLong();
            mg->m_unk4 = file->GetLong();
            mg->m_count = count;
            mg->m_weights = new tPrimGroupSkinned::MatrixWeight[count];
            memset(mg->m_weights, 0, count * sizeof(tPrimGroupSkinned::MatrixWeight));
            for (i = 0; i < count; i++) {
                mg->m_weights[i].m_matrix = file->GetLong();
                file->GetData(mg->m_weights[i].m_weight, 3, 4);
            }
            if (group->m_groups == 0) {
                group->m_groups = new tPrimGroupSkinned::MatrixGroup*[0x20];
            }
            group->m_groups[group->m_numGroups] = mg;
            group->m_numGroups++;
            break;
        }
#ifdef PORT
        // GameCube mem-image skin (see PortConvertMISkin)
        case 0x10014: {
            file->GetLong();
            file->GetLong();
            int size = file->GetLong();
            char data[256];
            file->GetData(data, size, 1);
            miDescSize = size < (int)sizeof(miDesc) ? size : (int)sizeof(miDesc);
            memcpy(miDesc, data, miDescSize);
            break;
        }
        case 0x10012: {
            file->GetLong();
            file->GetLong();
            int size = file->GetLong();
            delete[] miImage;
            miImage = new unsigned char[size + 4];
            miImageSize = size;
            file->GetData(miImage, size, 1);
            break;
        }
        case 0x10013: {
            file->GetLong();
            file->GetLong();
            int size = file->GetLong();
            delete[] miList;
            miList = new unsigned char[size + 4];
            miListSize = size;
            file->GetData(miList, size, 1);
            break;
        }
#else
        case 0x10013:
            break;
#endif
        }
        buffer->CloseStream(stream);
        file->EndChunk();
    }
#ifdef PORT
    if (miDescSize != 0 && miImage && miList) {
        PortConvertMISkin(group, m_vertexFormat, miDesc, miDescSize, miImage, miImageSize, miList, miListSize);
    }
    delete[] miImage;
    delete[] miList;
#endif
    return group;
}

// 0x80158838
// NONMATCHING: register allocation / stack layout
tPrimGroup* tPrimGroupLoader::LoadSkinned(tChunkFile* file, tEntityStore* store, rmt::Matrix* matrices,
                                          bool hardware) {
    pddiExtHardwareSkinning* ext = p3dSkinExt();
    if (!ext || !hardware) {
        return LoadSkinnedStreamed(file, store, matrices);
    }
    if (!ReadHeader(file, store)) {
        return 0;
    }
    rmt::Vector* positions = 0;
    if (ext) {
        positions = (rmt::Vector*)fn_801634D8(m_numVertices * sizeof(rmt::Vector));
    }
    tPrimGroupSkinnedOptimised* group = new tPrimGroupSkinnedOptimised(m_numVertices);
    pddiPrimBuffer* buffer = 0;
    bool haveBuffer = false;
    group->SetShader(m_shader);
    group->m_primType = m_primType;
    group->m_vertexFormat = m_vertexFormat;
    pddiPrimBufferStream* stream = 0;
    int numUVs = m_vertexFormat & 0xF;
    tColour colour;
    int i;
    while (file->ChunksRemaining()) {
        file->BeginChunk();
        switch (file->GetCurrentID()) {
        case 0x10014: {
            file->GetLong();
            file->GetLong();
            int size = file->GetLong();
            char data[256];
            file->GetData(data, size, 1);
            haveBuffer = true;
            buffer = p3dSkinExt()->NewPrimBuffer(m_vertexFormat, true);
            if (buffer) {
                buffer->AddRef();
            }
            if (group->m_buffer) {
                group->m_buffer->Release();
            }
            group->m_buffer = buffer;
            buffer->SetMemImage(size, data);
            break;
        }
        case 0x10005:
        case 0x10006:
        case 0x10007:
        case 0x10008:
        case 0x10010:
            if (!haveBuffer) {
                haveBuffer = true;
                buffer = p3dSkinExt()->NewPrimBuffer(m_vertexFormat, false);
                if (buffer) {
                    buffer->AddRef();
                }
                if (group->m_buffer) {
                    group->m_buffer->Release();
                }
                group->m_buffer = buffer;
                buffer->Create(m_primType, m_vertexFormat, 0, m_numVertices, m_numIndices);
            }
            break;
        }
        if (haveBuffer) {
            stream = buffer->GetStream();
        }
        switch (file->GetCurrentID()) {
        case 0x10005: {
            int count = file->GetLong();
            rmt::Vector* p = positions;
            for (i = 0; i < count; i++) {
                rmt::Vector v;
                file->GetData(&v, 3, 4);
                stream->Coord(v.x, v.y, v.z);
                if (ext) {
                    p->x = v.x;
                    p->y = v.y;
                    p->z = v.z;
                }
                p++;
            }
            break;
        }
        case 0x10006:
            if (m_vertexFormat & 0x10) {
                int count = file->GetLong();
                for (i = 0; i < count; i++) {
                    rmt::Vector n;
                    file->GetData(&n, 3, 4);
                    stream->Normal(n.x, n.y, n.z);
                    stream->Next();
                }
            }
            break;
        case 0x10010:
            if (m_vertexFormat & 0x10) {
                int count = file->GetLong();
                unsigned char* data = (unsigned char*)fn_801634D8(count);
                file->GetData(data, count, 1);
                for (i = 0; i < count; i++) {
                    float* n = sNormalTable[i];
                    stream->Normal(n[0], n[1], n[2]);
                    stream->Next();
                }
                fn_80163500(data);
            }
            break;
        case 0x10008:
            if (m_vertexFormat & 0x20) {
                int count = file->GetLong();
                for (i = 0; i < count; i++) {
                    unsigned int c;
                    file->GetData(&c, 1, 4);
                    colour.c = c;
                    stream->Colour(colour);
                    stream->Next();
                }
            }
            break;
        case 0x10007: {
            int count = file->GetLong();
            int channel = file->GetLong();
            if (channel < numUVs) {
                for (i = 0; i < count; i++) {
                    float uv[2];
                    file->GetData(uv, 2, 4);
                    stream->UV(uv[0], uv[1], channel);
                    stream->Next();
                }
            }
            break;
        }
        case 0x1000A: {
            int count = file->GetLong();
            unsigned short* indices = (unsigned short*)fn_801634D8(count * 2);
            unsigned short* p = indices;
            for (i = 0; i < count; i++) {
                *p++ = file->GetLong();
            }
            buffer->SetIndices(indices, count);
            fn_80163500(indices);
            break;
        }
        case 0x1000C: {
            int count = file->GetLong();
            for (i = 0; i < count; i++) {
                float w[3];
                file->GetData(w, 3, 4);
                stream->Weights(w[0], w[1], w[2]);
                stream->Next();
                group->m_singleWeight = group->m_singleWeight && w[1] == 0.0f;
            }
            break;
        }
        case 0x1000B: {
            int count = file->GetLong();
            for (i = 0; i < count; i++) {
                char m[4];
                file->GetData(m, 4, 1);
                stream->MatrixIndices(m[3], m[2], m[1], m[0]);
                stream->Next();
            }
            break;
        }
        case 0x1000D: {
            int count = file->GetLong();
            group->m_numMatrices = count;
            group->m_matrices = new rmt::Matrix*[count];
            for (i = 0; i < count; i++) {
                int index;
                file->GetData(&index, 1, 4);
                group->m_matrices[i] = &matrices[index];
            }
            break;
        }
        case 0x1000F: {
            group->m_unk18 = file->GetLong();
            int a = file->GetLong();
            int b = file->GetLong();
            group->m_instanceStride = m_numIndices > 0 ? b : a;
            break;
        }
        case 0x1000E: {
            group->m_hasGroups = true;
            tPrimGroupSkinned::MatrixGroup* mg = new tPrimGroupSkinned::MatrixGroup;
            int count = file->GetLong();
            mg->m_unk4 = file->GetLong();
            mg->m_count = count;
            mg->m_weights = new tPrimGroupSkinned::MatrixWeight[count];
            memset(mg->m_weights, 0, count * sizeof(tPrimGroupSkinned::MatrixWeight));
            for (i = 0; i < count; i++) {
                mg->m_weights[i].m_matrix = file->GetLong();
                file->GetData(mg->m_weights[i].m_weight, 3, 4);
            }
            if (group->m_groups == 0) {
                group->m_groups = new tPrimGroupSkinned::MatrixGroup*[0x20];
            }
            group->m_groups[group->m_numGroups] = mg;
            group->m_numGroups++;
            break;
        }
        case 0x10012: {
            file->GetLong();
            stream->SetMemImageParam(file->GetLong());
            int size = file->GetLong();
            void* image = stream->GetMemImage();
            file->GetData(image, size, 1);
            DCFlushRange(image, size);
            break;
        }
        case 0x10013: {
            file->GetLong();
            file->GetLong();
            int size = file->GetLong();
            buffer->SetIndexImageSize(size);
            file->GetData(buffer->GetIndexImage(), size, 1);
            buffer->SetIndexCount(m_numIndices);
            break;
        }
        }
        if (stream) {
            buffer->CloseStream(stream);
            stream = 0;
        }
        file->EndChunk();
    }
    if (positions && !group->m_hasGroups) {
        fn_80163500(positions);
        positions = 0;
    }
    if (group && positions) {
        group->m_positions = positions;
    }
    return group;
}

// 0x8015960C
// NONMATCHING: register allocation / stack layout
tPrimGroup* tPrimGroupLoader::Load(tChunkFile* file, tEntityStore* store) {
    if (!ReadHeader(file, store)) {
        return 0;
    }
    int numUVs = m_vertexFormat & 0xF;
    tColour colour;
    pddiPrimBuffer* buffer = 0;
    unsigned short* indices = 0;
    bool haveIndices = false;
    int i;
    while (file->ChunksRemaining()) {
        file->BeginChunk();
        switch (file->GetCurrentID()) {
        case 0x10014:
            if (buffer == 0) {
                file->GetLong();
                file->GetLong();
                int size = file->GetLong();
                char data[256];
                file->GetData(data, size, 1);
                buffer = p3dDevice()->NewPrimBuffer(p3dContext()->GetRenderContext());
                buffer->SetMemImage(size, data);
            }
            break;
        case 0x10005:
        case 0x10006:
        case 0x10007:
        case 0x10008:
            if (buffer == 0) {
                buffer = p3dDevice()->NewPrimBuffer(p3dContext()->GetRenderContext());
                buffer->Create(m_primType, m_vertexFormat, 0, m_numVertices, m_numIndices);
            }
            break;
        }
        switch (file->GetCurrentID()) {
        case 0x10005: {
            int count = file->GetLong();
            pddiPrimBufferStream* stream = buffer->GetStream();
            for (i = 0; i < count; i++) {
                rmt::Vector v;
                file->GetData(&v, 3, 4);
                stream->Coord(v.x, v.y, v.z);
            }
            buffer->CloseStream(stream);
            break;
        }
        case 0x10006:
            if (m_vertexFormat & 0x10) {
                int count = file->GetLong();
                pddiPrimBufferStream* stream = buffer->GetStream();
                for (i = 0; i < count; i++) {
                    rmt::Vector v;
                    file->GetData(&v, 3, 4);
                    stream->Normal(v.x, v.y, v.z);
                    stream->Next();
                }
                buffer->CloseStream(stream);
            }
            break;
        case 0x10008:
            if (m_vertexFormat & 0x20) {
                int count = file->GetLong();
                pddiPrimBufferStream* stream = buffer->GetStream();
                for (i = 0; i < count; i++) {
                    unsigned int c;
                    file->GetData(&c, 1, 4);
                    colour.c = c;
                    stream->Colour(colour);
                    stream->Next();
                }
                buffer->CloseStream(stream);
            }
            break;
        case 0x10007: {
            int count = file->GetLong();
            int channel = file->GetLong();
            if (channel < numUVs) {
                pddiPrimBufferStream* stream = buffer->GetStream();
                for (i = 0; i < count; i++) {
                    float uv[2];
                    file->GetData(uv, 2, 4);
                    stream->UV(uv[0], uv[1], channel);
                    stream->Next();
                }
                buffer->CloseStream(stream);
            }
            break;
        }
        case 0x1000A: {
            int count = file->GetLong();
            indices = (unsigned short*)fn_801634D8(count * 2);
            unsigned short* p = indices;
            for (i = 0; i < count; i++) {
                *p++ = file->GetLong();
            }
            break;
        }
        case 0x10014:
            haveIndices = true;
            break;
        case 0x10012: {
            haveIndices = true;
            pddiPrimBufferStream* stream = buffer->GetStream();
            file->GetLong();
            stream->SetMemImageParam(file->GetLong());
            int size = file->GetLong();
            void* image = stream->GetMemImage();
            file->GetData(image, size, 1);
            buffer->CloseStream(stream);
            DCFlushRange(image, size);
            break;
        }
        case 0x10013: {
            haveIndices = true;
            file->GetLong();
            file->GetLong();
            int size = file->GetLong();
            buffer->SetIndexImageSize(size);
            file->GetData(buffer->GetIndexImage(), size, 1);
            buffer->SetIndexCount(m_numIndices);
            break;
        }
        }
        file->EndChunk();
    }
    if (m_numIndices > 0 && !haveIndices) {
        buffer->SetIndices(indices, m_numIndices);
        fn_80163500(indices);
    }
    tPrimGroupOptimised* group = new tPrimGroupOptimised(buffer);
    group->SetShader(m_shader);
    group->m_primType = m_primType;
    group->m_vertexFormat = m_vertexFormat;
    return group;
}

// ---------------------------------------------------------------------------------------------
// tPrimGroupLoaderV13

// 0x80159F54
// NONMATCHING: 97% (register allocation)
tPrimGroup* tPrimGroupLoaderV13::Load(tChunkFile* file, tEntityStore* store, tVertexList* vertexList,
                                      bool owned) {
    if (file->GetCurrentID() != 0x3107) {
        return 0;
    }
    char name[256];
    file->GetPString(name);
    tShader* shader = store->Find<tShader>(name);
    if (shader == 0) {
        shader = store->Find<tShader>("p3d_default");
    }
    int primType = file->GetLong();
    int start = file->GetLong();
    int count = file->GetLong();
    int numIndices = file->GetLong();
    pddiPrimBuffer* buffer = p3dDevice()->NewPrimBuffer(p3dContext()->GetRenderContext());
    buffer->Create(primType, vertexList->m_format, 0, count, numIndices);
    pddiPrimBufferStream* stream = buffer->GetStream();
    vertexList->fn_80163EE4((pddiPrimStream*)stream, start, count);
    buffer->CloseStream(stream);
    tPrimGroupOptimised* group = new tPrimGroupOptimised(buffer);
    group->SetShader(shader);
    group->m_primType = primType;
    group->m_vertexFormat = vertexList->m_format;
    if (numIndices > 0) {
        unsigned short* indices = (unsigned short*)fn_801634D8(numIndices * 2);
        file->GetData(indices, numIndices, 2);
        buffer->SetIndices(indices, numIndices);
        fn_80163500(indices);
    }
    return group;
}

// @rename 0x80158834 __ct__Q217tPrimGroupSkinned12MatrixWeightFv
// @rename 0x80159608 SetMemImageParam__20pddiPrimBufferStreamFi
// @rename 0x80156B70 SetOffset__14pddiPrimBufferFi
// @rename 0x8015A25C HasMatrixGroups__17tPrimGroupSkinnedFv
// @rename 0x8015A264 FreePositions__17tPrimGroupSkinnedFv
