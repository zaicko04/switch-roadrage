// UNIT-NOTE: the optic effect loader TU: .text 0x8017D33C-0x8017E4A8 (tCoronaLoader,
// tLensFlareLoader, tCoronaLoaderV13, tLensFlareLoaderV13, then the weak loader dtors),
// .data 0x80256258-0x802564A0
// ("p3d_default", RTTI records, vtables tLensFlareLoaderV13 0x80256308, tCoronaLoaderV13 0x8025635C,
// tLensFlareLoader 0x802563B0, tCoronaLoader 0x80256458, tSafeEntityCaster<tShader> data),
// .sdata2 0x802ABAE8-0x802ABAF8 (0.5, 0, 1, 1000).
#define PURE3D_TCHUNKFILE_IMPL
#include "pure3d/tLensFlare.h"
#include "pure3d/tChunkFile.h"
#include "pure3d/tEntityStore.h"
#include "pure3d/tShader.h"

// 0x8017D33C
tCoronaLoader::tCoronaLoader() : tSimpleChunkHandler(0x16000) {}

// 0x8017D39C
// NONMATCHING: stack offsets only (target frame is larger; name buffer and temps sit higher)
tEntity* tCoronaLoader::LoadObject(tChunkFile* file, tEntityStore* store) {
    char name[256];
    file->GetPString(name);
    file->GetLong();
    tCorona* corona = new tCorona;
    corona->SetName(name);
    file->GetPString(name);
    tShader* shader = store->FindUID<tShader>(tName::MakeUID(name));
    if (shader == 0) {
        shader = store->FindUID<tShader>(tName::MakeUID("p3d_default"));
    }
    corona->SetShader(shader);
    corona->SetColour(tColour(file->GetLong()));
    int frameDelay = file->GetLong();
    if (frameDelay > 0) {
        corona->m_frameDelay = frameDelay;
    }
    int numFrames = file->GetLong();
    if (numFrames > 0) {
        corona->m_numFrames = numFrames;
    }
    corona->m_halfWidth = 0.5f * file->GetFloat();
    corona->m_halfHeight = 0.5f * file->GetFloat();
    corona->m_radius = file->GetFloat();
    corona->SetFadeTime(file->GetFloat());
    corona->SetMaxDistance(file->GetFloat());
    corona->m_fixedSize = file->GetLong() != 0;
    corona->SetFrameRate(file->GetFloat());
    while (file->ChunksRemaining()) {
        switch (file->BeginChunk()) {
        case 0x16F00: {
            float x = file->GetFloat();
            float y = file->GetFloat();
            float z = file->GetFloat();
            corona->SetPosition(x, y, z);
            break;
        }
        }
        file->EndChunk();
    }
    return corona;
}

// 0x8017D73C
tLensFlareLoader::tLensFlareLoader() : tSimpleChunkHandler(0x16001) {}

// 0x8017D79C
// NONMATCHING: stack offsets only (inline-temp slot order and frame size differ; code identical)
tEntity* tLensFlareLoader::LoadObject(tChunkFile* file, tEntityStore* store) {
    char name[256];
    file->GetPString(name);
    file->GetLong();
    tLensFlare* flare = new tLensFlare(file->GetLong());
    flare->SetName(name);
    flare->m_radius = file->GetFloat();
    flare->SetFadeTime(file->GetFloat());
    flare->SetMaxDistance(file->GetFloat());
    flare->SetFrameRate(file->GetFloat());
    unsigned int index = 0;
    while (file->ChunksRemaining()) {
        switch (file->BeginChunk()) {
        case 0x16002: {
            file->GetPString(name);
            tShader* shader = store->FindUID<tShader>(tName::MakeUID(name));
            if (shader == 0) {
                shader = store->FindUID<tShader>(tName::MakeUID("p3d_default"));
            }
            flare->SetShader(index, shader);
            flare->SetColour(index, tColour(file->GetLong()));
            flare->SetDistance(index, file->GetFloat());
            flare->SetWidth(index, file->GetFloat());
            flare->SetHeight(index, file->GetFloat());
            index++;
            break;
        }
        case 0x16F00: {
            float x = file->GetFloat();
            float y = file->GetFloat();
            float z = file->GetFloat();
            flare->SetPosition(x, y, z);
            break;
        }
        }
        file->EndChunk();
    }
    return flare;
}

// 0x8017DB48
tCoronaLoaderV13::tCoronaLoaderV13() : tSimpleChunkHandler(0x2400) {}

// 0x8017DBA4
// NONMATCHING: stack offsets only (inline-temp slot order and frame size differ; code identical)
tEntity* tCoronaLoaderV13::LoadObject(tChunkFile* file, tEntityStore* store) {
    char name[256];
    file->GetPString(name);
    file->GetLong();
    tCorona* corona = new tCorona;
    corona->SetName(name);
    float x = file->GetFloat();
    float y = file->GetFloat();
    float z = file->GetFloat();
    corona->SetPosition(x, y, z);
    corona->m_radius = file->GetFloat();
    corona->SetFadeTime(1.0f / file->GetFloat());
    corona->SetMaxDistance(file->GetFloat());
    file->GetLong();
    file->GetPString(name);
    tShader* shader = store->FindUID<tShader>(tName::MakeUID(name));
    if (shader == 0) {
        shader = store->FindUID<tShader>(tName::MakeUID("p3d_default"));
    }
    corona->SetShader(shader);
    corona->SetColour(tColour(file->GetLong()));
    corona->m_halfWidth = 0.5f * file->GetFloat();
    corona->m_halfHeight = 0.5f * file->GetFloat();
    corona->m_fixedSize = file->GetLong() != 0;
    return corona;
}

// 0x8017DEBC
tLensFlareLoaderV13::tLensFlareLoaderV13() : tSimpleChunkHandler(0x2401) {}

// 0x8017DF18
// NONMATCHING: stack offsets only (inline-temp slot order and frame size differ; code identical)
tEntity* tLensFlareLoaderV13::LoadObject(tChunkFile* file, tEntityStore* store) {
    char name[256];
    file->GetPString(name);
    file->GetLong();
    tLensFlare* flare = new tLensFlare(file->GetLong());
    flare->SetName(name);
    float x = file->GetFloat();
    float y = file->GetFloat();
    float z = file->GetFloat();
    flare->SetPosition(x, y, z);
    flare->m_radius = file->GetFloat();
    flare->SetFadeTime(1.0f / file->GetFloat());
    flare->SetMaxDistance(file->GetFloat());
    file->GetLong();
    unsigned int index = 0;
    while (file->ChunksRemaining()) {
        switch (file->BeginChunk()) {
        case 0x2402: {
            file->GetPString(name);
            tShader* shader = store->FindUID<tShader>(tName::MakeUID(name));
            if (shader == 0) {
                shader = store->FindUID<tShader>(tName::MakeUID("p3d_default"));
            }
            flare->SetShader(index, shader);
            flare->SetColour(index, tColour(file->GetLong()));
            flare->SetDistance(index, file->GetFloat());
            flare->SetWidth(index, file->GetFloat());
            flare->SetHeight(index, file->GetFloat());
            index++;
            break;
        }
        }
        file->EndChunk();
    }
    return flare;
}

// @rename 0x8017E298 __dt__19tLensFlareLoaderV13Fv
// @rename 0x8017E31C __dt__16tCoronaLoaderV13Fv
// @rename 0x8017E3A0 __dt__16tLensFlareLoaderFv
// @rename 0x8017E424 __dt__13tCoronaLoaderFv
