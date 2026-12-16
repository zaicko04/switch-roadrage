#ifndef GAME_PHLOADER_H
#define GAME_PHLOADER_H

// The physics object loader. PhLoader reads a physics object chunk (0xC111; PhOldLoader the old
// 0xC000 format without the object name and dynamic flag) into its scratch fields and builds a
// PhObj, PhRgdBody, PhSTreeObj skeleton or PhComposite from them (or, while lbl_802A9878 is
// set, a PhGenericObj template from which PhFindObject later creates objects of any type).
// TU: game/PhGenericObj.cpp (.text 0x8012FD3C-0x80131B9C). vtables: PhLoader 0x8024C3C8,
// PhOldLoader 0x8024C41C, PhGenericObj 0x8024C470.

#include "game/PhLRgdBody.h"
#include "game/PhCollEl.h"

#include "pure3d/tChunkHandler.h"
#include "pure3d/tChunkFile.h"
#include "pure3d/tEntityStore.h"

class PhPairElList;

// A physics object template (size 0x148): PhFindObject creates objects of any type from it.
// vtable 0x8024C470
class PhGenericObj : public tEntity {
public:
    PhGenericObj() : m_coll(0) {}
    virtual ~PhGenericObj();
    PhBasicObj* CreateObj(tEntityStore* store, int type);

    float m_mass;         // 0x10
    float m_radius;       // 0x14
    rmt::Vector m_centre; // 0x18
    PhSymMat m_inertia;   // 0x24
    PhCollEl* m_coll;     // 0x40
    char m_name[0x100];   // 0x44
    bool m_dynamic;       // 0x144
};

// size 0x268, vtable 0x8024C3C8
class PhLoader : public tSimpleChunkHandler {
public:
    PhLoader();
    virtual ~PhLoader();
    virtual tEntity* LoadObject(tChunkFile* file, tEntityStore* store);

    tEntity* Build(tEntityStore* store);
    static PhBasicObj* FindObject(int type, tEntityStore* store, unsigned long long uid);
    void Reset(tEntityStore* store);
    void ReadChunks(tChunkFile* file);
    void ReadCollEl(tChunkFile* file, PhCollEl** out);
    void ReadPair(tChunkFile* file);
    PhCollEl* GetCollEl(tChunkFile* file);
    void ReadLink(tChunkFile* file, PhSubSTreeObj* link);
    static void ReadVectorChunk(tChunkFile* file, rmt::Vector* v);
    static void ReadVector(tChunkFile* file, rmt::Vector* v);
    static void ReadSymMat(tChunkFile* file, PhSymMat* m);

protected:
    PhLoader(unsigned int chunkID) : tSimpleChunkHandler(chunkID) {}

public:
    PhGenericObj* m_obj;    // 0x18
    char m_name[0x100];     // 0x1C (entity name)
    char m_objName[0x100];  // 0x11C (physics object name)
    bool m_dynamic;         // 0x21C
    int m_numLinks;         // 0x220
    int m_unk224;           // 0x224
    float m_mass;           // 0x228
    float m_radius;         // 0x22C
    rmt::Vector m_centre;   // 0x230
    PhSymMat m_inertia;     // 0x23C
    PhCollEl* m_coll;       // 0x258
    PhSubSTreeObj* m_links; // 0x25C
    PhPairElList* m_pairs;  // 0x260
    bool m_old;             // 0x264
};

// vtable 0x8024C41C
class PhOldLoader : public PhLoader {
public:
    PhOldLoader();
};

// Finds the physics object a game object uses: type 6 a skeleton, type 7 a skeleton or else a
// PhObj (static) / PhRgdBody (dynamic); 0-5 PhBasicObj, PhObj, PhMovObj, PhParticle, PhRgdBody,
// PhLRgdBody, created from a PhGenericObj template if there is one.
PhBasicObj* PhFindObject(int type, tEntityStore* store, unsigned long long uid); // 0x80131530

#endif
