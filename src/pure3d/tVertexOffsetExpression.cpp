// UNIT-NOTE: the vertex offset expression TU: .text 0x80179DAC-0x8017B180 (tVertexOffsetExpression,
// tVertexOffsetExpressionLoader, tVertexOffsetExpressionMixer, then the weak
// ~tVertexOffsetExpressionLoader at 0x8017B0FC), .data 0x80255960-0x80255BD0 (vtables
// tVertexOffsetExpressionMixer 0x80255AC8, tVertexOffsetExpressionLoader 0x80255B88,
// tVertexOffsetExpression 0x80255BB8), .sdata2 0x802ABA80-0x802ABA90.
#pragma fp_contract off
#define PURE3D_TCHUNKFILE_IMPL
// the Offset copy and o.offset assignment are float-wise (lfs/stfs) in the original
#define RMT_VECTOR_ASSIGN
#include "pure3d/tVertexOffsetExpression.h"
#include "pure3d/tChunkFile.h"
#include "pure3d/tPolySkin.h"
#include "pure3d/tPrimGroup.h"
#include "pure3d/tDrawable.h"

extern "C" void* memset(void* dst, int c, unsigned long n);
extern "C" void* memcpy(void* dst, const void* src, unsigned long n);
extern "C" void qsort(void* base, unsigned long count, unsigned long size,
                      int (*compare)(const void*, const void*));

namespace rmt {
inline float Fabs(float f) {
    unsigned int i = *(unsigned int*)&f & 0x7FFFFFFF;
    return *(float*)&i;
}
} // namespace rmt

// 0x80179DAC
tVertexOffsetExpression::~tVertexOffsetExpression() {
    delete[] m_indices;
    delete[] m_weights;
    m_count = 0;
    m_indices = 0;
    m_weights = 0;
}

// 0x80179E44
tVertexOffsetExpressionLoader::tVertexOffsetExpressionLoader() : tSimpleChunkHandler(0x4A82) {}

// 0x80179EA0
tEntity* tVertexOffsetExpressionLoader::LoadObject(tChunkFile* file, tEntityStore* store) {
    char name[256];
    file->GetString(name);
    tVertexOffsetExpression* expression = new tVertexOffsetExpression;
    expression->SetName(name);
    expression->m_count = file->GetLong();
    expression->m_weights = new float[expression->m_count];
    expression->m_indices = new unsigned int[expression->m_count];
    unsigned int i;
    for (i = 0; i < expression->m_count; i++) {
        expression->m_weights[i] = file->GetFloat();
    }
    for (i = 0; i < expression->m_count; i++) {
        expression->m_indices[i] = file->GetLong();
    }
    return expression;
}

// 0x8017A03C
tVertexOffsetExpressionMixer::tVertexOffsetExpressionMixer() {
    m_basePositions = 0;
    m_positions = 0;
    m_target = 0;
    m_numBins = 0;
    m_numOffsets = 0;
}

// 0x8017A090
tVertexOffsetExpressionMixer::~tVertexOffsetExpressionMixer() {
    float pad[2];
    tPolySkin* skin = (tPolySkin*)m_target;
    if (skin) {
        for (int i = 0; i < skin->m_numPrimGroups; i++) {
            delete[] m_basePositions[i];
            delete[] m_positions[i];
        }
    }
    delete[] m_basePositions;
    delete[] m_positions;
    delete[] m_offsets;
    if (m_target) {
        m_target->Release();
    }
}

// 0x8017A164
bool tVertexOffsetExpressionMixer::ValidGroup(tExpressionGroup* group) {
    int count = group->GetNumStages();
    for (int i = 0; i < count; i++) {
        tAnimation* stage = group->m_stages[i];
        if (dynamic_cast<tVertexOffsetExpression*>(stage) == 0) {
            return false;
        }
    }
    return true;
}

// 0x8017A1F4
bool tVertexOffsetExpressionMixer::ValidTarget(tEntity* entity) {
    if (dynamic_cast<tDrawable*>(entity) == 0) {
        return false;
    }
    return true;
}

// A free inline, not tPolySkin::GetPrimGroup: the member accessor (one more inline level) moves the
// loaded group through r3 and costs SetTarget its match.
inline tPrimGroupSkinned* GetSkinPrimGroup(tPolySkin* skin, int i) {
    return (tPrimGroupSkinned*)skin->m_primGroups[i];
}

// 0x8017A23C
void tVertexOffsetExpressionMixer::SetTarget(tDrawable* target) {
    float pad[2];
    if (target) {
        target->AddRef();
    }
    if (m_target) {
        m_target->Release();
    }
    m_target = target;
    tPolySkin* skin = dynamic_cast<tPolySkin*>(m_target);
    int count = skin->m_numPrimGroups;
    if (m_basePositions == 0) {
        m_basePositions = new rmt::Vector*[count];
        m_positions = new rmt::Vector*[count];
    }
    for (int i = 0; i < count; i++) {
        tPrimGroupSkinned* group = GetSkinPrimGroup(skin, i);
        int numVertices = group->m_numVertices;
        if (group->HasMatrixGroups()) {
            m_basePositions[i] = new rmt::Vector[numVertices];
            m_positions[i] = new rmt::Vector[numVertices];
            group->GetPositions(0, numVertices, m_basePositions[i]);
            group->GetPositions(0, numVertices, m_positions[i]);
            group->FreePositions();
        } else {
            m_basePositions[i] = 0;
            m_positions[i] = 0;
        }
    }
    AssignBins();
    m_upToDate = false;
}

// 0x8017A3F0
// NONMATCHING: 97%, the unrolled stage-index loops pick their counter/offset registers in a
// different order
void tVertexOffsetExpressionMixer::AssignBins() {
    unsigned int count = m_group->m_numStages;
    unsigned int used[3];
    float pad[7];
    memset(used, 0, sizeof(used));
    int* indices = new int[count];
    memset(indices, 0, count * sizeof(int));
    for (unsigned int i = 0; i < count; i++) {
        int index = m_group->m_stageIndices[i];
        indices[i] = index;
        used[index] = 1;
    }
    for (unsigned int bin = 0; bin < 3; bin++) {
        if (used[bin] == 0) {
            for (unsigned int i = 0; i < count; i++) {
                if ((int)(bin + 1) == indices[i]) {
                    indices[i] = bin;
                    used[bin] = 1;
                    used[bin + 1] = 0;
                }
            }
        }
    }
    for (unsigned int b = 0; b < 3; b++) {
        if (used[b] == 1) {
            m_numBins++;
        }
    }
    for (unsigned int i = 0; i < count; i++) {
        m_group->m_stageIndices[i] = indices[i];
    }
    delete[] indices;
    BuildOffsets();
}

// 0x8017A7A0
void tVertexOffsetExpressionMixer::RestorePositions() {
    float pad[6];
    tPolySkin* skin = (tPolySkin*)m_target;
    for (int i = 0; i < skin->m_numPrimGroups; i++) {
        if (m_positions[i]) {
            tPrimGroupSkinned* group = (tPrimGroupSkinned*)skin->m_primGroups[i];
            group->SetPositions(0, group->m_numVertices, m_basePositions[i]);
            unsigned long size = ((tPrimGroupSkinned*)skin->m_primGroups[i])->m_numVertices * sizeof(rmt::Vector);
            memcpy(m_positions[i], m_basePositions[i], size);
        }
    }
}

// The expression key at or above the weight (the last key past the end).
inline float UpperKey(tVertexOffsetExpression* expression, float weight) {
    int count = expression->m_count;
    for (int k = 0; k < count; k++) {
        if (expression->m_weights[k] >= weight) {
            return expression->m_weights[k];
        }
    }
    return expression->m_weights[count - 1];
}

// The expression key below the weight (0 before the first).
inline float LowerKey(tVertexOffsetExpression* expression, float weight) {
    for (int k = (int)expression->m_count - 1; k >= 0; k--) {
        if (expression->m_weights[k] < weight) {
            return expression->m_weights[k];
        }
    }
    return 0.0f;
}

// 0x8017A860
// NONMATCHING: 95%, frame 0x78 too small (the original has more inline temporaries: Fabs at
// 0x54, sums/totals at 0x98/0x8c) and the offset/end/mask registers rotate
void tVertexOffsetExpressionMixer::Apply() {
    if (m_upToDate) {
        return;
    }
    RestorePositions();
    rmt::Vector sums[3];
    float totals[3] = {0.0f, 0.0f, 0.0f};
    memset(sums, 0, sizeof(sums));
    Offset* offset = m_offsets;
    Offset* end = m_offsets + m_numOffsets;
    unsigned int mask = 0;
    int i;
    for (i = 0; i < m_group->m_numStages; i++) {
        if (m_weights1[i] != 0.0f) {
            mask |= 1 << i;
        }
    }
    if (mask == 0) {
        m_upToDate = true;
        return;
    }
    while (offset < end) {
        rmt::Vector* vertex = offset->vertex;
        do {
            int stage = offset->stage;
            if (mask & (1 << stage)) {
                int bin = m_group->m_stageIndices[stage];
                float weight = m_weights1[stage];
                tVertexOffsetExpression* expression =
                    (tVertexOffsetExpression*)m_group->m_stages[stage];
                float absWeight = rmt::Fabs(weight);
                float upper = UpperKey(expression, absWeight);
                rmt::Vector* sum = &sums[bin];
                float* total = &totals[bin];
                Offset* prev = offset;
                bool done = false;
                bool notUpper;
                do {
                    float key = offset->key;
                    if (key != upper) {
                        notUpper = true;
                    } else {
                        notUpper = false;
                    }
                    if (key < absWeight) {
                        prev = offset;
                    } else if (prev == offset) {
                        done = true;
                        if (!notUpper) {
                            float lower = LowerKey(expression, absWeight);
                            float t = (absWeight - lower) / (key - lower) * weight;
                            sum->x += offset->offset.x * t;
                            sum->y += offset->offset.y * t;
                            sum->z += offset->offset.z * t;
                            *total += absWeight;
                        }
                    } else {
                        done = true;
                        float t = (absWeight - prev->key) / (key - prev->key);
                        if (notUpper) {
                            float s = t * weight;
                            sum->x += prev->offset.x * s;
                            sum->y += prev->offset.y * s;
                            sum->z += prev->offset.z * s;
                        } else {
                            float u = 1.0f - t;
                            sum->x += (prev->offset.x * u + offset->offset.x * t) * weight;
                            sum->y += (prev->offset.y * u + offset->offset.y * t) * weight;
                            sum->z += (prev->offset.z * u + offset->offset.z * t) * weight;
                        }
                        *total += absWeight;
                    }
                    offset++;
                } while (!done && stage == offset->stage && offset->vertex == vertex);
                if (!done && !notUpper) {
                    sum->x += offset[-1].offset.x * weight;
                    sum->y += offset[-1].offset.y * weight;
                    sum->z += offset[-1].offset.z * weight;
                    *total += absWeight;
                } else {
                    while (offset->stage == stage && offset->vertex == vertex) {
                        offset++;
                    }
                }
            } else {
                offset++;
            }
        } while (offset->vertex == vertex);
        for (i = 0; i < m_numBins; i++) {
            if (totals[i] > 0.0f) {
                float scale = 1.0f / totals[i];
                vertex->x += sums[i].x * scale;
                vertex->y += sums[i].y * scale;
                vertex->z += sums[i].z * scale;
                sums[i].x = 0.0f;
                sums[i].y = 0.0f;
                sums[i].z = 0.0f;
                totals[i] = 0.0f;
            }
        }
    }
    tPolySkin* skin = (tPolySkin*)m_target;
    for (i = 0; i < skin->m_numPrimGroups; i++) {
        if (m_positions[i]) {
            tPrimGroupSkinned* group = (tPrimGroupSkinned*)skin->m_primGroups[i];
            group->SetPositions(0, group->m_numVertices, m_positions[i]);
        }
    }
    m_upToDate = true;
}

// 0x8017AD84
// NONMATCHING: 94%, logic and copy shapes match; frame 0x50 too small (Offset temporary at 0x54
// vs 0x14) and the nested loop counters/offsets get different registers (the original keeps
// separate induction registers for m_indices[j] and m_weights[j], one more saved GPR, r16)
void tVertexOffsetExpressionMixer::BuildOffsets() {
    tPolySkin* skin = (tPolySkin*)m_target;
    int numStages = m_group->m_numStages;
    int i;
    for (i = 0; i < numStages; i++) {
        tVertexOffsetExpression* expression = (tVertexOffsetExpression*)m_group->m_stages[i];
        for (unsigned int j = 0; j < expression->m_count; j++) {
            unsigned int id = expression->m_indices[j];
            for (int p = 0; p < skin->m_numPrimGroups; p++) {
                tPrimGroupSkinned* group = (tPrimGroupSkinned*)skin->m_primGroups[p];
                for (unsigned int g = 0; g < group->m_numGroups; g++) {
                    if (id == (unsigned int)group->m_groups[g]->m_unk4) {
                        tPrimGroupSkinned::MatrixGroup* matrixGroup = group->GetMatrixGroup(g);
                        m_numOffsets += matrixGroup->m_count;
                    }
                }
            }
        }
    }
    m_offsets = new Offset[m_numOffsets];
    int n = 0;
    for (i = 0; i < numStages; i++) {
        tVertexOffsetExpression* expression = (tVertexOffsetExpression*)m_group->m_stages[i];
        for (unsigned int j = 0; j < expression->m_count; j++) {
            unsigned int id = expression->m_indices[j];
            float key = expression->m_weights[j];
            for (int p = 0; p < skin->m_numPrimGroups; p++) {
                tPrimGroupSkinned* group = (tPrimGroupSkinned*)skin->m_primGroups[p];
                for (unsigned int g = 0; g < group->m_numGroups; g++) {
                    if (id == (unsigned int)group->m_groups[g]->m_unk4) {
                        tPrimGroupSkinned::MatrixGroup* matrixGroup = group->GetMatrixGroup(g);
                        for (unsigned int w = 0; w < (unsigned int)matrixGroup->m_count; w++) {
                            int matrix = matrixGroup->m_weights[w].m_matrix;
                            Offset o;
                            o.stage = i;
                            o.key = key;
                            o.offset = *(rmt::Vector*)matrixGroup->m_weights[w].m_weight;
                            o.vertex = m_positions[p] + matrix;
                            m_offsets[n++] = o;
                        }
                    }
                }
            }
        }
    }
    qsort(m_offsets, m_numOffsets, sizeof(Offset), Offset::Compare);
}

// @rename 0x8017B064 __ct__Q228tVertexOffsetExpressionMixer6OffsetFv
// @rename 0x8017B080 Compare__Q228tVertexOffsetExpressionMixer6OffsetFPCvPCv
// @rename 0x8017B0F4 GetTarget__28tVertexOffsetExpressionMixerFv
// @rename 0x8017B0FC __dt__29tVertexOffsetExpressionLoaderFv
