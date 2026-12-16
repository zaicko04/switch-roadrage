#ifndef PURE3D_TLENSFLARE_H
#define PURE3D_TLENSFLARE_H

// pure3d tLensFlare: a row of textured quads placed along the line from the effect's view
// position to the screen centre (tOpticEffect::Display supplies the position and intensity).
// TU .text 0x8017CB04-0x8017D33C (src/pure3d/tLensFlare.cpp), .data 0x80256158-0x80256258
// (vtable 0x80256218), .sdata2 0x802ABAD0-0x802ABAE8. size 0x48.
// Its loaders (tLensFlareLoader chunk 0x16001, tLensFlareLoaderV13 chunk 0x2401) live in the optic
// effect loader TU (pure3d/tCoronaLoader.cpp).
#include "pure3d/tCorona.h"

// vtable 0x80256218, size 0x48
class tLensFlare : public tOpticEffect {
public:
    // One flare quad. size 0x14
    struct Flare {
        Flare() {} // weak 0x8017CBFC (new[] runs it)
        tShader* shader;  // 0x0
        tColour colour;   // 0x4
        float distance;   // 0x8 0 = at the effect, 1 = at the screen centre
        float halfWidth;  // 0xC
        float halfHeight; // 0x10
    };

    tLensFlare(unsigned int numFlares); // 0x8017CB04
    virtual ~tLensFlare();              // 0x8017CC00
    void SetShader(unsigned int index, tShader* shader);  // 0x8017CCA8
    void SetColour(unsigned int index, tColour colour);   // 0x8017CD08
    void SetDistance(unsigned int index, float distance); // 0x8017CD20
    void SetWidth(unsigned int index, float width);       // 0x8017CD34
    void SetHeight(unsigned int index, float height);     // 0x8017CD50
    virtual void DisplayEffect(const rmt::Vector& position, float intensity); // 0x8017CD6C

    unsigned int m_numFlares; // 0x40
    Flare* m_flares;          // 0x44
};

// chunk 0x16001. vtable 0x802563B0
class tLensFlareLoader : public tSimpleChunkHandler {
public:
    tLensFlareLoader();          // 0x8017D73C
    virtual ~tLensFlareLoader() {} // weak 0x8017E3A0
    virtual tEntity* LoadObject(tChunkFile* file, tEntityStore* store); // 0x8017D79C
};

// old (version 13) lens flare chunks 0x2401. vtable 0x80256308
class tLensFlareLoaderV13 : public tSimpleChunkHandler {
public:
    tLensFlareLoaderV13();          // 0x8017DEBC
    virtual ~tLensFlareLoaderV13() {} // weak 0x8017E298
    virtual tEntity* LoadObject(tChunkFile* file, tEntityStore* store); // 0x8017DF18
};

#endif
