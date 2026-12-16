// The TriggerVolumeLoader TU: .text 0x800A86E0-0x800A8CB4 (__sinit 0x800A8C78), .data
// 0x80215C58-0x80215D00.
// UNIT-NOTE: this TU starts at 0x800A86E0 with the constructor (the provisional unit
// pure3d/tChunkHandler_5.cpp, which #includes this file) and ends with its __sinit, the
// provisional unit game/unk_800A8C78.cpp (0x800A8C78-0x800A8CB4, also #includes this file).
#define PURE3D_P3DCONTEXT_GAME_FORM
#include "game/TriggerVolumeLoader.h"

extern "C" int strcmp(const char* a, const char* b);

// TODO(header): rmt vector helpers (radmath)
extern "C" void fn_801A3E64(rmt::Vector* out, const rmt::Vector* a, const rmt::Vector* b); // CrossProduct
extern "C" void fn_801A3EA0(rmt::Vector* v);                                               // Normalize
// end TODO(header)

#include "pure3d/tChunkFile.h"
#include "pure3d/tEntityStore.h"

// The section push / pop are called by address (declared in pure3d/tEntityStore.h): the inline
// tInventory::PushSection / PopSection forwarders cost this function stack slots.

inline tContext* p3dCurrentContext() {
    tContext* context = p3dContext();
    return context;
}

// Load reads its floats through two inline levels (stream read + reinterpret), one more than
// tChunkFile::GetFloat; the extra level sets Load's frame (0x18 bytes larger).
inline float StreamGetFloat(tFile* stream) {
    long value = stream->GetLong();
    return *(float*)&value;
}
inline float ChunkGetFloat(tChunkFile* file) { return StreamGetFloat(file->m_stream); }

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

// 0x800A86E0
TriggerVolumeLoader::TriggerVolumeLoader() {}

// 0x800A8728
TriggerVolumeLoader::~TriggerVolumeLoader() {}

// 0x800A879C
// NONMATCHING: the radius / extentY floats get swapped registers (target reads into f28 and copies to f27; CW here coalesces them into f27) and the points array sits 8 bytes higher in the frame; code otherwise identical
int TriggerVolumeLoader::Load(tChunkFile* file, tEntityStore* store) {
    char name[64];
    file->GetPString(name);
    char type[64];
    file->GetPString(type);
    int numPoints = file->GetLong();
    rmt::Vector points[12];
    for (int i = 0; i < numPoints; i++) {
        points[i].x = ChunkGetFloat(file);
        points[i].y = ChunkGetFloat(file);
        points[i].z = ChunkGetFloat(file);
    }
    float radius;
    float extentY = radius = ChunkGetFloat(file);
    float x = ChunkGetFloat(file);
    float y = ChunkGetFloat(file);
    float z = ChunkGetFloat(file);

    TriggerVolume* volume;
    if (strcmp(type, "SPHERE") == 0) {
        volume = new SphereTriggerVolume(rmt::Vector(x, y, z), radius);
    } else if (strcmp(type, "RECT") == 0) {
        rmt::Vector axisX;
        rmt::Vector axisY;
        rmt::Vector axisZ;
        axisX.Sub(points[0], points[3]);
        axisX.Scale(0.5f);
        radius = axisX.Magnitude();
        fn_801A3EA0(&axisX);
        axisZ.Sub(points[3], points[2]);
        axisZ.Scale(0.5f);
        float extentZ = axisZ.Magnitude();
        fn_801A3EA0(&axisZ);
        fn_801A3E64(&axisY, &axisZ, &axisX);
        fn_801A3EA0(&axisY);
        volume = new RectTriggerVolume(rmt::Vector(x, y, z), axisX, axisY, axisZ, radius, extentY,
                                       extentZ);
    } else {
        return 1;
    }
    fn_80146EEC(volume, name);
    volume->SetUID(tName::MakeUID(name));
    fn_80150674(p3dCurrentContext()->m_inventory, "TriggerVolumes");
    p3dContext()->m_inventory->Store(volume);
    fn_80150754(p3dContext()->m_inventory);
    return 0;
}

// 0x800A8C68
bool TriggerVolumeLoader::CheckChunkID(unsigned int id) {
    return id == 0x1004;
}

// 0x800A8C78

// (merged from pure3d/tChunkHandler_5.cpp)
// @rename 0x800A86E0 __ct__19TriggerVolumeLoaderFv
// (merged from game/unk_800A8C78.cpp)
// @rename 0x800A8C78 __sinit_TriggerVolumeLoader_cpp
