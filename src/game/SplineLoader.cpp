// The SplineLoader TU: .text 0x800AA0A4-0x800AA5AC (__sinit 0x800AA570), .data
// 0x80215DF0-0x80215E18, .sdata 0x802A3550 ("Splines"), .sdata2 0x802AAB68-0x802AAB70.
// UNIT-NOTE: this TU starts at 0x800AA0A4 with the constructor (the provisional unit
// pure3d/tChunkHandler_6.cpp, which #includes this file) and ends with its __sinit, the
// provisional unit game/unk_800AA570.cpp (0x800AA570-0x800AA5AC, also #includes this file).
#include "game/SplineLoader.h"
#include "pure3d/tChunkFile.h"

// TODO(header): pure3d entity store, inventory, context, chunk file
extern "C" void fn_80146EEC(tEntity* entity, const char* name); // tEntity::SetName

class tEntityStore {
public:
    virtual void vf08();
#ifdef PORT
    virtual void port_dtor_slot_vf08(); // GCC's second destructor slot
#endif
    virtual void vf0C();
    virtual void Store(tEntity* entity); // 0x10
};

class tInventory : public tEntityStore {};
extern "C" void fn_80150674(tInventory* inventory, const char* section); // PushSection
extern "C" void fn_80150754(tInventory* inventory);                      // PopSection

struct tContext {
    tInventory* m_inventory; // 0x0
};
extern "C" tContext** fn_801402F0(); // p3d::context
inline tContext* p3dContext() {
    tContext* context = *fn_801402F0();
    return context;
}

// end TODO(header)

// TODO(header): DirectionalSpline (game/DirectionalSpline.h): LaneChildInfo's last field
// (0xC) is a bool flag, not a float; this loader writes it with stb.
struct LoadedChildInfo {
    float m_offset;  // 0x0
    float m_density; // 0x4
    float m_speed;   // 0x8
    bool m_flag;     // 0xC
};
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

// 0x800AA0A4
SplineLoader::SplineLoader() {}

// 0x800AA0EC
SplineLoader::~SplineLoader() {}

// 0x800AA160
// NONMATCHING: frame 0x3E0 vs 0x3D8 and the GetFloat temporaries are laid out in a different order (the target puts the density/speed reads lowest); the child count lives in two registers in the target (r25 loop bound, r23 new[]/SetChildren) where CW coalesces them here, which shifts the register allocation (same issue as CameraSplineLoader::Load); code otherwise identical
int SplineLoader::Load(tChunkFile* file, tEntityStore* store) {
    tInventory* inventory = p3dContext()->m_inventory;
    DirectionalSpline* spline = new UniformNonRationalBSpline;
    char name[256];
    file->GetPString(name);
    fn_80146EEC(spline, name);
    spline->m_density = file->GetFloat();
    spline->m_speed = file->GetFloat();
    spline->m_closed = file->GetLong() ? true : false;

    unsigned int numChildren = file->GetLong();
    LoadedChildInfo* children = 0;
    unsigned int count = numChildren;
    if (count) {
        children = new LoadedChildInfo[count];
    }
    unsigned int i;
    for (i = 0; i < numChildren; i++) {
        children[i].m_offset = file->GetFloat();
        children[i].m_density = file->GetFloat();
        children[i].m_speed = file->GetFloat();
        children[i].m_flag = file->GetLong() ? true : false;
    }
    spline->SetChildren((const LaneChildInfo*)children, count);
    spline->SetNumChildren(count);
    delete[] children;

    file->GetFloat();
    file->GetFloat();
    file->GetFloat();
    unsigned int numCVs = file->GetLong();
    spline->Allocate(numCVs);
    i = 0;
    while (file->ChunksRemaining()) {
        if (i < numCVs) {
            fn_80150674(inventory, "Splines");
            file->BeginChunk();
            if (file->GetCurrentID() == 0x1003) {
                char cvName[256];
                char parentName[256];
                file->GetPString(cvName);
                file->GetPString(parentName);
                file->GetLong();
                rmt::Vector pos;
                pos.x = file->GetFloat();
                pos.y = file->GetFloat();
                pos.z = file->GetFloat();
                spline->AddCV(pos);
            }
            file->EndChunk();
            fn_80150754(inventory);
            i++;
        }
    }
    fn_80150674(inventory, "Splines");
    inventory->Store(spline);
    fn_80150754(inventory);
    return 0;
}

// 0x800AA560
bool SplineLoader::CheckChunkID(unsigned int id) {
    return id == 0x1005;
}

// 0x800AA570
// (__sinit_SplineLoader_cpp: the statics above)

// (merged from pure3d/tChunkHandler_6.cpp)
// @rename 0x800AA0A4 __ct__12SplineLoaderFv
// (merged from game/unk_800AA570.cpp)
// @rename 0x800AA570 __sinit_SplineLoader_cpp
