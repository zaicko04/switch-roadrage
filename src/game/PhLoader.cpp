// UNIT-NOTE: one TU, the physics loader (real name probably PhLoader.cpp): .text 0x8012FD3C-
// 0x80131B9C = this unit plus the provisional units pure3d/tExportInfo.cpp,
// pure3d/tExportInfoLoader.cpp, game/PhOldLoader.cpp (the weak implicit dtors of tExportInfo,
// tExportInfoLoader and PhOldLoader) and pure3d/tSafeEntityCaster_PhObj_.cpp (the four weak
// tSafeEntityCaster<T>::Cast instances); those files #include this one.
// .data 0x8024C100-0x8024C560, .sdata 0x802A4FF0-0x802A50E0 (strings, RTTI), .sdata2
// 0x802AB690-0x802AB6B8. Built with GC/1.2.5n (the physics library range).
// The weak tFile::GetUWord (0x801307E8, tFile vtable slot 0x24) is emitted right after its first
// user, PhLoader::LoadObject.
#define RMT_VECTOR_ASSIGN
#include "game/PhLoader.h"
#include "game/PhMovObj.h"
#include "game/PhUnits.h"
#include "game/PhSphere.h"
#include "game/PhCyl.h"
#include "game/PhOBBox.h"
#include "game/PhWall.h"
#include "game/PhBBox.h"
#include "game/PhPairEl.h"
#include "game/PhOneDOFData.h"
#include "game/PhSTreeObj.h"
#include "pure3d/tExportInfo.h"

extern "C" unsigned long strlen(const char* s);
extern "C" char* strcpy(char* dst, const char* src);
extern "C" int strcmp(const char* a, const char* b);
extern "C" char* fn_80100E74(char* dst, const char* src, unsigned long n); // strncpy

// TODO(header): the physics message stream (game/VoidPList.cpp: 0x8013FE4C returns the stream for
// a level, 0x8013FFB8 is operator<<(const char*), 0x8014000C ends the message; all out of line)
class PhMessage;
extern "C" PhMessage* fn_8013FE4C(int level);
extern "C" PhMessage* fn_8013FFB8(PhMessage* message, const char* text);
extern "C" void fn_8014000C(PhMessage* message, int flags);
enum PhMessageEnd { PhEndl };
class PhMessage {
public:
    PhMessage& operator<<(const char* text) { return *fn_8013FFB8(this, text); }
    void operator<<(PhMessageEnd) { fn_8014000C(this, 0); }
};
inline PhMessage& PhWarning() { return *fn_8013FE4C(0); }
// end TODO(header)

// TODO(header): unknown global flag: load PhGenericObj templates instead of physics objects
extern "C" bool lbl_802A9878;
// end TODO(header)

// TODO(header): PhComposite (the PhComposite TU in game/PhOneDOFData.cpp)
class tCompositeDrawable;
class tInventory;
class PhComposite : public tEntity {
public:
    PhComposite(PhSubSTreeObj* nodes);
    virtual ~PhComposite();
    void fn_8012CBC8(tCompositeDrawable* drawable, tInventory* inventory);

    tCompositeDrawable* m_drawable; // 0x10
    PhSubSTreeObj* m_nodes;         // 0x14
    PhSTreeObj* m_tree;             // 0x18
    unsigned char m_pad1C[0x24];
};
// end TODO(header)

// The name a physics object keeps (24 characters).
inline void PhCopyName(char* dst, const char* src) {
    fn_80100E74(dst, src, 0x17);
    dst[0x17] = 0;
    if (strlen(src) > 0x18) {
        fn_8014000C(fn_8013FFB8(fn_8013FFB8(fn_8013FFB8(fn_8013FFB8(fn_8013FFB8(fn_8013FE4C(0),
                    "Physics Warning : Chopping name: "), src), " to "), dst), "."), 0);
    }
}

// 0x8012FD3C
PhGenericObj::~PhGenericObj() {
    delete m_coll;
}

// NONMATCHING: register allocation only (target: store r31, this r30, obj r29)
// 0x8012FDCC
PhBasicObj* PhGenericObj::CreateObj(tEntityStore* store, int type) {
    PhBasicObj* obj = 0;
    if (type == 7) {
        if (m_dynamic) {
            type = 4;
        } else {
            type = 1;
        }
    }
    switch (type) {
    case 0:
        obj = new PhBasicObj;
        break;
    case 1:
        obj = new PhObj;
        break;
    case 2:
        obj = new PhMovObj;
        break;
    case 3:
        if (m_mass > 0.0f && m_radius > 0.0f) {
            obj = new PhParticle(m_mass, m_radius);
        }
        break;
    case 4:
        if (m_mass > 0.0f && m_radius > 0.0f) {
            obj = new PhRgdBody(m_centre, m_inertia, m_mass, m_radius);
        }
        break;
    case 5:
        if (m_mass > 0.0f && m_radius > 0.0f) {
            obj = new PhLRgdBody(m_centre, m_inertia, m_mass, m_radius);
        }
        break;
    case 6:
        break;
    }
    if (obj) {
        obj->m_uid = m_uid;
        fn_80100E74(obj->m_name, m_name, 0x17);
        obj->m_name[0x17] = 0;
        if (strlen(m_name) > 0x18) {
            PhWarning() << "Physics Warning : Chopping name: " << m_name << " to " << obj->m_name
                        << "." << PhEndl;
        }
        obj->SetCollEl(m_coll->Clone());
        store->Store(obj);
    }
    return obj;
}

// 0x80130024
PhLoader::PhLoader() : tSimpleChunkHandler(0xC111), m_obj(0), m_pairs(0), m_old(false) {}

// 0x801300AC
PhOldLoader::PhOldLoader() : PhLoader(0xC000) {
    m_obj = 0;
    m_pairs = 0;
    m_old = true;
}

// 0x8013013C
PhLoader::~PhLoader() {}

// 0x801301D0
tEntity* PhLoader::Build(tEntityStore* store) {
    if (m_numLinks == 0) {
        if (lbl_802A9878) {
            m_obj = new PhGenericObj;
            m_obj->m_mass = m_mass;
            m_obj->m_radius = m_radius;
            m_obj->m_centre = m_centre;
            m_obj->m_inertia = m_inertia;
            m_obj->m_coll = m_coll;
            fn_80146EEC(m_obj, m_name);
            m_obj->m_dynamic = m_dynamic;
            PhCopyName(m_obj->m_name, m_objName);
            return m_obj;
        }
        PhBasicObj* obj = 0;
        if (!m_dynamic) {
            obj = new PhObj;
        } else if (m_mass > 0.0f && m_radius > 0.0f) {
            obj = new PhRgdBody(m_centre, m_inertia, m_mass, m_radius);
        }
        if (obj) {
            fn_80146EEC(obj, m_name);
            PhCopyName(obj->m_name, m_objName);
            obj->SetCollEl(m_coll);
        }
        return obj;
    }
    if (0.0f == m_mass) {
        PhComposite* composite = new PhComposite(m_links);
        fn_80146EEC(composite, m_name);
        composite->fn_8012CBC8(0, (tInventory*)store);
        PhCopyName(composite->m_tree->m_name, m_objName);
        return composite;
    }
    PhSTreeObj* tree = new PhSTreeObj(m_mass, m_radius, m_links, m_numLinks);
    fn_80146EEC(tree, m_name);
    PhCopyName(tree->m_name, m_objName);
    m_coll = 0;
    if (m_pairs) {
        tree->SetPairs(m_pairs);
    }
    return tree;
}

// NONMATCHING: stack frame 0x28 bytes smaller than the target (code identical otherwise)
// 0x801305DC
tEntity* PhLoader::LoadObject(tChunkFile* file, tEntityStore* store) {
    Reset(store);
    file->GetLong();
    file->GetPString(m_name);
    tInventory* inventory = p3dContext()->m_inventory;
    tEntity* found = FindObject(7, inventory, fn_80146F38(m_name));
    if (found) {
        return found;
    }
    if (m_old) {
        strcpy(m_objName, "NoData");
        m_dynamic = false;
    } else {
        file->GetPString(m_objName);
        m_dynamic = file->GetWord() == 0 ? false : true;
    }
    m_mass = file->GetFloat();
    m_radius = file->GetFloat();
    m_unk224 = file->GetLong();
    m_numLinks = file->GetLong();
    if (m_numLinks > 0) {
        m_links = new PhSubSTreeObj[m_numLinks];
    }
    ReadChunks(file);
    return Build(store);
}

// @rename 0x801307E8 GetUWord__5tFileFv

// 0x80130824
PhBasicObj* PhLoader::FindObject(int type, tEntityStore* store, unsigned long long uid) {
    return PhFindObject(type, store, uid);
}

// 0x80130844
void PhLoader::Reset(tEntityStore* store) {
    if (!PhUnits::s_unitsSet) {
        tExportInfo* info = store->Find<tExportInfo>("Exported From Maya");
        if (info) {
            float length = 1.0f;
            float mass = length;
            float time = length;
            if (strcmp(info->m_units, "Millimeters") == 0) {
                length = 10.0f;
            } else if (strcmp(info->m_units, "Centimeters") == 0) {
                length = 1.0f;
            } else if (strcmp(info->m_units, "Meters") == 0) {
                length = 0.01f;
            } else if (strcmp(info->m_units, "Kilometers") == 0) {
                length = 0.00001f;
            } else if (strcmp(info->m_units, "Inches") == 0) {
                length = 0.3937f;
            } else if (strcmp(info->m_units, "Feet") == 0) {
                length = 0.03281f;
            } else if (strcmp(info->m_units, "Yards") == 0) {
                length = 0.01094f;
            } else if (strcmp(info->m_units, "Miles") == 0) {
                length = 0.0006214f;
            }
            PhUnitsManager units;
            units.SetUnits(length, mass, time);
        }
    }
    m_numLinks = 0;
    m_unk224 = 0;
    m_mass = 0.0f;
    m_radius = 0.0f;
    m_links = 0;
    m_pairs = 0;
    m_obj = 0;
    m_coll = 0;
    m_centre.x = 0.0f;
    m_centre.y = 0.0f;
    m_centre.z = 0.0f;
    m_inertia.Identity();
}

// 0x80130A54
void PhLoader::ReadChunks(tChunkFile* file) {
    int link = 0;
    while (file->ChunksRemaining()) {
        file->BeginChunk();
        switch (file->GetCurrentID()) {
        case 0xC020:
            ReadPair(file);
            break;
        case 0xC010:
            ReadVector(file, &m_centre);
            break;
        case 0xC001:
            ReadSymMat(file, &m_inertia);
            break;
        case 0xC011:
            ReadLink(file, &m_links[link]);
            link++;
            break;
        case 0xC002:
            ReadCollEl(file, &m_coll);
            break;
        }
        file->EndChunk();
    }
}

// 0x80130B64
void PhLoader::ReadCollEl(tChunkFile* file, PhCollEl** out) {
    int group = file->GetLong();
    int numChildren = file->GetLong();
    file->BeginChunk();
    switch (file->GetCurrentID()) {
    case 0xC003: {
        float radius = file->GetFloat();
        rmt::Vector pos;
        ReadVectorChunk(file, &pos);
        *out = new PhSphere(pos, radius);
        break;
    }
    case 0xC004: {
        float radius = file->GetFloat();
        float halfLength = PhAbs(file->GetFloat());
        rmt::Vector pos;
        rmt::Vector axis;
        ReadVectorChunk(file, &pos);
        ReadVectorChunk(file, &axis);
        *out = new PhCyl(pos, axis, halfLength, radius, false);
        break;
    }
    case 0xC005: {
        float ex = file->GetFloat();
        float ey = file->GetFloat();
        float ez = file->GetFloat();
        rmt::Vector pos;
        rmt::Vector ax;
        rmt::Vector ay;
        rmt::Vector az;
        ReadVectorChunk(file, &pos);
        ReadVectorChunk(file, &ax);
        ReadVectorChunk(file, &ay);
        ReadVectorChunk(file, &az);
        *out = new PhOBBox(pos, ex, ey, ez, ax,
                           ay, az);
        break;
    }
    case 0xC006: {
        rmt::Vector pos;
        rmt::Vector normal;
        ReadVectorChunk(file, &pos);
        ReadVectorChunk(file, &normal);
        *out = new PhWall(pos, normal);
        break;
    }
    case 0xC007:
        *out = new PhBBox;
        int unused = file->GetLong(); // read into a named local (its 4-byte slot is in the target)
        break;
    }
    file->EndChunk();
    (*out)->SetGroup(group);
    for (int i = 0; i < numChildren; i++) {
        file->BeginChunk();
        PhCollEl* child;
        ReadCollEl(file, &child);
        file->EndChunk();
        (*out)->AddChild(child);
    }
}

// 0x80130E98
void PhLoader::ReadPair(tChunkFile* file) {
    if (!m_pairs) {
        m_pairs = new PhPairElList(2);
    }
    PhCollEl* a = GetCollEl(file);
    PhCollEl* b = GetCollEl(file);
    m_pairs->Add(new PhPairEl(a, b));
}

// 0x80130F60
PhCollEl* PhLoader::GetCollEl(tChunkFile* file) {
    file->BeginChunk();
    int index = file->GetLong();
    bool child = file->GetWord() == 0 ? false : true;
    file->EndChunk();
    if (child) {
        return m_links[index].GetCollEl()->fn_80128674();
    }
    return m_links[index].GetCollEl();
}

// NONMATCHING: frame size matches but every local (coll included) sits 4 bytes higher here: the target
// has one more 4-byte slot below coll (sp+0x4C); code identical otherwise
// 0x80131024
void PhLoader::ReadLink(tChunkFile* file, PhSubSTreeObj* link) {
    int parent = file->GetLong();
    int unk5C = file->GetLong();
    file->GetWord();
    float mass = file->GetFloat();
    float unk = file->GetFloat();
    float upper = file->GetFloat();
    float lower = file->GetFloat();
    rmt::Vector offset(0.0f, 0.0f, 0.0f);
    PhVector axis;
    int dofType = -1;
    PhSymMat inertia;
    link->m_index = parent;
    link->m_parentIndex = unk5C;
    link->m_mass = mass;
    PhCollEl* coll = 0;
    while (file->ChunksRemaining()) {
        file->BeginChunk();
        switch (file->GetCurrentID()) {
        case 0xC012:
            dofType = file->GetLong();
            if (dofType == 1) {
                ReadVectorChunk(file, (rmt::Vector*)&axis);
            }
            break;
        case 0xC010:
            ReadVector(file, &offset);
            link->m_localCenter = offset;
            link->m_centerDist = link->m_localCenter.Magnitude();
            break;
        case 0xC001:
            ReadSymMat(file, &inertia);
            link->m_inertia = inertia;
            break;
        case 0xC002:
            ReadCollEl(file, &coll);
            link->SetCollEl(coll);
            break;
        }
        file->EndChunk();
    }
    if (dofType == 1 || dofType == 3) {
        PhDOFData* dof = 0;
        if (dofType == 1) {
            dof = new PhOneDOFData(axis);
        } else if (dofType == 3) {
            dof = new PhThreeDOFData;
        }
        dof->SetUpperLimit(upper);
        dof->SetLowerLimit(lower);
        link->SetDOF(dof);
    }
    link->SetUnkAC(unk);
}

// 0x8013135C
void PhLoader::ReadVectorChunk(tChunkFile* file, rmt::Vector* v) {
    file->BeginChunk();
    ReadVector(file, v);
    file->EndChunk();
}

// 0x801313A8
void PhLoader::ReadVector(tChunkFile* file, rmt::Vector* v) {
    v->x = file->GetFloat();
    v->y = file->GetFloat();
    v->z = file->GetFloat();
}

// 0x8013143C
void PhLoader::ReadSymMat(tChunkFile* file, PhSymMat* m) {
    m->m_xx = file->GetFloat();
    m->m_xy = file->GetFloat();
    m->m_xz = file->GetFloat();
    m->m_yy = file->GetFloat();
    m->m_yz = file->GetFloat();
    m->m_zz = file->GetFloat();
}

// 0x80131530
PhBasicObj* PhFindObject(int type, tEntityStore* store, unsigned long long uid) {
    if (type == 7) {
        PhSTreeObj* tree = store->FindUID<PhSTreeObj>(uid);
        if (tree) {
            return tree;
        }
    } else if (type == 6) {
        return store->FindUID<PhSTreeObj>(uid);
    }
    PhGenericObj* generic = store->FindUID<PhGenericObj>(uid);
    if (!generic) {
        return store->FindUID<PhObj>(uid);
    }
    return generic->CreateObj(store, type);
}

// NONMATCHING: the caster temporary sits 0x40 lower than in the target (stack only)
// 0x80131674
tEntity* tExportInfoLoader::LoadObject(tChunkFile* file, tEntityStore* store) {
    char name[128];
    char version[16];
    char unused[128];
    file->GetPString(name);
    tExportInfo* info = new tExportInfo;
    fn_80146EEC(info, name);
    file->BeginChunk();
    file->GetPString(name);
    file->GetPString(version);
    file->EndChunk();
    file->BeginChunk();
    file->GetPString(name);
    file->EndChunk();
    file->BeginChunk();
    file->GetPString(name);
    file->EndChunk();
    file->BeginChunk();
    file->GetPString(name);
    file->GetPString(info->m_units);
    file->EndChunk();
    if (store->Find<tExportInfo>("Exported From Maya")) {
        delete info;
        info = 0;
    }
    return info;
}

// @rename 0x80131940 __dt__11tExportInfoFv
// @rename 0x801319A4 __dt__17tExportInfoLoaderFv
// @rename 0x80131A28 __dt__11PhOldLoaderFv
// @rename 0x80131ACC Cast__25tSafeEntityCaster<5PhObj>FP7tEntity
// @rename 0x80131B00 Cast__33tSafeEntityCaster<12PhGenericObj>FP7tEntity
// @rename 0x80131B34 Cast__31tSafeEntityCaster<10PhSTreeObj>FP7tEntity
// @rename 0x80131B68 Cast__32tSafeEntityCaster<11tExportInfo>FP7tEntity

// (merged from pure3d/tExportInfo.cpp)
// @rename 0x80131940 __dt__11tExportInfoFv
// (merged from pure3d/tExportInfoLoader.cpp)
// @rename 0x801319A4 __dt__17tExportInfoLoaderFv
// (merged from game/PhOldLoader.cpp)
// @rename 0x80131A28 __dt__11PhOldLoaderFv
// (merged from pure3d/tSafeEntityCaster_PhObj_.cpp)
// @rename 0x80131ACC Cast__25tSafeEntityCaster<5PhObj>FP7tEntity
// @rename 0x80131B00 Cast__33tSafeEntityCaster<12PhGenericObj>FP7tEntity
// @rename 0x80131B34 Cast__31tSafeEntityCaster<10PhSTreeObj>FP7tEntity
// @rename 0x80131B68 Cast__32tSafeEntityCaster<11tExportInfo>FP7tEntity
