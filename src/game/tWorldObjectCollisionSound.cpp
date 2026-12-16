// UNIT-NOTE: the provisional units pure3d/tWorldObjectPrimaryCollisionSound.cpp (0x8006F614-
// 0x800702CC), pure3d/tWorldObjectCollisionSound.cpp (0x800702CC-0x80070330) and
// pure3d/tSafeEntityCaster_tWorldObjectSecondaryCollisionSound_.cpp (0x80070330-0x80070364) are
// one game TU, .text 0x8006F614-0x80070364: the collision sound player pool, the primary /
// secondary collision sounds, its __sinit (0x80070278), then the weak
// ~tWorldObjectCollisionSound (0x800702CC) and tSafeEntityCaster<Secondary>::Cast (0x80070330).
// .data 0x8020F268-0x8020F420, .sdata 0x802A22A8-0x802A2338, .sdata2 0x802AA390-0x802AA3D0,
// .sbss 0x802A9060-0x802A9070, .bss 0x8027BC38 (header statics).
#include "game/tWorldObjectCollisionSound.h"
#include "game/LevelSound.h"

extern "C" int strcmp(const char* a, const char* b);
extern "C" int sprintf(char* s, const char* format, ...);
#include "msl/math.h" // fn_80103010 (log10f)

// TODO(header): the game globals used here
extern "C" bool lbl_802A8D05; // sound disabled

class CSoundWrapper {
public:
    void GetLevelSound(LevelSound** out);
    unsigned char m_pad0[0x3C];
    CollisionSoundPlayer* m_collisionSounds; // 0x3C
};
extern "C" CSoundWrapper lbl_8026A0A0;

struct CGameSettings {
    unsigned char m_pad0[0x4];
    int m_gameMode; // 0x4 (4: two-player split screen)
    unsigned char m_pad8[0x2F4];
};
extern "C" CGameSettings lbl_80269DA4;

class tCamera {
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
    virtual void WorldToCamera(const rmt::Vector* in, rmt::Vector* out); // 0x30
};
struct PlayerView {
    unsigned char m_pad0[0x8];
    tCamera* m_camera; // 0x8
};
struct NavPlayer {
    unsigned char m_pad0[0x10];
    PlayerView* m_view; // 0x10
    unsigned char m_pad14[0x1C];
};
extern "C" NavPlayer lbl_8026AA48[2];

int fn_80018A7C(); // rand

extern "C" unsigned int fn_800FB278(float x); // __cvt_fp2unsigned
// end TODO(header)

// TODO(header): pure3d inventory / caster / context (only what is used here)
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

extern "C" unsigned long long fn_80146F38(const char* name); // tName::MakeUID

class tInventory {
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
extern "C" void fn_80150674(tInventory* inventory, const char* section); // push section
extern "C" void fn_80150754(tInventory* inventory);                      // pop section

struct tContextData {
    tInventory* m_inventory; // 0x0
};
struct tContext {
    tContextData* m_data; // 0x0
};
extern "C" tContext* fn_801402F0(); // p3d context accessor

inline tContextData* p3dData() {
    tContext* context = fn_801402F0();
    tContextData* data = context->m_data;
    return data;
}
inline tInventory* p3dInventory() {
    tInventory* inventory = p3dData()->m_inventory;
    return inventory;
}
// end TODO(header)

inline float Fabs(float f) {
    unsigned int i = *(unsigned int*)&f & 0x7FFFFFFF;
    return *(float*)&i;
}

template <class T>
inline T Min(T a, T b) {
    return a < b ? a : b;
}

inline float LogBase(float x, float base) { return fn_80103010(x) / fn_80103010(base); }

inline unsigned int MakeHash(const char* s) {
    if (s != 0) {
        unsigned int hash = 0;
        while (*s) {
            hash = (hash << 5) - hash + *s;
            s++;
        }
        return hash;
    } else {
        return 0;
    }
}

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
static rmt::Vector s_cameraOffset(4.3f, 1.4f, -9.08f); // another header-level static

static const char* s_secondaryNames[3] = {"plastic", "metal", "tinny"};
// @data 0x802A22C8 s_playerSuffix
static const char* s_playerSuffix = "Player";
static float s_dbScale = 27.0f;
static float s_dbBase = 25.0f;

static inline bool CanReuse(CollisionSoundSlot* slot, unsigned int hash) {
    if (slot && slot->m_hash == hash && !slot->m_player->IsPlaying()) {
        return true;
    }
    return false;
}

// NONMATCHING: float register allocation (strength/db swapped) and the target computes
// 0.5f + strength * 0.5f unfused (fmuls + fadds); 97%
void CollisionSoundSlot::Play(const rmt::Vector* position, bool primary, float impulse) {
    LevelSound* levelSound = 0;
    lbl_8026A0A0.GetLevelSound(&levelSound);
    bool ok = levelSound->fn_80065950(m_player, (const char*)m_hash);
    m_primary = primary;
    if (ok) {
        float strength = Min(Fabs(impulse) / 80.0f, 1.0f);
        static bool s_initialised;
        if (!s_initialised) {
            s_initialised = true;
        }
        float db;
        if (0.0f == strength) {
            db = -3.4028235e38f;
        } else {
            float t = 0.5f + strength * 0.5f;
            db = s_dbScale * LogBase(t, s_dbBase);
        }
        if (db < -98.0f) {
            db = -98.0f;
        }
        unsigned int volume = fn_800FB278(127.0f * ((db + 98.0f) / 98.0f));
        m_player->SetVolume(volume);
        m_player->SetPosition(radSoundVector(*(const radSoundVector*)position));
        m_player->Play();
    }
    levelSound->Release();
}

// Only its "Multiplier" string is left (in .data between s_secondaryNames and "CollisionSounds").
// @stripped
float CollisionSoundMultiplier(float (*lookup)(const char* name)) {
    return lookup("Multiplier");
}

// NONMATCHING: the caster temp sits 8 bytes lower in the frame (0x5C vs 0x64); 99.98% ignoring relocs
CollisionSoundPlayer::CollisionSoundPlayer() {
    m_primary = 0;
    m_secondary = 0;
    for (int i = 0; i < kNumSlots; i++) {
        m_slots[i] = 0;
        m_slots[i] = new CollisionSoundSlot;
        if (!lbl_802A8D05) {
            CollisionSoundSlot* slot = m_slots[i];
            LevelSound* levelSound = 0;
            lbl_8026A0A0.GetLevelSound(&levelSound);
            levelSound->CreateSoundPlayer((IRefCount**)&slot->m_player);
            levelSound->Release();
            slot->m_player->SetPositional(true);
            slot->m_player->SetMinMaxDistance(10.0f, 100.0f);
            slot->m_player->fn_800691F4(360.0f, 360.0f);
            slot->m_player->fn_80069310(0.0f);
        }
    }
    m_primary = new tWorldObjectPrimaryCollisionSound("static");
    m_primary->AddRef();
    fn_80150674(p3dInventory(), "CollisionSounds");
    tWorldObjectSecondaryCollisionSound* secondary =
        p3dInventory()->Find<tWorldObjectSecondaryCollisionSound>("secondary");
    if (!secondary) {
        secondary = new tWorldObjectSecondaryCollisionSound("secondary");
        p3dInventory()->Store(secondary);
    }
    if (m_secondary) {
        fn_8015A4C0(m_secondary);
    }
    m_secondary = secondary;
    m_secondary->AddRef();
    fn_80150754(p3dInventory());
}

CollisionSoundPlayer::~CollisionSoundPlayer() {
    for (int i = 0; i < kNumSlots; i++) {
        if (m_slots[i]) {
            delete m_slots[i];
            m_slots[i] = 0;
        }
    }
    if (m_primary) {
        fn_8015A4C0(m_primary);
        m_primary = 0;
    }
    if (m_secondary) {
        fn_8015A4C0(m_secondary);
        m_secondary = 0;
    }
}

void CollisionSoundPlayer::PlayPrimary(unsigned long long uid, float impulse,
                                       const rmt::Vector* position) {
    if (!lbl_802A8D05) {
        m_primary->m_hash = uid;
        Play(m_primary, position, impulse);
    }
}

// NONMATCHING: frame 0x40 vs 0x48 and one mr vs addi in the reuse branch (inline-temp slots); 99.2%
void CollisionSoundPlayer::Play(tWorldObjectCollisionSound* sound, const rmt::Vector* position,
                                float impulse) {
    if (lbl_802A8D05) {
        return;
    }
    if (CanReuse(sound->m_slot, sound->m_hash)) {
        CollisionSoundSlot* last = sound->m_slot;
        last->m_hash = sound->m_hash;
        last->Play(position, true, impulse);
        return;
    }
    int i;
    int freeSlot = -1;
    for (i = 0; i < kNumSlots; i++) {
        if (m_slots[i] && !m_slots[i]->m_player->IsPlaying()) {
            break;
        }
        if (m_slots[i] && !m_slots[i]->m_primary) {
            freeSlot = i;
        }
    }
    if (i == kNumSlots) {
        if (freeSlot != -1) {
            i = freeSlot;
        } else {
            i = 0;
        }
    }
    CollisionSoundSlot* slot = m_slots[i];
    sound->m_slot = slot;
    slot->Play(sound->m_hash, position, true, impulse);
}

// NONMATCHING: frame 0x58 vs 0x60 and one mr vs addi in the reuse branch, like Play; 99.3%
void CollisionSoundPlayer::PlaySecondary(const rmt::Vector* position, float impulse) {
    if (lbl_802A8D05) {
        return;
    }
    if (lbl_80269DA4.m_gameMode == 4) {
        return;
    }
    if (Fabs(impulse) < 5.00001f) {
        return;
    }
    unsigned int choice = (unsigned int)fn_80018A7C() % 3;
    tWorldObjectSecondaryCollisionSound* secondary = m_secondary;
    unsigned int* hash = &secondary->GetHashes()[choice];
    if (CanReuse(secondary->m_slot, *hash)) {
        CollisionSoundSlot* last = secondary->m_slot;
        last->m_hash = *hash;
        last->Play(position, false, impulse);
        return;
    }
    int i;
    int freeSlot = -1;
    unsigned int oldest = fn_80018A7C();
    for (i = 0; i < kNumSlots; i++) {
        if (m_slots[i] && !m_slots[i]->m_player->IsPlaying()) {
            break;
        }
        CollisionSoundSlot* slot = m_slots[i];
        if (slot && !slot->m_primary) {
            freeSlot = i;
        }
        if (slot && slot->m_time < oldest) {
            oldest = slot->m_time;
        }
    }
    if (i == kNumSlots) {
        if (freeSlot != -1) {
            i = freeSlot;
        } else {
            return;
        }
    }
    CollisionSoundSlot* slot = m_slots[i];
    secondary->m_slot = slot;
    slot->Play(*hash, position, false, impulse);
}

tWorldObjectPrimaryCollisionSound::tWorldObjectPrimaryCollisionSound(const char* name)
    : tWorldObjectCollisionSound(name) {
    if (lbl_802A8D05) {
        return;
    }
    const char* fallback = "big";
#ifdef PORT
    // Physics objects with an empty property string (some car parts, a few props) get here with
    // the null of strtok; the GameCube's strcmp read whatever lies at address 0 and went on.
    if (name == 0) {
        name = "";
    }
#endif
    if (strcmp(name, "") == 0 || strcmp(name, "NoData") == 0) {
        name = fallback;
    }
    char buffer[64];
    sprintf(buffer, "%s%s", name, s_playerSuffix);
    m_hash = MakeHash(buffer);
}

void tWorldObjectPrimaryCollisionSound::vf0C() {
    if (lbl_802A8D05) {
        return;
    }
}

// NONMATCHING: frame 0x48 vs 0x58 (0x14 more dead stack below the fabs temp in the target); 99.7%
void tWorldObjectCollisionSound::Play(int player, const rmt::Vector* position, float impulse) {
    if (lbl_802A8D05) {
        return;
    }
    if (Fabs(impulse) < 10.00001f) {
        return;
    }
    if (lbl_80269DA4.m_gameMode == 4) {
        if (player >= 2) {
            return;
        }
        rmt::Vector local;
        lbl_8026AA48[player].m_view->m_camera->WorldToCamera(position, &local);
        lbl_8026A0A0.m_collisionSounds->Play(this, &local, impulse);
    } else {
        lbl_8026A0A0.m_collisionSounds->Play(this, position, impulse);
    }
}

void tWorldObjectPrimaryCollisionSound::vf10() {
    if (lbl_802A8D05) {
        return;
    }
}

void tWorldObjectPrimaryCollisionSound::Reset() {}

tWorldObjectPrimaryCollisionSound::~tWorldObjectPrimaryCollisionSound() {
    Reset();
}

tWorldObjectSecondaryCollisionSound::tWorldObjectSecondaryCollisionSound(const char* name)
    : tWorldObjectCollisionSound(name) {
    for (int i = 0; i < 3; i++) {
        char buffer[64];
        sprintf(buffer, "%s%s", s_secondaryNames[i], s_playerSuffix);
        (&m_hash)[i] = MakeHash(buffer);
    }
}

void tWorldObjectSecondaryCollisionSound::vf0C() {
    if (lbl_802A8D05) {
        return;
    }
}

void tWorldObjectSecondaryCollisionSound::vf10() {}

void tWorldObjectSecondaryCollisionSound::Reset() {
    (&m_hash)[0] = 0;
    (&m_hash)[1] = 0;
    (&m_hash)[2] = 0;
}

tWorldObjectSecondaryCollisionSound::~tWorldObjectSecondaryCollisionSound() {
    Reset();
}

// @rename 0x8006F614 Play__18CollisionSoundSlotFPCQ23rmt6Vectorbf
// @rename 0x8006F7C0 __ct__20CollisionSoundPlayerFv
// @rename 0x8006FA04 __dt__20CollisionSoundPlayerFv
// @rename 0x8006FAD0 PlayPrimary__20CollisionSoundPlayerFUxfPCQ23rmt6Vector
// @rename 0x8006FB0C Play__20CollisionSoundPlayerFP26tWorldObjectCollisionSoundPCQ23rmt6Vectorf
// @rename 0x8006FC60 PlaySecondary__20CollisionSoundPlayerFPCQ23rmt6Vectorf
// @rename 0x8006FF3C vf0C__33tWorldObjectPrimaryCollisionSoundFv
// @rename 0x8006FF48 Play__26tWorldObjectCollisionSoundFiPCQ23rmt6Vectorf
// @rename 0x8007002C vf10__33tWorldObjectPrimaryCollisionSoundFv
// @rename 0x80070038 Reset__33tWorldObjectPrimaryCollisionSoundFv
// @rename 0x8007003C __dt__33tWorldObjectPrimaryCollisionSoundFv
// @rename 0x800700C8 __ct__35tWorldObjectSecondaryCollisionSoundFPCc
// @rename 0x800701C8 vf0C__35tWorldObjectSecondaryCollisionSoundFv
// @rename 0x800701D4 vf10__35tWorldObjectSecondaryCollisionSoundFv
// @rename 0x800701D8 Reset__35tWorldObjectSecondaryCollisionSoundFv
// @rename 0x800701EC __dt__35tWorldObjectSecondaryCollisionSoundFv
// @rename 0x80070278 __sinit_tWorldObjectCollisionSound_cpp
// @rename 0x800702CC __dt__26tWorldObjectCollisionSoundFv
// @rename 0x80070330 Cast__56tSafeEntityCaster<35tWorldObjectSecondaryCollisionSound>FP7tEntity

// (merged from pure3d/tWorldObjectCollisionSound.cpp)
// @rename 0x800702CC __dt__26tWorldObjectCollisionSoundFv
// (merged from pure3d/tSafeEntityCaster_tWorldObjectSecondaryCollisionSound_.cpp)
// @rename 0x80070330 Cast__56tSafeEntityCaster<35tWorldObjectSecondaryCollisionSound>FP7tEntity
