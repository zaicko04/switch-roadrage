// The LocatorLoader TU: .text 0x800A533C-0x800A635C (__sinit 0x800A62EC, then the weak
// tSafeEntityCaster<CameraLocator>::Cast 0x800A6328), .data 0x802150F8-0x802155B8 (the locator
// type-name table, strings, RTTI glue, vtables), .sdata 0x802A3358-0x802A3418 (gLocatorTypeNames
// first), .rodata 0x801FD248 (type names).
// UNIT-NOTE: this provisional unit (0x800A533C-0x800A5384, LocatorLoader's constructor) and
// game/LocatorLoader.cpp (0x800A5384-0x800A635C) are one TU; game/LocatorLoader.cpp #includes
// this file.
#include "game/LocatorLoader.h"
#include "pure3d/tChunkFile.h"
#include "game/CGameSettings.h"

// TODO(header): MSL C library
extern "C" char* strtok(char* s, const char* delim);
extern "C" int strcmp(const char* a, const char* b);
extern "C" int strncmp(const char* a, const char* b, unsigned int n);
extern "C" int atoi(const char* s);
extern "C" double fn_80100F8C(const char* s);       // atof
extern "C" char* fn_80100C20(const char* s, int c); // strchr
// end TODO(header)

// TODO(header): pure3d entity store, inventory, context, chunk file
extern "C" unsigned long long fn_80146F38(const char* name);    // tName::MakeUID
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

class tEntityStore {
public:
    virtual void vf08();
#ifdef PORT
    virtual void port_dtor_slot_vf08(); // GCC's second destructor slot
#endif
    virtual tEntity* Find(tSafeEntityCasterBase* caster, unsigned long long uid); // 0xC
    virtual void Store(tEntity* entity);                                           // 0x10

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

class tInventory : public tEntityStore {};
extern "C" void fn_80150470(tInventory* inventory, const char* section); // SelectSection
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
inline tInventory* p3dInventory() {
    tInventory* inventory = p3dContext()->m_inventory;
    return inventory;
}

template <class T>
inline T* p3dFind(const char* name) {
    return p3dInventory()->Find<T>(name);
}

// end TODO(header)

// TODO(header): TriggerVolume (game/TriggerVolume.cpp)
class TriggerVolume : public tEntity {
public:
    Locator* m_locator; // 0x10
};
// end TODO(header)

// TODO(header): the per-type locator pools (game/Locator_2.cpp)
class LocatorPool {
public:
    Locator* Create(int type);
};
extern "C" Locator* fn_800A70F0(LocatorPool* pool, int type); // LocatorPool::Create
extern "C" LocatorPool* lbl_802A8D00;
// end TODO(header)

// TODO(header): PedestrianManager (game/PedestrianManager.h; including it pulls in the render
// engine headers)
class PedestrianManager {
public:
    static void AddModel(const char* name); // 0x800883F8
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

static const char s_nameCarstart[] = "CARSTART";
static const char s_namePickup[] = "PICKUP";
static const char s_nameDropoff[] = "DROPOFF";
static const char s_nameCamerapos[] = "CAMERAPOS";
static const char s_namePedestrian[] = "PEDESTRIAN";
static const char s_nameAmbsound[] = "AMBSOUND";
static const char s_nameCv[] = "CV";
static const char s_nameIntersection[] = "INTERSECTION";
static const char s_nameWaypoint[] = "WAYPOINT";
static const char s_nameEvent[] = "EVENT";
static const char s_nameCameraevent[] = "CAMERAEVENT";
static const char s_nameMissionthing[] = "MISSIONTHING";
LocatorTypeName gLocatorTypeNameTable[LocatorType::NUM_TYPES] = {
    { s_nameCarstart, LocatorType::CARSTART },
    { s_namePickup, LocatorType::PICKUP },
    { s_nameDropoff, LocatorType::DROPOFF },
    { s_nameCamerapos, LocatorType::CAMERAPOS },
    { s_namePedestrian, LocatorType::PEDESTRIAN },
    { s_nameAmbsound, LocatorType::AMBSOUND },
    { s_nameCv, LocatorType::CV },
    { s_nameIntersection, LocatorType::INTERSECTION },
    { s_nameWaypoint, LocatorType::WAYPOINT },
    { s_nameEvent, LocatorType::EVENT },
    { s_nameCameraevent, LocatorType::CAMERAEVENT },
    { s_nameMissionthing, LocatorType::MISSIONTHING },
};
LocatorTypeName* gLocatorTypeNames = gLocatorTypeNameTable;

static rmt::Vector s_unkVector0(0.0f, 1.0f, 0.0f);
static UnkHandle s_unkHandle;
static rmt::Vector s_unkVector1(0.0f, 0.0f, 0.0f);
static rmt::Vector s_unkVector2(0.0f, 0.0f, 0.0f);

// 0x800A533C
LocatorLoader::LocatorLoader() {}

// 0x800A5384
LocatorLoader::~LocatorLoader() {}

// 0x800A53F8
// NONMATCHING: register allocation (file in r29 vs r25, swapped caster/uid registers) and stack offsets of the locals; name[65] only reproduces the frame size
int LocatorLoader::Load(tChunkFile* file, tEntityStore* store) {
    char name[65];
    file->GetPString(name);
    Locator* found = p3dFind<Locator>(name);
    if (found != 0) {
        return 0;
    }

    char data[257];
    file->GetPString(data);
    int id = file->GetLong();
    rmt::Vector pos;
    pos.x = file->GetFloat();
    pos.y = file->GetFloat();
    pos.z = file->GetFloat();

    char seps[] = " ,";
    char* token = strtok(data, seps);
    int type = LocatorType::NUM_TYPES;
    for (int i = 0; i < LocatorType::NUM_TYPES; i++) {
        if (strcmp(token + 5, gLocatorTypeNames[i].m_name) == 0) {
            type = gLocatorTypeNames[i].m_type;
            break;
        }
    }

    Locator* locator = fn_800A70F0(lbl_802A8D00, type);
    if (locator == 0) {
        return 0;
    }
    fn_80146EEC(locator, name);
    locator->m_id = id;
    locator->SetPosition(pos);

    tInventory* inventory = p3dInventory();
    if (type == LocatorType::DROPOFF) {
        token = strtok(0, seps);
        fn_80150470(inventory, "TriggerVolumes");
        TriggerVolume* volume = p3dFind<TriggerVolume>(token + 9);
        volume->AddRef();
        dynamic_cast<TriggerLocator*>(locator)->AddTriggerVolume(volume);
        token = strtok(0, seps);
        while (token != 0 && strncmp(token, "transition=", 11) != 0) {
            token = strtok(0, seps);
        }
        if (token != 0) {
            dynamic_cast<DropoffLocator*>(locator)->SetTransition(atoi(token + 11));
        } else {
            dynamic_cast<DropoffLocator*>(locator)->SetTransition(0);
        }
    } else if (type == LocatorType::PICKUP) {
        token = strtok(0, seps);
        fn_80150470(inventory, "TriggerVolumes");
        TriggerVolume* volume = p3dFind<TriggerVolume>(token + 9);
        volume->AddRef();
        dynamic_cast<TriggerLocator*>(locator)->AddTriggerVolume(volume);
        token = strtok(0, seps);
        if (strncmp(token + 9, "ERROR!!!!", 9) != 0) {
            if (strncmp(token, "dropoffs=", 9) == 0) {
                dynamic_cast<PickupLocator*>(locator)->AddDropoff(fn_80146F38(token + 9));
                token = strtok(0, seps);
                while (token != 0 && fn_80100C20(token, '=') == 0) {
                    dynamic_cast<PickupLocator*>(locator)->AddDropoff(fn_80146F38(token));
                    token = strtok(0, seps);
                }
            }
        } else {
            token = strtok(0, seps);
        }
        if (token != 0 && strncmp(token, "special=", 8) == 0) {
            dynamic_cast<PickupLocator*>(locator)->SetSpecial(atoi(token + 8));
        } else {
            dynamic_cast<PickupLocator*>(locator)->SetSpecial(0);
        }
    } else if (type == LocatorType::CARSTART) {
        token = strtok(0, seps);
        if (strncmp(token, "facing=", 7) == 0) {
            dynamic_cast<CarStartLocator*>(locator)->m_rotation = fn_80100F8C(token + 7);
        }
        token = strtok(0, seps);
        fn_80150470(inventory, "TriggerVolumes");
        TriggerVolume* volume = p3dFind<TriggerVolume>(token + 9);
        if (volume != 0) {
            volume->AddRef();
            dynamic_cast<TriggerLocator*>(locator)->AddTriggerVolume(volume);
        }
    } else if (type == LocatorType::CAMERAPOS) {
        float x = fn_80100F8C(strtok(0, seps) + 7);
        float y = fn_80100F8C(strtok(0, seps));
        float z = fn_80100F8C(strtok(0, seps));
        rmt::Vector target(x, y, z);
        dynamic_cast<CameraLocator*>(locator)->SetTarget(target);
    } else if (type == LocatorType::PEDESTRIAN) {
        token = strtok(0, seps);
        if (strncmp(token, "name=", 5) == 0) {
            dynamic_cast<PedestrianLocator*>(locator)->m_uid = fn_80146F38(token + 5);
            PedestrianManager::AddModel(token + 5);
        }
        if (strncmp(strtok(0, seps), "facing=", 7) == 0) {
        }
        locator->m_flags |= 1;
    } else if (type == LocatorType::AMBSOUND) {
        token = strtok(0, seps);
        ((AmbSoundLocator*)locator)->SetSoundName(token + 5);
        strtok(0, seps);
        strtok(0, seps);
        token = strtok(0, seps);
        if (strncmp(token + 8, "true", 4) == 0) {
            dynamic_cast<AmbSoundLocator*>(locator)->m_flags |= 2;
        } else {
            dynamic_cast<AmbSoundLocator*>(locator)->m_flags &= ~2;
        }
        token = strtok(0, seps);
        while (token != 0) {
            if (strncmp(token, "triggers=", 9) == 0) {
                token += 9;
            }
            fn_80150470(inventory, "TriggerVolumes");
        TriggerVolume* volume = p3dFind<TriggerVolume>(token);
            volume->AddRef();
            dynamic_cast<TriggerLocator*>(locator)->AddTriggerVolume(volume);
            token = strtok(0, seps);
        }
    } else if (type == LocatorType::INTERSECTION || type == LocatorType::WAYPOINT) {
        token = strtok(0, seps);
        fn_80150470(inventory, "TriggerVolumes");
        TriggerVolume* volume = p3dFind<TriggerVolume>(token + 9);
        volume->AddRef();
        dynamic_cast<TriggerLocator*>(locator)->AddTriggerVolume(volume);
    } else if (type == LocatorType::EVENT) {
        int event = locator->m_id;
        dynamic_cast<EventLocator*>(locator)->SetEvent(event);
        token = strtok(0, seps);
        while (token != 0) {
            if (strncmp(token, "triggers=", 9) == 0) {
                token += 9;
            }
            fn_80150470(inventory, "TriggerVolumes");
        TriggerVolume* volume = p3dFind<TriggerVolume>(token);
            volume->AddRef();
            dynamic_cast<TriggerLocator*>(locator)->AddTriggerVolume(volume);
            token = strtok(0, seps);
        }
    } else if (type == LocatorType::CAMERAEVENT) {
        dynamic_cast<EventLocator*>(locator)->SetEvent(0);
        token = strtok(0, seps);
        while (token != 0 && strncmp(token, "cameras=", 8) != 0) {
            if (strncmp(token, "triggers=", 9) == 0) {
                token += 9;
            }
            fn_80150470(inventory, "TriggerVolumes");
        TriggerVolume* volume = p3dFind<TriggerVolume>(token);
            volume->AddRef();
            dynamic_cast<TriggerLocator*>(locator)->AddTriggerVolume(volume);
            token = strtok(0, seps);
        }
        if (token != 0 && strncmp(token + 8, "ERROR!!!!", 9) != 0) {
            while (token != 0) {
                if (strncmp(token, "cameras=", 8) == 0) {
                    token += 8;
                }
                CameraLocator* camera = p3dFind<CameraLocator>(token);
                if (camera != 0) {
                    dynamic_cast<CutCamEventLocator*>(locator)->AddCamera(camera);
                }
                token = strtok(0, seps);
            }
        } else {
            strtok(0, seps);
        }
    } else if (type == LocatorType::MISSIONTHING) {
        token = strtok(0, seps);
        fn_80150470(inventory, "TriggerVolumes");
        TriggerVolume* volume = p3dFind<TriggerVolume>(token + 9);
        volume->AddRef();
        dynamic_cast<TriggerLocator*>(locator)->AddTriggerVolume(volume);
        token = strtok(0, seps);
        dynamic_cast<MissionThingLocator*>(locator)->m_mission = atoi(token + 8);
        CGameSettings* settings = &lbl_80269DA4;
        if (settings->m_unk4 == 5) {
            MissionThingLocator* thing = dynamic_cast<MissionThingLocator*>(locator);
            if (settings->fn_800183D0() == thing->m_mission - 1) {
                dynamic_cast<MissionThingLocator*>(locator)->m_flags |= 0x40;
                locator->m_flags |= 1;
            }
        }
    } else {
        delete locator;
        return 0;
    }

    fn_80150674(inventory, "Locators");
    inventory->Store(locator);
    fn_80150754(inventory);
    return 0;
}

// 0x800A62DC
bool LocatorLoader::CheckChunkID(unsigned int id) {
    return id == 0x1003;
}

// (merged from game/LocatorLoader.cpp)
// @rename 0x800A5384 __dt__13LocatorLoaderFv
// @rename 0x800A53F8 Load__13LocatorLoaderFP10tChunkFileP12tEntityStore
// @rename 0x800A62DC CheckChunkID__13LocatorLoaderFUi
// @rename 0x800A62EC __sinit_LocatorLoader_cpp
// @rename 0x800A6328 Cast__34tSafeEntityCaster<13CameraLocator>FP7tEntity
