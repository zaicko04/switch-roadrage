// UNIT-NOTE: the SimpsonGeometry TU is .text 0x8005BAA0-0x8005C68C (ctors 0x801FC400), .data
// 0x8020D4A0-0x8020D658 (tSafeEntityCaster<SimpsonGeometry> / SimpsonGeometryLoader /
// SimpsonGeometry vtables and RTTI). Provisional units: SimpsonGeometry.cpp (this file, up to the
// loader ctor), pure3d/tSimpleChunkHandler.cpp (0x8005BFF8, the weak ~tSimpleChunkHandler this TU
// emits after the loader ctor), SimpsonGeometryLoader.cpp (CreateGeometry, LoadObject, loader
// dtor), unk_8005C594.cpp (__sinit) and pure3d/tSafeEntityCaster_SimpsonGeometry_.cpp
// (0x8005C5D0-0x8005C68C: the weak inline tGeometry virtuals and
// tSafeEntityCaster<SimpsonGeometry>::Cast, all emitted after the __sinit).
#include "game/SimpsonGeometry.h"

// TODO(header): MSL C library
extern "C" unsigned long strlen(const char* str);
extern "C" int strcmp(const char* a, const char* b);
// end TODO(header)

#include "radmath/radmath.hpp"
#include "radmath/geometry.hpp" // rmt::Vector4

// TODO(header): pure3d context / pddi (only the slots used here)
class pddiRenderContext {
public:
    virtual void vf08();
    virtual void vf0C();
    virtual void vf10();
    virtual void vf14();
#ifdef PORT
    virtual void port_dtor_slot_vf14(); // GCC's second destructor slot
#endif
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
    virtual void vf58();
    virtual void vf5C();
    virtual void vf60();
    virtual void vf64();
    virtual void vf68();
    virtual void vf6C();
    virtual void vf70();
    virtual void vf74();
    virtual void vf78();
    virtual void vf7C();
    virtual void vf80();
    virtual void vf84();
    virtual void vf88();
    virtual void vf8C();
    virtual void vf90();
    virtual void vf94();
    virtual void vf98();
    virtual void vf9C();
    virtual void vfA0();
    virtual void vfA4();
    virtual void vfA8();
    virtual void vfAC();
    virtual void vfB0();
    virtual void vfB4();
    virtual void vfB8();
    virtual void vfBC();
    virtual void vfC0();
    virtual void vfC4();
    virtual void vfC8();
    virtual void vfCC();
    virtual void SetStencilMode(int mode); // +0xD0
    virtual int GetStencilMode();          // +0xD4
};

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
    virtual void* Find(tSafeEntityCasterBase* caster, unsigned long long uid); // +0xC

    template <class T>
    T* Find(const char* name) {
        T* found = FindUID<T>(fn_80146F38(name));
        return found;
    }
    template <class T>
    T* FindUID(unsigned long long uid) {
        tSafeEntityCaster<T> caster;
        T* found = (T*)Find(&caster, uid);
        return found;
    }
};

struct tContext {
    tInventory* m_inventory;   // 0x0
    unsigned char m_pad4[0xE8];
    pddiRenderContext* m_pddi; // 0xEC
};
extern "C" tContext** fn_801402F0(); // p3d::context
inline tContext* p3dContext() {
    tContext* context = *fn_801402F0();
    return context;
}
template <class T>
inline T* p3dFind(const char* name) {
    T* found = p3dContext()->m_inventory->Find<T>(name);
    return found;
}
// end TODO(header)

// TODO(header): pure3d chunk file and primitive group loader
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
    virtual unsigned char GetUChar();                            // +0x20
    virtual void vf24();
    virtual long GetLong();                                      // +0x28
    virtual void vf2C();
    virtual void GetData(void* buf, unsigned int count, int size); // +0x30
};

extern "C" bool fn_80142984(tChunkFile* file); // ChunksRemaining
extern "C" void fn_80142A00(tChunkFile* file); // BeginChunk
extern "C" void fn_80142C04(tChunkFile* file); // EndChunk
extern "C" int fn_80142C8C(tChunkFile* file);  // GetCurrentID

class tChunkFile {
public:
#ifdef PORT
    bool ChunksRemaining(); // pure3d/tChunkFile.cpp
    void BeginChunk();
    void EndChunk();
    int GetCurrentID();
#else
    bool ChunksRemaining() { return fn_80142984(this); }
    void BeginChunk() { fn_80142A00(this); }
    void EndChunk() { fn_80142C04(this); }
    int GetCurrentID() { return fn_80142C8C(this); }
#endif
    unsigned char GetUChar() { return m_stream->GetUChar(); }
    long GetLong() { return m_stream->GetLong(); }
    float GetFloat() {
        long value = GetLong();
        return *(float*)&value;
    }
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

class tPrimGroupLoader {
public:
    tPrimGroupLoader();  // 0x80157884
    ~tPrimGroupLoader(); // 0x8015789C
    unsigned char m_pad0[0x1C];
    int m_unk1C;         // 0x1C
};
extern "C" tPrimGroup* fn_8015960C(tPrimGroupLoader* loader, tChunkFile* file, tEntityStore* store);
extern "C" tPrimGroup* fn_801578E8(tPrimGroupLoader* loader, tChunkFile* file, tEntityStore* store);
// end TODO(header)


// @rename 0x80146E40 __ct__7tEntityFv
// @rename 0x80146E88 __dt__7tEntityFv
// @rename 0x8014AED4 __ct__9tGeometryFi
// @rename 0x8014AF94 __dt__9tGeometryFv
// @rename 0x80157884 __ct__16tPrimGroupLoaderFv
// @rename 0x8015789C __dt__16tPrimGroupLoaderFv
// @rename 0x800BD3EC __ct__16CPrimGroupShadowFP10tPrimGroup

// Header-level statics seen in many game TUs (each TU has its own copy).
// TODO(header): unknown 8-byte type whose constructor sets its first word to -1
struct UnkHandle {
    UnkHandle() : m_id(-1) {}
    int m_id;     // 0x0
    int m_unk4;   // 0x4
};
// end TODO(header)
static rmt::Vector s_unkVector0(0.0f, 1.0f, 0.0f);
static UnkHandle s_unkHandle;
static rmt::Vector s_unkVector1(0.0f, 0.0f, 0.0f);
static rmt::Vector s_unkVector2(0.0f, 0.0f, 0.0f);

// 0x8005BAA0
SimpsonGeometry::~SimpsonGeometry() {
    if (m_shadows) {
        for (int i = 0; i < GetNumPrimGroup(); i++) {
            fn_8015A4C0(m_shadows[i]);
        }
        delete[] m_shadows;
    }
}

// 0x8005BB64
void fn_8005BB64(SimpsonGeometry* geometry, CPrimGroupShadow* source) {
    for (int i = 0; i < geometry->GetNumPrimGroup(); i++) {
        fn_800BE074(geometry->m_shadows[i], source);
    }
}

// 0x8005BBE8
void SimpsonGeometry::Display() {
    for (int i = 0; i < m_numPrimGroups; i++) {
        if (m_primGroups[i]) {
            m_primGroups[i]->Display();
        }
    }
}

// Planar projection matrix: projects along `light` onto `plane`.
// 0x8005BC60
extern "C" rmt::Matrix fn_8005BC60(const rmt::Vector& light, const rmt::Vector4& plane) {
    rmt::Matrix m;
    m.Identity();
    float dot = light.x * plane.x + light.y * plane.y + light.z * plane.z;
    m.m[0][0] = dot - plane.x * light.x;
    m.m[1][0] = -(plane.x * light.y);
    m.m[2][0] = -(plane.x * light.z);
    m.m[0][1] = -(plane.y * light.x);
    m.m[1][1] = dot - plane.y * light.y;
    m.m[2][1] = -(plane.y * light.z);
    m.m[0][2] = -(plane.z * light.x);
    m.m[1][2] = -(plane.z * light.y);
    m.m[2][2] = dot - plane.z * light.z;
    m.m[0][3] = -(plane.w * light.x);
    m.m[1][3] = -(plane.w * light.y);
    m.m[2][3] = -(plane.w * light.z);
    return m;
}

inline pddiRenderContext* p3dPddi() {
    tContext* context = p3dContext();
    pddiRenderContext* pddi = context->m_pddi;
    return pddi;
}

// 0x8005BE38
void fn_8005BE38(SimpsonGeometry* geometry) {
    int oldMode = p3dPddi()->GetStencilMode();
    p3dPddi()->SetStencilMode(1);
    for (int i = 0; i < geometry->m_numPrimGroups; i++) {
        fn_800BDAF8(geometry->m_shadows[i]);
        fn_800BDD20(geometry->m_shadows[i]);
        geometry->m_shadows[i]->Display();
    }
    p3dPddi()->SetStencilMode(2);
    for (int j = 0; j < geometry->m_numPrimGroups; j++) {
        fn_800BDD60(geometry->m_shadows[j]);
        geometry->m_shadows[j]->Display();
    }
    p3dPddi()->SetStencilMode(oldMode);
}

// 0x8005BF8C
SimpsonGeometryLoader::SimpsonGeometryLoader() : tSimpleChunkHandler(0x10000) {
    m_unk18 = false;
    m_unk1C = -1;
}

#ifdef PORT
// PORT_WORLD: drop the roadblock prim groups baked into seam terrain tiles (list in world.c).
// This TU only has a stand-in tPrimGroup, so the shader is read at its real offset
// (tPrimGroup::m_shader 0x8, tEntity UID 0x8). The geometry holds the only reference.
static void PortWorldHidePrimGroups(SimpsonGeometry* geometry, const char* name) {
    const char* shader;
    for (int k = 0; (shader = port_world_hidden_shader(name, k)) != 0; k++) {
        unsigned long long uid = fn_80146F38(shader);
        int kept = 0;
        for (int i = 0; i < geometry->m_numPrimGroups; i++) {
            tPrimGroup* group = geometry->m_primGroups[i];
            char* shaderObj = group ? *(char**)((char*)group + 8) : 0;
            if (shaderObj && *(unsigned long long*)(shaderObj + 8) == uid && !geometry->m_shadows) {
                port_log("[world] hide %s / %s\n", name, shader);
                fn_8015A4C0(group);
                continue;
            }
            geometry->m_primGroups[kept++] = group;
        }
        geometry->m_numPrimGroups = kept;
    }
}
#endif

// 0x8005C06C
SimpsonGeometry* SimpsonGeometryLoader::CreateGeometry(int numPrimGroups, bool shadow) {
    return new SimpsonGeometry(numPrimGroups, shadow);
}

// 0x8005C108
// NONMATCHING: the tSafeEntityCaster stack object and the GetFloat temporaries sit 4 bytes lower
// than in the target (one 4-byte inline temporary is placed differently); frame and code match
tEntity* SimpsonGeometryLoader::LoadObject(tChunkFile* file, tEntityStore* store) {
    char name[256];
    file->GetPString(name);
    SimpsonGeometry* found = p3dFind<SimpsonGeometry>(name);
#ifdef PORT
    // PORT_WORLD: every level's horizon panorama loads (tInventory keeps the extra copies for
    // Horizon::Display, which draws the one for the player's location).
    if (found && port_world() && strcmp(name, "horizonShape1") == 0) {
        found = 0;
    }
#endif
    if (found) {
        return found;
    }

    file->GetLong();
    bool shadow = false;
    int numPrimGroups = file->GetLong();
    int suffix = strlen(name) - strlen("_shadow");
    if (suffix >= 0 && strcmp(name + suffix, "_shadow") == 0) {
        shadow = true;
    }

    SimpsonGeometry* geometry = CreateGeometry(numPrimGroups, shadow);
    fn_80146EEC(geometry, name);

    int i = 0;
    while (file->ChunksRemaining()) {
        file->BeginChunk();
        switch (file->GetCurrentID()) {
        case 0x10002: {
            tPrimGroupLoader loader;
            loader.m_unk1C = m_unk1C;
            if (!shadow) {
                geometry->m_primGroups[i] = fn_8015960C(&loader, file, store);
            } else {
                tPrimGroup* primGroup = fn_801578E8(&loader, file, store);
                geometry->m_primGroups[i] = primGroup;
                geometry->m_shadows[i] = new CPrimGroupShadow(primGroup);
                geometry->m_shadows[i]->AddRef();
            }
            geometry->m_primGroups[i]->AddRef();
            i++;
            break;
        }
        case 0x10003: {
            float x0 = file->GetFloat();
            float y0 = file->GetFloat();
            float z0 = file->GetFloat();
            float x1 = file->GetFloat();
            float y1 = file->GetFloat();
            float z1 = file->GetFloat();
            geometry->SetBoundingBox(x0, y0, z0, x1, y1, z1);
            break;
        }
        case 0x10004: {
            float x = file->GetFloat();
            float y = file->GetFloat();
            float z = file->GetFloat();
            float r = file->GetFloat();
            geometry->SetBoundingSphere(x, y, z, r);
            break;
        }
        }
        file->EndChunk();
    }
#ifdef PORT
    PortWorldHidePrimGroups(geometry, name);
#endif
    return geometry;
}

// 0x8005C510
SimpsonGeometryLoader::~SimpsonGeometryLoader() {
}

// (merged from game/SimpsonGeometryLoader.cpp)
// @rename 0x8005C06C CreateGeometry__21SimpsonGeometryLoaderFib
// @rename 0x8005C108 LoadObject__21SimpsonGeometryLoaderFP10tChunkFileP12tEntityStore
// @rename 0x8005C510 __dt__21SimpsonGeometryLoaderFv
// @rename 0x80146E88 __dt__7tEntityFv
// @rename 0x8014AED4 __ct__9tGeometryFi
// @rename 0x80157884 __ct__16tPrimGroupLoaderFv
// @rename 0x8015789C __dt__16tPrimGroupLoaderFv
// @rename 0x800BD3EC __ct__16CPrimGroupShadowFP10tPrimGroup
// (merged from game/unk_8005C594.cpp)
// @rename 0x8005C594 __sinit_SimpsonGeometry_cpp
// @rename 0x8005BFF8 __dt__19tSimpleChunkHandlerFv
// @rename 0x8005C5D0 GetNumPrimGroup__9tGeometryFv
// @rename 0x8005C5D8 GetBoundingBox__9tGeometryFP6tBox3D
// @rename 0x8005C60C GetBoundingSphere__9tGeometryFP7tSphere
// @rename 0x8005C630 GetNumPrimGroupInline__9tGeometryFv
// @rename 0x8005C638 GetPrimGroup__9tGeometryFi
// @rename 0x8005C648 GetUnk38__9tGeometryFv
// @rename 0x8005C650 GetUnk3C__9tGeometryFv
// @rename 0x8005C658 Cast__36tSafeEntityCaster<15SimpsonGeometry>FP7tEntity
// @rename 0x801A1F58 Identity__Q23rmt6MatrixFv
