// The SimpleLoad TU: .text 0x8000C5CC-0x8000E4A8, .data 0x80204650-0x80204ADC, .sdata
// 0x802A0560-0x802A0614 (plus the two file-name tables in .rodata at 0x801FC600/0x801FC640).
// UNIT-NOTE: one TU spread over the provisional units SimpleLoad.cpp (the source functions),
// SimpleLoad_2.cpp (0x8000E3B4, the __sinit), SimpleLoad_3.cpp (0x8000E3F0, the AsyncDone
// this-adjusting thunk), pure3d/tFileFTT.cpp (0x8000E3F8, a weak function that calls
// fn_8015A4C0; it sits in this TU's weak-function block) and SimpleLoad_4.cpp
// (0x8000E418-0x8000E4A8: weak ~tDriverScriptLoader, the tImageHandler accessors and
// SimpleLoad's in-class vtable inlines). The other provisional units include this file.
#include "game/SimpleLoad.h"
#include "game/CGameSettings.h"

// TODO(header): MSL C library
extern "C" int sprintf(char* s, const char* format, ...);

// Header-level statics seen in many game TUs (each TU's __sinit initialises its own copy).
struct HeaderStaticInt {
    HeaderStaticInt() : m_value(-1) {}
    int m_value;
};
static rmt::Vector s_headerUp(0.0f, 1.0f, 0.0f);
static HeaderStaticInt s_headerInt;
static rmt::Vector s_headerVec1(0.0f, 0.0f, 0.0f);
static rmt::Vector s_headerVec2(0.0f, 0.0f, 0.0f);

// TODO(header): the object at lbl_802A8D00 (size 1)
class UnkLoadHelper;
extern "C" UnkLoadHelper* lbl_802A8D00;

// TODO(header): the object at lbl_8026A538
class UnkLevelInfo {
public:
    unsigned char m_pad0[0xC];
    void* m_unkC; // 0xC
};
extern "C" UnkLevelInfo lbl_8026A538;

// Other units (not named yet)
void* operator new(unsigned long size);
extern "C" void fn_800A6DF4(UnkLoadHelper* helper);
extern "C" void fn_800A6DF8(UnkLoadHelper* helper, bool flag);
extern "C" bool fn_8009DE88(UnkLevelInfo* info, int value);
extern "C" const char* fn_8009F0A4(UnkLevelInfo* info);
extern "C" int fn_8009F0B0(UnkLevelInfo* info);
extern "C" void fn_80150090(tInventory* inventory, const char* section); // add section
extern "C" void fn_80150154(tInventory* inventory, const char* section); // delete section
extern "C" void fn_801503B8(tInventory* inventory, const char* section); // remove section elements
extern "C" void fn_80150470(tInventory* inventory, const char* section); // select section
extern "C" void fn_80150674(tInventory* inventory, const char* section); // push section
extern "C" void fn_80150754(tInventory* inventory);                      // pop section

extern "C" void fn_801DA9AC(IRadCementLibrary** lib, const char* file, int, int, int);
#ifdef PORT
static IRadCementLibrary* s_portDestLibs[6]; // PORT_WORLD: the other locations' dest%d.rcf
#endif

// @stripped
void SimpleLoad::LoadFile(const char* name) {
    char buf[128];
    tFileFTT* file = new tFileFTT(name, true);
    if (tPlatform::Get()->m_context->m_loadManager->Load(file, 0) != 0) {
        sprintf(buf, "WARNING - could not load pure3d file: %s\n", name);
    } else {
        sprintf(buf, "loaded pure3d file: %s\n", name);
    }
}

// @stripped
void SimpleLoad::LoadFileAsync(const char* name, const char* section) {
    char buf[128];
    fn_80150090(tPlatform::Get()->m_context->m_inventory, section);
    sprintf(buf, "async loading pure3d file: %s\n", name);
    m_waiting = 1;
    tFileFTT* file = new tFileFTT(name, false);
    tPlatform::Get()->m_context->m_loadManager->AsyncLoad(file, section, this, 0, 0);
}

// 0x8000C5CC
SimpleLoad::SimpleLoad() {
    for (int i = 0; i < 6; i++) {
        m_libs[i] = 0;
    }
    m_levelLib = 0;
    m_unk28 = 0;
    m_sequenceLoader = 0;
}

// 0x8000C624
SimpleLoad::~SimpleLoad() {
    delete m_sequenceLoader;
}

// 0x8000C6A0
void SimpleLoad::fn_8000C6A0() {
    m_sequenceLoader = new SequenceLoader;
    m_state = 0;
    m_waiting = 0;
}

// 0x8000C6F8
void SimpleLoad::OnEnter(FlowServer*, int, unsigned int, unsigned int, int) {}

// 0x8000C6FC
// NONMATCHING: logic/calls/strings match; the original frame is 0x340 bytes larger (unexplained
// region below the inlined LoadFile buffers), register allocation differs (the original reuses r21
// for several temporaries) and the m_waiting early return is laid out after the switch dispatch.
bool SimpleLoad::OnInput(FlowServer*, int, unsigned int newState, unsigned int oldState, int) {
    if (!(newState & 0x13F0) && (oldState & 0x13F0)) {
        if (m_waiting != 0) {
            return false;
        }
        switch (m_state) {
        default:
        case 0: {
            fn_80150090(tPlatform::Get()->m_context->m_inventory, "Grids");
            fn_80150090(tPlatform::Get()->m_context->m_inventory, "TriggerVolumes");
            fn_80150090(tPlatform::Get()->m_context->m_inventory, "Locators");
            fn_80150090(tPlatform::Get()->m_context->m_inventory, "Splines");
            fn_80150090(tPlatform::Get()->m_context->m_inventory, "NAV");
            fn_80150090(tPlatform::Get()->m_context->m_inventory, "CameraSplines");
            fn_80150090(tPlatform::Get()->m_context->m_inventory, "CameraChains");
            UnkLoadHelper* helper = (UnkLoadHelper*)operator new(1);
            if (helper != 0) {
                fn_800A6DF4(helper);
            }
            lbl_802A8D00 = helper;
            if (lbl_80269DA4.m_unk4 == 5) {
                if (fn_8009DE88(&lbl_8026A538, lbl_80269DA4.fn_800183D0())) {
                    lbl_80269DA4.m_unk10 = fn_8009F0B0(&lbl_8026A538);
                }
            }
            char path[64];
            sprintf(path, "art\\dest\\dest%d.rcf", lbl_80269DA4.m_unk18);
            fn_801DA9AC(&m_levelLib, path, 0, 0, 0);
            m_levelLib->WaitForCompletion();
#ifdef PORT
            // PORT_WORLD: every location's destination pictures (<locator id>.1.png), so fares
            // into the other locations show theirs too.
            if (port_world()) {
                for (int i = 0; i < 6; i++) {
                    if (i != lbl_80269DA4.m_unk18 && !s_portDestLibs[i]) {
                        sprintf(path, "art\\dest\\dest%d.rcf", i);
                        fn_801DA9AC(&s_portDestLibs[i], path, 0, 0, 0);
                        s_portDestLibs[i]->WaitForCompletion();
                    }
                }
            }
#endif

            PushSection("HUD_BITS");
            LoadFile("hud.p3d");
            tImageHandler* handler =
                (tImageHandler*)tPlatform::Get()->m_context->m_loadManager->GetHandler("png");
            int format = handler->GetLoadType();
            handler->SetLoadType(2);
            handler->SetFullPath(true);
            LoadFile("navmap.png");
            LoadFile("mapfill.png");
            LoadFile("caricon.png");
            LoadFile("oppicon.png");
            LoadFile("pickicon.png");
            LoadFile("dropicon.png");
            LoadFile("wayicon.png");
            handler->SetLoadType(format);
            PopSection();

            PushSection("Cars");
            int loaded[2];
            loaded[0] = -1;
            loaded[1] = -1;
            bool useAlt = false;
            for (int i = 0; i < lbl_80269DA4.fn_8001825C(); i++) {
                int id = (&lbl_80269DA4.m_unk10)[i];
                if (id == 22) {
                    useAlt = true;
                }
                lbl_8026A5A4.LoadVehicleDB(i, lbl_8026A5A4.fn_8000B33C(id));
                char name[32];
                sprintf(name, "%s.p3d", lbl_8026A5A4.GetVehiclePtr(i)->GetMeshName());
                bool found = false;
                for (int j = 0; j < i; j++) {
                    if (id == loaded[j]) {
                        found = true;
                        break;
                    }
                }
                if (!found) {
                    LoadFile(name);
                    loaded[i] = id;
                }
            }
            if (lbl_80269DA4.m_unk4 != 4) {
                lbl_8026A5A4.LoadVehicleDB(2, lbl_8026A5A4.fn_8000B33C(useAlt ? 24 : 22));
                char name[32];
                sprintf(name, "%s.p3d", lbl_8026A5A4.GetVehiclePtr(2)->GetMeshName());
                LoadFile(name);
            }
            if (lbl_80269DA4.m_unk4 != 5 && lbl_80269DA4.m_unk4 != 4 && !lbl_80269DA4.fn_80017A8C(0x40)) {
                lbl_8026A5A4.LoadVehicleDB(3, lbl_8026A5A4.fn_8000B33C(23));
                char name[32];
                sprintf(name, "%s.p3d", lbl_8026A5A4.GetVehiclePtr(3)->GetMeshName());
                LoadFile(name);
            }
            PopSection();
            m_state++;
            return false;
        }
        case 1:
            LoadFileAsync("traffic.p3d", "Cars");
            return false;
        case 2:
            PushSection("Passengers");
            LoadCharacters();
            PopSection();
            m_state++;
            return false;
        case 3:
            LoadFileAsync("peds.p3d", "Pedestrians");
            return false;
        case 4: {
            PushSection("~APU~");
            LoadFile("pass.p3d");
            PopSection();

            PushSection("Sequences");
            m_sequenceLoader->Load("events.seq");
            m_sequenceLoader->Load("apu.seq");
            m_sequenceLoader->Load("barney.seq");
            m_sequenceLoader->Load("child.seq");
            m_sequenceLoader->Load("fat.seq");
            m_sequenceLoader->Load("female.seq");
            m_sequenceLoader->Load("homer.seq");
            m_sequenceLoader->Load("krusty.seq");
            m_sequenceLoader->Load("moe.seq");
            m_sequenceLoader->Load("old.seq");
            m_sequenceLoader->Load("skinner.seq");
            m_sequenceLoader->Load("snake.seq");
            m_sequenceLoader->Load("willie.seq");
            if (lbl_80269DA4.m_unk4 != 4) {
                m_sequenceLoader->Load("burns.seq");
            }
            PopSection();

            PushSection("DriverAi");
            tDriverScriptLoader loader;
            tInventory* inventory = tPlatform::Get()->m_context->m_inventory;
            tFileFTT* file = new tFileFTT("ai.seq", true);
            loader.LoadStream(file, inventory);
            file->Release();
            PopSection();

            PushSection("Level");
            if (lbl_80269DA4.m_unk4 == 5) {
                if (lbl_8026A538.m_unkC != 0) {
                    char path[256];
                    sprintf(path, "%s%s", "", fn_8009F0A4(&lbl_8026A538));
                    LoadFile(path);
                }
            } else if (lbl_80269DA4.m_unk4 == 4) {
                switch (lbl_80269DA4.m_unk18) {
                case 0:
                    LoadFile("everh2h.p3d");
                    break;
                case 1:
                    LoadFile("moesh2h.p3d");
                    break;
                case 2:
                    LoadFile("damh2h.p3d");
                    break;
                case 3:
                    LoadFile("powerh2h.p3d");
                    break;
                case 4:
                    LoadFile("dtownh2h.p3d");
                    break;
                case 5:
                    LoadFile("mnth2h.p3d");
                    break;
                }
            } else {
                switch (lbl_80269DA4.m_unk18) {
                case 0:
                    LoadFile("everrr.p3d");
                    break;
                case 1:
                    LoadFile("moesrr.p3d");
                    break;
                case 2:
                    LoadFile("damrr.p3d");
                    break;
                case 3:
                    LoadFile("powerrr.p3d");
                    break;
                case 4:
                    LoadFile("dtownrr.p3d");
                    break;
                case 5:
                    LoadFile("mntrr.p3d");
                    break;
                }
#ifdef PORT
                // PORT_WORLD: the other five locations too (same coordinate space; their grids
                // join cGridManager's list). The chosen one loads first so its same-named
                // entities (start locators, sky, sun) win.
                if (port_world()) {
                    port_world_horizons_reset();
                    static const char* const s_files[6] = {"everrr.p3d", "moesrr.p3d", "damrr.p3d",
                                                           "powerrr.p3d", "dtownrr.p3d", "mntrr.p3d"};
                    for (int i = 0; i < 6; i++) {
                        if (i != lbl_80269DA4.m_unk18) {
                            LoadFile(s_files[i]);
                        }
                    }
                }
#endif
            }
            PopSection();
            m_state = 0;
            return true;
        }
        }
    }
    return true;
}

// 0x8000D9CC
void SimpleLoad::Done(int status, unsigned int id, void* user) {
    m_state++;
    m_waiting = 0;
}

static inline void DeleteSection(const char* name) {
    fn_801503B8(tPlatform::Get()->m_context->m_inventory, name);
    fn_80150154(tPlatform::Get()->m_context->m_inventory, name);
}

// 0x8000D9E4
void SimpleLoad::OnLeave(FlowServer*, int, unsigned int newState, unsigned int oldState, int) {
    char buf[664]; // unused: reproduces the original frame size (0x2C0)
    if ((newState & 0x13F0) && !(oldState & 0x13F0)) {
        ((tContextUnkEC*)tPlatform::Get()->m_context->m_renderContext)->fn_0x17C();
        if (m_levelLib != 0) {
            m_levelLib->Release();
            m_levelLib = 0;
        }
#ifdef PORT
        for (int i = 0; i < 6; i++) {
            if (s_portDestLibs[i]) {
                s_portDestLibs[i]->Release();
                s_portDestLibs[i] = 0;
            }
        }
#endif
        if (m_libs[0] != 0) {
            m_libs[0]->Release();
            m_libs[0] = 0;
        }
        if (m_libs[1] != 0) {
            m_libs[1]->Release();
            m_libs[1] = 0;
        }
        if (m_libs[2] != 0) {
            m_libs[2]->Release();
            m_libs[2] = 0;
        }
        if (m_libs[3] != 0) {
            m_libs[3]->Release();
            m_libs[3] = 0;
        }
        if (m_libs[4] != 0) {
            m_libs[4]->Release();
            m_libs[4] = 0;
        }
        if (m_libs[5] != 0) {
            m_libs[5]->Release();
            m_libs[5] = 0;
        }
        fn_80150470(tPlatform::Get()->m_context->m_inventory, "default");
        DeleteSection("HUD_BITS");
        DeleteSection("Cars");
        DeleteSection("Passengers");
        DeleteSection("Pedestrians");
        DeleteSection("~APU~");
        DeleteSection("Sequences");
        DeleteSection("DriverAi");
        DeleteSection("Level");
        DeleteSection("CameraSplines");
        DeleteSection("Grids");
        fn_801503B8(tPlatform::Get()->m_context->m_inventory, "Lanes");
        DeleteSection("Locators");
        DeleteSection("NAV");
        DeleteSection("Splines");
        DeleteSection("TriggerVolumes");
        DeleteSection("CameraChains");
        fn_800A6DF8(lbl_802A8D00, true);
    }
}

// 0x8000DDD0
void SimpleLoad::PushSection(const char* name) {
    char buf[40]; // unused: reproduces the original frame size (0x40)
    fn_80150090(tPlatform::Get()->m_context->m_inventory, name);
    fn_80150674(tPlatform::Get()->m_context->m_inventory, name);
}

// 0x8000DE20
void SimpleLoad::PopSection() {
    fn_80150754(tPlatform::Get()->m_context->m_inventory);
}

// 0x8000DE4C
SequenceLoader::SequenceLoader() {}

// 0x8000DE50
bool SequenceLoader::Load(const char* name) {
    long result = 1; // `long` keeps CW from folding `result == 0` (matches li/cntlzw/srwi)
    tSequencerLoader* seq = new tSequencerLoader;
    if (seq != 0) {
        char buf[100];
        char unused[28]; // unused: reproduces the original frame layout
        sprintf(buf, "Loading: %s \n", name);
        seq->AddRef();
        tInventory* inventory = tPlatform::Get()->m_context->m_inventory;
        tFileFTT* file = new tFileFTT(name, true);
        seq->LoadFile(file, inventory);
        file->Release();
        seq->Release();
    }
    return result == 0;
}

// 0x8000DF40
// NONMATCHING: logic matches; the original frame has 0x80 more bytes below the inlined LoadFile
// buffers (not reproduced: unused locals land above them) and the name/file registers in the
// character loop are swapped (r27/r26).
void SimpleLoad::LoadCharacters() {
    if (lbl_80269DA4.m_unk4 == 5) {
        LoadFile("apuskel.p3d");
        if (lbl_80269DA4.fn_800183D0() == 1) {
            LoadFile("homer.p3d");
        } else if (lbl_80269DA4.fn_800183D0() == 6) {
            LoadFile("quimby.p3d");
        }
    } else {
        const char* characters[16] = {
            "homer.p3d", "bart.p3d", "marge.p3d", "lisa.p3d", "grampa.p3d", "willie.p3d",
            "krusty.p3d", "barney.p3d", "wiggum.p3d", "apu.p3d", "otto.p3d", "moe.p3d",
            "frink.p3d", "snake.p3d", "lovejoy.p3d", "ned_flanders.p3d",
        };
        const char* passengers[13] = {
            "bumblebee.p3d", "captain.p3d", "comic_book_guy.p3d", "drnick.p3d", "jasper.p3d",
            "krabapple.p3d", "milhouse.p3d", "moleman.p3d", "nelson.p3d", "quimby.p3d",
            "ralph.p3d", "skinner.p3d", "squeakyteen.p3d",
        };
        for (int i = 0; i < 16; i++) {
            if (i == 9 && lbl_8026A5A4.fn_8000B5C8(i) == true) {
                LoadFile("apuskel.p3d");
            } else if (!lbl_8026A5A4.fn_8000B5C8(i)) {
                LoadFile(characters[i]);
            }
        }
        for (int i = 0; i < 13; i++) {
            LoadFile(passengers[i]);
        }
    }
}

// Known-identity callees in other units (base ctor/dtor of the RTTI-named tScriptLoader):
// @rename 0x800BC160 __ct__13tScriptLoaderFv
// @rename 0x800BC1A8 __dt__13tScriptLoaderFv

// (merged from game/SimpleLoad_2.cpp)
// @rename 0x8000E3B4 __sinit_SimpleLoad_cpp
// (merged from game/SimpleLoad_3.cpp)
// @rename 0x8000E3F0 @4@Done__10SimpleLoadFiUiPv
// (merged from game/SimpleLoad_4.cpp)
// @rename 0x8000E418 __dt__19tDriverScriptLoaderFv
// @rename 0x8000E494 OnUpdate__10SimpleLoadFP10FlowServeriUiUiUii
// @rename 0x8000E498 OnUpdate2__10SimpleLoadFP10FlowServeriUiUiUiUii
// @rename 0x8000E49C GetName__10SimpleLoadFv
