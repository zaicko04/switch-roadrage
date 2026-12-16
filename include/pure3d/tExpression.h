#ifndef PURE3D_TEXPRESSION_H
#define PURE3D_TEXPRESSION_H

// pure3d expressions (facial / vertex-offset expression groups) and expression animations.
//
// The expression TU is .text 0x8016D2C4-0x8016E6B0 (provisional units pure3d/tExpressionPreset.cpp
// .. pure3d/tExpressionGroupLoader_tExpressionStore.cpp):
//   tExpressionPreset        vtable 0x80253734 { dtor }, size 0x20
//   tExpressionGroup         vtable 0x80253714 { dtor }, size 0x30
//   tExpressionMixer         vtable 0x802536C8 { dtor, 4 pure, ResetWeights }, size 0x20
//   tExpressionPresetLoader  vtable 0x80253694 { Load }, size 0x4 (a stack object)
//   tExpressionGroupLoader   vtable 0x80253660 (chunk 0x4A01)
//   tExpressionGroupLoader::tExpressionStore vtable 0x802535E8, size 0x10
//   tExpressionMixerLoader   vtable 0x80253570 (chunk 0x4A20)
// The expression animation TU is .text 0x8016E6B0-0x8016F630 (tExpressionAnimChannel,
// tExpressionAnimation, tExpressionAnimationController, tExpressionAnimChannelLoader,
// tExpressionAnimationLoader, then the weak loader dtor and controller GetMixer):
//   tExpressionAnimChannel         vtable 0x80253AA0, size 0x14
//   tExpressionAnimation           vtable 0x80253A28, size 0x28
//   tExpressionAnimationController vtable 0x802539CC, size 0xD0
//   tExpressionAnimChannelLoader   vtable 0x802538D8 { Load }, size 0x4 (a stack object)
//   tExpressionAnimationLoader     vtable 0x8025389C (chunk 0x4A10)
#include "pure3d/tChunkHandler.h"
#include "pure3d/tChunkFile.h"
#include "pure3d/tEntityStore.h"
#include "pure3d/tAnimation.h"
#include "pure3d/tChannel.h"
#include "pure3d/tFrameController.h"

class tDrawable;

// One preset: a weight pair per expression stage. size 0x20
class tExpressionPreset {
public:
    tExpressionPreset(int numExpressions); // 0x8016D2C4
    virtual ~tExpressionPreset();          // 0x8016D3A0

    tUID m_uid;               // 0x8
    int m_numExpressions;     // 0x10
    tUID* m_expressionUIDs;   // 0x14
    float* m_values0;         // 0x18
    float* m_values1;         // 0x1C
};

// The animations (stages) a mixer blends, plus the presets. size 0x30
class tExpressionGroup : public tEntity {
public:
    tExpressionGroup(int numStages, int numPresets); // 0x8016D440
    virtual ~tExpressionGroup();                     // 0x8016D558

    // 0x8016D698: the stage whose UID is uid (index in *index, -1 when not found)
    tAnimation* FindStage(tUID uid, int* index);
    tAnimation* FindStage(const char* name, int* index) {
        return FindStage(tName::MakeUID(name), index);
    }

    int GetNumStages() { return m_numStages; }
    tUID GetTargetUID() { return m_targetUID; }

    int m_numStages;              // 0x10
    tAnimation** m_stages;        // 0x14
    int* m_stageIndices;          // 0x18
    int m_numPresets;             // 0x1C
    tExpressionPreset** m_presets; // 0x20
    int m_unk24;                  // 0x24
    tUID m_targetUID;             // 0x28
};

// Base class of tPoseExpressionMixer / tVertexOffsetExpressionMixer. size 0x20
class tExpressionMixer : public tEntity {
public:
    tExpressionMixer();          // 0x8016D700
    virtual ~tExpressionMixer(); // 0x8016D750
    virtual void Apply() = 0;                     // 0x0C
    virtual void SetTarget(tDrawable* target) = 0; // 0x10
    virtual tDrawable* GetTarget() = 0;               // 0x14
    virtual bool ValidGroup(tExpressionGroup* group) = 0; // 0x18
    virtual void ResetWeights();                  // 0x1C 0x8016DADC

    void SetGroup(tExpressionGroup* group);        // 0x8016D7FC
    void SetWeight0(tUID uid, float weight);       // 0x8016D9E4
    void SetWeight1(tUID uid, float weight);       // 0x8016DA60
    void SetWeight0(const char* name, float weight) { SetWeight0(tName::MakeUID(name), weight); }
    void SetWeight1(const char* name, float weight) { SetWeight1(tName::MakeUID(name), weight); }
    tExpressionGroup* GetGroup() { return m_group; }
    void SetWeight0ByIndex(int index, float weight) {
        m_weights0[index] = weight;
        m_upToDate = false;
    }
    void SetWeight1ByIndex(int index, float weight) {
        m_weights1[index] = weight;
        m_upToDate = false;
    }
    int GetNumStages() {
        if (m_group == 0) {
            return 0;
        }
        return m_group->GetNumStages();
    }

    tExpressionGroup* m_group; // 0x10
    float* m_weights0;         // 0x14
    float* m_weights1;         // 0x18
    bool m_upToDate;           // 0x1C
#ifdef PORT
    // 0x1D-0x20 is tail padding: CodeWarrior never reuses it, GCC would.
    unsigned char port_tail1D[3];
#endif
};

class tExpressionPresetLoader {
public:
    virtual tExpressionPreset* Load(tChunkFile* file); // 0x8016DB30
};

class tExpressionGroupLoader : public tSimpleChunkHandler {
public:
    // Collects the animation each stage sub-chunk loads.
    class tExpressionStore : public tEntityStore {
    public:
        tExpressionStore();          // 0x8016E040
        virtual ~tExpressionStore(); // 0x8016E094
        virtual void* Find(tSafeEntityCasterBase* caster, unsigned long long uid); // 0x8016E130
        virtual void Store(tEntity* entity);                                       // 0x8016E160

        void SetStore(tEntityStore* store) {
            if (store) {
                store->AddRef();
            }
            if (m_store) {
                m_store->Release();
            }
            m_store = store;
        }
        void SetSlot(tAnimation** slot) { m_slot = slot; }

        tAnimation** m_slot;  // 0x8
        tEntityStore* m_store; // 0xC
    };

    tExpressionGroupLoader(); // 0x8016DFE4
    virtual ~tExpressionGroupLoader() {}
    virtual tEntity* LoadObject(tChunkFile* file, tEntityStore* store); // 0x8016DD38
};

class tExpressionMixerLoader : public tSimpleChunkHandler {
public:
    tExpressionMixerLoader(); // 0x8016E1D4
    virtual ~tExpressionMixerLoader() {}
    virtual tEntity* LoadObject(tChunkFile* file, tEntityStore* store); // 0x8016E230
};

// ---- expression animation ----

// One key of an expression channel: the two mixer weights of a stage.
struct tExpressionWeights {
    float weight0; // 0x0
    float weight1; // 0x4
};

// Animates the weights of the group stage named m_name. size 0x14
class tExpressionAnimChannel : public tDynamicVectorChannel {
public:
    tExpressionAnimChannel(int numFrames) : tDynamicVectorChannel(numFrames) {
        m_name = 0;
        m_values = 0;
        m_values = new tExpressionWeights[numFrames + 1];
    }
    virtual ~tExpressionAnimChannel();                    // 0x8016E6B0
    virtual void GetValue(float frame, rmt::Vector* out); // 0x8016E770 (x, y = weights)

    const char* GetName() { return m_name; }

    char* m_name;                 // 0xC
    tExpressionWeights* m_values; // 0x10
};

// size 0x28
class tExpressionAnimation : public tAnimation {
public:
    tExpressionAnimation() {
        m_numChannels = 0;
        m_channels = 0;
    }
    virtual ~tExpressionAnimation(); // 0x8016E87C

    int GetNumChannels() { return m_numChannels; }
    tExpressionAnimChannel* GetChannel(int i) { return m_channels[i]; }

    unsigned int m_unk1C;               // 0x1C
    int m_numChannels;                  // 0x20
    tExpressionAnimChannel** m_channels; // 0x24
};

// size 0xD0. Drives a tExpressionMixer from blended tExpressionAnimations.
class tExpressionAnimationController : public tBlendFrameController {
public:
    tExpressionAnimationController(); // 0x8016E958
    tExpressionAnimationController(const tExpressionAnimationController& c)
        : tBlendFrameController(c) {
        m_mixer = 0;
        m_weights0 = 0;
        m_weights1 = 0;
        if (c.m_mixer) {
            c.m_mixer->AddRef();
        }
        if (m_mixer) {
            m_mixer->Release();
        }
        m_mixer = c.m_mixer;
        if (((tExpressionAnimationController&)c).GetAnimation()) {
            SetAnimation(((tExpressionAnimationController&)c).GetAnimation());
        }
        if (m_mixer) {
            int count = m_mixer->GetNumStages();
            m_weights0 = new float[count];
            m_weights1 = new float[count];
            ClearWeights();
        }
    }
    virtual ~tExpressionAnimationController();      // 0x8016EAF0
    virtual tFrameController* Clone();              // 0x20 0x8016E9A4
    virtual bool ValidAnimation(tAnimation* anim);  // 0x38 0x8016EB9C
    virtual void UpdateSingle();                    // 0x44 0x8016ED84
    virtual void UpdateBlended();                   // 0x48 0x8016EE6C
    virtual bool ValidMixer(tEntity* entity);       // 0x50 0x8016EC7C
    virtual void SetMixer(tExpressionMixer* mixer); // 0x54 0x8016ECBC
    virtual tExpressionMixer* GetMixer() { return m_mixer; } // 0x58 0x8016F628 (weak)

    void ClearWeights(); // 0x8016F0E0
    void AssignMixer(tExpressionMixer* mixer) {
        if (mixer) {
            mixer->AddRef();
        }
        if (m_mixer) {
            m_mixer->Release();
        }
        m_mixer = mixer;
    }

    tExpressionMixer* m_mixer; // 0xC0
    float* m_weights0;         // 0xC4
    float* m_weights1;         // 0xC8
    unsigned int m_unkCC;      // 0xCC
};

class tExpressionAnimChannelLoader {
public:
    virtual tExpressionAnimChannel* Load(tChunkFile* file, tEntityStore* store); // 0x8016F130
};

class tExpressionAnimationLoader : public tSimpleChunkHandler {
public:
    tExpressionAnimationLoader(); // 0x8016F548
    virtual ~tExpressionAnimationLoader() {}
    virtual tEntity* LoadObject(tChunkFile* file, tEntityStore* store); // 0x8016F36C
};

#endif
