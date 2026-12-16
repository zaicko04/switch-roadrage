// The tDriverScriptLoader TU: .text 0x800BBB04-0x800BC160 (__sinit 0x800BC124, the provisional
// unit game/unk_800BC124.cpp, which includes this file), .data 0x80216E78-0x80216F98 ("driverscript",
// RTTI, vtable), .sdata 0x802A3900-0x802A3934 (keywords), .bss 0x8027CC78 (header statics).
#include "pure3d/tDriverScriptLoader.h"
#include "game/ScriptReader.h"

// TODO(header): MSL
extern "C" int strcmp(const char* a, const char* b);
extern "C" int atoi(const char* s);
// end TODO(header)

// TODO(header): pure3d tEntity::SetName, context / inventory (only the slots used here)
extern "C" void fn_80146EEC(tEntity* entity, const char* name); // tEntity::SetName
class tSafeEntityCasterBase {
public:
    tSafeEntityCasterBase();
    virtual tEntity* Cast(tEntity* entity) = 0;
};
template <class T>
class tSafeEntityCaster : public tSafeEntityCasterBase {
public:
    virtual tEntity* Cast(tEntity* entity) { return dynamic_cast<T*>(entity); }
};
extern "C" unsigned long long fn_80146F38(const char* name); // tName::MakeUID
class tDsInventory {
public:
    virtual void vf08();
#ifdef PORT
    virtual void port_dtor_slot_vf08(); // GCC's second destructor slot (tEntityStore::~)
#endif
    virtual tEntity* Find(tSafeEntityCasterBase* caster, unsigned long long uid); // 0xC
    virtual void Store(tEntity* entity);                                          // 0x10

    template <class T>
    T* Find(const char* name) {
        return FindUID<T>(fn_80146F38(name));
    }
    template <class T>
    T* FindUID(unsigned long long uid) {
        tSafeEntityCaster<T> caster;
        return (T*)Find(&caster, uid);
    }
};
struct tDsContext {
    tDsInventory* m_inventory; // 0x0
};
extern "C" tDsContext** fn_801402F0();
inline tDsContext* p3dContext() {
    tDsContext* context = *fn_801402F0();
    return context;
}
inline tDsInventory* p3dInventory() {
    tDsInventory* inventory = p3dContext()->m_inventory;
    return inventory;
}
inline void p3dStore(tEntity* entity) {
    tDsInventory* inventory = p3dInventory();
    inventory->Store(entity);
}
template <class T>
inline T* p3dFind(const char* name) {
    T* result = p3dInventory()->Find<T>(name);
    return result;
}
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

// 0x800BBB04
int tDriverScriptLoader::Process(ScriptReader* s) {
    while (s->More()) {
        if (s->Next()) {
            char token[128];
            s->GetToken(token, 128);
            if (strcmp(token, "driverscript") == 0) {
                DriverScript* script = LoadScript(s);
                if (script) {
                    p3dStore(script);
                }
            }
        }
    }
    return 0;
}

// 0x800BBBD0
// NONMATCHING: stack layout only: `end` and the list::insert temporaries sit 4 bytes lower in the
// target (a 4-byte gap above `end`); same instructions
DriverScript* tDriverScriptLoader::LoadScript(ScriptReader* s) {
    char token[128];
    s->GetToken(token, 128);
    if (strcmp(token, "driverscript") != 0) {
        return 0;
    }
    if (!s->Find("{")) {
        return 0;
    }
    DriverScript* script = new DriverScript;
    while (s->More()) {
        s->Next();
        s->GetToken(token, 128);
        if (strcmp("name", token) == 0) {
            char name[128];
            s->Next();
            s->GetToken(name, 128);
            fn_80146EEC(script, name);
        } else if (strcmp("actions", token) == 0) {
            LoadActions(s, script);
        } else if (strcmp("}", token) == 0) {
            Action* end = 0;
            end = p3dFind<Action>("end");
            if (end) {
                end->AddRef();
                script->m_actions.push_back((Scrooby::Drawable*&)end);
            }
            break;
        }
    }
    if (!s->More()) {
        fn_8015A4C0(script);
        return 0;
    }
    return script;
}

// 0x800BBDC0
// NONMATCHING: stack layout only: frame 8 bytes smaller than the target (target has a 4-byte gap
// above `action`, like `end` in LoadScript); same instructions
bool tDriverScriptLoader::LoadActions(ScriptReader* s, DriverScript* script) {
    char token[128];
    s->GetToken(token, 128);
    if (strcmp(token, "actions") != 0) {
        return false;
    }
    if (!s->Find("{")) {
        return false;
    }
    while (s->More()) {
        s->Next();
        s->GetToken(token, 128);
        if (strcmp("action", token) == 0) {
            Action* action = 0;
            LoadAction(s, &action);
            if (action) {
                script->m_actions.push_back((Scrooby::Drawable*&)action);
            }
        } else if (strcmp("}", token) == 0) {
            break;
        }
    }
    if (!s->More()) {
        fn_8015A4C0(script);
        return false;
    }
    return true;
}

// 0x800BBF00
bool tDriverScriptLoader::LoadAction(ScriptReader* s, Action** action) {
    char token[128];
    char value[128];
    s->GetToken(token, 128);
    if (strcmp(token, "action") != 0) {
        return false;
    }
    bool found = s->Find("{");
    unsigned int param = 0;
    if (!found) {
        return false;
    }
    while (s->More()) {
        s->Next();
        s->GetToken(token, 128);
        if (strcmp("name", token) == 0) {
            s->Next();
            s->GetToken(value, 128);
            Action* prototype = p3dFind<Action>(value);
            if (prototype) {
                *action = fn_800B6DB0(prototype);
                (*action)->AddRef();
            }
        } else if (strcmp("param", token) == 0) {
            s->Next();
            s->GetToken(value, 128);
            if (*action) {
                if (param < 20) {
                    (*action)->m_params[param] = atoi(value);
                }
                param++;
            }
        } else if (strcmp("time", token) == 0) {
            s->Next();
            s->GetToken(value, 128);
            if (*action) {
                (*action)->m_duration = atoi(value);
            }
        } else if (strcmp("}", token) == 0) {
            break;
        }
    }
    if (!s->More()) {
        return false;
    }
    return true;
}

// (merged from game/unk_800BC124.cpp)
// 0x800BC124
// @rename 0x800BC124 __sinit_tDriverScriptLoader_cpp

// Shared weak std::list<T*> implementation (__list_imp<const void*>, include/msl/list):
// @rename 0x800396F4 clear__Q23std38__list_imp<PCv,Q23std14allocator<PCv>>Fv
// @rename 0x8003976C insert__Q23std38__list_imp<PCv,Q23std14allocator<PCv>>FQ33std38__list_imp<PCv,Q23std14allocator<PCv>>8iteratorRCPCv
// @rename 0x80039838 __ct__Q23std38__list_imp<PCv,Q23std14allocator<PCv>>FRCQ23std14allocator<PCv>
