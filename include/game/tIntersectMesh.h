#ifndef GAME_TINTERSECTMESH_H
#define GAME_TINTERSECTMESH_H

// The tIntersectMesh TU (src/game/tIntersectMesh.cpp): .text 0x8005879C-0x80059F20 (__sinit
// 0x80059A2C, then the weak std::map<void*, tIntersectCache::Entry> tail), .data
// 0x8020D110-0x8020D290.
// The ground collision meshes of the world grid ("intersect" chunks 0x1008), the triangle
// queries the cGridManager runs on them, and the per-owner cache of the last triangle hit.

#include "game/DynamicDataObj.h"
#include "game/cGridLoader.h"
#include "msl/map"

// One primitive group of an intersect mesh: a triangle list. size 0x14
struct tIntersectPrimGroup {
    int m_type;               // 0x0 surface type (0-4)
    int m_vertexCount;        // 0x4
    int m_indexCount;         // 0x8
    unsigned short* m_indices; // 0xC
    rmt::Vector* m_vertices;  // 0x10
};

// vtable 0x8020D24C { dtor }, size 0x18
class tIntersectMesh : public tEntity {
public:
    tIntersectMesh() {}
    virtual ~tIntersectMesh();

    int m_count;                   // 0x10
    tIntersectPrimGroup* m_prims;  // 0x14
};

// Chunk handler for chunk 0x1008 (sub-chunks 0x1009 prim group, 0x10005 vertices,
// 0x1000A indices). vtable 0x8020D1E0, size 0x10
class tIntersectMeshLoader : public tChunkHandler {
public:
    tIntersectMeshLoader() {}
    virtual ~tIntersectMeshLoader();
    virtual int Load(tChunkFile* file, tEntityStore* store);
    virtual bool CheckChunkID(unsigned int id);
    virtual tEntity* LoadObject(tChunkFile* file, tEntityStore* store); // 0x14
};

// The last triangle each owner (vehicle, pedestrian...) stood on, so that the next ground query
// can test it first. Lives at cGridManager+0x78 (cGridManager.h still calls it cGroundCache).
// vtable 0x8020D21C { dtor }, size 0x1C
class tIntersectCache {
public:
    struct Entry {
        int m_tri;            // 0x0 first index of the triangle in the prim group
        int m_prim;           // 0x4 prim group index
        unsigned int m_flags; // 0x8 the CellObject flags (0x08000000: m_object is a DynamicDataObj)
        void* m_object;       // 0xC tIntersectMesh or DynamicDataObj
    };

    tIntersectCache(int maxSize);
    virtual ~tIntersectCache();
    bool GetHeight(void* owner, float* height, rmt::Vector* normal, int* surface, float x, float z);
    void Add(void* owner, int tri, int prim, unsigned int flags, void* object);
    void Clear();

    unsigned int m_maxSize;             // 0x4
    unsigned int m_count;               // 0x8
    std::map<void*, Entry> m_entries;   // 0xC
};

#endif
