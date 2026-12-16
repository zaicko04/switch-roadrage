// UNIT-NOTE: the animation channel TU: .text 0x80167820-0x8016A570 (tTimeIndex, the vector/rotation/
// colour/visibility/entity channels and their loaders, then the weak tColourChannel accessors,
// static channel dtors and tSafeEntityCaster<tEntity>::Cast), .data 0x80252490-0x80252910
// (the reciprocal table, then RTTI/vtables), .sdata2 0x802AB998-0x802AB9B0.
#pragma fp_contract off
#define PURE3D_TCHUNKFILE_IMPL
#include "pure3d/tChannel.h"
#include "pure3d/tChunkFile.h"
#include "pure3d/tEntityStore.h"

// TODO(header): msl
extern "C" void* memcpy(void* dst, const void* src, unsigned long n);
// end TODO(header)

// radmath library functions called here (src/radcore/radmath); names from behaviour
// @rename 0x801A23BC FillRotateYZX__Q23rmt6MatrixFfff
// @rename 0x801A2F74 BuildFromAngleXYZ__Q23rmt10QuaternionFfff
// @rename 0x801A3084 ConvertToMatrix__Q23rmt10QuaternionCFPQ23rmt6Matrix
// @rename 0x801A3430 Slerp__Q23rmt10QuaternionFRCQ23rmt10QuaternionRCQ23rmt10Quaternionf
// @rename 0x801A3C6C ExtractEulerYZX__Q23rmt6VectorFRCQ23rmt6Matrix

// 1/n for the frame span between two keys (n < 64)
static float s_reciprocal[64] = {
    0.0f, 1.0f, 0.5f, 0.333333f, 0.25f, 0.2f, 0.166667f, 0.142857f,
    0.125f, 0.111111f, 0.1f, 0.090909f, 0.083333f, 0.076923f, 0.071429f, 0.066667f,
    0.0625f, 0.058824f, 0.055556f, 0.052632f, 0.05f, 0.047619f, 0.045455f, 0.043478f,
    0.041667f, 0.04f, 0.038462f, 0.037037f, 0.035714f, 0.034483f, 0.033333f, 0.032258f,
    0.03125f, 0.030303f, 0.029412f, 0.028571f, 0.027778f, 0.027027f, 0.026316f, 0.025641f,
    0.025f, 0.02439f, 0.02381f, 0.023256f, 0.022727f, 0.022222f, 0.021739f, 0.021277f,
    0.020833f, 0.020408f, 0.02f, 0.019608f, 0.019231f, 0.018868f, 0.018519f, 0.018182f,
    0.017857f, 0.017544f, 0.017241f, 0.016949f, 0.016667f, 0.016393f, 0.016129f, 0.015873f,
};

// 0x80167820
tTimeIndex::tTimeIndex(int count, bool temp) {
    m_frames = 0;
    m_temp = temp;
    if (temp) {
        m_frames = (unsigned short*)fn_801634D8(count * 2);
    } else {
        m_frames = new unsigned short[count];
    }
}

// 0x80167888
tTimeIndex::tTimeIndex(int count, tTimeIndex* src, bool temp) {
    m_temp = temp;
    if (src) {
        if (temp) {
            m_frames = (unsigned short*)fn_801634D8(count * 2);
        } else {
            m_frames = new unsigned short[count];
        }
        memcpy(m_frames, src->m_frames, count * 2);
    } else {
        if (temp) {
            m_frames = (unsigned short*)fn_801634D8(2 * 2);
        } else {
            m_frames = new unsigned short[2];
        }
        m_frames[0] = 0;
        m_frames[1] = 0xFFFF;
    }
}

// 0x80167958
tTimeIndex::~tTimeIndex() {
    if (m_frames) {
        if (m_temp) {
            fn_80163500(m_frames);
        } else {
            delete[] m_frames;
        }
    }
}

// 0x801679D4
// NONMATCHING: splitter artefact only. The trailing (dead) blr after the infinite loop is split
// off by dtk as a separate function fn_80167A54 (size 4); the code here is otherwise identical.
int tTimeIndex::FindIndex(int frame, int count) {
    int lo = 0;
    int hi = count - 1;
    int mid = hi / 2;
    if (frame >= 0xFFFF) {
        return hi;
    }
    while (true) {
        if (frame >= m_frames[mid] && frame < m_frames[mid + 1]) {
            return mid;
        }
        if (m_frames[mid] < frame) {
            lo = mid + 1;
        } else if (m_frames[mid] > frame) {
            hi = mid - 1;
        }
        mid = (lo + hi) / 2;
    }
}

// 0x80167A58
float tTimeIndex::GetDelta(float frame, int index) {
    return (frame - GetFrame(index)) * s_reciprocal[(GetFrame(index + 1) - GetFrame(index)) & 63];
}

// 0x80167AB0
tDynamicVectorChannel::tDynamicVectorChannel(int numFrames) {
    m_numFrames = numFrames;
    m_times = new tTimeIndex(m_numFrames + 1, false);
}

// 0x80167BD0
tVectorChannel3DOF::tVectorChannel3DOF(const tVectorChannel3DOF* src) : tDynamicVectorChannel(src) {
    if (src) {
        m_values = (rmt::Vector*)new char[(m_numFrames + 1) * sizeof(rmt::Vector)];
        memcpy(m_values, src->m_values, (m_numFrames + 1) * sizeof(rmt::Vector));
    } else {
        m_values = (rmt::Vector*)new char[2 * sizeof(rmt::Vector)];
        m_values[0].x = 0.0f;
        m_values[1].x = 0.0f;
        m_values[0].y = 0.0f;
        m_values[1].y = 0.0f;
        m_values[0].z = 0.0f;
        m_values[1].z = 0.0f;
    }
}

// 0x80167D30
tVectorChannel3DOF::~tVectorChannel3DOF() {
    delete[] (char*)m_values;
}

// 0x80167DD8
void tVectorChannel3DOF::SetKey(int index, unsigned short frame, const rmt::Vector* value) {
    if (index < m_numFrames && index >= 0) {
        m_times->m_frames[index] = frame;
        m_values[index] = *value;
    }
}

// 0x80167E24
// NONMATCHING: stack frame 0x18 too small (target has three extra inline-temp slots; same pattern in other channel users)
void tVectorChannel3DOF::GetValue(float frame, rmt::Vector* out) {
    int index = m_times->FindIndex((int)frame, m_numFrames);
    if (frame == m_times->GetFrame(index)) {
        out->x = m_values[index].x;
        out->y = m_values[index].y;
        out->z = m_values[index].z;
    } else {
        float t = m_times->GetDelta(frame, index);
        out->x = m_values[index].x + t * (m_values[index + 1].x - m_values[index].x);
        out->y = m_values[index].y + t * (m_values[index + 1].y - m_values[index].y);
        out->z = m_values[index].z + t * (m_values[index + 1].z - m_values[index].z);
    }
}

// 0x80167F7C
tVectorChannel1DOF::~tVectorChannel1DOF() {
    delete[] m_values;
}

// 0x80168024
// NONMATCHING: stack frame 0x18 too small (inline-temp slots), otherwise identical
void tVectorChannel1DOF::GetValue(float frame, rmt::Vector* out) {
    int index = m_times->FindIndex((int)frame, m_numFrames);
    float key = m_times->m_frames[index];
    if (m_hasDefault) {
        out->x = m_default.x;
        out->y = m_default.y;
        out->z = m_default.z;
    }
    if (frame == key) {
        ((float*)out)[m_component] = m_values[index];
    } else {
        float t = m_times->GetDelta(frame, index);
        ((float*)out)[m_component] = m_values[index] + t * (m_values[index + 1] - m_values[index]);
    }
}

// 0x80168164
void tStaticVectorChannel::GetValue(float frame, rmt::Vector* out) {
    out->x = m_value.x;
    out->y = m_value.y;
    out->z = m_value.z;
}

// 0x80168180
tRotationChannel::~tRotationChannel() {}

// 0x801681CC
tDynamicRotationChannel::~tDynamicRotationChannel() {
    delete m_times;
}

// 0x80168258
tQuaternionChannel::~tQuaternionChannel() {
    if (m_values) {
        delete[] (char*)m_values;
        m_values = 0;
    }
}

// 0x80168310
void tQuaternionChannel::GetEuler(float frame, rmt::Vector* out) {
    rmt::Quaternion q;
    rmt::Matrix m;
    Evaluate(frame, &q);
    q.ConvertToMatrix(&m);
    out->ExtractEulerYZX(m);
}

// 0x80168358
void tQuaternionChannel::GetQuaternion(float frame, rmt::Quaternion* out) {
    Evaluate(frame, out);
}

// 0x80168378
void tQuaternionChannel::GetMatrix(float frame, rmt::Matrix* out) {
    rmt::Quaternion q;
    Evaluate(frame, &q);
    q.ConvertToMatrix(out);
}

// 0x801683B4
// NONMATCHING: stack frame / register allocation around the slerp call
void tQuaternionChannel::Evaluate(float frame, rmt::Quaternion* out) {
    int index = m_times->FindIndex((int)frame, m_numFrames);
    if (frame == m_times->GetFrame(index)) {
        out->w = m_values[index].w;
        out->x = m_values[index].x;
        out->y = m_values[index].y;
        out->z = m_values[index].z;
    } else {
        out->Slerp(m_values[index], m_values[index + 1], m_times->GetDelta(frame, index));
    }
}

// 0x801684DC
tEulerChannel3DOF::tEulerChannel3DOF(const tEulerChannel3DOF* src) : tDynamicRotationChannel(src) {
    if (src) {
        m_values = new unsigned int[m_numFrames + 1];
        memcpy(m_values, src->m_values, (m_numFrames + 1) * sizeof(unsigned int));
    } else {
        m_values = new unsigned int[2];
        m_values[0] = 0;
        m_values[1] = 0;
    }
}

// 0x8016861C
tEulerChannel3DOF::~tEulerChannel3DOF() {
    if (m_values) {
        delete[] m_values;
        m_values = 0;
    }
}

// 0x801686D4
// NONMATCHING: register allocation (load order of m_times vs value)
void tEulerChannel3DOF::SetKey(int index, unsigned short frame, const unsigned int* value) {
    if (index < m_numFrames && index >= 0) {
        m_times->m_frames[index] = frame;
        m_values[index] = *value;
    }
}

// 0x8016870C
void tEulerChannel3DOF::GetEuler(float frame, rmt::Vector* out) {
    Evaluate(frame, out);
}

// 0x8016872C
void tEulerChannel3DOF::GetQuaternion(float frame, rmt::Quaternion* out) {
    rmt::Vector v;
    Evaluate(frame, &v);
    out->BuildFromAngleXYZ(v.x, v.y, v.z);
}

// 0x80168770
void tEulerChannel3DOF::GetMatrix(float frame, rmt::Matrix* out) {
    rmt::Vector v;
    Evaluate(frame, &v);
    out->FillRotateYZX(v.x, v.y, v.z);
}

// 0x801687B4
// NONMATCHING: stack frame 0x20 too small (inline temps) and some scheduling
void tEulerChannel3DOF::Evaluate(float frame, rmt::Vector* out) {
    int index = m_times->FindIndex((int)frame, m_numFrames);
    unsigned int a = m_values[index];
    if (frame == m_times->GetFrame(index)) {
        out->x = 0.0000958738f * ((a << 21) >> 16);
        out->y = 0.0000958738f * (((a << 10) & 0xFFE00000) >> 16);
        out->z = 0.0000958738f * ((a & 0xFFC00000) >> 16);
    } else {
        unsigned int b = m_values[index + 1];
        float t = m_times->GetDelta(frame, index);
        unsigned int bx = b << 21;
        unsigned int ax = a << 21;
        out->x = 0.0000958738f * (((int)ax >> 16) + t * ((int)(bx - ax) >> 16));
        out->y = 0.0000958738f * (((int)((a << 10) & 0xFFE00000) >> 16) +
                                  t * ((int)(((b << 10) & 0xFFE00000) - ((a << 10) & 0xFFE00000)) >> 16));
        out->z = 0.0000958738f * (((int)(a & 0xFFC00000) >> 16) +
                                  t * ((int)((b & 0xFFC00000) - (a & 0xFFC00000)) >> 16));
    }
}

// 0x801689D0
tEulerChannel1DOF::~tEulerChannel1DOF() {
    if (m_values) {
        delete[] m_values;
        m_values = 0;
    }
}

// 0x80168A88
void tEulerChannel1DOF::GetEuler(float frame, rmt::Vector* out) {
    Evaluate(frame, out);
}

// 0x80168AA8
void tEulerChannel1DOF::GetQuaternion(float frame, rmt::Quaternion* out) {
    rmt::Vector v;
    Evaluate(frame, &v);
    out->BuildFromAngleXYZ(v.x, v.y, v.z);
}

// 0x80168AEC
void tEulerChannel1DOF::GetMatrix(float frame, rmt::Matrix* out) {
    rmt::Vector v;
    Evaluate(frame, &v);
    out->FillRotateYZX(v.x, v.y, v.z);
}

// 0x80168B30
// NONMATCHING: stack frame 0x58 vs 0x78 (four unexplained inline-temp slots, as in 3DOF), code otherwise identical
void tEulerChannel1DOF::Evaluate(float frame, rmt::Vector* out) {
    int index = m_times->FindIndex((int)frame, m_numFrames);
    float key = m_times->m_frames[index];
    if (m_hasDefault) {
        out->x = m_default.x;
        out->y = m_default.y;
        out->z = m_default.z;
    }
    if (frame == key) {
        ((float*)out)[m_component] = 0.0000958738f * m_values[index];
    } else {
        float t = m_times->GetDelta(frame, index);
        unsigned int a = m_values[index] << 16;
        unsigned int b = m_values[index + 1] << 16;
        ((float*)out)[m_component] = 0.0000958738f * (((int)a >> 16) + t * ((int)(b - a) >> 16));
    }
}

// 0x80168CCC
void tStaticQuaternionChannel::GetEuler(float frame, rmt::Vector* out) {
    rmt::Matrix m;
    m_value.ConvertToMatrix(&m);
}

// 0x80168CF4
void tStaticQuaternionChannel::GetQuaternion(float frame, rmt::Quaternion* out) {
    out->w = m_value.w;
    out->x = m_value.x;
    out->y = m_value.y;
    out->z = m_value.z;
}

// 0x80168D18
void tStaticQuaternionChannel::GetMatrix(float frame, rmt::Matrix* out) {
    m_value.ConvertToMatrix(out);
}

// 0x80168D3C
void tStaticEulerChannel::GetEuler(float frame, rmt::Vector* out) {
    out->x = m_value.x;
    out->y = m_value.y;
    out->z = m_value.z;
}

// 0x80168D58
void tStaticEulerChannel::GetQuaternion(float frame, rmt::Quaternion* out) {
    out->BuildFromAngleXYZ(m_value.x, m_value.y, m_value.z);
}

// 0x80168D8C
void tStaticEulerChannel::GetMatrix(float frame, rmt::Matrix* out) {
    out->FillRotateYZX(m_value.x, m_value.y, m_value.z);
}

#pragma auto_inline off
// 0x80168DC0
// NONMATCHING: one instruction scheduling difference
tColourChannel::tColourChannel(int numFrames, bool temp) {
    m_numFrames = numFrames;
    m_temp = temp;
    if (temp) {
        m_times = new (fn_801634D8(sizeof(tTimeIndex))) tTimeIndex(m_numFrames + 1, true);
        m_values = (tColour*)fn_801634D8((m_numFrames + 1) * sizeof(tColour));
    } else {
        m_times = new tTimeIndex(m_numFrames + 1, false);
        m_values = new tColour[m_numFrames + 1];
    }
    m_times->m_frames[m_numFrames] = 0xFFFF;
    m_values[m_numFrames] = tColour(0xFFFFFFFF);
}
#pragma auto_inline reset

// 0x80168EF4
// NONMATCHING: one instruction scheduling difference
tColourChannel::tColourChannel(const tColourChannel* src, bool temp) {
    m_temp = temp;
    if (src) {
        m_numFrames = src->m_numFrames;
        if (temp) {
            m_times = new (fn_801634D8(sizeof(tTimeIndex))) tTimeIndex(m_numFrames + 1, src->m_times, true);
            m_values = (tColour*)fn_801634D8((m_numFrames + 1) * sizeof(tColour));
        } else {
            m_times = new tTimeIndex(m_numFrames + 1, src->m_times, true);
            m_values = new tColour[m_numFrames + 1];
        }
        memcpy(m_values, src->m_values, (m_numFrames + 1) * sizeof(tColour));
    } else {
        m_numFrames = 1;
        if (temp) {
            m_times = new (fn_801634D8(sizeof(tTimeIndex))) tTimeIndex(2, 0, true);
            m_values = (tColour*)fn_801634D8(2 * sizeof(tColour));
        } else {
            m_times = new tTimeIndex(2, 0, false);
            m_values = new tColour[2];
        }
        m_values[0] = tColour(0xFFFFFFFF);
        m_values[1] = m_values[0];
    }
}

// 0x801690C0
tColourChannel::~tColourChannel() {
    if (m_temp) {
        m_times->~tTimeIndex();
        fn_80163500(m_times);
        fn_80163500(m_values);
    } else {
        delete m_times;
        delete[] m_values;
    }
}

// 0x8016917C
// NONMATCHING: colour interpolation expression shape not found (49%)
void tColourChannel::GetValue(float frame, tColour* out) {
    int index = m_times->FindIndex((int)frame, m_numFrames);
    if (frame == m_times->GetFrame(index)) {
        *out = m_values[index];
    } else {
        tColour a = m_values[index];
        tColour b = m_values[index + 1];
        float t = m_times->GetDelta(frame, index);
        int ra = (a.c >> 16) & 0xFF;
        int ga = (a.c >> 8) & 0xFF;
        int ba = a.c & 0xFF;
        int rb = (b.c >> 16) & 0xFF;
        int gb = (b.c >> 8) & 0xFF;
        int bb = b.c & 0xFF;
        *out = tColour((int)(ra + t * (rb - ra)), (int)(ga + t * (gb - ga)), (int)(ba + t * (bb - ba)));
    }
}

// 0x8016935C
// NONMATCHING: one register swap
tVectorChannel* tVectorChannelLoader::Load(tChunkFile* file) {
    if (file->GetCurrentID() != 0x4702) {
        return 0;
    }
    char name[128];
    file->GetPString(name);
    file->GetLong();
    m_version = file->GetLong();
    file->BeginChunk();
    tVectorChannel* channel = LoadChannel(file);
    file->EndChunk();
    return channel;
}

// 0x80169444
bool tVectorChannelLoader::CheckChunkID(unsigned int id) {
    switch (id) {
    case 0x4800:
    case 0x4801:
    case 0x4804:
        return true;
    }
    return false;
}

// 0x80169474
// NONMATCHING: register allocation / scheduling in the per-type switch
tVectorChannel* tVectorChannelLoader::LoadChannel(tChunkFile* file) {
    switch (file->GetCurrentID()) {
    case 0x4800: {
        int numFrames = file->GetLong();
        tVectorChannel1DOF* channel = new tVectorChannel1DOF(numFrames);
        channel->m_component = file->GetLong();
        channel->m_hasDefault = file->GetLong();
        if (channel->m_hasDefault == 3) {
            channel->m_default.x = file->GetFloat();
            channel->m_default.y = file->GetFloat();
            channel->m_default.z = file->GetFloat();
        }
        unsigned short* frames = channel->m_times->m_frames;
        file->GetData(frames, numFrames, 2);
        file->GetData(channel->m_values, numFrames, 4);
        frames[numFrames] = 0xFFFF;
        channel->m_values[numFrames] = channel->m_values[numFrames - 1];
        return channel;
    }
    case 0x4801: {
        int numFrames = file->GetLong();
        tVectorChannel3DOF* channel = new tVectorChannel3DOF(numFrames);
        unsigned short* frames = channel->m_times->m_frames;
        file->GetData(frames, numFrames, 2);
        file->GetData(channel->m_values, numFrames * 3, 4);
        frames[numFrames] = 0xFFFF;
        channel->m_values[numFrames] = channel->m_values[numFrames - 1];
        return channel;
    }
    case 0x4804: {
        tStaticVectorChannel* channel = new tStaticVectorChannel;
        channel->m_value.x = file->GetFloat();
        channel->m_value.y = file->GetFloat();
        channel->m_value.z = file->GetFloat();
        return channel;
    }
    }
    return 0;
}

// 0x80169828
tRotationChannel* tRotationChannelLoader::Load(tChunkFile* file) {
    if (file->GetCurrentID() != 0x4702) {
        return 0;
    }
    char name[128];
    file->GetPString(name);
    file->GetLong();
    m_version = file->GetLong();
    file->BeginChunk();
    tRotationChannel* channel = LoadChannel(file);
    file->EndChunk();
    return channel;
}

// 0x80169910
bool tRotationChannelLoader::CheckChunkID(unsigned int id) {
    switch (id) {
    case 0x4802:
    case 0x4803:
    case 0x4805:
    case 0x4806:
    case 0x4807:
        return true;
    }
    return false;
}

// 0x80169940
// NONMATCHING: one register swap
tRotationChannel* tRotationChannelLoader::LoadChannel(tChunkFile* file) {
    switch (file->GetCurrentID()) {
    case 0x4806: {
        int numFrames = file->GetLong();
        tQuaternionChannel* channel = new tQuaternionChannel(numFrames);
        unsigned short* frames = channel->m_times->m_frames;
        file->GetData(frames, numFrames, 2);
        file->GetData(channel->m_values, numFrames * 4, 4);
        frames[numFrames] = 0xFFFF;
        channel->m_values[numFrames] = channel->m_values[numFrames - 1];
        return channel;
    }
    case 0x4802: {
        int numFrames = file->GetLong();
        tEulerChannel1DOF* channel = new tEulerChannel1DOF(numFrames);
        channel->m_component = file->GetLong();
        channel->m_hasDefault = file->GetLong();
        channel->m_default.x = file->GetFloat();
        channel->m_default.y = file->GetFloat();
        channel->m_default.z = file->GetFloat();
        unsigned short* frames = channel->m_times->m_frames;
        file->GetData(frames, numFrames, 2);
        file->GetData(channel->m_values, numFrames, 2);
        frames[numFrames] = 0xFFFF;
        channel->m_values[numFrames] = channel->m_values[numFrames - 1];
        return channel;
    }
    case 0x4803: {
        int numFrames = file->GetLong();
        tEulerChannel3DOF* channel = new tEulerChannel3DOF(numFrames);
        unsigned short* frames = channel->m_times->m_frames;
        file->GetData(frames, numFrames, 2);
        file->GetData(channel->m_values, numFrames, 4);
        frames[numFrames] = 0xFFFF;
        channel->m_values[numFrames] = channel->m_values[numFrames - 1];
        return channel;
    }
    case 0x4807: {
        tStaticQuaternionChannel* channel = new tStaticQuaternionChannel;
        channel->m_value.w = file->GetFloat();
        channel->m_value.x = file->GetFloat();
        channel->m_value.y = file->GetFloat();
        channel->m_value.z = file->GetFloat();
        return channel;
    }
    case 0x4805: {
        tStaticEulerChannel* channel = new tStaticEulerChannel;
        channel->m_value.x = file->GetFloat();
        channel->m_value.y = file->GetFloat();
        channel->m_value.z = file->GetFloat();
        return channel;
    }
    }
    return 0;
}

// 0x80169EDC
// NONMATCHING: frame 0x38 vs 0x30; target keeps the channel in the new-expression register (r29), we copy it to r30 (98%)
tColourChannel* tColourChannelLoader::Load(tChunkFile* file, bool temp) {
    if (file->GetCurrentID() != 0x4216) {
        return 0;
    }
    int numFrames = file->GetLong();
    tColourChannel* channel;
    if (temp) {
        channel = new (fn_801634D8(sizeof(tColourChannel))) tColourChannel(numFrames, true);
    } else {
        channel = new tColourChannel(numFrames, false);
    }
    unsigned short* frames = channel->m_times->m_frames;
    file->GetData(frames, numFrames, 2);
    file->GetData(channel->m_values, numFrames, 4);
    frames[numFrames] = 0xFFFF;
    channel->m_values[numFrames] = channel->m_values[numFrames - 1];
    return channel;
}

// 0x8016A00C
tVisibilityChannel::tVisibilityChannel() {
    m_uid = 0;
    m_visible = true;
    m_numFrames = 0;
    m_frames = 0;
}

// 0x8016A038
void tVisibilityChannel::SetUID(unsigned long long uid) {
    m_uid = uid;
}

// 0x8016A044
void tVisibilityChannel::SetVisible(short visible) {
    bool b;
    if (visible == 0) {
        b = false;
    } else {
        b = true;
    }
    m_visible = b;
}

// 0x8016A060
void tVisibilityChannel::SetNumFrames(int count) {
    m_numFrames = count;
    m_frames = new int[count];
}

// 0x8016A098
void tVisibilityChannel::SetFrame(int index, int frame) {
    m_frames[index] = frame;
}

// 0x8016A0A8
int tVisibilityChannel::GetFrame(int index) {
    return m_frames[index];
}

// 0x8016A0B8
tVisibilityChannel::~tVisibilityChannel() {
    delete m_frames;
}

// 0x8016A118
tEntityChannel::~tEntityChannel() {
    for (int i = 0; i < m_numFrames; i++) {
        if (m_values[i]) {
            m_values[i]->Release();
        }
    }
    m_numFrames = 0;
    if (m_times) {
        delete m_times;
    }
    if (m_values) {
        delete[] m_values;
    }
    m_times = 0;
    m_values = 0;
}

// 0x8016A1F0
void tEntityChannel::GetValue(float frame, tEntity** out) {
    if (out) {
        int index = m_times->FindIndex((int)frame, m_numFrames);
        *out = m_values[index];
    }
}

// 0x8016A250
// NONMATCHING: stack slots of the GetPString buffer (tChunkFile inline shape)
tEntityChannel* tEntityChannel::Load(tChunkFile* file, tEntityStore* store) {
    if (file->GetCurrentID() != 0x42A0) {
        return 0;
    }
    int numFrames = file->GetLong();
    tEntityChannel* channel = new tEntityChannel(numFrames);
    unsigned short* frames = channel->m_times->m_frames;
    file->GetData(frames, numFrames, 2);
    for (int i = 0; i < numFrames; i++) {
        char name[128];
        file->GetPString(name);
        channel->m_values[i] = store->FindUID<tEntity>(tName::MakeUID(name));
        if (channel->m_values[i]) {
            channel->m_values[i]->AddRef();
        }
    }
    frames[numFrames] = 0xFFFF;
    channel->m_values[numFrames] = channel->m_values[numFrames - 1];
    return channel;
}

// @rename 0x8016A42C SetFrame__14tColourChannelFiUs
// @rename 0x8016A440 SetValue__14tColourChannelFiP7tColour
// @rename 0x8016A454 __dt__19tStaticEulerChannelFv
// @rename 0x8016A4B0 __dt__24tStaticQuaternionChannelFv
// @rename 0x8016A50C __dt__20tStaticVectorChannelFv
// @rename 0x8016A568 Cast__27tSafeEntityCaster<7tEntity>FP7tEntity
// @rename 0x80167B44 __dt__21tDynamicVectorChannelFv
