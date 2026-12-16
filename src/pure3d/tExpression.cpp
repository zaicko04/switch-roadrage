// UNIT-NOTE: the expression TU: .text 0x8016D2C4-0x8016E6B0 (tExpressionPreset, tExpressionGroup,
// tExpressionMixer, tExpressionPresetLoader, tExpressionGroupLoader + tExpressionStore,
// tExpressionMixerLoader, then the weak loader dtors and tSafeEntityCaster<tExpressionGroup>::Cast),
// .data 0x80253410-0x80253760.
#define PURE3D_TCHUNKFILE_IMPL
#include "pure3d/tExpression.h"
#include "pure3d/tLoadManager.h"
#include "pure3d/tDrawable.h"

#include "pure3d/tPoseExpressionMixer.h"
#include "pure3d/tVertexOffsetExpression.h"


// 0x8016D2C4
tExpressionPreset::tExpressionPreset(int numExpressions)
    : m_uid(0), m_numExpressions(numExpressions), m_expressionUIDs(0), m_values0(0), m_values1(0) {
    m_expressionUIDs = new tUID[m_numExpressions];
    m_values0 = new float[m_numExpressions];
    m_values1 = new float[m_numExpressions];
    for (int i = 0; i < m_numExpressions; i++) {
        m_expressionUIDs[i] = 0;
        m_values0[i] = 0.0f;
        m_values1[i] = 1.0f;
    }
}

// 0x8016D3A0
tExpressionPreset::~tExpressionPreset() {
    if (m_expressionUIDs) {
        delete[] m_expressionUIDs;
        m_expressionUIDs = 0;
    }
    if (m_values0) {
        delete[] m_values0;
        m_values0 = 0;
    }
    if (m_values1) {
        delete[] m_values1;
        m_values1 = 0;
    }
}

// 0x8016D440
tExpressionGroup::tExpressionGroup(int numStages, int numPresets)
    : m_numStages(numStages), m_stages(0), m_stageIndices(0), m_numPresets(numPresets),
      m_presets(0), m_targetUID(0) {
    m_stages = new tAnimation*[m_numStages];
    m_stageIndices = new int[m_numStages];
    int i;
    for (i = 0; i < m_numStages; i++) {
        m_stages[i] = 0;
        m_stageIndices[i] = 0;
    }
    m_presets = new tExpressionPreset*[m_numPresets];
    for (i = 0; i < m_numPresets; i++) {
        m_presets[i] = 0;
    }
}

// 0x8016D558
tExpressionGroup::~tExpressionGroup() {
    int i;
    if (m_stages) {
        for (i = 0; i < m_numStages; i++) {
            if (m_stages[i]) {
                m_stages[i]->Release();
                m_stages[i] = 0;
            }
        }
        delete[] m_stages;
        m_stages = 0;
    }
    if (m_stageIndices) {
        delete[] m_stageIndices;
        m_stageIndices = 0;
    }
    if (m_presets) {
        for (i = 0; i < m_numPresets; i++) {
            if (m_presets[i]) {
                delete m_presets[i];
                m_presets[i] = 0;
            }
        }
        delete[] m_presets;
        m_presets = 0;
    }
}

// 0x8016D698
tAnimation* tExpressionGroup::FindStage(tUID uid, int* index) {
    for (int i = 0; i < m_numStages; i++) {
        if (m_stages[i]->GetUID() == uid) {
            *index = i;
            return m_stages[i];
        }
    }
    *index = -1;
    return 0;
}

// 0x8016D700
tExpressionMixer::tExpressionMixer() {
    m_group = 0;
    m_weights0 = 0;
    m_weights1 = 0;
    m_upToDate = false;
}

// 0x8016D750
tExpressionMixer::~tExpressionMixer() {
    if (m_group) {
        m_group->Release();
        m_group = 0;
    }
    if (m_weights0) {
        delete[] m_weights0;
        m_weights0 = 0;
    }
    if (m_weights1) {
        delete[] m_weights1;
        m_weights1 = 0;
    }
}

// TODO(header): tRefCounted's assign helper (pure3d/tRefCounted.h has no template). Taking the
// source by const reference gives the original's 8-byte frame slot.
template <class T>
inline void ExprAssign(T*& dst, T* const& src) {
    if (src) {
        src->AddRef();
    }
    if (dst) {
        dst->Release();
    }
    dst = src;
}
// end TODO(header)

// 0x8016D7FC
void tExpressionMixer::SetGroup(tExpressionGroup* group) {
    if (m_weights0) {
        delete[] m_weights0;
        m_weights0 = 0;
    }
    if (m_weights1) {
        delete[] m_weights1;
        m_weights1 = 0;
    }
    ExprAssign(m_group, group);
    int count = GetNumStages();
    m_weights0 = new float[count];
    m_weights1 = new float[count];
    for (int i = 0; i < count; i++) {
        m_weights0[i] = 0.0f;
        m_weights1[i] = 0.0f;
    }
    m_upToDate = false;
}

// 0x8016D9E4
void tExpressionMixer::SetWeight0(tUID uid, float weight) {
    int index;
    m_group->FindStage(uid, &index);
    float& w = m_weights0[index];
    if (weight != w) {
        w = weight;
        m_upToDate = false;
    }
}

// 0x8016DA60
void tExpressionMixer::SetWeight1(tUID uid, float weight) {
    int index;
    m_group->FindStage(uid, &index);
    float& w = m_weights1[index];
    if (weight != w) {
        w = weight;
        m_upToDate = false;
    }
}

// 0x8016DADC
void tExpressionMixer::ResetWeights() {
    for (int i = 0; i < GetNumStages(); i++) {
        m_weights0[i] = 0.0f;
        m_weights1[i] = 0.0f;
    }
    m_upToDate = false;
}

// 0x8016DB30
// NONMATCHING: stack frame 0x10 too small and register allocation (tChunkFile GetPString/GetFloat inline shape)
tExpressionPreset* tExpressionPresetLoader::Load(tChunkFile* file) {
    if (file->GetCurrentID() != 0x4A00) {
        return 0;
    }
    char name[256];
    file->GetPString(name);
    file->GetLong();
    unsigned int count = file->GetLong();
    tExpressionPreset* preset = new tExpressionPreset(count);
    preset->m_uid = tName::MakeUID(name);
    for (unsigned int i = 0; i < count; i++) {
        char expression[256];
        file->GetPString(expression);
        preset->m_expressionUIDs[i] = tName::MakeUID(expression);
        preset->m_values0[i] = 0.0f;
        preset->m_values1[i] = 1.0f;
    }
    unsigned int j;
    for (j = 0; j < count; j++) {
        preset->m_values0[j] = file->GetFloat();
    }
    for (j = 0; j < count; j++) {
        preset->m_values1[j] = file->GetFloat();
    }
    return preset;
}

// 0x8016DD38
// NONMATCHING: stack frame 0x18 too small and register allocation (tChunkFile inline shape)
tEntity* tExpressionGroupLoader::LoadObject(tChunkFile* file, tEntityStore* store) {
    char name[256];
    file->GetPString(name);
    file->GetLong();
    char target[256];
    file->GetPString(target);
    int numStages = file->GetLong();
    int numPresets = file->GetLong();
    tExpressionGroup* group = new tExpressionGroup(numStages, numPresets);
    group->SetName(name);
    group->m_targetUID = tName::MakeUID(target);
    for (int i = 0; i < numStages; i++) {
        group->m_stageIndices[i] = file->GetLong();
    }
    int preset = 0;
    int stage = 0;
    while (file->ChunksRemaining()) {
        switch (file->BeginChunk()) {
        case 0x4A00: {
            tExpressionPresetLoader loader;
            tExpressionPreset* p = loader.Load(file);
            if (!p) {
                return 0;
            }
            group->m_presets[preset] = p;
            preset++;
            break;
        }
        default: {
            tP3DFileHandler* p3d = p3dContext()->GetLoadManager()->GetP3DHandler();
            tChunkHandler* handler = p3d->GetHandler(file->GetCurrentID());
            if (handler) {
                tExpressionStore* stageStore = new tExpressionStore;
                stageStore->AddRef();
                stageStore->SetStore(store);
                stageStore->SetSlot(&group->m_stages[stage]);
                int status = handler->Load(file, stageStore);
                stageStore->Release();
                if (status) {
                    m_status = status;
                    return 0;
                }
                stage++;
            }
            break;
        }
        }
        file->EndChunk();
    }
    return group;
}

// 0x8016DFE4
tExpressionGroupLoader::tExpressionGroupLoader() : tSimpleChunkHandler(0x4A01) {}

// 0x8016E040
tExpressionGroupLoader::tExpressionStore::tExpressionStore() {
    m_slot = 0;
    m_store = 0;
}

// 0x8016E094
tExpressionGroupLoader::tExpressionStore::~tExpressionStore() {
    m_slot = 0;
    if (m_store) {
        m_store->Release();
        m_store = 0;
    }
}

// 0x8016E130
void* tExpressionGroupLoader::tExpressionStore::Find(tSafeEntityCasterBase* caster,
                                                     unsigned long long uid) {
    return m_store->Find(caster, uid);
}

// 0x8016E160
void tExpressionGroupLoader::tExpressionStore::Store(tEntity* entity) {
    tAnimation* animation = dynamic_cast<tAnimation*>(entity);
    ExprAssign(*m_slot, animation);
}

// 0x8016E1D4
tExpressionMixerLoader::tExpressionMixerLoader() : tSimpleChunkHandler(0x4A20) {}

// 0x8016E230
// NONMATCHING: stack frame 0x18 too small (tChunkFile inline shape); code otherwise identical
tEntity* tExpressionMixerLoader::LoadObject(tChunkFile* file, tEntityStore* store) {
    char name[256];
    file->GetPString(name);
    file->GetLong();
    int type = file->GetLong();
    char target[256];
    file->GetPString(target);
    char groupName[256];
    file->GetPString(groupName);
    if (type != 1 && type != 3) {
        m_status = 1;
        return 0;
    }
    tExpressionMixer* mixer = 0;
    switch (type) {
    case 0:
        break;
    case 1: {
        tPoseExpressionMixer* pose = new tPoseExpressionMixer;
        pose->SetName(name);
        tExpressionGroup* group = store->FindUID<tExpressionGroup>(tName::MakeUID(groupName));
        tDrawable* drawable = store->FindUID<tDrawable>(tName::MakeUID(target));
        if (!group || !drawable) {
            pose->Release();
            break;
        }
        pose->SetGroup(group);
        pose->SetTarget(drawable);
        mixer = pose;
        break;
    }
    case 2:
        break;
    case 3: {
        tVertexOffsetExpressionMixer* offset = new tVertexOffsetExpressionMixer;
        offset->SetName(name);
        tExpressionGroup* group = store->FindUID<tExpressionGroup>(tName::MakeUID(groupName));
        tDrawable* drawable = store->FindUID<tDrawable>(tName::MakeUID(target));
        if (!group || !drawable) {
            offset->Release();
            break;
        }
        offset->SetGroup(group);
        offset->SetTarget(drawable);
        mixer = offset;
        break;
    }
    }
    return mixer;
}

// @rename 0x8016E574 __dt__22tExpressionMixerLoaderFv
// @rename 0x8016E5F8 __dt__22tExpressionGroupLoaderFv
// @rename 0x8016E67C Cast__37tSafeEntityCaster<16tExpressionGroup>FP7tEntity
// @rename 0x80172EBC __ct__20tPoseExpressionMixerFv
// @rename 0x8017A03C __ct__28tVertexOffsetExpressionMixerFv
// @data 0x8020646C __vt__21tSafeEntityCasterBase
// @data 0x8020B9C0 __vt__29tSafeEntityCaster<9tDrawable>
