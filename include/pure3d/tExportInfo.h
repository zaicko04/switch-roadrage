#ifndef PURE3D_TEXPORTINFO_H
#define PURE3D_TEXPORTINFO_H

// tExportInfo: the "Exported From Maya" entity of an art file; m_units names the length unit the
// physics data was exported in (PhLoader::Reset scales the physics units by it).
// TU: game/PhGenericObj.cpp (the physics loader TU, .text 0x8012FD3C-0x80131B9C).

#include "game/PhLoader.h"

// size 0x38
class tExportInfo : public tEntity {
public:
    tExportInfo() {}
    virtual ~tExportInfo() {}

    char m_units[0x28]; // 0x10
};

class tExportInfoLoader : public tSimpleChunkHandler {
public:
    tExportInfoLoader();
    virtual ~tExportInfoLoader() {}
    virtual tEntity* LoadObject(tChunkFile* file, tEntityStore* store);
};

#endif
