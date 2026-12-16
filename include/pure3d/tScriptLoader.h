#ifndef PURE3D_TSCRIPTLOADER_H
#define PURE3D_TSCRIPTLOADER_H

// Base class of the text-script loaders (driver scripts from ai.seq, mission scripts): opens a
// file, wraps it in a ScriptReader and hands that to Process. The tScriptLoader TU is .text
// 0x800BC160-0x800BC38C (provisional units pure3d/tChunkHandler_7.cpp, pure3d/tScriptLoader.cpp,
// game/unk_800BC350.cpp = its __sinit), .data 0x80216EF4-0x80217080 (RTTI, vtable 0x80217050).

#include "game/AiVehicle.h"

class tChunkFile;
class tEntityStore;
class tInventory;
class tFile;
class ScriptReader;

// TODO(header): pure3d tChunkHandler (vtable 0x8020C8B8: { dtor, Load, CheckChunkID })
#ifndef PURE3D_TCHUNKHANDLER_GRID_TODO
#define PURE3D_TCHUNKHANDLER_GRID_TODO
class tChunkHandler : public tEntity {
public:
    tChunkHandler() {}
    virtual ~tChunkHandler() {}
    virtual int Load(tChunkFile* file, tEntityStore* store) = 0;
    virtual bool CheckChunkID(unsigned int id) = 0;
};
#endif
// end TODO(header)

// vtable __vt__13tScriptLoader 0x80217050, size 0x10
class tScriptLoader : public tChunkHandler {
public:
    tScriptLoader();
    virtual ~tScriptLoader();
    virtual int Load(tChunkFile* file, tEntityStore* store); // 0x800BC21C
    virtual bool CheckChunkID(unsigned int id);              // 0x800BC348
    virtual int Process(ScriptReader* s) = 0;                // 0x14

    int LoadFile(const char* name, tInventory* inventory); // 0x800BC224
    int LoadStream(tFile* file, tInventory* inventory);    // 0x800BC2B4
};

#endif
