#ifndef PURE3D_TDRIVERSCRIPTLOADER_H
#define PURE3D_TDRIVERSCRIPTLOADER_H

// Loads the "driverscript" blocks of ai.seq into DriverScripts (a name and a list of cloned
// Actions with up to 20 integer params and a time limit each) and stores them in the inventory.
// The tDriverScriptLoader TU is .text 0x800BBB04-0x800BC160 (__sinit 0x800BC124 = provisional
// unit game/unk_800BC124.cpp), .data 0x80216E78-0x80216F98, .sdata 0x802A3900-0x802A3934.
// Its inline dtor is emitted in the SimpleLoad TU (0x8000E418).

#include "pure3d/tScriptLoader.h"
#include "game/DriverAi.h"

// vtable __vt__19tDriverScriptLoader 0x80216F80, size 0x10
class tDriverScriptLoader : public tScriptLoader {
public:
    tDriverScriptLoader() {}
    virtual ~tDriverScriptLoader() {}
    virtual int Process(ScriptReader* s);

    DriverScript* LoadScript(ScriptReader* s);                // 0x800BBBD0
    bool LoadActions(ScriptReader* s, DriverScript* script);  // 0x800BBDC0
    bool LoadAction(ScriptReader* s, Action** action);        // 0x800BBF00
};

#endif
