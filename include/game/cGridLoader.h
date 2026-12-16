#ifndef GAME_CGRIDLOADER_H
#define GAME_CGRIDLOADER_H

// The world grid: cGrid (an nx * nz array of cGridCells over the level's bounding box), the
// chunk handler that loads it (cGridLoader, chunk 0x1000) and the per-cell loader
// (cGridCellLoader, chunk 0x1001) that creates or finds the objects placed in each cell.
#include "game/cGridCell.h"

#include "msl/list"

#include "pure3d/tEntity.h"

// TODO(header): rmt::Vector (radmath)
#include "radmath/radmath.hpp"
// end TODO(header)

#include "pure3d/tChunkHandler.h"

// TODO(header): pure3d tBox3D
#ifndef PURE3D_TBOX3D_GRID_TODO
#define PURE3D_TBOX3D_GRID_TODO
struct tGridBox {
    tGridBox() {}
    tGridBox(const rmt::Vector& l, const rmt::Vector& h) : low(l), high(h) {}
    tGridBox& operator=(const tGridBox& b) {
        low.x = b.low.x;
        low.y = b.low.y;
        low.z = b.low.z;
        high.x = b.high.x;
        high.y = b.high.y;
        high.z = b.high.z;
        return *this;
    }
    rmt::Vector low;  // 0x0
    rmt::Vector high; // 0xC
};
#endif
// end TODO(header)

class cGrid;

// Loads the objects of one grid cell (chunk 0x1001). vtable 0x8020CCBC: { Load, CheckChunkID }
class cGridCellLoader {
public:
    virtual void Load(tChunkFile* file, tEntityStore* store, cGridCell* cell, unsigned int* flags,
                      std::list<tEntity*>* physics, cGrid* grid);
    virtual bool CheckChunkID(unsigned int id);

    unsigned int m_time; // 0x4 load time of the current object (yields to the game loop)
};

// The world grid. vtable 0x8020C8E0, size 0x128
class cGrid : public tEntity {
public:
    cGrid(int numX, int numZ, tGridBox box);
    virtual ~cGrid();
    void GetCellCentre(int i, int j, float* x, float* z);
    void ForEach(float x, float z, unsigned int mask, cGridCellCallback callback, void* context);
    void ForEach(float x, float z, float radius, unsigned int mask, cGridCellCallback callback,
                 void* context);
    void ComputeFrustum();
    bool GetVisibleRange(int* i0, int* i1, int* j0, int* j1);
    void ForEachVisible(int unused, unsigned int mask, cGridCellCallback callback, void* context);
    tGridBox GetBounds(const rmt::Vector* points, int count);
    bool GetCell(float x, float z, int* i, int* j);
    CellObject* Add(void* object, unsigned int flags, const rmt::Vector* pos);
    bool Add(CellObject* object, unsigned int flags, const rmt::Vector* pos);

    float m_farPlane;          // 0x10
    int m_numX;                // 0x14
    int m_numZ;                // 0x18
    cGridCell* m_cells;        // 0x1C
    unsigned int m_flags;      // 0x20 union of the flags of all cells
    float m_sizeX;             // 0x24
    float m_sizeZ;             // 0x28
    float m_cellSizeX;         // 0x2C
    float m_cellSizeZ;         // 0x30
    tGridBox m_box;            // 0x34
    int m_world;               // 0x4C 0 ever, 1 moes, 2 dam, 3 powerplant, 4 downtown, 5 mountain
    rmt::Vector m_frustum[8];  // 0x50 view-space frustum corners (near, far)
    rmt::Vector m_world8[8];   // 0xB0 the corners in world space
    int m_frame;               // 0x110
    bool m_frustumValid;       // 0x114
    bool m_visible;            // 0x115
    int m_i0;                  // 0x118
    int m_i1;                  // 0x11C
    int m_j0;                  // 0x120
    int m_j1;                  // 0x124
};

// Chunk handler for the world grid (chunk 0x1000). vtable 0x8020C8A0, size 0x1C
class cGridLoader : public tChunkHandler {
public:
    cGridLoader();
    virtual ~cGridLoader();
    virtual int Load(tChunkFile* file, tEntityStore* store);
    virtual bool CheckChunkID(unsigned int id);
    virtual cGrid* LoadObject(tChunkFile* file, tEntityStore* store);

    std::list<tEntity*> m_physics; // 0x10 physics objects to register in the "Level" section
};

#endif
