#ifndef PURE3D_TCORONA_H
#define PURE3D_TCORONA_H

// pure3d tCorona: a camera-facing glow quad drawn at a world position by tOpticEffect::Display.
// The texture can hold an animation strip (m_numFrames cells across, m_frameDelay effect frames
// each). TU .text 0x8017C3F0-0x8017CB04 (src/pure3d/tCorona.cpp), .data 0x80256068-0x80256158
// (vtable 0x8025611C), .sdata2 0x802ABAC0-0x802ABAD0. size 0x60.
// Its loaders (tCoronaLoader chunk 0x16000, tCoronaLoaderV13 chunk 0x2400) live in the optic
// effect loader TU (pure3d/tCoronaLoader.cpp).
#include "pure3d/tOpticEffect.h"
#include "pure3d/tChunkHandler.h"

class tShader;

#ifndef PURE3D_TCOLOUR_TODO
#define PURE3D_TCOLOUR_TODO
// pure3d tColour (packed ARGB, passed by value)
struct tColour {
    tColour() {}
    tColour(unsigned int v) : c(v) {}
    int Red() const { return (c >> 16) & 0xFF; }
    int Green() const { return (c >> 8) & 0xFF; }
    int Blue() const { return c & 0xFF; }
    int Alpha() const { return c >> 24; }
    unsigned int c; // 0x0
};
#endif

// vtable 0x8025611C, size 0x60
class tCorona : public tOpticEffect {
public:
    tCorona();          // 0x8017C3F0
    virtual ~tCorona(); // 0x8017C458
    void SetColour(tColour colour);  // 0x8017C4D4
    void SetShader(tShader* shader); // 0x8017C4E0
    virtual void DisplayEffect(const rmt::Vector& position, float intensity); // 0x8017C538

    tShader* m_shader;  // 0x40
    tColour m_colour;   // 0x44
    int m_frameDelay;   // 0x48 effect frames per texture cell
    int m_numFrames;    // 0x4C texture cells across
    float m_halfWidth;  // 0x50
    float m_halfHeight; // 0x54
    bool m_fixedSize;   // 0x58 true: size in view units; false: scaled by the view depth
    int m_unk5C;        // 0x5C
};

// chunk 0x16000. vtable 0x80256458
class tCoronaLoader : public tSimpleChunkHandler {
public:
    tCoronaLoader();          // 0x8017D33C
    virtual ~tCoronaLoader() {} // weak 0x8017E424
    virtual tEntity* LoadObject(tChunkFile* file, tEntityStore* store); // 0x8017D39C
};

// old (version 13) corona chunks 0x2400. vtable 0x8025635C
class tCoronaLoaderV13 : public tSimpleChunkHandler {
public:
    tCoronaLoaderV13();          // 0x8017DB48
    virtual ~tCoronaLoaderV13() {} // weak 0x8017E31C
    virtual tEntity* LoadObject(tChunkFile* file, tEntityStore* store); // 0x8017DBA4
};

#endif
