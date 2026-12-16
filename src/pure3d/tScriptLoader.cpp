// The tScriptLoader TU: .text 0x800BC160-0x800BC38C (__sinit 0x800BC350), .data
// 0x80216EF4-0x80217080 (RTTI glue, vtable 0x80217050), .bss 0x8027CCA0 (header statics).
// UNIT-NOTE: this file holds the whole TU; the provisional units pure3d/tScriptLoader.cpp
// (0x800BC1A8-0x800BC350) and game/unk_800BC350.cpp (the __sinit) include it.
#include "pure3d/tScriptLoader.h"
#include "game/ScriptReader.h"

// TODO(header): pure3d tFile / tFileStream (tFileStream ctor 0x801482F0; only the slot used here)
class tFile {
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
    virtual void vf20();
    virtual void vf24();
    virtual void vf28();
    virtual void vf2C();
    virtual void vf30();
    virtual void vf34();
    virtual void vf38();
    virtual void vf3C();
    virtual void vf40();
    virtual void vf44();
    virtual void vf48();
    virtual void vf4C();
    virtual void vf50();
    virtual void vf54();
    virtual void Release(); // 0x58
};
class tFileStream : public tFile {
public:
    tFileStream(const char* name, bool sync);

    unsigned char m_pad4[0x70]; // size 0x74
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

// 0x800BC160
tScriptLoader::tScriptLoader() {}

// 0x800BC1A8
tScriptLoader::~tScriptLoader() {}

// 0x800BC21C
int tScriptLoader::Load(tChunkFile* file, tEntityStore* store) {
    return 1;
}

// 0x800BC224
int tScriptLoader::LoadFile(const char* name, tInventory* inventory) {
    int result = 1;
    tFile* file = new tFileStream(name, true);
    if (file) {
        result = LoadStream(file, inventory);
        file->Release();
    }
    return result;
}

// 0x800BC2B4
int tScriptLoader::LoadStream(tFile* file, tInventory* inventory) {
    if (!file) {
        return 1;
    }
    ScriptReader* reader = new ScriptReader(file);
    int result = Process(reader);
    delete reader;
    return result;
}

// 0x800BC348
bool tScriptLoader::CheckChunkID(unsigned int id) {
    return true;
}

// (merged from pure3d/tScriptLoader.cpp)
// @rename 0x800BC1A8 __dt__13tScriptLoaderFv
// @rename 0x800BC21C Load__13tScriptLoaderFP10tChunkFileP12tEntityStore
// @rename 0x800BC224 LoadFile__13tScriptLoaderFPCcP10tInventory
// @rename 0x800BC2B4 LoadStream__13tScriptLoaderFP5tFileP10tInventory
// @rename 0x800BC348 CheckChunkID__13tScriptLoaderFUi
// (merged from game/unk_800BC350.cpp)
// @rename 0x800BC350 __sinit_tScriptLoader_cpp
