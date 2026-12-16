// The LocatorCountLoader TU: .text 0x800A635C-0x800A6544 (__sinit 0x800A6508).
// UNIT-NOTE: this provisional unit (0x800A635C-0x800A63A4, LocatorCountLoader's constructor),
// game/LocatorCountLoader.cpp (0x800A63A4-0x800A6508) and game/unk_800A6508.cpp (the __sinit)
// are one TU; the other two files #include this file.
#include "game/LocatorCountLoader.h"

// TODO(header): MSL C library
extern "C" int strcmp(const char* a, const char* b);
// end TODO(header)

// TODO(header): pure3d chunk file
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
};

class tChunkFile {
public:
    unsigned char GetUChar() { return m_stream->GetUChar(); }
    long GetLong() { return m_stream->GetLong(); }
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

// TODO(header): the per-type locator pools (game/Locator_2.cpp)
extern "C" void fn_800A724C(int type, int count); // reserves count locators of the given type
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

// 0x800A635C
LocatorCountLoader::LocatorCountLoader() {}

// 0x800A63A4
LocatorCountLoader::~LocatorCountLoader() {}

// 0x800A6418
int LocatorCountLoader::Load(tChunkFile* file, tEntityStore* store) {
    unsigned int count = file->GetLong();
    LocatorTypeName* names = gLocatorTypeNames;
    for (unsigned int i = 0; i < count; i++) {
        char name[257];
        file->GetPString(name);
        if (strcmp(name, names[i].m_name) == 0) {
#ifdef PORT
            // PORT_WORLD loads six level files, but a pool is only allocated by the first
            // count chunk; size it for all of them (largest sum over the six is ~400).
            unsigned int n = file->GetLong();
            if (port_world()) {
                n = n * 6 + 256;
            }
            fn_800A724C(names[i].m_type, n);
#else
            fn_800A724C(names[i].m_type, file->GetLong());
#endif
        }
    }
    return 0;
}

// 0x800A64F8
bool LocatorCountLoader::CheckChunkID(unsigned int id) {
    return id == 0x1023;
}

// (merged from game/LocatorCountLoader.cpp)
// @rename 0x800A63A4 __dt__18LocatorCountLoaderFv
// @rename 0x800A6418 Load__18LocatorCountLoaderFP10tChunkFileP12tEntityStore
// @rename 0x800A64F8 CheckChunkID__18LocatorCountLoaderFUi
// (merged from game/unk_800A6508.cpp)
// @rename 0x800A6508 __sinit_LocatorCountLoader_cpp
