#ifndef PURE3D_TTEXTUREANIMATION_H
#define PURE3D_TTEXTUREANIMATION_H

// pure3d texture animation (round 16, worker C). One TU: .text 0x801793B0-0x80179A44
// (src/pure3d/tTextureAnimation.cpp):
//   tTextureAnimation           vtable 0x802557E4, size 0x28
//   tTextureAnimationController vtable 0x802557A4, size 0x30
//   tTextureAnimationLoader     vtable 0x80255690 (chunk 0x3520)
// The animation swaps the base texture ('TEX' parameter) of a shader from an entity channel.
#include "pure3d/tAnimation.h"
#include "pure3d/tChannel.h"
#include "pure3d/tFrameController.h"
#include "pure3d/tShader.h"

// size 0x28
class tTextureAnimation : public tAnimation {
public:
    tTextureAnimation() {
        m_textures = 0;
        m_material = 0;
    }
    virtual ~tTextureAnimation(); // 0x801793B0

    tShader* GetMaterial() { return m_material; }
    void SetMaterial(tShader* material) {
        if (material) {
            material->AddRef();
        }
        // the out-of-line Release call reloads the field it tested (the inline
        // tRefCounted::Release() wrapper would reuse the tested value)
        if (m_material) {
            fn_8015A4C0((tRefCounted*)m_material);
        }
        m_material = material;
    }
    tEntityChannel* GetTextures() {
        tEntityChannel* channel = m_textures;
        return channel;
    }

    unsigned int m_unk1C;       // 0x1C
    tEntityChannel* m_textures; // 0x20 chunk 0x42A0 (tTexture entities), owned
    tShader* m_material;        // 0x24 referenced
};

// size 0x30
class tTextureAnimationController : public tSimpleFrameController {
public:
    tTextureAnimationController(); // 0x8017944C
    tTextureAnimationController(const tTextureAnimationController& c);
    virtual ~tTextureAnimationController();        // 0x80179490
    virtual tFrameController* Clone();             // 0x20 0x8017950C
    virtual void Update();                         // 0x24 0x80179660
    virtual bool ValidAnimation(tAnimation* anim); // 0x38 0x80179620

    void SetMaterial(tShader* material); // 0x801795C8

    unsigned int m_unk24; // 0x24
    tShader* m_material;  // 0x28
    unsigned int m_unk2C; // 0x2C
};

class tTextureAnimationLoader : public tSimpleChunkHandler {
public:
    tTextureAnimationLoader(); // 0x8017970C
    virtual ~tTextureAnimationLoader() {} // 0x801799C0 (weak)
    virtual tEntity* LoadObject(tChunkFile* file, tEntityStore* store); // 0x80179768
};

#endif
