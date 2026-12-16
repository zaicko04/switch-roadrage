// The CameraChainLoader TU: .text 0x800C0370-0x800C0868 (__sinit 0x800C07F8, then the weak
// tSafeEntityCaster<CameraSpline>::Cast at 0x800C0834).
// UNIT-NOTE: this TU starts at 0x800C0370 with the constructor (the provisional unit
// pure3d/tChunkHandler_8.cpp, which #includes this file) and ends with its __sinit (the
// provisional unit game/unk_800C07F8.cpp) and tSafeEntityCaster<CameraSpline>::Cast (the
// provisional unit pure3d/tSafeEntityCaster_CameraSpline_.cpp); both #include this file.
// tSafeEntityCaster<CameraLocator> (vtable lbl_802154A0, Cast 0x800A6328) is the weak copy kept
// from the Locator_2 TU.
#include "game/CameraChainLoader.h"
#include "pure3d/tChunkFile.h"

// TODO(header): pure3d entity store, inventory, context, chunk file
extern "C" void fn_80146EEC(tEntity* entity, const char* name);   // tEntity::SetName
extern "C" unsigned long long fn_80146F38(const char* name);      // tName::MakeUID

class tSafeEntityCasterBase {
public:
    tSafeEntityCasterBase();
    virtual void* Cast(tEntity* entity) = 0;
};

template <class T>
class tSafeEntityCaster : public tSafeEntityCasterBase {
public:
    virtual void* Cast(tEntity* entity) { return dynamic_cast<T*>(entity); }
};

class tEntityStore {
public:
    virtual void vf08();
#ifdef PORT
    virtual void port_dtor_slot_vf08(); // GCC's second destructor slot
#endif
    virtual void* Find(tSafeEntityCasterBase* caster, unsigned long long uid); // 0xC
    virtual void Store(tEntity* entity);                                       // 0x10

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

// 0x800C0370
CameraChainLoader::CameraChainLoader() {}

// 0x800C03B8
CameraChainLoader::~CameraChainLoader() {}

// 0x800C042C
// NONMATCHING: register allocation (the target keeps one more callee-saved register, r17-r31, and
// reuses carRelative's r29 = 0 for the name terminator) and the frame is 0x78 bytes larger;
// instruction sequence otherwise identical
int CameraChainLoader::Load(tChunkFile* file, tEntityStore* store) {
    CameraChain* chain = new CameraChain;
    char name[256];
    file->GetPString(name);
    fn_80146EEC(chain, name);
    chain->m_flags = file->GetLong();
    chain->m_carMask = file->GetLong();
    chain->m_unk14 = file->GetLong();
    chain->m_worldMask = file->GetLong();
    bool carRelative = (unsigned long)file->GetLong() ? true : false;
    unsigned int numLinks = file->GetLong();
    unsigned int count = numLinks;
    unsigned int i = 0;
    CameraChainLink* links = new CameraChainLink[count];
    CameraChainLink* link = links;
    while (file->ChunksRemaining()) {
        if (i < count) {
            file->BeginChunk();
            if (file->GetCurrentID() == 0x1010) {
                char linkName[256];
                file->GetPString(linkName);
                unsigned int type = file->GetLong();
                if (type == 0) {
                    link->m_locator = p3dContext()->m_inventory->Find<CameraLocator>(linkName);
                } else if (type == 1) {
                    link->m_spline = p3dContext()->m_inventory->Find<CameraSpline>(linkName);
                }
                link->m_duration = file->GetFloat();
                links[i].SetTargetType((unsigned long)file->GetLong() ? 1 : 0);
                link->m_defaultTargetType = link->m_targetType;
                link->m_springK = file->GetFloat();
                link->m_transition = file->GetFloat();
                link->m_carRelative = carRelative;
            }
            file->EndChunk();
            link++;
            i++;
        }
    }
    chain->SetLinks(links, numLinks);
    fn_80150674(p3dContext()->m_inventory, "CameraChains");
    p3dContext()->m_inventory->Store(chain);
    fn_80150754(p3dContext()->m_inventory);
    return 0;
}

// 0x800C07E8
bool CameraChainLoader::CheckChunkID(unsigned int id) {
    return id == 0x1011;
}

// 0x800C07F8
// (__sinit_CameraChainLoader_cpp: the statics above)

// (merged from pure3d/tChunkHandler_8.cpp)
// @rename 0x800C0370 __ct__17CameraChainLoaderFv
// (merged from game/unk_800C07F8.cpp)
// @rename 0x800C07F8 __sinit_CameraChainLoader_cpp
// (merged from pure3d/tSafeEntityCaster_CameraSpline_.cpp)
// @rename 0x800C0834 Cast__33tSafeEntityCaster<12CameraSpline>FP7tEntity
