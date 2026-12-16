// UNIT-NOTE: the tPolySkin TU: .text 0x80170C90-0x8017159C (tPolySkin dtor, Display(tPose*),
// DisplayInstance, tPolySkinLoader ctor / LoadObject, then the weak loader dtor,
// SetHardwareSkinning, tPolySkin::Display, GetBoundingBox, GetBoundingSphere); .data 0x80254020-0x80254248
// (tSafeEntityCaster<tSkeleton> RTTI names, loader RTTI + vtable 0x8025410C, tPolySkin RTTI +
// vtable 0x802541D8); .sdata2 0x802ABA38-0x802ABA40. The tSafeEntityCaster<tSkeleton> vtables
// used by LoadObject are weak copies kept elsewhere (0x8020646C, 0x80210DC4).
#include "pure3d/tPolySkin.h"
#include "pure3d/tPose.h"
#include "pure3d/tPrimGroup.h"
#include "pure3d/tChunkFile.h"
#include "pure3d/tEntityStore.h"
#include "pddi/pddiPrimBuffer.h"


// p3d::context in the form that keeps a local (one stack slot in the callers' frames).
inline tContext* p3dSkinContext() {
    tContext* context = tPlatform::Get()->m_context;
    return context;
}

// 0x80170C90
tPolySkin::~tPolySkin() {
    delete[] m_matrices;
    int i;
    for (i = 0; i < m_numPrimGroups; i++) {
        fn_8015A4C0(m_primGroups[i]);
    }
    delete[] m_primGroups;
    tRefCounted::Release(m_skeleton);
}

// 0x80170D64
void tPolySkin::Display(tPose* pose) {
    if (pose) {
        pose->Evaluate();
        for (int i = 0; i < pose->GetNumJoints(); i++) {
            m_matrices[i].Mult(m_skeleton->GetJoint(i)->inverseWorldMatrix,
                               pose->GetJoint(i)->worldMatrix);
        }
        pddiExtHardwareSkinning* ext = p3dSkinContext()->GetDefaultShader();
        if (ext) {
            ext->Begin();
        }
        for (int j = 0; j < GetNumPrimGroups(); j++) {
            m_primGroups[j]->Display();
        }
        if (ext) {
            ext->End();
        }
    }
}

// 0x80170E74
void tPolySkin::DisplayInstance(tPose* pose, int instance) {
    for (int i = 0; i < pose->GetNumJoints(); i++) {
        m_matrices[i] = pose->GetJoint(i)->worldMatrix;
    }
    pddiExtHardwareSkinning* ext = p3dSkinContext()->GetDefaultShader();
    if (ext) {
        ext->Begin();
    }
    for (int i = 0; i < GetNumPrimGroups(); i++) {
        ((tPrimGroupSkinned*)m_primGroups[i])->DisplayInstance(instance);
    }
    if (ext) {
        ext->End();
    }
}

// 0x80170FDC
tPolySkinLoader::tPolySkinLoader() : tSimpleChunkHandler(0x10001) {
    m_hardware = true;
}

// 0x80171044
// NONMATCHING: stack layout only: frame 0x208 vs 0x220 (caster/float temps 0x10 lower, new-temp
// and loader 4 bytes apart instead of 8, skeleton-name buffer 4 bytes larger); code identical
tEntity* tPolySkinLoader::LoadObject(tChunkFile* file, tEntityStore* store) {
    char name[128];
    char skeletonName[128];
    file->GetPString(name);
    file->GetLong();
    file->GetPString(skeletonName);
    int numPrimGroups = file->GetLong();

    tPolySkin* skin = new tPolySkin(numPrimGroups);
    skin->SetName(name);
    skin->m_skeleton = store->Find<tSkeleton>(skeletonName);
    if (skin->m_skeleton) {
        skin->m_skeleton->AddRef();
        int count = skin->m_skeleton->m_numJoints + 1;
        skin->m_matrices = new rmt::Matrix[count];
        int last = skin->m_skeleton->m_numJoints;
        skin->m_matrices[last].Identity();
    }

    int group = 0;
    while (file->ChunksRemaining()) {
        file->BeginChunk();
        switch (file->GetCurrentID()) {
        case 0x10002: {
            tPrimGroupLoader loader;
            skin->m_primGroups[group] =
                loader.LoadSkinned(file, store, skin->m_matrices, m_hardware);
            skin->m_primGroups[group]->AddRef();
            group++;
            break;
        }
        case 0x10004:
            skin->m_sphere.m_centre[0] = file->GetFloat();
            skin->m_sphere.m_centre[1] = file->GetFloat();
            skin->m_sphere.m_centre[2] = file->GetFloat();
            skin->m_sphere.m_radius = file->GetFloat();
            break;
        case 0x10003:
            skin->m_box.m_low[0] = file->GetFloat();
            skin->m_box.m_low[1] = file->GetFloat();
            skin->m_box.m_low[2] = file->GetFloat();
            skin->m_box.m_high[0] = file->GetFloat();
            skin->m_box.m_high[1] = file->GetFloat();
            skin->m_box.m_high[2] = file->GetFloat();
            break;
        }
        file->EndChunk();
    }
    return skin;
}

// @rename 0x80171498 __dt__15tPolySkinLoaderFv
// @rename 0x8017151C SetHardwareSkinning__15tPolySkinLoaderFb
// @rename 0x80171524 Display__9tPolySkinFv
// @rename 0x80171544 GetBoundingBox__9tPolySkinFP6tBox3D
// @rename 0x80171578 GetBoundingSphere__9tPolySkinFP7tSphere
