// The tIntersectMesh TU: .text 0x8005879C-0x80059F20 (__sinit 0x80059A2C, then the weak
// std::map<void*, tIntersectCache::Entry> functions 0x80059A68-0x80059F20), .data
// 0x8020D110-0x8020D290 (tSafeEntityCaster<tIntersectMesh> strings/vtable copy, the loader,
// tIntersectCache and tIntersectMesh RTTI/vtables, the tree error strings).
// tSafeEntityCaster<tIntersectMesh>::Cast and the rmt::Vector ctor are the weak copies kept from
// the cGridLoader TU (vtable lbl_8020C9EC).
#define PURE3D_SAFECASTER_CTOR_OUTOFLINE
#define PURE3D_P3DCONTEXT_GAME_FORM
#include "game/tIntersectMesh.h"
#include "pure3d/tChunkFile.h"
#include "pure3d/tEntityStore.h"
#include "game/cGridManager.h"

// TODO(header): rmt vector helpers (radmath)
extern "C" rmt::Vector* fn_801A3E28(rmt::Vector* self, const rmt::Vector* v); // CrossProduct(v), returns this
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

extern "C" bool fn_80059068(int count, rmt::Vector* poly, rmt::Vector* point);
extern "C" float fn_80059148(rmt::Vector a, rmt::Vector b, rmt::Vector c, float x, float z);

// 0x8005879C
tIntersectMesh::~tIntersectMesh() {
    for (int i = 0; i < m_count; i++) {
        delete[] m_prims[i].m_indices;
        delete[] m_prims[i].m_vertices;
    }
    delete[] m_prims;
}

// NONMATCHING: target frame is 0x10 bigger (one more stack temp) and allocates r26-r31 differently
// 0x8005885C
// cGridManager ground-height query callback (ForEach over the cells around (m_x, m_z)).
extern "C" void fn_8005885C(void* context, CellObject* object) {
    cGridManager* mgr = (cGridManager*)context;
    tIntersectMesh* mesh;
    if (object->m_flags & 0x08000000) {
        DynamicDataObj* data = (DynamicDataObj*)object->m_object;
        if (data->GetState() != DynamicDataObj::LOADED) {
            return;
        }
        mesh = (tIntersectMesh*)data->m_object;
    } else {
        mesh = (tIntersectMesh*)object->m_object;
    }
    if (mgr->m_found) {
        return;
    }
    float x = mgr->m_x;
    float z = mgr->m_z;
    rmt::Vector point(x, 0.0f, z);
    int numPrims = mesh->m_count;
    for (int i = 0; i < numPrims; i++) {
        tIntersectPrimGroup* prim = &mesh->m_prims[i];
        int count = prim->m_indexCount;
        unsigned short* idx = prim->m_indices;
        for (int j = 0; j < count; idx += 3, j += 3) {
            rmt::Vector tri[3];
            rmt::Vector unused;
            rmt::Vector* verts = prim->m_vertices;
            rmt::Vector* p = &verts[idx[0]];
            tri[0].x = p->x;
            tri[0].y = p->y;
            tri[0].z = p->z;
            p = &verts[idx[1]];
            tri[1].x = p->x;
            tri[1].y = p->y;
            tri[1].z = p->z;
            p = &verts[idx[2]];
            tri[2].x = p->x;
            tri[2].y = p->y;
            tri[2].z = p->z;
            if (x < tri[0].x && x < tri[1].x && x < tri[2].x) {
                continue;
            }
            if (x > tri[0].x && x > tri[1].x && x > tri[2].x) {
                continue;
            }
            if (z < tri[0].z && z < tri[1].z && z < tri[2].z) {
                continue;
            }
            if (z > tri[0].z && z > tri[1].z && z > tri[2].z) {
                continue;
            }
            if (fn_80059068(3, tri, &point)) {
                mgr->m_height = fn_80059148(tri[0], tri[1], tri[2], x, z);
                rmt::Vector e1;
                rmt::Vector e2;
                e1.x = tri[1].x - tri[0].x;
                e1.y = tri[1].y - tri[0].y;
                e1.z = tri[1].z - tri[0].z;
                e2.x = tri[2].x - tri[0].x;
                e2.y = tri[2].y - tri[0].y;
                e2.z = tri[2].z - tri[0].z;
                mgr->m_normal.CrossProduct(e1, e2);
                mgr->m_normal.Normalize();
                mgr->m_surface = prim->m_type;
                mgr->m_unk2C = j;
                mgr->m_unk30 = i;
                mgr->m_unk34 = object->m_flags;
                mgr->m_unk38 = (int)object->m_object;
                mgr->m_found = true;
                return;
            }
        }
    }
}

// 0x80058B40
extern "C" bool fn_80058B40(int tri, tIntersectPrimGroup* prim, float* height, rmt::Vector* normal,
                            int* surface, float x, float z) {
    rmt::Vector v[3];
    rmt::Vector* verts = prim->m_vertices;
    unsigned short* indices = prim->m_indices;
    rmt::Vector point(x, 0.0f, z);
    rmt::Vector* p = &verts[indices[tri]];
    v[0].x = p->x;
    v[0].y = p->y;
    v[0].z = p->z;
    p = &verts[indices[tri + 1]];
    v[1].x = p->x;
    v[1].y = p->y;
    v[1].z = p->z;
    p = &verts[indices[tri + 2]];
    v[2].x = p->x;
    v[2].y = p->y;
    v[2].z = p->z;
    if (x < v[0].x && x < v[1].x && x < v[2].x) {
        return false;
    }
    if (x > v[0].x && x > v[1].x && x > v[2].x) {
        return false;
    }
    if (z < v[0].z && z < v[1].z && z < v[2].z) {
        return false;
    }
    if (z > v[0].z && z > v[1].z && z > v[2].z) {
        return false;
    }
    if (fn_80059068(3, v, &point)) {
        *height = fn_80059148(v[0], v[1], v[2], x, z);
        rmt::Vector e1;
        rmt::Vector e2;
        e1.x = v[1].x - v[0].x;
        e1.y = v[1].y - v[0].y;
        e1.z = v[1].z - v[0].z;
        e2.x = v[2].x - v[0].x;
        e2.y = v[2].y - v[0].y;
        e2.z = v[2].z - v[0].z;
        normal->CrossProduct(e1, e2);
        normal->Normalize();
        if (surface) {
            *surface = prim->m_type;
        }
        return true;
    }
    return false;
}

// 0x80058DDC
extern "C" bool fn_80058DDC(tIntersectPrimGroup* prim, float* height, rmt::Vector* normal, int* surface,
                            int* triOut, float x, float z) {
    int count = prim->m_indexCount;
    for (int i = 0; i < count; i += 3) {
        if (fn_80058B40(i, prim, height, normal, surface, x, z)) {
            *triOut = i;
            return true;
        }
    }
    return false;
}

// NONMATCHING: same as fn_8005885C, frame 0x10 short and register allocation differs
// 0x80058E7C
// cGridManager world query callback: is (m_x, m_z) over any triangle of the object's mesh?
extern "C" void fn_80058E7C(void* context, CellObject* object) {
    cGridManager* mgr = (cGridManager*)context;
    tIntersectMesh* mesh;
    if (object->m_flags & 0x08000000) {
        DynamicDataObj* data = (DynamicDataObj*)object->m_object;
        if (data->GetState() != DynamicDataObj::LOADED) {
            return;
        }
        mesh = (tIntersectMesh*)data->m_object;
    } else {
        mesh = (tIntersectMesh*)object->m_object;
    }
    if (mgr->m_found) {
        return;
    }
    float x = mgr->m_x;
    float z = mgr->m_z;
    rmt::Vector point(x, 0.0f, z);
    int numPrims = mesh->m_count;
    for (int i = 0; i < numPrims; i++) {
        tIntersectPrimGroup* prim = &mesh->m_prims[i];
        int count = prim->m_indexCount;
        unsigned short* idx = prim->m_indices;
        for (int j = 0; j < count; j += 3, idx += 3) {
            rmt::Vector tri[3];
            rmt::Vector* verts = prim->m_vertices;
            rmt::Vector* p = &verts[idx[0]];
            tri[0].x = p->x;
            tri[0].y = p->y;
            tri[0].z = p->z;
            p = &verts[idx[1]];
            tri[1].x = p->x;
            tri[1].y = p->y;
            tri[1].z = p->z;
            p = &verts[idx[2]];
            tri[2].x = p->x;
            tri[2].y = p->y;
            tri[2].z = p->z;
            if (x < tri[0].x && x < tri[1].x && x < tri[2].x) {
                continue;
            }
            if (x > tri[0].x && x > tri[1].x && x > tri[2].x) {
                continue;
            }
            if (z < tri[0].z && z < tri[1].z && z < tri[2].z) {
                continue;
            }
            if (z > tri[0].z && z > tri[1].z && z > tri[2].z) {
                continue;
            }
            if (fn_80059068(3, tri, &point)) {
                mgr->m_found = true;
                return;
            }
        }
    }
}

// 0x80059068
// Point-in-polygon test in the xz plane (crossing count).
extern "C" bool fn_80059068(int count, rmt::Vector* poly, rmt::Vector* point) {
    bool inside = false;
    for (int i = 0, j = count - 1; i < count; j = i++) {
        if ((poly[i].z <= point->z && point->z < poly[j].z &&
             (point->x - poly[i].x) * (poly[j].z - poly[i].z) <
                 (point->z - poly[i].z) * (poly[j].x - poly[i].x)) ||
            (poly[j].z <= point->z && point->z < poly[i].z &&
             (point->x - poly[i].x) * (poly[j].z - poly[i].z) >
                 (point->z - poly[i].z) * (poly[j].x - poly[i].x))) {
            inside = !inside;
        }
    }
    return inside;
}

// NONMATCHING: frame only, target reserves 0x58 more bytes of unused inline temporaries
// 0x80059148
// Height at (x, z) of the plane through a, b, c.
extern "C" float fn_80059148(rmt::Vector a, rmt::Vector b, rmt::Vector c, float x, float z) {
    b.x -= a.x;
    b.y -= a.y;
    b.z -= a.z;
    rmt::Vector e1 = b;
    c.x -= a.x;
    c.y -= a.y;
    c.z -= a.z;
    rmt::Vector e2 = c;
    float scale = 1.0f / (e1.x * e2.z + e1.z * -e2.x);
    rmt::Vector p(x - a.x, -a.y, z - a.z);
    rmt::Vector* n = fn_801A3E28(&p, &e1);
    return scale * (e2.x * n->x + e2.y * n->y + e2.z * n->z);
}

// Inlined into tIntersectCache::GetHeight: find the triangle under (x, z) in any prim group.
static inline bool MeshHit(tIntersectMesh* mesh, float* height, rmt::Vector* normal, int* surface,
                           int* triOut, int* primOut, float x, float z) {
    int count = mesh->m_count;
    for (int k = 0; k < count; k++) {
        tIntersectPrimGroup* prim = &mesh->m_prims[k];
        if (fn_80058DDC(prim, height, normal, surface, triOut, x, z)) {
            *primOut = k;
            return true;
        }
    }
    return false;
}

// 0x8005927C
tIntersectCache::tIntersectCache(int maxSize) : m_maxSize(maxSize), m_count(0) {}

// 0x800592D8
tIntersectCache::~tIntersectCache() {
    Clear();
}

// NONMATCHING: frame 0x20 short (code otherwise identical; missing inline temp slots around the find() temporaries)
// 0x8005935C
bool tIntersectCache::GetHeight(void* owner, float* height, rmt::Vector* normal, int* surface, float x,
                                float z) {
    std::map<void*, Entry>::iterator it = m_entries.find(owner);
    if (it != m_entries.end()) {
        tIntersectMesh* mesh;
        Entry* entry = &(*it).second;
        if (entry->m_flags & 0x08000000) {
            DynamicDataObj* data = (DynamicDataObj*)entry->m_object;
            if (data->GetState() != DynamicDataObj::LOADED) {
                return false;
            }
            mesh = (tIntersectMesh*)data->m_object;
        } else {
            mesh = (tIntersectMesh*)entry->m_object;
        }
        tIntersectPrimGroup* prim = &mesh->m_prims[entry->m_prim];
        if (fn_80058B40(entry->m_tri, prim, height, normal, surface, x, z)) {
            return true;
        }
        if (fn_80058DDC(prim, height, normal, surface, &entry->m_tri, x, z)) {
            return true;
        }
        if (MeshHit(mesh, height, normal, surface, &entry->m_tri, &entry->m_prim, x, z)) {
            return true;
        }
        return false;
    }
    return false;
}

// 0x8005952C
void tIntersectCache::Add(void* owner, int tri, int prim, unsigned int flags, void* object) {
    Entry entry;
    entry.m_tri = tri;
    entry.m_prim = prim;
    entry.m_flags = flags;
    entry.m_object = object;
    std::map<void*, Entry>::iterator it = m_entries.find(owner);
    if (it == m_entries.end()) {
        if (m_count > m_maxSize) {
            return;
        }
        m_count++;
    }
    m_entries[owner] = entry;
}

// 0x8005960C
void tIntersectCache::Clear() {
    m_entries.tree_.clear();
    m_count = 0;
}

// 0x80059644
bool tIntersectMeshLoader::CheckChunkID(unsigned int id) {
    return id == 0x1008;
}

// 0x80059654
int tIntersectMeshLoader::Load(tChunkFile* file, tEntityStore* store) {
    tEntity* entity = LoadObject(file, store);
    if (entity == 0) {
        return 1;
    }
    store->Store(entity);
    return 0;
}

inline tInventory* p3dInventory() {
    tInventory* inventory = p3dContext()->m_inventory;
    return inventory;
}
template <class T>
inline T* p3dFind(const char* name) {
    return p3dInventory()->tEntityStore::Find<T>(name);
}
// 0x800596B4
tEntity* tIntersectMeshLoader::LoadObject(tChunkFile* file, tEntityStore* store) {
    char name[256];
    file->GetString(name);
    tIntersectMesh* found = p3dFind<tIntersectMesh>(name);
    if (found) {
        return found;
    }
    tIntersectMesh* mesh = new tIntersectMesh;
    mesh->SetName(name);
    int numPrims = file->GetLong();
    mesh->m_count = numPrims;
    tIntersectPrimGroup* prims = new tIntersectPrimGroup[numPrims];
    mesh->m_prims = prims;
    tIntersectPrimGroup* prim = prims - 1;
    while (file->ChunksRemaining()) {
        switch (file->BeginChunk()) {
        case 0x1009:
            prim++;
            switch (file->GetLong()) {
            case 0:
                prim->m_type = 0;
                break;
            case 1:
                prim->m_type = 1;
                break;
            case 2:
                prim->m_type = 2;
                break;
            case 3:
                prim->m_type = 3;
                break;
            default:
                prim->m_type = 4;
                break;
            }
            while (file->ChunksRemaining()) {
                switch (file->BeginChunk()) {
                case 0x1000A: {
                    int count = file->GetLong();
                    unsigned short* indices = new unsigned short[count];
                    for (int i = 0; i < count; i++) {
                        indices[i] = file->GetLong();
                    }
                    prim->m_indices = indices;
                    prim->m_indexCount = count;
                    break;
                }
                case 0x10005: {
                    int count = file->GetLong();
                    rmt::Vector* vertices = new rmt::Vector[count];
                    for (int i = 0; i < count; i++) {
                        file->GetData(&vertices[i], 3, 4);
                    }
                    prim->m_vertices = vertices;
                    prim->m_vertexCount = count;
                    break;
                }
                }
                file->EndChunk();
            }
            break;
        }
        file->EndChunk();
    }
    return mesh;
}

// 0x800599B8
tIntersectMeshLoader::~tIntersectMeshLoader() {}

// 0x80059A2C
// (__sinit_tIntersectMesh_cpp: the header statics above)

// @rename 0x80059A2C __sinit_tIntersectMesh_cpp

// Weak std::map<void*, tIntersectCache::Entry> instances:
// @rename 0x80059A68 destroy__Q23std124__tree<Q23std35pair<CPv,Q215tIntersectCache5Entry>,Q33std49map<Pv,Q215tIntersectCache5Entry,Q23std8less<Pv>>13value_compare>FPQ33std124__tree<Q23std35pair<CPv,Q215tIntersectCache5Entry>,Q33std49map<Pv,Q215tIntersectCache5Entry,Q23std8less<Pv>>13value_compare>4node
// NONMATCHING (weak msl/tree instances, shared header): find frame 0x10 short; clear does not
// inline destroy (CW compiles clear before destroy here, target order is destroy, find, clear);
// insert swaps r8/r9; create_node frame 8 short.
// @rename 0x80059BCC find<Q33std49map<Pv,Q215tIntersectCache5Entry,Q23std8less<Pv>>10key_holder>__Q23std124__tree<Q23std35pair<CPv,Q215tIntersectCache5Entry>,Q33std49map<Pv,Q215tIntersectCache5Entry,Q23std8less<Pv>>13value_compare>FRCQ33std49map<Pv,Q215tIntersectCache5Entry,Q23std8less<Pv>>10key_holder
// @rename 0x80059C40 clear__Q23std124__tree<Q23std35pair<CPv,Q215tIntersectCache5Entry>,Q33std49map<Pv,Q215tIntersectCache5Entry,Q23std8less<Pv>>13value_compare>Fv
// @rename 0x80059D18 insert__Q23std124__tree<Q23std35pair<CPv,Q215tIntersectCache5Entry>,Q33std49map<Pv,Q215tIntersectCache5Entry,Q23std8less<Pv>>13value_compare>FRCQ23std35pair<CPv,Q215tIntersectCache5Entry>
// @rename 0x80059DD4 __ct__Q23std124__tree<Q23std35pair<CPv,Q215tIntersectCache5Entry>,Q33std49map<Pv,Q215tIntersectCache5Entry,Q23std8less<Pv>>13value_compare>FRCQ33std49map<Pv,Q215tIntersectCache5Entry,Q23std8less<Pv>>13value_compareRCQ23std16__tree_allocator
// @rename 0x80059DFC create_node__Q23std124__tree<Q23std35pair<CPv,Q215tIntersectCache5Entry>,Q33std49map<Pv,Q215tIntersectCache5Entry,Q23std8less<Pv>>13value_compare>FPQ23std16__tree_node_basebbRCQ23std35pair<CPv,Q215tIntersectCache5Entry>
