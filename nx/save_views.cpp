#include "game/CGuiSaveLoad.h"
static_assert(sizeof(CMemoryCardEntry)==0x120 && sizeof(CMemoryCardInfo)==0x110);
// CGuiScreenSave/Load use provisional names and int flags. Convert each
// flag at the boundary so the ARM callee always receives canonical bools.
#define METHOD(name,symbol,...) \
    extern "C" void name(CGuiSaveLoad *s,__VA_ARGS__) asm("_ZN12CGuiSaveLoad" symbol); \
    extern "C" void name(CGuiSaveLoad *s,__VA_ARGS__)
METHOD(idle,"11fn_8002D1B8Eii",int load,int hide){s->ShowIdle(load,hide);}
METHOD(saving,"11fn_80030074Ei",int load){s->ShowSaving(load);}
METHOD(prompt,"11fn_80030440Ei",int load){s->ShowFormatPrompt(load);}
METHOD(waitView,"11fn_800306F0Ei",int load){s->ShowWait(load);}
#define LINES const char *a,const char *b,const char *c
METHOD(choice,"11ShowMessageEPKcS1_S1_iiii",LINES,int first,int load,int left,int right){
    s->ShowChoice(a,b,c,first,load,left,right);
}
METHOD(message,"15ShowMessage092CEPKcS1_S1_i",LINES,int load){s->ShowMessage(a,b,c,load);}
METHOD(failure,"15ShowMessage0D84EPKcS1_S1_ii",LINES,int load,int skip){s->ShowError(a,b,c,load,skip);}
METHOD(overwrite3,"15ShowMessageEDE0EPKcS1_S1_i",LINES,int load){s->ShowOverwrite3(a,b,c,load);}
METHOD(overwrite2,"15ShowMessageF334EPKcS1_S1_i",LINES,int load){s->ShowOverwrite2(a,b,c,load);}
METHOD(fileList,"12ShowFileListEPSt4listI11MemCardInfoSaIS1_EEb",const std::list<CMemoryCardEntry>* files,bool force){
    s->ShowLoadList(*files,force);
}
