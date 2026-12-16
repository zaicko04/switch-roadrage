// The BlackMagicLoader TU: .text 0x800C5960-0x800C5AE0, .data from 0x80217BA0.
// UNIT-NOTE: the ctor (0x800C5960) lies at the end of the provisional unit
// game/CMemoryCardManager.cpp, a different TU; the __sinit (0x800C5AA4) is the provisional unit
// game/unk_800C5AA4.cpp, which #includes this file.
#include "game/BlackMagicLoader.h"
#include "game/GameLoopInfo.h"
#include "game/GCNManager.h"

extern "C" unsigned int fn_801E389C(); // radTimeGetMilliseconds
extern GameLoop lbl_80269D14;
extern GCNManager lbl_8027ACC0;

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

// 0x800C5960
BlackMagicLoader::BlackMagicLoader() {}

// @rename 0x800C59A8 __dt__16BlackMagicLoaderFv

// 0x800C5A1C
int BlackMagicLoader::Load(tChunkFile* file, tEntityStore* store) {
    static unsigned int s_lastTime = 0;
    if (fn_801E389C() - s_lastTime > 500) {
        s_lastTime = fn_801E389C();
        lbl_80269D14.fn_80014514(0);
    } else {
        lbl_8027ACC0.Update();
    }
    return 0;
}

// 0x800C5A94
bool BlackMagicLoader::CheckChunkID(unsigned int id) {
    return id == 0x1025;
}

// (merged from game/unk_800C5AA4.cpp)
// @rename 0x800C5AA4 __sinit_BlackMagicLoader_cpp
