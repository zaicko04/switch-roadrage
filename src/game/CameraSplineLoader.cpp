// The CameraSplineLoader TU: .text 0x8007FCE4-0x8008010C (__sinit 0x800800D0), .data
// 0x80210C70-0x80210D18.
// UNIT-NOTE: this TU starts at 0x8007FCE4 (the constructor, currently the last function of the
// provisional unit game/CameraSpline.cpp) and ends with its __sinit, the provisional unit
// game/unk_800800D0.cpp (0x800800D0-0x8008010C), which #includes this file.
#include "game/CameraSplineLoader.h"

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

class tFileStream {
public:
    virtual void vf08();
#ifdef PORT
    virtual void port_dtor_slot_vf08(); // GCC's second destructor slot
#endif
    virtual void vf0C();
    virtual void vf10();
    virtual void vf14();
    virtual void vf18();
    virtual void vf1C();
    virtual unsigned char GetUChar();                              // 0x20
    virtual void vf24();
    virtual long GetLong();                                        // 0x28
    virtual void vf2C();
    virtual void GetData(void* buf, unsigned int count, int size); // 0x30
    float GetFloat() {
        long value = GetLong();
        return *(float*)&value;
    }
};

extern "C" bool fn_80142984(tChunkFile* file); // ChunksRemaining
extern "C" int fn_80142A00(tChunkFile* file);  // BeginChunk
extern "C" void fn_80142C04(tChunkFile* file); // EndChunk
extern "C" unsigned int fn_80142C8C(tChunkFile* file); // GetCurrentID

class tChunkFile {
public:
#ifdef PORT
    bool ChunksRemaining(); // pure3d/tChunkFile.cpp
    int BeginChunk();
    void EndChunk();
    unsigned int GetCurrentID();
#else
    bool ChunksRemaining() { return fn_80142984(this); }
    int BeginChunk() { return fn_80142A00(this); }
    void EndChunk() { fn_80142C04(this); }
    unsigned int GetCurrentID() { return fn_80142C8C(this); }
#endif
    unsigned char GetUChar() { return m_stream->GetUChar(); }
    long GetLong() { return m_stream->GetLong(); }
    float GetFloat() { return m_stream->GetFloat(); }
    void GetData(void* buf, unsigned int count, int size) { m_stream->GetData(buf, count, size); }
    char* GetPString(char* buf) {
        unsigned char len = GetUChar();
        GetData(buf, len, 1);
        buf[len] = 0;
        return buf;
    }

    unsigned char m_pad0[0x204];
    tFileStream* m_stream; // 0x204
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

// 0x8007FCE4
CameraSplineLoader::CameraSplineLoader() {}

// 0x8007FD2C
CameraSplineLoader::~CameraSplineLoader() {}

// 0x8007FDA0
// NONMATCHING: frame 0x3C8 vs 0x400 (the target has more inline-temporary slots, the same 0x50-ish gap as cGridLoader::LoadObject's GetFloat chain) and the point count lives in two registers (r23 for new[]/the loop bound, r30 for SetPoints) where CW coalesces them here; code otherwise identical
int CameraSplineLoader::Load(tChunkFile* file, tEntityStore* store) {
    CameraSpline* spline = new CameraSpline;
    char name[256];
    file->GetPString(name);
    fn_80146EEC(spline, name);
    spline->m_unk10.x = file->GetFloat();
    spline->m_unk10.y = file->GetFloat();
    spline->m_unk10.z = file->GetFloat();
    spline->m_unk20 = file->GetLong();
    spline->m_unk1C = file->GetLong() ? true : false;
    unsigned int numPoints = file->GetLong();
    unsigned int count = numPoints;
    unsigned int i = 0;
    rmt::Vector* points = new rmt::Vector[count];
    rmt::Vector* p = points;
    while (file->ChunksRemaining()) {
        if (i < count) {
            file->BeginChunk();
            if (file->GetCurrentID() == 0x1003) {
                char pointName[256];
                char parentName[256];
                file->GetPString(pointName);
                file->GetPString(parentName);
                file->GetLong();
                float x = file->GetFloat();
                float y = file->GetFloat();
                float z = file->GetFloat();
                p->x = x;
                p->y = y;
                p->z = z;
            }
            file->EndChunk();
            p++;
            i++;
        }
    }
    spline->SetPoints(points, numPoints);
    fn_80150674(p3dContext()->m_inventory, "CameraSplines");
    p3dContext()->m_inventory->Store(spline);
    fn_80150754(p3dContext()->m_inventory);
    return 0;
}

// 0x800800C0
bool CameraSplineLoader::CheckChunkID(unsigned int id) {
    return id == 0x1007;
}

// 0x800800D0

// (merged from game/unk_800800D0.cpp)
// @rename 0x800800D0 __sinit_CameraSplineLoader_cpp
