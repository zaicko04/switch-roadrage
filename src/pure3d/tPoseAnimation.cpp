// UNIT-NOTE: the tPoseAnimation TU: .text 0x8017198C-0x80172EBC (the weak tPoseAnimation dtor
// 0x8017198C, tPoseAnimationConcrete, tPoseAnimationMirrored, tPoseAnimationController, the loader
// ctor, LoadObject + the weak loader dtor and the weak tPoseAnimationConcrete::GetNumJoints).
// .data 0x80254270-0x802546C8 (RTTI names, the loader warning, the tSafeEntityCaster<tSkeleton>
// names, vtables), .sdata2 0x802ABA40-0x802ABA50 (30, 1, -1, 0).
#pragma fp_contract off
#include "radmath/quaternion.hpp"
#include "pure3d/tPoseAnimation.h"
#include "pure3d/tPose.h"
#include "pure3d/tChunkFile.h"
#include "pure3d/tEntityStore.h"

extern "C" void* memset(void* dst, int c, unsigned long n);

// radmath library functions called here (src/radcore/radmath); names from behaviour
// @rename 0x801A23BC FillRotateYZX__Q23rmt6MatrixFfff
// @rename 0x801A2F74 BuildFromAngleXYZ__Q23rmt10QuaternionFfff
// @rename 0x801A3084 ConvertToMatrix__Q23rmt10QuaternionCFPQ23rmt6Matrix
// @rename 0x801A3134 BuildFromMatrix__Q23rmt10QuaternionFRCQ23rmt6Matrix
// @rename 0x801A3430 Slerp__Q23rmt10QuaternionFRCQ23rmt10QuaternionRCQ23rmt10Quaternionf

// TODO(header): DebugStream (game/DebugStream.cpp)
class DebugStream {
public:
    DebugStream& operator<<(const char* s); // 0x8013FFB8
    DebugStream& operator<<(int manip);     // 0x8014000C (0 = end of line)
};
DebugStream& fn_8013FE4C(int channel);
// end TODO(header)

// 0x80171A00
tPoseAnimationConcrete::~tPoseAnimationConcrete() {
    for (int i = 0; i < m_numJoints; i++) {
        if (m_rotations && m_rotations[i]) {
            if (m_rotations[i]) {
                delete m_rotations[i];
            }
        }
        if (m_translations && m_translations[i]) {
            if (m_translations[i]) {
                delete m_translations[i];
            }
        }
    }
    delete[] m_rotations;
    delete[] m_translations;
}

// 0x80171B30
bool tPoseAnimationConcrete::HasRotation(int joint) {
    if (joint >= 0 && joint < m_numJoints && m_rotations && m_rotations[joint]) {
        return true;
    }
    return false;
}

// 0x80171B70
bool tPoseAnimationConcrete::HasTranslation(int joint) {
    if (joint < m_numJoints && m_translations && m_translations[joint]) {
        return true;
    }
    return false;
}

// 0x80171BA8
void tPoseAnimationConcrete::GetEuler(int joint, float frame, rmt::Vector* out) {
    if (m_rotations[joint]) {
        m_rotations[joint]->GetEuler(frame, out);
    }
}

// 0x80171BEC
void tPoseAnimationConcrete::GetQuaternion(int joint, float frame, rmt::Quaternion* out) {
    if (m_rotations[joint]) {
        m_rotations[joint]->GetQuaternion(frame, out);
    }
}

// 0x80171C30
void tPoseAnimationConcrete::GetMatrix(int joint, float frame, rmt::Matrix* out) {
    if (m_rotations[joint]) {
        m_rotations[joint]->GetMatrix(frame, out);
    }
}

// 0x80171C74
void tPoseAnimationConcrete::GetTranslation(int joint, float frame, rmt::Vector* out) {
    if (m_translations[joint]) {
        m_translations[joint]->GetValue(frame, out);
    }
}

// 0x80171CB8
tPoseAnimationMirrored::~tPoseAnimationMirrored() {
    m_source->Release();
    m_skeleton->Release();
}

// 0x80171D50
int tPoseAnimationMirrored::GetNumJoints() {
    return m_source->m_numJoints;
}

// 0x80171D5C
bool tPoseAnimationMirrored::HasRotation(int joint) {
    return m_source->HasRotation(joint);
}

// 0x80171D8C
bool tPoseAnimationMirrored::HasTranslation(int joint) {
    return m_source->HasTranslation(joint);
}

// 0x80171DBC
// NONMATCHING: same operations, but the target's frame is 0x58 bytes larger (promoted temporaries),
// it addresses the two mirrorOffset vectors through computed pointers (add + lfs 0/4/8, lfsu 0xE0)
// and the scale lives in f30/f29/f31; by-value Vector helpers and Vector& locals made it worse
void tPoseAnimationMirrored::GetEuler(int joint, float frame, rmt::Vector* out) {
    int mirror = m_skeleton->m_joints[joint].mirrorJoint;
    if (mirror == -1) {
        m_source->m_rotations[joint]->GetEuler(frame, out);
    } else if (m_source->m_rotations[mirror]) {
        rmt::Vector v;
        float sx = m_skeleton->m_joints[joint].mirrorScale.x;
        float sy = m_skeleton->m_joints[joint].mirrorScale.y;
        float sz = m_skeleton->m_joints[joint].mirrorScale.z;
        m_source->m_rotations[mirror]->GetEuler(frame, &v);
        float mx = m_skeleton->GetJoint(mirror)->mirrorOffset.x;
        float my = m_skeleton->GetJoint(mirror)->mirrorOffset.y;
        float mz = m_skeleton->GetJoint(mirror)->mirrorOffset.z;
        float ox = m_skeleton->GetJoint(joint)->mirrorOffset.x;
        float oy = m_skeleton->GetJoint(joint)->mirrorOffset.y;
        float oz = m_skeleton->GetJoint(joint)->mirrorOffset.z;
        v.x -= mx;
        v.y -= my;
        v.z -= mz;
        v.x *= sx;
        v.y *= sy;
        v.z *= sz;
        v.x += ox;
        v.y += oy;
        v.z += oz;
        out->x = v.x;
        out->y = v.y;
        out->z = v.z;
    }
}

// 0x80171F48
void tPoseAnimationMirrored::GetQuaternion(int joint, float frame, rmt::Quaternion* out) {
    if (m_source->m_rotations[joint]) {
        rmt::Vector euler;
        GetEuler(joint, frame, &euler);
        out->BuildFromAngleXYZ(euler.x, euler.y, euler.z);
    }
}

// 0x80171FB0
void tPoseAnimationMirrored::GetMatrix(int joint, float frame, rmt::Matrix* out) {
    if (m_source->m_rotations[joint]) {
        rmt::Vector euler;
        GetEuler(joint, frame, &euler);
        out->FillRotateYZX(euler.x, euler.y, euler.z);
    }
}

// 0x80172018
void tPoseAnimationMirrored::GetTranslation(int joint, float frame, rmt::Vector* out) {
    int mirror = m_skeleton->GetJoint(joint)->mirrorJoint;
    if (mirror == -1) {
        m_source->m_translations[joint]->GetValue(frame, out);
    } else {
        if (m_source->m_translations[mirror]) {
            m_source->m_translations[mirror]->GetValue(frame, out);
            if (1.0f == m_skeleton->GetJoint(mirror)->mirrorScale.x) {
                out->x *= -1.0f;
            } else if (1.0f == m_skeleton->GetJoint(mirror)->mirrorScale.y) {
                out->y *= -1.0f;
            } else if (1.0f == m_skeleton->GetJoint(mirror)->mirrorScale.z) {
                out->z *= -1.0f;
            }
        }
    }
}

// 0x80172134
tPoseAnimationController::tPoseAnimationController() : m_pose(0) {}

// 0x80172178
tPoseAnimationController::~tPoseAnimationController() {
    if (m_pose) {
        m_pose->Release();
    }
}

// 0x801721EC
tFrameController* tPoseAnimationController::Clone() {
    return new tPoseAnimationController(*this);
}

// 0x801722B4
void tPoseAnimationController::SetPose(tPose* pose) {
    float pad[2];
    if (pose) {
        pose->AddRef();
    }
    if (m_pose) {
        m_pose->Release();
    }
    m_pose = pose;
}

// 0x8017230C
bool tPoseAnimationController::ValidAnimation(tAnimation* anim) {
    if (dynamic_cast<tPoseAnimation*>(anim)) {
        return true;
    }
    return false;
}

// 0x80172354
void tPoseAnimationController::UpdateSingle() {
    tPoseAnimation* anim = (tPoseAnimation*)m_layers[0].anim;
    float end = m_layers[0].rangeEnd;
    float start = m_layers[0].rangeStart;
    float frame = anim->RelativeFrame(m_layers[0].frame, start, end);
    int numJoints = m_pose->GetNumJoints();
    for (int i = 0; i < numJoints; i++) {
        tPose::Joint* joint = m_pose->GetJoint(i);
        tSkeleton::Joint* rest = m_pose->GetSkeleton()->GetJoint(i);
        bool fixed = rest->fixedTranslation;
        if (fixed) {
            joint->objectMatrix.FillTranslate(rest->restPose.Row(3));
        } else if (anim->HasTranslation(i)) {
            anim->GetTranslation(i, frame, &joint->objectMatrix.Row(3));
        } else {
            joint->objectMatrix.FillTranslate(rest->restPose.Row(3));
        }
        if (anim->HasRotation(i)) {
            anim->GetMatrix(i, frame, &joint->objectMatrix);
        } else {
            joint->objectMatrix = rest->restPose;
        }
    }
    m_pose->m_evaluated = false;
}

// 0x80172520
// NONMATCHING: stack layout only: target frame 0x20 larger, with 0x24 bytes between the Slerp
// source copy (0x64) and r (0x98) and every other local 0x24 higher; code identical
inline float LayerFrame(tAnimation* a, tBlendFrameController::Layer& l) {
    float end = l.rangeEnd;
    float start = l.rangeStart;
    return a->RelativeFrame(l.frame, start, end);
}

void tPoseAnimationController::UpdateBlended() {
    int numJoints = m_pose->GetNumJoints();
    int i;
    for (i = 0; i < numJoints; i++) {
        tSkeleton::Joint* rest = m_pose->GetSkeleton()->GetJoint(i);
        bool fixed = rest->fixedTranslation;
        if (fixed) {
            m_pose->GetJoint(i)->objectMatrix.FillTranslate(rest->restPose.Row(3));
        } else {
            rmt::Vector t;
            t.x = 0.0f;
            t.y = 0.0f;
            t.z = 0.0f;
            tPoseAnimation* anim = (tPoseAnimation*)m_layers[0].anim;
            if (anim->HasTranslation(i)) {
                anim->GetTranslation(i,
                                     LayerFrame(anim, m_layers[0]),
                                     &t);
            } else {
                t.x = rest->restPose.m[3][0];
                t.y = rest->restPose.m[3][1];
                t.z = rest->restPose.m[3][2];
            }
            for (int l = 1; l < m_numLayers; l++) {
                anim = (tPoseAnimation*)m_layers[l].anim;
                if (anim->HasTranslation(i)) {
                    float frame = LayerFrame(anim, m_layers[l]);
                    rmt::Vector v;
                    t.Scale(1.0f - m_layers[l].weight);
                    anim->GetTranslation(i, frame, &v);
                    t.ScaleAdd(t, m_layers[l].weight, v);
                }
            }
            rmt::Vector& dst = m_pose->GetJoint(i)->objectMatrix.Row(3);
            dst.x = t.x;
            dst.y = t.y;
            dst.z = t.z;
        }
    }
    for (i = 0; i < numJoints; i++) {
        rmt::Quaternion q;
        q.w = 0.0f;
        q.x = 0.0f;
        q.y = 0.0f;
        q.z = 1.0f;
        tPoseAnimation* anim = (tPoseAnimation*)m_layers[0].anim;
        if (anim->HasRotation(i)) {
            anim->GetQuaternion(i,
                                LayerFrame(anim, m_layers[0]),
                                &q);
        } else {
            q.BuildFromMatrix(m_pose->GetSkeleton()->GetJoint(i)->restPose);
        }
        for (int l = 1; l < m_numLayers; l++) {
            anim = (tPoseAnimation*)m_layers[l].anim;
            if (anim->HasRotation(i)) {
                rmt::Quaternion r;
                anim->GetQuaternion(i,
                                    LayerFrame(anim, m_layers[l]),
                                    &r);
                float w = m_layers[l].weight;
                rmt::Quaternion from = q;
                q.Slerp(from, r, w);
            }
        }
        q.ConvertToMatrix(&m_pose->GetJoint(i)->objectMatrix);
    }
    m_pose->m_evaluated = false;
}

// 0x801728B8
tPoseAnimationLoader::tPoseAnimationLoader() : tSimpleChunkHandler(0x4700) {}

inline tSkeleton* FindSkeleton(tEntityStore* store, const char* name) {
    return store->FindUID<tSkeleton>(tName::MakeUID(name));
}

// 0x80172914
// NONMATCHING: stack layout only (the target frame is 0x10 bytes larger; caster and channel
// loaders sit at different offsets)
tEntity* tPoseAnimationLoader::LoadObject(tChunkFile* file, tEntityStore* store) {
    char name[256];
    file->GetPString(name);
    file->GetLong();
    tPoseAnimationConcrete* anim = new tPoseAnimationConcrete;
    anim->SetName(name);
    file->GetPString(name);
    tSkeleton* skeleton = FindSkeleton(store, name);
    if (!skeleton) {
        fn_8013FE4C(0) << "tPoseAnimationLoader - skipping anim because no skeleton: " << name << 0;
        delete anim;
        return 0;
    }
    anim->m_numFrames = file->GetLong();
    anim->m_frameRate = file->GetFloat();
    anim->m_cyclic = file->GetLong() == 1;
    int numJoints = skeleton->GetNumJoints();
    anim->SetNumJoints(numJoints);

    while (file->ChunksRemaining()) {
        switch (file->BeginChunk()) {
        case 0x4201:
            switch (file->GetLong()) {
            case 1: {
                int count = file->GetLong();
                tVectorChannel** channels = new tVectorChannel*[numJoints];
                memset(channels, 0, numJoints * sizeof(tVectorChannel*));
                tVectorChannelLoader loader;
                loader.m_version = 0;
                for (int c = 0; c < count; c++) {
                    file->BeginChunk();
                    tVectorChannel* channel = loader.Load(file);
                    if (loader.m_version < numJoints) {
                        channels[loader.m_version] = channel;
                    }
                    file->EndChunk();
                }
                anim->m_translations = channels;
                break;
            }
            case 0:
            case 3: {
                if (anim->m_rotations) {
                    for (int j = 0; j < anim->m_numJoints; j++) {
                        delete anim->m_rotations[j];
                    }
                    delete[] anim->m_rotations;
                }
                int count = file->GetLong();
                tRotationChannel** channels = new tRotationChannel*[numJoints];
                memset(channels, 0, numJoints * sizeof(tRotationChannel*));
                tRotationChannelLoader loader;
                loader.m_version = 0;
                for (int c = 0; c < count; c++) {
                    file->BeginChunk();
                    tRotationChannel* channel = loader.Load(file);
                    if (loader.m_version < numJoints) {
                        channels[loader.m_version] = channel;
                    }
                    file->EndChunk();
                }
                anim->m_rotations = channels;
                break;
            }
            }
            break;
        case 0x4703: {
            tPoseAnimationMirrored* mirrored = new tPoseAnimationMirrored;
            file->GetPString(name);
            mirrored->SetName(name);
            mirrored->m_numFrames = anim->m_numFrames;
            mirrored->m_frameRate = anim->m_frameRate;
            mirrored->m_cyclic = anim->m_cyclic;
            mirrored->m_source = anim;
            mirrored->m_skeleton = skeleton;
            mirrored->m_source->AddRef();
            mirrored->m_skeleton->AddRef();
            store->Store(mirrored);
            break;
        }
        }
        file->EndChunk();
    }
    return anim;
}

// @rename 0x8017198C __dt__14tPoseAnimationFv
// @rename 0x80172E30 __dt__20tPoseAnimationLoaderFv
// @rename 0x80172EB4 GetNumJoints__22tPoseAnimationConcreteFv
