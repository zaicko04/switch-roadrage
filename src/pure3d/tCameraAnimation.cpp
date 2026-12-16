// UNIT-NOTE: the camera animation TU: .text 0x80166CBC-0x80167820 (includes the weak
// tVectorChannel dtor 0x80166E18), .data 0x8025220C-0x80252490 (with the tVectorChannel vtable
// 0x80252464), .sdata 0x802A6008-0x802A6070, .sdata2 0x802AB978-0x802AB998.
#define PURE3D_TCHUNKFILE_IMPL
#include "pure3d/tAnimation.h"
#include "pure3d/tChannel.h"
#include "pure3d/tChunkFile.h"

// No pure3d TU uses fused multiply-add.
#pragma fp_contract off

// TODO(header): tRefCounted::Assign (pure3d's ref-counted pointer assignment)
template <class T> inline void tRefAssign(T*& dst, T* src) {
    if (src) {
        src->AddRef();
    }
    if (dst) {
        dst->Release();
    }
    dst = src;
}
// end TODO(header)

// @stripped
tCameraAnimation::tCameraAnimation() : m_position(0), m_direction(0), m_up(0), m_fov(0) {}

// @rename 0x80166CBC __dt__10tAnimationFv

// 0x80166D20
tCameraAnimation::~tCameraAnimation() {
    delete m_position;
    delete m_direction;
    delete m_up;
    delete m_fov;
}

// @rename 0x80166E18 __dt__14tVectorChannelFv

// 0x80166E64
tCameraAnimationController::tCameraAnimationController() {
    m_camera = 0;
}

// 0x80166EA8
tCameraAnimationController::~tCameraAnimationController() {
    if (m_camera) {
        m_camera->Release();
    }
}

// 0x80166F1C
tFrameController* tCameraAnimationController::Clone() {
    return new tCameraAnimationController(*this);
}

// 0x80166FD0
void tCameraAnimationController::SetCamera(tVectorCamera* camera) {
    float pad[2];
    tRefAssign(m_camera, camera);
}

// 0x80167028
bool tCameraAnimationController::ValidAnimation(tAnimation* anim) {
    return dynamic_cast<tCameraAnimation*>(anim) != 0;
}

// 0x80167068
void tCameraAnimationController::UpdateSingle() {
    if (m_camera) {
        rmt::Vector v;
        float oldFov, aspect;
        float pad;
        tVectorChannel* position;
        tVectorChannel* direction;
        tVectorChannel* up;
        tVectorChannel* fov;
        tCameraAnimation* anim = (tCameraAnimation*)m_layers[0].anim;
        float frame = anim->RelativeFrame(m_layers[0].frame, -1.0f, -1.0f);
        position = anim->m_position;
        direction = anim->m_direction;
        up = anim->m_up;
        fov = anim->m_fov;
        frame = (float)(unsigned int)(0.5f + frame);
        if (position) {
            position->GetValue(frame, &v);
            m_camera->SetPosition(v);
        }
        if (direction) {
            direction->GetValue(frame, &v);
            m_camera->SetDirection(v);
        }
        if (up) {
            up->GetValue(frame, &v);
            m_camera->SetVUp(v);
        }
        if (fov) {
            fov->GetValue(frame, &v);
            m_camera->GetFOV(&oldFov, &aspect);
            m_camera->SetFOV(v.x, aspect);
        }
    }
}

// 0x801671DC
void tCameraAnimationController::UpdateBlended() {
    if (m_camera) {
        rmt::Vector position(0.0f, 0.0f, 0.0f);
        rmt::Vector direction(0.0f, 0.0f, 0.0f);
        rmt::Vector up(0.0f, 0.0f, 0.0f);
        rmt::Vector fov(0.0f, 0.0f, 0.0f);
        rmt::Vector v;
        float oldFov, aspect;
        float pad[2];
        tVectorChannel* positionChannel;
        tVectorChannel* directionChannel;
        tVectorChannel* upChannel;
        tVectorChannel* fovChannel;
        for (int i = 0; i < m_numLayers; i++) {
            tCameraAnimation* anim = (tCameraAnimation*)m_layers[i].anim;
            float frame = anim->RelativeFrame(m_layers[i].frame, -1.0f, -1.0f);
            float weight = m_layers[i].weight;
            if (i == 0) {
                weight = 1.0f;
            }
            positionChannel = anim->m_position;
            directionChannel = anim->m_direction;
            upChannel = anim->m_up;
            fovChannel = anim->m_fov;
            if (positionChannel) {
                positionChannel->GetValue(frame, &v);
                position.x += v.x * weight;
                position.y += v.y * weight;
                position.z += v.z * weight;
            }
            if (directionChannel) {
                directionChannel->GetValue(frame, &v);
                direction.x += v.x * weight;
                direction.y += v.y * weight;
                direction.z += v.z * weight;
            }
            if (upChannel) {
                upChannel->GetValue(frame, &v);
                up.x += v.x * weight;
                up.y += v.y * weight;
                up.z += v.z * weight;
            }
            if (fovChannel) {
                fovChannel->GetValue(frame, &v);
                fov.x += v.x * weight;
                fov.y += v.y * weight;
                fov.z += v.z * weight;
            }
        }
        m_camera->SetPosition(position);
        m_camera->SetDirection(direction);
        m_camera->SetVUp(up);
        m_camera->GetFOV(&oldFov, &aspect);
        m_camera->SetFOV(fov.x, aspect);
    }
}

// 0x80167488
tCameraAnimationLoader::tCameraAnimationLoader() : tSimpleChunkHandler(0x4900) {}

// 0x801674E4
// NONMATCHING: stack slot order only (the GetFloat temporary sits 4 bytes higher and the four
// channel loaders 4 bytes lower in the target); GetString instead of GetPString is worse
tEntity* tCameraAnimationLoader::LoadObject(tChunkFile* file, tEntityStore* store) {
    char name[256];
    file->GetPString(name);
    file->GetLong();

    tCameraAnimation* anim = new tCameraAnimation;
    anim->SetName(name);

    file->GetPString(name);
    anim->m_numFrames = file->GetLong();
    anim->m_frameRate = file->GetFloat();
    anim->m_cyclic = file->GetLong() != 0;

    while (file->ChunksRemaining()) {
        switch (file->BeginChunk()) {
        case 0x4901:
            while (file->ChunksRemaining()) {
                switch (file->BeginChunk()) {
                case 0x4902: {
                    tVectorChannelLoader loader;
                    loader.m_version = 0;
                    file->BeginChunk();
                    anim->m_position = loader.LoadChannel(file);
                    file->EndChunk();
                    break;
                }
                case 0x4903: {
                    tVectorChannelLoader loader;
                    loader.m_version = 0;
                    file->BeginChunk();
                    anim->m_direction = loader.LoadChannel(file);
                    file->EndChunk();
                    break;
                }
                case 0x4904: {
                    tVectorChannelLoader loader;
                    loader.m_version = 0;
                    file->BeginChunk();
                    anim->m_up = loader.LoadChannel(file);
                    file->EndChunk();
                    break;
                }
                case 0x4905: {
                    tVectorChannelLoader loader;
                    loader.m_version = 0;
                    file->BeginChunk();
                    anim->m_fov = loader.LoadChannel(file);
                    file->EndChunk();
                    break;
                }
                }
                file->EndChunk();
            }
            break;
        }
        file->EndChunk();
    }
    return anim;
}

// @rename 0x8016779C __dt__22tCameraAnimationLoaderFv
