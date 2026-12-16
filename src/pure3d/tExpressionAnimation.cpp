// UNIT-NOTE: the expression animation TU: .text 0x8016E6B0-0x8016F630 (tExpressionAnimChannel,
// tExpressionAnimation, tExpressionAnimationController, tExpressionAnimChannelLoader,
// tExpressionAnimationLoader, then the weak ~tExpressionAnimationLoader and
// tExpressionAnimationController::GetMixer), .data 0x80253760-0x80253AD0, .sdata2
// 0x802AB9F0-0x802ABA04.
#pragma fp_contract off
#define PURE3D_TCHUNKFILE_IMPL
#include "pure3d/tExpression.h"
// TODO(header): msl string functions
extern "C" unsigned int strlen(const char* s);
extern "C" char* strcpy(char* dst, const char* src);
// end TODO(header)

// 0x8016E6B0
tExpressionAnimChannel::~tExpressionAnimChannel() {
    if (m_name) {
        delete[] m_name;
    }
    if (m_values) {
        delete[] m_values;
    }
}

// 0x8016E770
void tExpressionAnimChannel::GetValue(float frame, rmt::Vector* out) {
    int key = m_times->FindIndex((int)frame, m_numFrames);
    if (frame == m_times->GetKeyFrame(key)) {
        out->x = m_values[key].weight0;
        out->y = m_values[key].weight1;
    } else {
        float t = m_times->GetDelta(frame, key);
        float a = m_values[key].weight0;
        out->x = a + t * (m_values[key + 1].weight0 - a);
        float b = m_values[key].weight1;
        out->y = b + t * (m_values[key + 1].weight1 - b);
    }
}

// 0x8016E87C
// NONMATCHING: ~tAnimation is inlined in the target but declared out of line in pure3d/tAnimation.h
tExpressionAnimation::~tExpressionAnimation() {
    for (int i = 0; i < m_numChannels; i++) {
        if (m_channels[i]) {
            delete m_channels[i];
            m_channels[i] = 0;
        }
    }
    if (m_channels) {
        delete[] m_channels;
        m_channels = 0;
    }
}

// 0x8016E958
tExpressionAnimationController::tExpressionAnimationController() {
    m_mixer = 0;
    m_weights0 = 0;
    m_weights1 = 0;
}

// 0x8016E9A4
tFrameController* tExpressionAnimationController::Clone() {
    return new tExpressionAnimationController(*this);
}

// 0x8016EAF0
tExpressionAnimationController::~tExpressionAnimationController() {
    if (m_mixer) {
        m_mixer->Release();
        m_mixer = 0;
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

// 0x8016EB9C
// NONMATCHING: index stack slot 8 bytes off (inline temp layout)
bool tExpressionAnimationController::ValidAnimation(tAnimation* anim) {
    bool valid = dynamic_cast<tExpressionAnimation*>(anim) != 0;
    bool found = true;
    if (valid) {
        tExpressionAnimation* expression = (tExpressionAnimation*)anim;
        tExpressionGroup* group = m_mixer->GetGroup();
        for (int i = 0; i < expression->GetNumChannels(); i++) {
            const char* name = expression->GetChannel(i)->GetName();
            int index = -1;
            if (!group->FindStage(name, &index) ||
                index == -1) {
                found = false;
            }
        }
    }
    return valid && found;
}

// 0x8016EC7C
bool tExpressionAnimationController::ValidMixer(tEntity* entity) {
    return dynamic_cast<tExpressionMixer*>(entity) != 0;
}

// 0x8016ECBC
void tExpressionAnimationController::SetMixer(tExpressionMixer* mixer) {
    AssignMixer(mixer);
    int count = m_mixer->GetNumStages();
    if (m_weights0) {
        delete[] m_weights0;
        m_weights0 = 0;
    }
    if (m_weights1) {
        delete[] m_weights1;
        m_weights1 = 0;
    }
    m_weights0 = new float[count];
    m_weights1 = new float[count];
    ClearWeights();
}

// 0x8016ED84
// NONMATCHING: frame 0x58 vs 0x50 (the value vector sits at 0x1C vs 0x10) and register allocation (anim/count/name rotate) (95%)
void tExpressionAnimationController::UpdateSingle() {
    if (m_mixer) {
        tExpressionAnimation* anim = (tExpressionAnimation*)m_layers[0].anim;
        float frame = m_layers[0].frame;
        int count = anim->m_numChannels;
        for (int i = 0; i < count; i++) {
            tExpressionAnimChannel* channel = anim->m_channels[i];
            const char* name = channel->GetName();
            rmt::Vector value;
            channel->GetValue(frame, &value);
            tExpressionMixer* mixer = m_mixer;
            tUID uid = tName::MakeUID(name);
            mixer->SetWeight0(uid, value.x);
            m_mixer->SetWeight1(name, value.y);
        }
        m_mixer->Apply();
    }
}

// 0x8016EE6C
// NONMATCHING: stack frame 0x18 too small (missing inline temps), GetValue vtable load order and register allocation
void tExpressionAnimationController::UpdateBlended() {
    if (m_mixer) {
        ClearWeights();
        tExpressionAnimation* anim = (tExpressionAnimation*)m_layers[0].anim;
        int count = anim->GetNumChannels();
        tExpressionGroup* group = m_mixer->GetGroup();
        int i;
        for (i = 0; i < count; i++) {
            tExpressionAnimChannel* channel = anim->GetChannel(i);
            const char* name = channel->GetName();
            int index = -1;
            group->FindStage(name, &index);
            rmt::Vector value;
            channel->GetValue(m_layers[0].frame, &value);
            m_weights0[index] = value.x;
            m_weights1[index] = value.y;
        }
        for (int layer = 1; layer < m_numLayers; layer++) {
            anim = (tExpressionAnimation*)m_layers[layer].anim;
            count = anim->GetNumChannels();
            for (i = 0; i < count; i++) {
                tExpressionAnimChannel* channel = anim->GetChannel(i);
                const char* name = channel->GetName();
                int index = -1;
                group->FindStage(name, &index);
                rmt::Vector value;
                channel->GetValue(m_layers[layer].frame, &value);
                float keep = 1.0f - m_layers[layer].weight;
                m_weights0[index] *= keep;
                m_weights1[index] *= keep;
                m_weights0[index] += value.x * m_layers[layer].weight;
                m_weights1[index] += value.y * m_layers[layer].weight;
            }
        }
        for (i = 0; i < m_mixer->GetNumStages(); i++) {
            m_mixer->SetWeight0ByIndex(i, m_weights0[i]);
            m_mixer->SetWeight1ByIndex(i, m_weights1[i]);
        }
        m_mixer->Apply();
    }
}

// 0x8016F0E0
void tExpressionAnimationController::ClearWeights() {
    for (int i = 0; i < m_mixer->GetNumStages(); i++) {
        m_weights0[i] = 0.0f;
        m_weights1[i] = 0.0f;
    }
}

// 0x8016F130
// NONMATCHING: stack frame 8 bytes too small and register allocation (tChunkFile inline shape)
tExpressionAnimChannel* tExpressionAnimChannelLoader::Load(tChunkFile* file, tEntityStore* store) {
    if (file->GetCurrentID() != 0x4A11) {
        return 0;
    }
    char name[256];
    file->GetPString(name);
    file->GetLong();
    char stage[256];
    file->GetPString(stage);
    int numFrames = file->GetLong();
    tExpressionAnimChannel* channel = new tExpressionAnimChannel(numFrames);
    channel->m_name = new char[strlen(stage) + 1];
    strcpy(channel->m_name, stage);
    unsigned short* frames = channel->m_times->m_frames;
    file->GetData(frames, numFrames, 2);
    int i;
    for (i = 0; i < numFrames; i++) {
        channel->m_values[i].weight0 = file->GetFloat();
    }
    for (i = 0; i < numFrames; i++) {
        channel->m_values[i].weight1 = file->GetFloat();
    }
    frames[numFrames] = 0xFFFF;
    channel->m_values[numFrames] = channel->m_values[numFrames - 1];
    return channel;
}

// 0x8016F36C
// NONMATCHING: stack slots of the GetPString buffer (tChunkFile inline shape)
tEntity* tExpressionAnimationLoader::LoadObject(tChunkFile* file, tEntityStore* store) {
    char name[256];
    file->GetPString(name);
    file->GetLong();
    tExpressionAnimation* anim = new tExpressionAnimation;
    anim->SetName(name);
    anim->m_numFrames = file->GetLong();
    anim->m_frameRate = file->GetFloat();
    anim->m_cyclic = file->GetLong() == 1;
    anim->m_numChannels = file->GetLong();
    anim->m_channels = new tExpressionAnimChannel*[anim->m_numChannels];
    int channel = 0;
    while (file->ChunksRemaining()) {
        switch (file->BeginChunk()) {
        case 0x4A11: {
            tExpressionAnimChannelLoader loader;
            tExpressionAnimChannel* c = loader.Load(file, store);
            if (!c) {
                m_status = 1;
                return 0;
            }
            anim->m_channels[channel] = c;
            channel++;
            break;
        }
        }
        file->EndChunk();
    }
    return anim;
}

// 0x8016F548
tExpressionAnimationLoader::tExpressionAnimationLoader() : tSimpleChunkHandler(0x4A10) {}

// @rename 0x8016F5A4 __dt__26tExpressionAnimationLoaderFv
// @rename 0x8016F628 GetMixer__30tExpressionAnimationControllerFv
// @rename 0x80165104 __ct__21tBlendFrameControllerFv
// @rename 0x801651AC __ct__21tBlendFrameControllerFRC21tBlendFrameController
// @rename 0x80165274 __dt__21tBlendFrameControllerFv
// @rename 0x80167AB0 __ct__21tDynamicVectorChannelFi
// @rename 0x801679D4 FindIndex__10tTimeIndexFii
// @rename 0x80167A58 GetDelta__10tTimeIndexFfi
