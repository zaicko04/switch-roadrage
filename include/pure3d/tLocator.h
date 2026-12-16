#ifndef PURE3D_TLOCATOR_H
#define PURE3D_TLOCATOR_H

// pure3d tLocator: a named point (chunk 0x14000). TU .text 0x80153368-0x801535EC (dtor, loader
// ctor, LoadObject, weak loader dtor), .data 0x8024F660-0x8024F760 (vtables 0x8024F700 loader,
// 0x8024F750 tLocator). The tLocator ctor is inline (only LoadObject constructs one).
#include "pure3d/tChunkHandler.h"
#include "radmath/radmath.hpp"

// vtable 0x8024F750 { dtor }. size 0x20
class tLocator : public tEntity {
public:
    tLocator() {}
    virtual ~tLocator(); // 0x80153368

    rmt::Vector m_position; // 0x10
    int m_unk1C;            // 0x1C first long of the chunk after the name
};

// vtable 0x8024F700. size 0x18
class tLocatorLoader : public tSimpleChunkHandler {
public:
    tLocatorLoader();                // 0x801533CC
    virtual ~tLocatorLoader() {}     // 0x80153568 (weak)
    virtual tEntity* LoadObject(tChunkFile* file, tEntityStore* store); // 0x8015342C
};

#endif
