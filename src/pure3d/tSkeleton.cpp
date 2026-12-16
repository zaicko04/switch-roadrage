// UNIT-NOTE: the tSkeleton TU: .text 0x80178BB8-0x801793B0 (Joint ctor 0x80178BB8, ~tSkeleton,
// FindJoint, NewPose, tSkeletonLoader ctor 0x80178CD4, LoadObject 0x80178D30 and the weak loader
// dtor 0x8017932C). .data 0x80255400-0x80255540 (loader warning, RTTI names, loader vtable
// 0x802554E0, tSkeleton vtable 0x80255530), .sdata2 0x802ABA68-0x802ABA70 (1.0f).
#include "pure3d/tSkeleton.h"
#include "pure3d/tChunkFile.h"

// TODO(header): tPose (pure3d/tPose.h still carries its own tSkeleton copy; see tSkeleton.h)
class tPose : public tRefCounted {
public:
    tPose(tSkeleton* skeleton); // 0x8017159C
    virtual ~tPose();

    int m_numJoints;       // 0x8
    tSkeleton* m_skeleton; // 0xC
    void* m_joints;        // 0x10
    bool m_evaluated;      // 0x14
};
// end TODO(header)

// TODO(header): DebugStream (game/DebugStream.cpp)
class DebugStream {
public:
    DebugStream& operator<<(const char* s); // 0x8013FFB8
    DebugStream& operator<<(int manip);     // 0x8014000C (0 = end of line)
};
DebugStream& fn_8013FE4C(int channel);
// end TODO(header)

// radmath (out of line, another TU)
// @rename 0x801A3C6C ExtractEulerYZX__Q23rmt6VectorFRCQ23rmt6Matrix

// TODO(header): radmath rmt::Matrix inline (copy then InvertOrtho); real name unknown
inline void InvertOrtho(rmt::Matrix* dst, const rmt::Matrix& src) {
    *dst = src;
    dst->InvertOrtho();
}
// end TODO(header)

// 0x80178BB8
tSkeleton::Joint::Joint() {}

// 0x80178BBC
tSkeleton::~tSkeleton() {
    delete[] m_joints;
}

// 0x80178C2C
tSkeleton::Joint* tSkeleton::FindJoint(tUID uid) {
    for (int i = 0; i < m_numJoints; i++) {
        if (m_joints[i].uid == uid) {
            return &m_joints[i];
        }
    }
    return 0;
}

// 0x80178C84
tPose* tSkeleton::NewPose() {
    return new tPose(this);
}

// 0x80178CD4
tSkeletonLoader::tSkeletonLoader() : tSimpleChunkHandler(0x4500) {}

// 0x80178D30
// NONMATCHING: stack offsets only (the three GetFloat temporaries of case 0x4503 sit 4 bytes
// lower: ours has an unused 4-byte slot at 0x48 right below the inlined tSkeleton ctor's `this`
// spill 0x4C, the target has it below the floats at 0x3C; jointName in the block, named
// DebugStream, GetData/InvertOrtho/fixedTranslation forms don't move it; `pad` is a filler for
// an unidentified 8-byte slot between the two name buffers)
tEntity* tSkeletonLoader::LoadObject(tChunkFile* file, tEntityStore* store) {
    char name[128];
    int pad[2];
    char jointName[128];
    file->GetPString(name);
    file->GetLong();
    int numJoints = file->GetLong();
    if (numJoints < 1) {
        fn_8013FE4C(0) << "tSkeletonLoader - skipping skeleton: " << name << " because nJoints < 1" << 0;
        return 0;
    }

    tSkeleton* skeleton = new tSkeleton(numJoints);
    skeleton->SetName(name);

    int i = 0;
    while (file->ChunksRemaining()) {
        file->BeginChunk();
        if (file->GetCurrentID() == 0x4501) {
            file->GetPString(jointName);
            skeleton->m_joints[i].uid = tName::MakeUID(jointName);
            skeleton->m_joints[i].parent = file->GetLong();
            skeleton->m_joints[i].unkC = file->GetLong();
            file->GetLong();
            file->GetLong();
            file->GetLong();
            file->GetLong();
            file->GetData(&skeleton->m_joints[i].restPose, 16, 4);
            skeleton->m_joints[i].mirrorOffset.ExtractEulerYZX(skeleton->m_joints[i].restPose);
            skeleton->m_joints[i].mirrorJoint = i;
            skeleton->m_joints[i].mirrorScale.x = 1.0f;
            skeleton->m_joints[i].mirrorScale.y = 1.0f;
            skeleton->m_joints[i].mirrorScale.z = 1.0f;
            skeleton->m_joints[i].fixedTranslation = false;
            while (file->ChunksRemaining()) {
                file->BeginChunk();
                switch (file->GetCurrentID()) {
                case 0x4504:
                    skeleton->m_joints[i].fixedTranslation = file->GetLong() ? true : false;
                    break;
                case 0x4503:
                    skeleton->m_joints[i].mirrorJoint = file->GetLong();
                    skeleton->m_joints[i].mirrorScale.x = file->GetFloat();
                    skeleton->m_joints[i].mirrorScale.y = file->GetFloat();
                    skeleton->m_joints[i].mirrorScale.z = file->GetFloat();
                    break;
                }
                file->EndChunk();
            }
            i++;
        }
        file->EndChunk();
    }

    skeleton->m_joints[0].worldMatrix = skeleton->m_joints[0].restPose;
    InvertOrtho(&skeleton->m_joints[0].inverseWorldMatrix, skeleton->m_joints[0].restPose);
    for (i = 1; i < skeleton->m_numJoints; i++) {
        skeleton->m_joints[i].worldMatrix.Mult(skeleton->m_joints[i].restPose,
                                               skeleton->m_joints[skeleton->m_joints[i].parent].worldMatrix);
        InvertOrtho(&skeleton->m_joints[i].inverseWorldMatrix, skeleton->m_joints[i].worldMatrix);
    }
    return skeleton;
}

// @rename 0x8017932C __dt__15tSkeletonLoaderFv
