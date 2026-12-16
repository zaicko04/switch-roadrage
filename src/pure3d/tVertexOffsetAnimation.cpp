// UNIT-NOTE: the vertex offset animation TU: .text 0x80179A44-0x80179DAC (tVertexOffsetAnimation,
// tVertexOffsetAnimationLoader, then the weak tVertexOffset ctor and ~tVertexOffsetAnimationLoader),
// .data 0x80255810-0x80255960 (vtables tVertexOffsetAnimationLoader 0x802558C0,
// tVertexOffsetAnimation 0x80255944), .sdata2 0x802ABA78-0x802ABA80.
#pragma fp_contract off
#define PURE3D_TCHUNKFILE_IMPL
#include "pure3d/tVertexOffsetExpression.h"
#include "pure3d/tChunkFile.h"

// 0x80179A44
tVertexOffsetAnimation::~tVertexOffsetAnimation() {
    if (m_offsets) {
        delete[] m_offsets;
    }
}

// 0x80179AD0
tVertexOffsetAnimationLoader::tVertexOffsetAnimationLoader() : tSimpleChunkHandler(0x4A81) {}

// 0x80179B2C
tEntity* tVertexOffsetAnimationLoader::LoadObject(tChunkFile* file, tEntityStore* store) {
    char name[256];
    file->GetPString(name);
    file->GetLong();
    tVertexOffsetAnimation* anim = new tVertexOffsetAnimation;
    anim->SetName(name);
    anim->m_numOffsets = file->GetLong();
    anim->m_offsets = new tVertexOffset[anim->m_numOffsets];
    int i = 0;
    while (file->ChunksRemaining()) {
        switch (file->BeginChunk()) {
        case 0x4A80:
            anim->m_offsets[i].index = file->GetLong();
            anim->m_offsets[i].offset.x = file->GetFloat();
            anim->m_offsets[i].offset.y = file->GetFloat();
            anim->GetOffsets()[i].offset.z = file->GetFloat();
            i++;
            break;
        }
        file->EndChunk();
    }
    return anim;
}

// @rename 0x80179D24 __ct__13tVertexOffsetFv
// @rename 0x80179D28 __dt__28tVertexOffsetAnimationLoaderFv
