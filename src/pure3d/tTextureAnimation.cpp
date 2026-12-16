// UNIT-NOTE: the texture animation TU: .text 0x801793B0-0x80179A44 (tTextureAnimation,
// tTextureAnimationController, tTextureAnimationLoader, then the weak ~tTextureAnimationLoader),
// .data 0x80255540-0x80255810 (vtables tTextureAnimationLoader 0x80255690,
// tTextureAnimationController 0x802557A4, tTextureAnimation 0x802557E4), .sdata2 0x802ABA70-0x802ABA78.
#pragma fp_contract off
#define PURE3D_TCHUNKFILE_IMPL
#include "pure3d/tTextureAnimation.h"
#include "pure3d/tTexture.h"
#include "pure3d/tChunkFile.h"
#include "pure3d/tEntityStore.h"

#include "pddi/pddiShader.h"

inline tShader* FindShaderUID(tEntityStore* store, tUID uid) {
    return store->FindUID<tShader>(uid);
}

inline tShader* FindShader(tEntityStore* store, const char* name) {
    return FindShaderUID(store, tName::MakeUID(name));
}

inline tTextureAnimationController::tTextureAnimationController(const tTextureAnimationController& c) {
    m_material = 0;
    SetNameObject(*(const tName*)&c);
    tShader* material = c.m_material;
    SetMaterial(material);
    SetAnimation(((tTextureAnimationController&)c).GetAnimation());
    m_speed = c.m_speed;
}

// 0x801793B0
tTextureAnimation::~tTextureAnimation() {
    if (m_material) {
        m_material->Release();
    }
    m_material = 0;
    delete m_textures;
}

// 0x8017944C
tTextureAnimationController::tTextureAnimationController() {
    m_material = 0;
}

// 0x80179490
tTextureAnimationController::~tTextureAnimationController() {
    if (m_material) {
        m_material->Release();
        m_material = 0;
    }
}

// 0x8017950C
tFrameController* tTextureAnimationController::Clone() {
    return new tTextureAnimationController(*this);
}

// 0x801795C8
void tTextureAnimationController::SetMaterial(tShader* material) {
    float pad[2];
    if (material) {
        material->AddRef();
    }
    if (m_material) {
        m_material->Release();
    }
    m_material = material;
}

// 0x80179620
bool tTextureAnimationController::ValidAnimation(tAnimation* anim) {
    return dynamic_cast<tTextureAnimation*>(anim) != 0;
}

// 0x80179660
void tTextureAnimationController::Update() {
    if (m_material) {
        tTextureAnimation* anim = (tTextureAnimation*)m_animation;
        if (anim) {
            float frame = anim->RelativeFrame(m_frame, -1.0f, -1.0f);
            tEntity* texture;
            anim->GetTextures()->GetValue(frame, &texture);
            if (m_material) {
                m_material->SetTexture(0x584554, (tTexture*)texture);
            }
        }
    }
}

// 0x8017970C
tTextureAnimationLoader::tTextureAnimationLoader() : tSimpleChunkHandler(0x3520) {}

// 0x80179768
// NONMATCHING: stack layout only (the caster / float temporaries sit 4 bytes lower)
tEntity* tTextureAnimationLoader::LoadObject(tChunkFile* file, tEntityStore* store) {
    char name[256];
    file->GetPString(name);
    file->GetLong();
    tTextureAnimation* anim = new tTextureAnimation;
    anim->SetName(name);
    file->GetPString(name);
    tShader* material = FindShader(store, name);
    anim->SetMaterial(material);
    anim->m_numFrames = file->GetLong();
    anim->m_frameRate = file->GetFloat();
    anim->m_cyclic = file->GetLong() != 0;
    while (file->ChunksRemaining()) {
        switch (file->BeginChunk()) {
        case 0x3521:
            while (file->ChunksRemaining()) {
                switch (file->BeginChunk()) {
                case 0x42A0:
                    anim->m_textures = tEntityChannel::Load(file, store);
                    break;
                }
                file->EndChunk();
            }
            break;
        }
        file->EndChunk();
    }
    return anim;
}

// @rename 0x801799C0 __dt__23tTextureAnimationLoaderFv
