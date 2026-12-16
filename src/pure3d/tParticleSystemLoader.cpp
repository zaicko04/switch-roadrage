// UNIT-NOTE: the particle-system loader TU (tParticleSystemLoader, tEmitterLoader /
// tPointEmitterLoader / tSpriteEmitterLoader, the generator loaders, tParticleForceLoader +
// point/plane, tParticleCollisionLoader + plane, tParticleSystemLoaderV13, weak loader dtors,
// tSafeEntityCaster<tParticleCollision/tParticleForce>::Cast, __sinit):
// .text 0x80180530-0x80184EF0 (__sinit 0x80184EB4, .ctors 0x801FC568),
// .data 0x80256890-0x80256FD8, .sdata2 0x802ABB30-0x802ABB48, .bss 0x8029BA88 (0x28),
// .sbss 0x802A9970. Real file name: something like particlesystemloader.cpp.
#include "pure3d/tParticleSystemLoader.h"
#include "pure3d/tChunkFile.h"
#include "pure3d/tEntityStore.h"
#include "pure3d/tGenerator.h"
#include "pure3d/tChannel.h"
#include "pure3d/tEmitter.h"
#include "pure3d/tShader.h"
#include "radmath/matrix.hpp"

#define PURE3D_TEFFECT_PARTICLE
#include "pure3d/tEffect.h"

#include "pure3d/tParticleSystem.h"
#include "pure3d/tParticleForce.h"

#include "pure3d/tParticlePlaneCollision.h"

#include "pure3d/utility.h"

// Takes the matrix by value: the dead 0x40-byte parameter copy is what gives the loaders their
// extra stack space. Real name unknown (probably a setter on the loaded object).
inline void SetMatrix(rmt::Matrix& dst, rmt::Matrix src) {
    dst = src;
}

template <class T>
inline void TempDelete(T* p) {
    p->~T();
    fn_80163500(p);
}

template <class T>
inline void Assign(T*& dst, T* src) {
    if (src) {
        src->AddRef();
    }
    if (dst) {
        dst->Release();
    }
    dst = src;
}

// Header statics every pure3d/game TU constructs (see game/VehicleDB.cpp).
struct UnkHandle {
    UnkHandle() : m_id(-1) {}
    int m_id;
    int m_unk4;
};
static rmt::Vector s_unkVector0(0.0f, 1.0f, 0.0f);
static UnkHandle s_unkHandle;
static rmt::Vector s_unkVector1(0.0f, 0.0f, 0.0f), s_unkVector2(0.0f, 0.0f, 0.0f);

static tPointGenerator* LoadPointGenerator(tChunkFile* file);
static tPlaneGenerator* LoadPlaneGenerator(tChunkFile* file);
static tSphereGenerator* LoadSphereGenerator(tChunkFile* file);
static tEmitter* LoadEmitterV13(tChunkFile* file, tEntityStore* store, tParticleSystem* system);
static tPointGenerator* LoadPointGeneratorV13(tChunkFile* file);
static tPlaneGenerator* LoadPlaneGeneratorV13(tChunkFile* file);
static tSphereGenerator* LoadSphereGeneratorV13(tChunkFile* file);

// 0x80180530
static tGeneratorCurve* LoadCurve(tChunkFile* file, bool temp) {
    file->BeginChunk();
    tGeneratorCurve* curve;
    if (temp) {
        curve = new (fn_801634D8(sizeof(tGeneratorCurve))) tGeneratorCurve(true);
    } else {
        curve = new tGeneratorCurve(false);
    }
    int numKeys = file->GetLong();
    int n = numKeys;
    curve->SetNumKeys(n);
    int* frames;
    float* values;
    if (temp) {
        frames = (int*)fn_801634D8(n * 4);
        values = (float*)fn_801634D8(n * 4);
    } else {
        frames = new int[n];
        values = new float[n];
    }
    int i;
    for (i = 0; i < numKeys; i++) {
        frames[i] = file->GetLong();
    }
    for (i = 0; i < numKeys; i++) {
        values[i] = file->GetFloat();
    }
    curve->SetFrames(frames);
    curve->SetValues(values);
    file->EndChunk();
    return curve;
}

// 0x801806A8
tParticleSystemLoader::tParticleSystemLoader() : tSimpleChunkHandler(0x15000) {}

// 0x80180708
// NONMATCHING: stack layout only (target frame 0x28 bytes larger; unknown unused locals)
tEntity* tParticleSystemLoader::LoadObject(tChunkFile* file, tEntityStore* store) {
    tParticleSystem* system = new tParticleSystem;
    char name[128];
    file->GetPString(name);
    system->SetName(name);
    file->GetLong();
    int numEmitters = file->GetLong();
    system->m_frameTime = 1000.0f / file->GetFloat();
    system->m_numFrames = (float)file->GetLong();
    system->m_unk20 = (float)file->GetLong();
    system->m_startFrame = (float)file->GetLong();
    bool cycle = false;
    if (file->GetUWord() != 0) {
        cycle = true;
    }
    system->m_cycle = cycle;
    system->m_sortEmitters = (file->GetUWord() != 0) ? true : false;
    if (numEmitters > 0) {
        int i = 0;
        tEmitter** emitters = new tEmitter*[numEmitters];
        while (file->ChunksRemaining()) {
            switch (file->BeginChunk()) {
            case 0x15401: {
                tPointEmitterLoader loader;
                emitters[i] = loader.LoadEmitter(file, store, system);
                emitters[i]->AddRef();
                i++;
                break;
            }
            case 0x15402: {
                tSpriteEmitterLoader loader;
                emitters[i] = loader.LoadEmitter(file, store, system);
                emitters[i]->AddRef();
                i++;
                break;
            }
            case 0x15F00: {
                rmt::Matrix m;
                file->GetData(&m, 16, 4);
                SetMatrix(system->m_transform, m);
                break;
            }
            }
            file->EndChunk();
        }
        system->m_numEmitters = numEmitters;
        system->m_emitters = emitters;
    }
    tParticleSystemInstance* instance = new tParticleSystemInstance(system, name);
    store->Store(instance);
    return system;
}

// 0x80180AB8
// NONMATCHING: stack layout only (casters 4 bytes apart, frame 0x18 larger)
void tEmitterLoader::LoadData(tChunkFile* file, tEntityStore* store, tParticleSystem* system,
                              tEmitter* emitter) {
    file->GetLong();
    char name[128];
    file->GetPString(name);
    emitter->m_uid = tName::MakeUID(name);
    emitter->m_particleType = file->GetLong();
    emitter->m_mode = file->GetUWord();
    while (file->ChunksRemaining()) {
        switch (file->BeginChunk()) {
        case 0x15640: {
            file->GetLong();
            emitter->SetNumForces(file->GetLong());
            if (emitter->m_numForces > 0) {
                int i = 0;
                while (file->ChunksRemaining()) {
                    switch (file->BeginChunk()) {
                    case 0x15641:
                        file->GetLong();
                        file->GetPString(name);
                        emitter->SetForce(i, store->FindUID<tParticleForce>(tName::MakeUID(name)));
                        i++;
                        break;
                    }
                    file->EndChunk();
                }
            }
            break;
        }
        case 0x15740: {
            file->GetLong();
            emitter->SetNumCollisions(file->GetLong());
            if (emitter->m_numCollisions > 0) {
                int i = 0;
                while (file->ChunksRemaining()) {
                    switch (file->BeginChunk()) {
                    case 0x15741:
                        file->GetLong();
                        file->GetPString(name);
                        emitter->SetCollision(i,
                                      store->FindUID<tParticleCollision>(tName::MakeUID(name)));
                        i++;
                        break;
                    }
                    file->EndChunk();
                }
            }
            break;
        }
        }
        file->EndChunk();
    }
}

// 0x80180E0C
tEmitter* tPointEmitterLoader::LoadEmitter(tChunkFile* file, tEntityStore* store,
                                           tParticleSystem* system) {
    tPointEmitter* emitter = new tPointEmitter(system, 0);
    LoadData(file, store, system, emitter);
    return emitter;
}

// 0x80180E88
// NONMATCHING: stack layout only (frame 0x10 larger) plus a swapped pair of case-constant registers
void tPointEmitterLoader::LoadData(tChunkFile* file, tEntityStore* store, tParticleSystem* system,
                                   tEmitter* e) {
    tPointEmitter* emitter = (tPointEmitter*)e;
    file->GetLong();
    char name[128];
    file->GetPString(name);
    emitter->m_uid = tName::MakeUID(name);
    file->GetPString(name);
    emitter->SetShader(store->FindUID<tShader>(tName::MakeUID(name)));
    int numBlendData = file->GetLong();
    if (numBlendData > 0) {
        emitter->m_blendData = new tEmitterBlendData*[numBlendData];
    }
    tGeneratorCurve* curve58 = 0;
    tGeneratorCurve* curve120 = 0;
    tColourChannel* colour = 0;
    tGeneratorCurve* curve48 = 0;
    tGeneratorCurve* curve44 = 0;
    tGeneratorCurve* curve4C = 0;
    tGeneratorCurve* curve2B0 = 0;
    tVectorChannel* translation = 0;
    tRotationChannel* rotation = 0;
    tColourChannel* colour1E8 = 0;
    tGenerator* generator = 0;
    while (file->ChunksRemaining()) {
        switch (file->BeginChunk()) {
        case 0x15400:
            tEmitterLoader::LoadData(file, store, system, emitter);
            break;
        case 0x15501: {
            tPointEmitterBlendData* blend = new tPointEmitterBlendData;
            LoadBlendData(file, store, system, emitter, blend);
            emitter->m_blendData[emitter->m_numBlendData] = blend;
            emitter->m_numBlendData++;
            break;
        }
        case 0x15214:
            curve58 = LoadCurve(file, true);
            break;
        case 0x15217:
            curve120 = LoadCurve(file, true);
            break;
        case 0x15218: {
            file->BeginChunk();
            tColourChannelLoader loader;
            colour = loader.Load(file, true);
            file->EndChunk();
            break;
        }
        case 0x15219:
            curve48 = LoadCurve(file, false);
            break;
        case 0x1521A: {
            file->BeginChunk();
            tColourChannelLoader loader;
            colour1E8 = loader.Load(file, true);
            file->EndChunk();
            break;
        }
        case 0x1521B:
            curve44 = LoadCurve(file, false);
            break;
        case 0x1521C:
            curve4C = LoadCurve(file, false);
            break;
        case 0x1521D:
            curve2B0 = LoadCurve(file, true);
            break;
        case 0x15227: {
            file->BeginChunk();
            tVectorChannelLoader loader;
            loader.m_version = 0;
            translation = loader.LoadChannel(file);
            file->EndChunk();
            break;
        }
        case 0x15228: {
            file->BeginChunk();
            tRotationChannelLoader loader;
            loader.m_version = 0;
            rotation = loader.LoadChannel(file);
            file->EndChunk();
            break;
        }
        case 0x15140:
            generator = LoadPointGenerator(file);
            break;
        case 0x15141:
            generator = LoadPlaneGenerator(file);
            break;
        case 0x15142:
            generator = LoadSphereGenerator(file);
            break;
        }
        file->EndChunk();
    }
    if (colour1E8) {
        emitter->m_colourChannel = new tColourChannel(1, false);
        tColour white(-1);
        emitter->m_colourChannel->SetValue(0, &white);
        emitter->m_colourChannel->SetFrame(0, 0);
    } else {
        emitter->m_colourChannel = new tColourChannel(colour, false);
    }
    TempDelete(colour);
    emitter->m_unk48 = curve48;
    emitter->m_unk44 = curve44;
    emitter->m_unk4C = curve4C;
    emitter->m_unk50 = (tVectorChannel3DOF*)translation;
    emitter->m_unk54 = (tEulerChannel3DOF*)rotation;
    emitter->SetGenerator(generator);
    fn_80188624(curve58, emitter->m_unk58, 50, system->m_unk20, 1.0f);
    if (curve58) {
        TempDelete(curve58);
    }
    fn_80188624(curve120, emitter->m_unk120, 50, system->m_unk20, 1.0f);
    if (curve120) {
        TempDelete(curve120);
    }
    fn_80188760(colour1E8, emitter->m_unk1E8, 50, system->m_unk20, tColour(-1));
    if (colour1E8) {
        TempDelete(colour1E8);
    }
    fn_80188624(curve2B0, emitter->m_unk2B0, 50, system->m_unk20, 1.0f);
    if (curve2B0) {
        TempDelete(curve2B0);
    }
}

// 0x801814F4
// NONMATCHING: stack layout only (frame 8 larger); the target converts GetMaxValue() twice before the compare
void tPointEmitterLoader::LoadBlendData(tChunkFile* file, tEntityStore* store,
                                        tParticleSystem* system, tEmitter* emitter,
                                        tEmitterBlendData* b) {
    tPointEmitterBlendData* blend = (tPointEmitterBlendData*)b;
    int version = file->GetLong();
    char name[128];
    file->GetPString(name);
    while (file->ChunksRemaining()) {
        switch (file->BeginChunk()) {
        case 0x15210:
            blend->m_unk4 = LoadCurve(file, false);
            break;
        case 0x15211:
            blend->m_unk10 = LoadCurve(file, false);
            break;
        case 0x15212:
            blend->m_unk8 = LoadCurve(file, false);
            break;
        case 0x15213:
            blend->m_unk14 = LoadCurve(file, false);
            break;
        case 0x15215:
            blend->m_unkC = LoadCurve(file, false);
            break;
        case 0x15216:
            blend->m_unk18 = LoadCurve(file, false);
            break;
        case 0x15224: {
            blend->m_unk1C = LoadCurve(file, false);
            int max = (int)blend->m_unk1C->GetMaxValue();
            if (emitter->m_maxParticles < max) {
                emitter->m_maxParticles = max;
            }
            break;
        }
        case 0x15225:
            blend->m_unk20 = LoadCurve(file, false);
            break;
        case 0x15226:
            blend->m_unk24 = LoadCurve(file, false);
            break;
        case 0x15229:
            blend->m_unk28 = LoadCurve(file, false);
            break;
        case 0x15500:
            break;
        }
        file->EndChunk();
    }
    if (blend->m_unk28 == 0) {
        blend->m_unk28 = new tGeneratorCurve(1, false);
        blend->m_unk28->SetKey(0, 0, 0.0f);
    }
}

// 0x8018176C
tEmitter* tSpriteEmitterLoader::LoadEmitter(tChunkFile* file, tEntityStore* store,
                                            tParticleSystem* system) {
    tSpriteEmitter* emitter = new tSpriteEmitter(system, 0);
    LoadData(file, store, system, emitter);
    return emitter;
}

// 0x801817E8
// NONMATCHING: stack layout and register allocation (the emitter parameter is used directly in the target)
void tSpriteEmitterLoader::LoadData(tChunkFile* file, tEntityStore* store, tParticleSystem* system,
                                    tEmitter* emitter) {
    int version = file->GetLong();
    char name[128];
    file->GetPString(name);
    ((tSpriteEmitter*)emitter)->m_uid = tName::MakeUID(name);
    ((tSpriteEmitter*)emitter)->m_unk51C = file->GetLong();
    ((tSpriteEmitter*)emitter)->m_unk520 = file->GetFloat();
    int value = file->GetLong();
    if (value > 0) {
        ((tSpriteEmitter*)emitter)->m_unk518 = value;
    }
    ((tSpriteEmitter*)emitter)->SetNumFrames(file->GetLong());
    int numBlendData = file->GetLong();
    if (numBlendData > 0) {
        ((tSpriteEmitter*)emitter)->m_blendData = new tEmitterBlendData*[numBlendData];
    }
    tGeneratorCurve* curve380 = 0;
    tGeneratorCurve* curve448 = 0;
    while (file->ChunksRemaining()) {
        switch (file->BeginChunk()) {
        case 0x15401:
            tPointEmitterLoader::LoadData(file, store, system, emitter);
            break;
        case 0x15502: {
            tSpriteEmitterBlendData* blend = new tSpriteEmitterBlendData;
            LoadBlendData(file, store, system, emitter, blend);
            ((tSpriteEmitter*)emitter)->m_blendData[((tSpriteEmitter*)emitter)->m_numBlendData] = blend;
            ((tSpriteEmitter*)emitter)->m_numBlendData++;
            break;
        }
        case 0x15220:
            curve380 = LoadCurve(file, true);
            break;
        case 0x15223:
            curve448 = LoadCurve(file, true);
            break;
        }
        file->EndChunk();
    }
    fn_80188624(curve380, ((tSpriteEmitter*)emitter)->m_unk380, 50, system->m_unk20, 1.0f);
    if (curve380) {
        TempDelete(curve380);
    }
    fn_80188624(curve448, ((tSpriteEmitter*)emitter)->m_unk448, 50, system->m_unk20, 1.0f);
    if (curve448) {
        TempDelete(curve448);
    }
}

// 0x80181A9C
void tSpriteEmitterLoader::LoadBlendData(tChunkFile* file, tEntityStore* store,
                                         tParticleSystem* system, tEmitter* emitter,
                                         tEmitterBlendData* blend) {
    file->GetLong();
    char name[128];
    file->GetPString(name);
    while (file->ChunksRemaining()) {
        switch (file->BeginChunk()) {
        case 0x15501:
            tPointEmitterLoader::LoadBlendData(file, store, system, emitter, blend);
            break;
        case 0x1521E:
            ((tSpriteEmitterBlendData*)blend)->m_unk2C = LoadCurve(file, false);
            break;
        case 0x1521F:
            ((tSpriteEmitterBlendData*)blend)->m_unk34 = LoadCurve(file, false);
            break;
        case 0x15221:
            ((tSpriteEmitterBlendData*)blend)->m_unk30 = LoadCurve(file, false);
            break;
        case 0x15222:
            ((tSpriteEmitterBlendData*)blend)->m_unk38 = LoadCurve(file, false);
            break;
        }
        file->EndChunk();
    }
}

// 0x80181C14
static tPointGenerator* LoadPointGenerator(tChunkFile* file) {
    tPointGenerator* generator = new tPointGenerator;
    int version = file->GetLong();
    while (file->ChunksRemaining()) {
        switch (file->BeginChunk()) {
        case 0x15101:
            generator->m_thetaSpreadCurve = LoadCurve(file, false);
            break;
        case 0x15102:
            generator->m_phiSpreadCurve = LoadCurve(file, false);
            break;
        case 0x15103:
            generator->m_distanceCurve = LoadCurve(file, false);
            break;
        }
        file->EndChunk();
    }
    if (generator->m_distanceCurve == 0) {
        generator->m_distanceCurve = new tGeneratorCurve(1, false);
        generator->m_distanceCurve->SetKey(0, 0, 0.0f);
    }
    return generator;
}

// 0x80181D40
static tPlaneGenerator* LoadPlaneGenerator(tChunkFile* file) {
    int version = file->GetLong();
    tPlaneGenerator* generator = new tPlaneGenerator;
    generator->m_axisU.x = file->GetFloat();
    generator->m_axisU.y = file->GetFloat();
    generator->m_axisU.z = file->GetFloat();
    generator->m_axisV.x = file->GetFloat();
    generator->m_axisV.y = file->GetFloat();
    generator->m_axisV.z = file->GetFloat();
    while (file->ChunksRemaining()) {
        switch (file->BeginChunk()) {
        case 0x15104:
            generator->m_widthCurve = LoadCurve(file, false);
            break;
        case 0x15105:
            generator->m_heightCurve = LoadCurve(file, false);
            break;
        case 0x15101:
            generator->m_thetaSpreadCurve = LoadCurve(file, false);
            break;
        case 0x15102:
            generator->m_phiSpreadCurve = LoadCurve(file, false);
            break;
        case 0x15103:
            generator->m_distanceCurve = LoadCurve(file, false);
            break;
        }
        file->EndChunk();
    }
    if (generator->m_distanceCurve == 0) {
        generator->m_distanceCurve = new tGeneratorCurve(1, false);
        generator->m_distanceCurve->SetKey(0, 0, 0.0f);
    }
    if (generator->m_widthCurve == 0) {
        generator->m_widthCurve = new tGeneratorCurve(1, false);
        generator->m_widthCurve->SetKey(0, 0, generator->m_axisU.x);
    }
    if (generator->m_heightCurve == 0) {
        generator->m_heightCurve = new tGeneratorCurve(1, false);
        generator->m_heightCurve->SetKey(0, 0, generator->m_axisV.z);
    }
    return generator;
}

// 0x80181FE0
static tSphereGenerator* LoadSphereGenerator(tChunkFile* file) {
    int version = file->GetLong();
    tSphereGenerator* generator = new tSphereGenerator;
    generator->m_radius = file->GetFloat();
    while (file->ChunksRemaining()) {
        switch (file->BeginChunk()) {
        case 0x15106:
            generator->m_radiusCurve = LoadCurve(file, false);
            break;
        case 0x15103:
            generator->m_distanceCurve = LoadCurve(file, false);
            break;
        }
        file->EndChunk();
    }
    if (generator->m_distanceCurve == 0) {
        generator->m_distanceCurve = new tGeneratorCurve(1, false);
        generator->m_distanceCurve->SetKey(0, 0, 0.0f);
    }
    if (generator->m_radiusCurve == 0) {
        generator->m_radiusCurve = new tGeneratorCurve(1, false);
        generator->m_radiusCurve->SetKey(0, 0, generator->m_radius);
    }
    return generator;
}

// 0x80182164
tParticleForceLoader::tParticleForceLoader() : tSimpleChunkHandler(0x15650) {}

// 0x801821C4
tEntity* tParticleForceLoader::LoadObject(tChunkFile* file, tEntityStore* store) {
    tParticleForce* force = new tParticleForce;
    Load(file, force);
    force->Reset();
    return force;
}

// 0x80182250
// NONMATCHING: stack layout only (frame 0x10 larger)
void tParticleForceLoader::Load(tChunkFile* file, tParticleForce* force) {
    bool cycle = false;
    file->GetLong();
    char name[128];
    file->GetPString(name);
    force->SetName(name);
    force->m_frameTime = 1000.0f / file->GetFloat();
    force->m_numFrames = (float)file->GetLong();
    if (file->GetUWord() != 0) {
        cycle = true;
    }
    force->m_cycle = cycle;
    while (file->ChunksRemaining()) {
        switch (file->BeginChunk()) {
        case 0x15F00: {
            rmt::Matrix m;
            file->GetData(&m, 16, 4);
            SetMatrix(force->m_transform, m);
            break;
        }
        }
        file->EndChunk();
    }
}

// 0x8018244C
tParticlePointForceLoader::tParticlePointForceLoader() {
    m_chunkID = 0x15651;
}

// 0x80182544
tEntity* tParticlePointForceLoader::LoadObject(tChunkFile* file, tEntityStore* store) {
    tParticlePointForce* force = new tParticlePointForce;
    Load(file, force);
    force->Reset();
    return force;
}

// 0x801825D0
void tParticlePointForceLoader::Load(tChunkFile* file, tParticleForce* f) {
    tParticlePointForce* force = dynamic_cast<tParticlePointForce*>(f);
    file->GetLong();
    char name[129];
    file->GetPString(name);
    force->SetName(name);
    force->SetFalloff(file->GetLong());
    while (file->ChunksRemaining()) {
        switch (file->BeginChunk()) {
        case 0x15650:
            tParticleForceLoader::Load(file, force);
            break;
        case 0x15600:
            force->m_radiusCurve = LoadCurve(file, false);
            break;
        case 0x15601:
            force->m_magnitudeCurve = LoadCurve(file, false);
            break;
        }
        file->EndChunk();
    }
}

// 0x8018272C
tParticlePlaneForceLoader::tParticlePlaneForceLoader() {
    m_chunkID = 0x15652;
}

// 0x80182848
tEntity* tParticlePlaneForceLoader::LoadObject(tChunkFile* file, tEntityStore* store) {
    tParticlePlaneForce* force = new tParticlePlaneForce;
    Load(file, force);
    force->Reset();
    return force;
}

// 0x801828D4
void tParticlePlaneForceLoader::Load(tChunkFile* file, tParticleForce* f) {
    tParticlePlaneForce* force = dynamic_cast<tParticlePlaneForce*>(f);
    file->GetLong();
    char name[128];
    file->GetPString(name);
    force->SetName(name);
    force->m_unkD0 = file->GetUWord() == 1;
    while (file->ChunksRemaining()) {
        switch (file->BeginChunk()) {
        case 0x15651:
            tParticlePointForceLoader::Load(file, force);
            break;
        case 0x15602:
            force->m_widthCurve = LoadCurve(file, false);
            break;
        case 0x15603:
            force->m_heightCurve = LoadCurve(file, false);
            break;
        }
        file->EndChunk();
    }
}

// 0x80182A38
tParticleCollisionLoader::tParticleCollisionLoader() : tSimpleChunkHandler(0x15750) {}

// 0x80182A98
tEntity* tParticleCollisionLoader::LoadObject(tChunkFile* file, tEntityStore* store) {
    tParticleCollision* collision = new tParticleCollision;
    Load(file, collision);
    return collision;
}

// 0x80182B0C
void tParticleCollisionLoader::Load(tChunkFile* file, tParticleCollision* collision) {
    file->GetLong();
    char name[129];
    file->GetString(name);
    collision->SetName(name);
    collision->m_type = file->GetUWord();
    while (file->ChunksRemaining()) {
        switch (file->BeginChunk()) {
        case 0x15F00: {
            rmt::Matrix m;
            file->GetData(&m, 16, 4);
            SetMatrix(collision->m_transform, m);
            break;
        }
        }
        file->EndChunk();
    }
}

// 0x80182C9C
tParticlePlaneCollisionLoader::tParticlePlaneCollisionLoader() {
    m_chunkID = 0x15751;
}

// 0x80182D94
tEntity* tParticlePlaneCollisionLoader::LoadObject(tChunkFile* file, tEntityStore* store) {
    tParticlePlaneCollision* collision = new tParticlePlaneCollision;
    Load(file, collision);
    return collision;
}

// 0x80182E08
// NONMATCHING: stack layout only (the last two GetFloat temporaries sit below the inlined base Load's locals)
void tParticlePlaneCollisionLoader::Load(tChunkFile* file, tParticleCollision* c) {
    tParticlePlaneCollision* collision = dynamic_cast<tParticlePlaneCollision*>(c);
    file->GetLong();
    char name[128];
    file->GetPString(name);
    collision->SetName(name);
    collision->m_infinite = file->GetUWord() == 1;
    collision->m_width = file->GetFloat();
    collision->m_height = file->GetFloat();
    float a4 = file->GetFloat();
    if (a4 >= 0.0f) {
        collision->m_unkA4 = a4;
    }
    float a8 = file->GetFloat();
    if (a8 >= 0.0f && a8 <= 1.0f) {
        collision->m_unkA8 = 1.0f - a8;
    }
    while (file->ChunksRemaining()) {
        switch (file->BeginChunk()) {
        case 0x15750:
            tParticleCollisionLoader::Load(file, collision);
            break;
        }
        file->EndChunk();
    }
}

// 0x80183118
tParticleSystemLoaderV13::tParticleSystemLoaderV13() : tSimpleChunkHandler(0x2100) {}

// 0x80183174
// NONMATCHING: stack layout only (frame 0x28 larger)
tEntity* tParticleSystemLoaderV13::LoadObject(tChunkFile* file, tEntityStore* store) {
    tParticleSystem* system = new tParticleSystem;
    char name[128];
    file->GetPString(name);
    system->SetName(name);
    file->GetLong();
    file->GetUWord();
    int numEmitters = file->GetLong();
    system->m_frameTime = 1000.0f / file->GetFloat();
    system->m_numFrames = (float)file->GetLong();
    system->m_unk20 = (float)file->GetLong();
    if (0.0f == system->m_numFrames) {
        system->m_numFrames = system->m_unk20;
    }
    system->m_startFrame = (float)file->GetLong();
    system->m_cycle = file->GetUWord() ? true : false;
    system->m_sortEmitters = file->GetUWord() ? true : false;
    if (numEmitters > 0) {
        tEmitter** emitters = new tEmitter*[numEmitters];
        tEmitter** e = emitters;
        while (file->ChunksRemaining()) {
            switch (file->BeginChunk()) {
            case 0x2102:
                *e = LoadEmitterV13(file, store, system);
                (*e++)->AddRef();
                break;
            }
            file->EndChunk();
        }
        system->m_numEmitters = numEmitters;
        system->m_emitters = emitters;
    }
    tParticleSystemInstance* instance = new tParticleSystemInstance(system, name);
    store->Store(instance);
    return system;
}

// 0x80183428
// NONMATCHING: register allocation (the system is kept in r14, the default curve is spilled) and the shader/generator refcount assignments reload through a second emitter pointer
static tEmitter* LoadEmitterV13(tChunkFile* file, tEntityStore* store, tParticleSystem* system) {
    tVectorChannelLoader vectorLoader;
    tRotationChannelLoader rotationLoader;
    tColourChannelLoader colourLoader;
    tGeneratorCurve* curve4 = 0;
    tGeneratorCurve* curve8 = 0;
    tGeneratorCurve* curveC = 0;
    tGeneratorCurve* curve10 = 0;
    tGeneratorCurve* curve14 = 0;
    tGeneratorCurve* curve18 = 0;
    tGeneratorCurve* curve58 = 0;
    tGeneratorCurve* curve120 = 0;
    tGeneratorCurve* curve1C = 0;
    tGeneratorCurve* curve20 = 0;
    tVectorChannel* translation = 0;
    tRotationChannel* rotation = 0;
    tGeneratorCurve* curve24 = 0;
    tGenerator* generator = 0;
    int mode = 0;
    tGeneratorCurve* curve2C = 0;
    tGeneratorCurve* curve30 = 0;
    tGeneratorCurve* curve44 = 0;
    tColourChannel* colour = 0;
    tGeneratorCurve* curve4C = 0;
    tGeneratorCurve* curve48 = 0;
    tGeneratorCurve* curve380 = 0;
    tGeneratorCurve* curve448 = 0;
    tGeneratorCurve* curve34 = 0;
    tGeneratorCurve* curve38 = 0;
    tColourChannel* colour1E8 = 0;
    tGeneratorCurve* curve2B0 = 0;
    vectorLoader.m_version = 0;
    rotationLoader.m_version = 0;

    int version = file->GetLong();
    char name[128];
    file->GetPString(name);
    int type = file->GetLong();
    int unk51C = file->GetLong();
    float unk520 = file->GetFloat();
    int unused = file->GetLong();
    int unk518 = (int)file->GetFloat();
    int value = file->GetLong();
    int value2 = value;
    char shaderName[128];
    file->GetPString(shaderName);

    while (file->ChunksRemaining()) {
        switch (file->BeginChunk()) {
        case 0x2101:
            file->GetLong();
            file->GetPString(name);
            mode = file->GetUWord();
            while (file->ChunksRemaining()) {
                switch (file->BeginChunk()) {
                case 0x2110:
                    curve4 = LoadCurve(file, true);
                    break;
                case 0x2111:
                    curve8 = LoadCurve(file, true);
                    break;
                case 0x2112:
                    curveC = LoadCurve(file, true);
                    break;
                case 0x2113:
                    curve10 = LoadCurve(file, true);
                    break;
                case 0x2114:
                    curve14 = LoadCurve(file, true);
                    break;
                case 0x2115:
                    curve18 = LoadCurve(file, true);
                    break;
                case 0x2117:
                    curve58 = LoadCurve(file, true);
                    break;
                case 0x2118:
                    curve120 = LoadCurve(file, true);
                    break;
                case 0x2119:
                    curve1C = LoadCurve(file, true);
                    break;
                case 0x211A:
                    curve20 = LoadCurve(file, true);
                    break;
                case 0x212B:
                    curve24 = LoadCurve(file, true);
                    break;
                case 0x2130:
                    file->BeginChunk();
                    translation = vectorLoader.LoadChannel(file);
                    file->EndChunk();
                    break;
                case 0x2131:
                    file->BeginChunk();
                    rotation = rotationLoader.LoadChannel(file);
                    file->EndChunk();
                    break;
                case 0x2128:
                    generator = LoadPointGeneratorV13(file);
                    break;
                case 0x2129:
                    generator = LoadPlaneGeneratorV13(file);
                    break;
                case 0x212A:
                    generator = LoadSphereGeneratorV13(file);
                    break;
                }
                file->EndChunk();
            }
            break;
        case 0x211B:
            curve2C = LoadCurve(file, true);
            break;
        case 0x211C:
            curve30 = LoadCurve(file, true);
            break;
        case 0x211D:
            curve44 = LoadCurve(file, true);
            break;
        case 0x211E:
            file->BeginChunk();
            colour = colourLoader.Load(file, true);
            file->EndChunk();
            break;
        case 0x211F:
            curve34 = LoadCurve(file, true);
            break;
        case 0x2120:
            curve38 = LoadCurve(file, true);
            break;
        case 0x2121:
            curve4C = LoadCurve(file, true);
            break;
        case 0x2122:
            curve48 = LoadCurve(file, true);
            break;
        case 0x2123:
            curve380 = LoadCurve(file, true);
            break;
        case 0x2124:
            curve448 = LoadCurve(file, true);
            break;
        case 0x2125:
            curve2B0 = LoadCurve(file, true);
            break;
        case 0x2126:
            file->BeginChunk();
            colour1E8 = colourLoader.Load(file, true);
            file->EndChunk();
            break;
        }
        file->EndChunk();
    }

    tShader* shader = store->FindUID<tShader>(tName::MakeUID(shaderName));
    tGeneratorCurve* curve28 = new tGeneratorCurve(1, false);
    curve28->SetKey(0, 0, 0.0f);

    switch (type) {
    case 2: {
        tSpriteEmitter* sprite = new tSpriteEmitter(system, name);
        tPointEmitter* emitter = sprite;
        sprite->m_particleType = type;
        sprite->m_unk51C = unk51C;
        sprite->m_unk520 = unk520;
        sprite->m_mode = mode;
        if (unk518 < 1) {
            unk518 = 1;
        }
        sprite->m_unk518 = unk518;
        if (value < 1) {
            sprite->SetNumFrames(1);
        } else {
            sprite->SetNumFrames(value2);
        }
        fn_80188624(curve58, emitter->m_unk58, 50, system->m_unk20, 1.0f);
        fn_80188624(curve120, emitter->m_unk120, 50, system->m_unk20, 1.0f);
        fn_80188760(colour1E8, emitter->m_unk1E8, 50, system->m_unk20, tColour(-1));
        fn_80188624(curve2B0, emitter->m_unk2B0, 50, system->m_unk20, 1.0f);
        fn_80188624(curve380, sprite->m_unk380, 50, system->m_unk20, 1.0f);
        fn_80188624(curve448, sprite->m_unk448, 50, system->m_unk20, 1.0f);
        if (colour1E8) {
            sprite->m_colourChannel = new tColourChannel(1, false);
            tColour white(-1);
            emitter->m_colourChannel->SetValue(0, &white);
            emitter->m_colourChannel->SetFrame(0, 0);
        } else {
            sprite->m_colourChannel = new tColourChannel(colour, false);
        }
        sprite->m_unk44 = new tGeneratorCurve(curve44, false);
        sprite->m_unk48 = new tGeneratorCurve(curve48, false);
        sprite->m_unk4C = new tGeneratorCurve(curve4C, false);
        sprite->m_unk50 = (tVectorChannel3DOF*)translation;
        sprite->m_unk54 = (tEulerChannel3DOF*)rotation;
        Assign(sprite->m_shader, shader);
        Assign(sprite->m_generator, generator);

        tSpriteEmitterBlendData* blend = new tSpriteEmitterBlendData;
        blend->m_unk2C = new tGeneratorCurve(curve2C, false);
        blend->m_unk34 = new tGeneratorCurve(curve34, false);
        if (curve30) {
            blend->m_unk30 = new tGeneratorCurve(curve30, false);
            TempDelete(curve30);
        } else {
            blend->m_unk30 = new tGeneratorCurve(1, false);
            blend->m_unk30->SetKey(0, 0, 0.0f);
        }
        if (curve38) {
            blend->m_unk38 = new tGeneratorCurve(curve38, false);
            TempDelete(curve38);
        } else {
            blend->m_unk38 = new tGeneratorCurve(1, false);
            blend->m_unk38->SetKey(0, 0, 0.0f);
        }
        blend->m_unk4 = new tGeneratorCurve(curve4, false);
        blend->m_unk8 = new tGeneratorCurve(curve8, false);
        blend->m_unkC = new tGeneratorCurve(curveC, false);
        blend->m_unk10 = new tGeneratorCurve(curve10, false);
        blend->m_unk14 = new tGeneratorCurve(curve14, false);
        blend->m_unk18 = new tGeneratorCurve(curve18, false);
        blend->m_unk1C = new tGeneratorCurve(curve1C, false);
        sprite->m_maxParticles = (int)curve1C->GetMaxValue();
        blend->m_unk20 = new tGeneratorCurve(curve20, false);
        blend->m_unk24 = new tGeneratorCurve(curve24, false);
        blend->m_unk28 = curve28;
        if (curve58) {
            TempDelete(curve58);
        }
        if (curve120) {
            TempDelete(curve120);
        }
        if (colour1E8) {
            TempDelete(colour1E8);
        }
        if (curve2B0) {
            TempDelete(curve2B0);
        }
        if (curve380) {
            TempDelete(curve380);
        }
        if (curve448) {
            TempDelete(curve448);
        }
        TempDelete(curve4);
        TempDelete(curve10);
        TempDelete(curve8);
        TempDelete(curve14);
        TempDelete(curveC);
        TempDelete(curve18);
        TempDelete(colour);
        TempDelete(curve48);
        TempDelete(curve44);
        TempDelete(curve4C);
        TempDelete(curve2C);
        TempDelete(curve34);
        TempDelete(curve24);
        TempDelete(curve1C);
        TempDelete(curve20);
        sprite->m_blendData = new tEmitterBlendData*[1];
        sprite->m_blendData[0] = blend;
        sprite->m_numBlendData = 1;
        return sprite;
    }
    default: {
        tPointEmitter* emitter = new tPointEmitter(system, name);
        emitter->m_particleType = type;
        emitter->m_mode = mode;
        fn_80188624(curve58, emitter->m_unk58, 50, system->m_unk20, 1.0f);
        fn_80188624(curve120, emitter->m_unk120, 50, system->m_unk20, 1.0f);
        fn_80188760(colour1E8, emitter->m_unk1E8, 50, system->m_unk20, tColour(-1));
        fn_80188624(curve2B0, emitter->m_unk2B0, 50, system->m_unk20, 1.0f);
        if (colour1E8) {
            emitter->m_colourChannel = new tColourChannel(1, false);
            tColour white(-1);
            emitter->m_colourChannel->SetValue(0, &white);
            emitter->m_colourChannel->SetFrame(0, 0);
        } else {
            emitter->m_colourChannel = new tColourChannel(colour, false);
        }
        emitter->m_unk44 = new tGeneratorCurve(curve44, false);
        emitter->m_unk48 = new tGeneratorCurve(curve48, false);
        emitter->m_unk4C = new tGeneratorCurve(curve4C, false);
        emitter->m_unk50 = (tVectorChannel3DOF*)translation;
        emitter->m_unk54 = (tEulerChannel3DOF*)rotation;
        Assign(emitter->m_shader, shader);
        Assign(emitter->m_generator, generator);

        tPointEmitterBlendData* blend = new tPointEmitterBlendData;
        blend->m_unk4 = new tGeneratorCurve(curve4, false);
        blend->m_unk8 = new tGeneratorCurve(curve8, false);
        blend->m_unkC = new tGeneratorCurve(curveC, false);
        blend->m_unk10 = new tGeneratorCurve(curve10, false);
        blend->m_unk14 = new tGeneratorCurve(curve14, false);
        blend->m_unk18 = new tGeneratorCurve(curve18, false);
        blend->m_unk1C = new tGeneratorCurve(curve1C, false);
        emitter->m_maxParticles = (int)curve1C->GetMaxValue();
        blend->m_unk20 = new tGeneratorCurve(curve20, false);
        blend->m_unk24 = new tGeneratorCurve(curve24, false);
        blend->m_unk28 = curve28;
        if (curve58) {
            TempDelete(curve58);
        }
        if (curve120) {
            TempDelete(curve120);
        }
        if (colour1E8) {
            TempDelete(colour1E8);
        }
        if (curve2B0) {
            TempDelete(curve2B0);
        }
        if (curve2C) {
            TempDelete(curve2C);
        }
        if (curve34) {
            TempDelete(curve34);
        }
        if (curve380) {
            TempDelete(curve380);
        }
        if (curve30) {
            TempDelete(curve30);
        }
        if (curve38) {
            TempDelete(curve38);
        }
        if (curve448) {
            TempDelete(curve448);
        }
        TempDelete(curve4);
        TempDelete(curve10);
        TempDelete(curve8);
        TempDelete(curve14);
        TempDelete(curveC);
        TempDelete(curve18);
        TempDelete(colour);
        TempDelete(curve48);
        TempDelete(curve44);
        TempDelete(curve4C);
        TempDelete(curve24);
        TempDelete(curve1C);
        TempDelete(curve20);
        emitter->m_blendData = new tEmitterBlendData*[1];
        emitter->m_blendData[0] = blend;
        emitter->m_numBlendData = 1;
        return emitter;
    }
    }
}

// 0x801847C0
static tPointGenerator* LoadPointGeneratorV13(tChunkFile* file) {
    tPointGenerator* generator = new tPointGenerator;
    int version = file->GetLong();
    while (file->ChunksRemaining()) {
        switch (file->BeginChunk()) {
        case 0x212E:
            generator->m_thetaSpreadCurve = LoadCurve(file, false);
            break;
        case 0x212F:
            generator->m_phiSpreadCurve = LoadCurve(file, false);
            break;
        }
        file->EndChunk();
    }
    if (generator->m_distanceCurve == 0) {
        generator->m_distanceCurve = new tGeneratorCurve(1, false);
        generator->m_distanceCurve->SetKey(0, 0, 0.0f);
    }
    return generator;
}

// 0x801848C4
static tPlaneGenerator* LoadPlaneGeneratorV13(tChunkFile* file) {
    int version = file->GetLong();
    tPlaneGenerator* generator = new tPlaneGenerator;
    generator->m_axisU.x = file->GetFloat();
    generator->m_axisU.y = file->GetFloat();
    generator->m_axisU.z = file->GetFloat();
    generator->m_axisV.x = file->GetFloat();
    generator->m_axisV.y = file->GetFloat();
    generator->m_axisV.z = file->GetFloat();
    while (file->ChunksRemaining()) {
        switch (file->BeginChunk()) {
        case 0x212E:
            generator->m_thetaSpreadCurve = LoadCurve(file, false);
            break;
        case 0x212F:
            generator->m_phiSpreadCurve = LoadCurve(file, false);
            break;
        }
        file->EndChunk();
    }
    if (generator->m_distanceCurve == 0) {
        generator->m_distanceCurve = new tGeneratorCurve(1, false);
        generator->m_distanceCurve->SetKey(0, 0, 0.0f);
    }
    if (generator->m_widthCurve == 0) {
        generator->m_widthCurve = new tGeneratorCurve(1, false);
        generator->m_widthCurve->SetKey(0, 0, generator->m_axisU.x);
    }
    if (generator->m_heightCurve == 0) {
        generator->m_heightCurve = new tGeneratorCurve(1, false);
        generator->m_heightCurve->SetKey(0, 0, generator->m_axisV.z);
    }
    return generator;
}

// 0x80184B10
static tSphereGenerator* LoadSphereGeneratorV13(tChunkFile* file) {
    int version = file->GetLong();
    tSphereGenerator* generator = new tSphereGenerator;
    generator->m_radius = file->GetFloat();
    if (generator->m_distanceCurve == 0) {
        generator->m_distanceCurve = new tGeneratorCurve(1, false);
        generator->m_distanceCurve->SetKey(0, 0, 0.0f);
    }
    if (generator->m_radiusCurve == 0) {
        generator->m_radiusCurve = new tGeneratorCurve(1, false);
        generator->m_radiusCurve->SetKey(0, 0, generator->m_radius);
    }
    return generator;
}

// @rename 0x80180708 LoadObject__21tParticleSystemLoaderFP10tChunkFileP12tEntityStore
// @rename 0x80180AB8 LoadData__14tEmitterLoaderFP10tChunkFileP12tEntityStoreP15tParticleSystemP8tEmitter
// @rename 0x80180E0C LoadEmitter__19tPointEmitterLoaderFP10tChunkFileP12tEntityStoreP15tParticleSystem
// @rename 0x80180E88 LoadData__19tPointEmitterLoaderFP10tChunkFileP12tEntityStoreP15tParticleSystemP8tEmitter
// @rename 0x801814F4 LoadBlendData__19tPointEmitterLoaderFP10tChunkFileP12tEntityStoreP15tParticleSystemP8tEmitterP17tEmitterBlendData
// @rename 0x8018176C LoadEmitter__20tSpriteEmitterLoaderFP10tChunkFileP12tEntityStoreP15tParticleSystem
// @rename 0x801817E8 LoadData__20tSpriteEmitterLoaderFP10tChunkFileP12tEntityStoreP15tParticleSystemP8tEmitter
// @rename 0x80181A9C LoadBlendData__20tSpriteEmitterLoaderFP10tChunkFileP12tEntityStoreP15tParticleSystemP8tEmitterP17tEmitterBlendData
// @rename 0x80181C14 LoadPointGenerator__FP10tChunkFile
// @rename 0x80181D40 LoadPlaneGenerator__FP10tChunkFile
// @rename 0x80181FE0 LoadSphereGenerator__FP10tChunkFile
// @rename 0x80182164 __ct__20tParticleForceLoaderFv
// @rename 0x801821C4 LoadObject__20tParticleForceLoaderFP10tChunkFileP12tEntityStore
// @rename 0x80182250 Load__20tParticleForceLoaderFP10tChunkFileP14tParticleForce
// @rename 0x8018244C __ct__25tParticlePointForceLoaderFv
// @rename 0x801824C0 __dt__20tParticleForceLoaderFv
// @rename 0x80182544 LoadObject__25tParticlePointForceLoaderFP10tChunkFileP12tEntityStore
// @rename 0x801825D0 Load__25tParticlePointForceLoaderFP10tChunkFileP14tParticleForce
// @rename 0x8018272C __ct__25tParticlePlaneForceLoaderFv
// @rename 0x801827B4 __dt__25tParticlePointForceLoaderFv
// @rename 0x80182848 LoadObject__25tParticlePlaneForceLoaderFP10tChunkFileP12tEntityStore
// @rename 0x801828D4 Load__25tParticlePlaneForceLoaderFP10tChunkFileP14tParticleForce
// @rename 0x80182A38 __ct__24tParticleCollisionLoaderFv
// @rename 0x80182A98 LoadObject__24tParticleCollisionLoaderFP10tChunkFileP12tEntityStore
// @rename 0x80182B0C Load__24tParticleCollisionLoaderFP10tChunkFileP18tParticleCollision
// @rename 0x80182C9C __ct__29tParticlePlaneCollisionLoaderFv
// @rename 0x80182D10 __dt__24tParticleCollisionLoaderFv
// @rename 0x80182D94 LoadObject__29tParticlePlaneCollisionLoaderFP10tChunkFileP12tEntityStore
// @rename 0x80182E08 Load__29tParticlePlaneCollisionLoaderFP10tChunkFileP18tParticleCollision
// @rename 0x80183118 __ct__24tParticleSystemLoaderV13Fv
// @rename 0x80183174 LoadObject__24tParticleSystemLoaderV13FP10tChunkFileP12tEntityStore
// @rename 0x80183428 LoadEmitterV13__FP10tChunkFileP12tEntityStoreP15tParticleSystem
// @rename 0x801847C0 LoadPointGeneratorV13__FP10tChunkFile
// @rename 0x801848C4 LoadPlaneGeneratorV13__FP10tChunkFile
// @rename 0x80184B10 LoadSphereGeneratorV13__FP10tChunkFile
// @rename 0x80184C18 __dt__24tParticleSystemLoaderV13Fv
// @rename 0x80184C9C __dt__29tParticlePlaneCollisionLoaderFv
// @rename 0x80184D30 __dt__25tParticlePlaneForceLoaderFv
// @rename 0x80184DC4 LoadBlendData__14tEmitterLoaderFP10tChunkFileP12tEntityStoreP15tParticleSystemP8tEmitterP17tEmitterBlendData
// @rename 0x80184DC8 __dt__21tParticleSystemLoaderFv
// @rename 0x80184E4C Cast__39tSafeEntityCaster<18tParticleCollision>FP7tEntity
// @rename 0x80184E80 Cast__35tSafeEntityCaster<14tParticleForce>FP7tEntity
// @rename 0x80184EB4 __sinit_tParticleSystemLoader_cpp
