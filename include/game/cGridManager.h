#ifndef GAME_CGRIDMANAGER_H
#define GAME_CGRIDMANAGER_H

#include "game/Task.h"
#include "game/cRenderEngine.h"
#include "game/cGridLoader.h"

#include "msl/list"

namespace Scrooby {
class Drawable;
}
class cViewDisplay;

// The pointer list instance used for the grid and renderable lists: the target calls the same
// weak std::list functions as CGuiScreenCredits (ctor 0x80039838, insert 0x8003976C, clear
// 0x800396F4), so the element type must be the same pointer type there.
typedef std::list<Scrooby::Drawable*> cGridPtrList;

// TODO(header): the ground-height cache at cGridManager+0x78 (implemented in the cGridLoader TU)
struct cGroundCache;
extern "C" void fn_8005960C(cGroundCache* cache); // clear
struct cGroundCache {
    cGroundCache(int size); // 0x8005927C
    ~cGroundCache();        // 0x800592D8
    void Clear() { fn_8005960C(this); }
    unsigned char m_pad0[0x1C];
};
extern "C" bool fn_8005935C(cGroundCache* cache, void* owner, float* height, rmt::Vector* normal,
                            int* surface, float x, float z);                        // lookup
extern "C" void fn_8005952C(cGroundCache* cache, void* owner, int a, int b, int c, int d); // add
// end TODO(header)

// Owns the world grids found in the "Grids" inventory section when the game enters a render
// state, creates the cGridRenderables drawn by each player view and answers ground-height and
// world queries on the grids. The global instance is lbl_8026A92C (a simulation FlowClient).
// vtable 0x8020D6A0. size 0x94
class cGridManager : public Task {
public:
    cGridManager();
    virtual ~cGridManager();
    void fn_8005C7FC();
    virtual void OnUpdate(FlowServer* server, int id, unsigned int x, unsigned int y,
                          unsigned int mask, int userData);
    virtual void OnUpdate2(FlowServer* server, int id, unsigned int x, unsigned int y,
                           unsigned int a, unsigned int b, int userData) {}
    virtual void OnEnter(FlowServer* server, int id, unsigned int oldState, unsigned int newState,
                         int userData);
    virtual bool OnInput(FlowServer* server, int id, unsigned int oldState, unsigned int newState,
                         int userData);
    virtual void OnLeave(FlowServer* server, int id, unsigned int oldState, unsigned int newState,
                         int userData);
    void CreateRenderables();
    void DestroyRenderables();
    bool GetHeight(void* owner, float* height, rmt::Vector* normal, int* surface, float x,
                   float z);
    void ForEach(unsigned int mask, cGridCellCallback callback, void* context, bool sameWorld,
                 int world, float x, float z, float radius);
    CellObject* Add(void* object, unsigned int flags, rmt::Vector* pos);
    void Add(CellObject* object, rmt::Vector* pos);
    void Remove(CellObject* object);
    bool GetWorld(int* world, float x, float z);
    int GetWorld(float x, float z);

    // 0x0 Task vptr
    bool m_found;                // 0x4 set by the query callbacks
    float m_x;                   // 0x8 query position
    float m_z;                   // 0xC
    float m_height;              // 0x10 query result
    rmt::Vector m_normal;        // 0x14
    int m_surface;               // 0x20
    unsigned char m_pad24[0x4];
    cGrid* m_grid;               // 0x28 grid being queried
    int m_unk2C;                 // 0x2C
    int m_unk30;                 // 0x30
    int m_unk34;                 // 0x34
    int m_unk38;                 // 0x38
    cGridPtrList m_grids;        // 0x3C cGrid*
    cGridPtrList m_renderables;  // 0x48 cGridRenderable*
    cViewDisplay* m_views[2];    // 0x54 per player
    std::list<int> m_ids[2];     // 0x5C per player: ids of the renderables in the view
    unsigned char m_pad74[0x4];
    cGroundCache m_cache;        // 0x78
};

#endif
