// The SuperCamDefLoader TU: .text 0x800A4B0C-0x800A4F90 (__sinit 0x800A4F3C), .data
// 0x80214F58-0x80214FF0 (strings, RTTI glue, vtable).
// (merged from the provisional units pure3d/tChunkHandler_2.cpp, game/SuperCamDefLoader.cpp and
// game/unk_800A4F3C.cpp)
#include "game/SuperCamDefLoader.h"
#include "game/CGameSettings.h"

#include "pure3d/tChunkFile.h"

// TODO(header): SuperCam (game/SuperCam.cpp) static camera definitions
struct SuperCamDef {
    rmt::Vector m_unk0; // 0x0
    rmt::Vector m_unkC; // 0xC
    float m_unk18;      // 0x18
    float m_unk1C;      // 0x1C
    float m_unk20;      // 0x20
    float m_unk24;      // 0x24
    float m_unk28;      // 0x28
    float m_unk2C;      // 0x2C
};
extern "C" int lbl_802A329C[2];               // definition-set ids, -1 = free
extern "C" SuperCamDef lbl_8027C638[2][4];    // definition sets
// Header-level static of SuperCam.h (every TU including it has its own copy).
static rmt::Vector s_superCamOffset(4.3f, 1.4f, -9.08f);
// end TODO(header)

// Header-level statics seen in many game TUs (each TU has its own copy).
// TODO(header): unknown 8-byte type whose constructor sets its first word to -1
struct UnkHandle {
    UnkHandle() : m_id(-1) {}
    int m_id;   // 0x0
    int m_unk4; // 0x4
};
// end TODO(header)
static rmt::Vector s_unkVector0(0.0f, 1.0f, 0.0f);
static UnkHandle s_unkHandle;
static rmt::Vector s_unkVector1(0.0f, 0.0f, 0.0f);
static rmt::Vector s_unkVector2(0.0f, 0.0f, 0.0f);

inline int FindFreeSet() {
    int set;
    for (set = 0; set < 2; set++) {
        if (lbl_802A329C[set] == -1) {
            break;
        }
    }
    return set;
}

// 0x800A4B0C
SuperCamDefLoader::SuperCamDefLoader() {}

// 0x800A4B54
SuperCamDefLoader::~SuperCamDefLoader() {}

// 0x800A4BC8
// NONMATCHING: register allocation (file r31/set r29 vs r30/r31) and the GetFloat temporaries sit
// 0x10 higher in the frame; instruction sequence otherwise identical
int SuperCamDefLoader::Load(tChunkFile* file, tEntityStore* store) {
    int set = FindFreeSet();
    if (set >= 2) {
        return 0;
    }
    char name[256];
    file->GetPString(name);
    int id = file->GetLong();
    bool mode4 = (unsigned long)file->GetLong() ? true : false;
    if ((mode4 && lbl_80269DA4.m_unk4 == 4) || (!mode4 && lbl_80269DA4.m_unk4 != 4)) {
        SuperCamDef* def = lbl_8027C638[set];
        lbl_802A329C[set] = id;
        int count = 0;
        while (file->ChunksRemaining()) {
            if (count >= 4) {
                break;
            }
            file->BeginChunk();
            if (file->GetCurrentID() != 0x1013) {
                break;
            }
            char defName[256];
            file->GetPString(defName);
            file->GetLong();
            float x = file->GetFloat();
            float y = file->GetFloat();
            float z = file->GetFloat();
            def->m_unk0.x = x;
            def->m_unk0.y = y;
            def->m_unk0.z = z;
            x = file->GetFloat();
            y = file->GetFloat();
            z = file->GetFloat();
            def->m_unkC.x = x;
            def->m_unkC.y = y;
            def->m_unkC.z = z;
            def->m_unk18 = file->GetFloat();
            def->m_unk1C = file->GetFloat();
            def->m_unk20 = file->GetFloat();
            def->m_unk20 = file->GetFloat();
            def->m_unk28 = file->GetFloat();
            def->m_unk2C = file->GetFloat();
            file->EndChunk();
            def++;
            count++;
        }
    }
    return 0;
}

// 0x800A4F2C
bool SuperCamDefLoader::CheckChunkID(unsigned int id) {
    return id == 0x1014;
}

// 0x800A4F3C

// @rename 0x800A4B54 __dt__17SuperCamDefLoaderFv
// @rename 0x800A4BC8 Load__17SuperCamDefLoaderFP10tChunkFileP12tEntityStore
// @rename 0x800A4F2C CheckChunkID__17SuperCamDefLoaderFUi
// @rename 0x800A4F3C __sinit_SuperCamDefLoader_cpp
