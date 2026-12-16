// UNIT-NOTE: the tLocator TU: .text 0x80153368-0x801535EC (tLocator dtor, tLocatorLoader ctor,
// LoadObject, then the weak tLocatorLoader dtor); .data 0x8024F660-0x8024F760 (RTTI names and
// records, vtables 0x8024F700 tLocatorLoader, 0x8024F750 tLocator). No __sinit.
#include "pure3d/tLocator.h"
#include "pure3d/tChunkFile.h"

// 0x80153368
tLocator::~tLocator() {}

// 0x801533CC
tLocatorLoader::tLocatorLoader() : tSimpleChunkHandler(0x14000) {}

// 0x8015342C
tEntity* tLocatorLoader::LoadObject(tChunkFile* file, tEntityStore* store) {
    char name[256];
    file->GetPString(name);
    int unk = file->GetLong();
    rmt::Vector position;
    position.x = file->GetFloat();
    position.y = file->GetFloat();
    position.z = file->GetFloat();
    int pad[2]; // frame filler
    tLocator* locator = new tLocator;
    locator->SetName(name);
    locator->m_unk1C = unk;
    locator->m_position = position;
    return locator;
}

// @rename 0x80153568 __dt__14tLocatorLoaderFv
