#ifndef PURE3D_TPARTICLESYSTEMLOADER_H
#define PURE3D_TPARTICLESYSTEMLOADER_H

// pure3d particle-system loaders (chunk handlers). One TU (src/pure3d/tParticleSystemLoader.cpp):
// .text 0x80180530-0x80184EF0 (__sinit 0x80184EB4, .ctors 0x801FC568), .data 0x80256890-0x80256FD8,
// .bss 0x8029BA88 (0x28), .sbss 0x802A9970.
//
// Chunk ids: particle system 0x15000 (V13: 0x2100, emitters 0x2102), point emitter 0x15401, sprite
// emitter 0x15402, emitter base data 0x15400, forces 0x15650 / 0x15651 (point) / 0x15652 (plane),
// collisions 0x15750 / 0x15751 (plane), matrix 0x15F00.
#include "pure3d/tChunkHandler.h"

class tChunkFile;
class tEntityStore;
class tParticleSystem;
class tEmitter;
class tEmitterBlendData;
class tParticleForce;
class tParticleCollision;

// vtable 0x80256F94, size 0x18. Chunk 0x15000.
class tParticleSystemLoader : public tSimpleChunkHandler {
public:
    tParticleSystemLoader();                                               // 0x801806A8
    virtual ~tParticleSystemLoader() {}                                    // 0x80184DC8 (weak)
    virtual tEntity* LoadObject(tChunkFile* file, tEntityStore* store);    // 0x80180708
};

// Stack-only helper objects (vptr only): one per emitter type in a particle-system chunk.
// vtable 0x80256F44 { LoadEmitter (pure), LoadData, LoadBlendData (weak 0x80184DC4) }
class tEmitterLoader {
public:
    virtual tEmitter* LoadEmitter(tChunkFile* file, tEntityStore* store, tParticleSystem* system) = 0;
    // chunk 0x15400: name, forces (0x15640/0x15641), collisions (0x15740/0x15741)
    virtual void LoadData(tChunkFile* file, tEntityStore* store, tParticleSystem* system,
                          tEmitter* emitter);                                                // 0x80180AB8
    virtual void LoadBlendData(tChunkFile* file, tEntityStore* store, tParticleSystem* system,
                               tEmitter* emitter, tEmitterBlendData* blend) {}               // 0x80184DC4
};

// vtable 0x80256EA8. Chunk 0x15401.
class tPointEmitterLoader : public tEmitterLoader {
public:
    virtual tEmitter* LoadEmitter(tChunkFile* file, tEntityStore* store, tParticleSystem* system); // 0x80180E0C
    virtual void LoadData(tChunkFile* file, tEntityStore* store, tParticleSystem* system,
                          tEmitter* emitter);                                                // 0x80180E88
    virtual void LoadBlendData(tChunkFile* file, tEntityStore* store, tParticleSystem* system,
                               tEmitter* emitter, tEmitterBlendData* blend);                 // 0x801814F4
};

// vtable 0x80256E48. Chunk 0x15402.
class tSpriteEmitterLoader : public tPointEmitterLoader {
public:
    virtual tEmitter* LoadEmitter(tChunkFile* file, tEntityStore* store, tParticleSystem* system); // 0x8018176C
    virtual void LoadData(tChunkFile* file, tEntityStore* store, tParticleSystem* system,
                          tEmitter* emitter);                                                // 0x801817E8
    virtual void LoadBlendData(tChunkFile* file, tEntityStore* store, tParticleSystem* system,
                               tEmitter* emitter, tEmitterBlendData* blend);                 // 0x80181A9C
};

// vtable 0x80256DCC, size 0x18. Chunk 0x15650.
class tParticleForceLoader : public tSimpleChunkHandler {
public:
    tParticleForceLoader();                                                // 0x80182164
    virtual ~tParticleForceLoader() {}                                     // 0x801824C0 (weak)
    virtual tEntity* LoadObject(tChunkFile* file, tEntityStore* store);    // 0x801821C4
    virtual void Load(tChunkFile* file, tParticleForce* force);            // 0x80182250
};

// vtable 0x80256DAC. Chunk 0x15651.
class tParticlePointForceLoader : public tParticleForceLoader {
public:
    tParticlePointForceLoader();                                           // 0x8018244C
    virtual ~tParticlePointForceLoader() {}                                // 0x801827B4 (weak)
    virtual tEntity* LoadObject(tChunkFile* file, tEntityStore* store);    // 0x80182544
    virtual void Load(tChunkFile* file, tParticleForce* force);            // 0x801825D0
};

// vtable 0x80256D8C. Chunk 0x15652.
class tParticlePlaneForceLoader : public tParticlePointForceLoader {
public:
    tParticlePlaneForceLoader();                                           // 0x8018272C
    virtual ~tParticlePlaneForceLoader() {}                                // 0x80184D30 (weak)
    virtual tEntity* LoadObject(tChunkFile* file, tEntityStore* store);    // 0x80182848
    virtual void Load(tChunkFile* file, tParticleForce* force);            // 0x801828D4
};

// vtable 0x80256C98, size 0x18. Chunk 0x15750.
class tParticleCollisionLoader : public tSimpleChunkHandler {
public:
    tParticleCollisionLoader();                                            // 0x80182A38
    virtual ~tParticleCollisionLoader() {}                                 // 0x80182D10 (weak)
    virtual tEntity* LoadObject(tChunkFile* file, tEntityStore* store);    // 0x80182A98
    virtual void Load(tChunkFile* file, tParticleCollision* collision);    // 0x80182B0C
};

// vtable 0x80256C78. Chunk 0x15751.
class tParticlePlaneCollisionLoader : public tParticleCollisionLoader {
public:
    tParticlePlaneCollisionLoader();                                       // 0x80182C9C
    virtual ~tParticlePlaneCollisionLoader() {}                            // 0x80184C9C (weak)
    virtual tEntity* LoadObject(tChunkFile* file, tEntityStore* store);    // 0x80182D94
    virtual void Load(tChunkFile* file, tParticleCollision* collision);    // 0x80182E08
};

// Old (version 13) particle-system format. vtable 0x80256BD0, size 0x18. Chunk 0x2100.
class tParticleSystemLoaderV13 : public tSimpleChunkHandler {
public:
    tParticleSystemLoaderV13();                                            // 0x80183118
    virtual ~tParticleSystemLoaderV13() {}                                 // 0x80184C18 (weak)
    virtual tEntity* LoadObject(tChunkFile* file, tEntityStore* store);    // 0x80183174
};

#endif
