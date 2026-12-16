#ifndef GAME_TRAFFICMANAGER_H
#define GAME_TRAFFICMANAGER_H

// The TrafficManager TU: .text 0x80093368-0x800950CC (__sinit 0x80094F9C, weak tail
// 0x80095084-0x800950CC = provisional unit game/TrafficManager_2.cpp), .data 0x802133F0-0x802136F0
// (__vt__14TrafficManager 0x802136B4), .sdata 0x802A2E18-0x802A2EE4, .sbss 0x802A9210-0x802A9220,
// .bss 0x8027C2A0 (the header statics).
// Owns the pool of traffic cars and their models: creates them when the game enters a render
// state, spawns free cars on the lane spawn points around each player, and tears everything down
// when the state is left. The global instance is lbl_8026ABF0 (a simulation FlowClient).

#include "game/Traffic.h"
#include "game/EventListener.h"

class FlowServer;

#include "game/Task.h"

// TODO(header): pure3d drawable (only the type is needed here)
class tDrawable;
// end TODO(header)

class tCamera;
class CellObject;
class DrawTraffic;
class TrafficSpawnPoint;

// Spawn mix of the traffic: percentages of the three model groups and the follow / speed
// parameters. Five presets in .data 0x802133F0 (the last is the default).
struct TrafficSettings {
    int m_cars;            // 0x0 weight of the car group
    int m_vans;            // 0x4 weight of the van group
    int m_trucks;          // 0x8 weight of the truck group
    int m_unkC;            // 0xC
    float m_followDist;    // 0x10
    float m_unk14;         // 0x14
    float m_unk18;         // 0x18
    float m_unk1C;         // 0x1C
};

// A traffic model type: how many instances to create and the model name.
struct TrafficType {
    int m_count;           // 0x0
    const char* m_name;    // 0x4
};

// One loaded traffic car model (drawable, shadow and physics object), lent to one Traffic car at
// a time. size 0x14
class TrafficModel {
public:
    TrafficModel() : m_drawable(0), m_phys(0), m_used(false), m_unk10(0.0f) {}
    ~TrafficModel();
    void Attach(Traffic* traffic);
    void Detach(Traffic* traffic);
    void Load(const char* name);

    tDrawable* m_drawable;  // 0x0
    tDrawable* m_shadow;    // 0x4
    PhObj* m_phys;          // 0x8
    bool m_used;            // 0xC
    float m_unk10;          // 0x10
};

// vtable 0x802136B4 (EventListener part 0x802136D8), size 0x124
class TrafficManager : public Task, public EventListener {
public:
    TrafficManager();
    virtual ~TrafficManager();
    void SetSettings(TrafficSettings* settings);
    virtual void HandleEvent(int id, void* data, unsigned int userData);
    void Init();
    void fn_80093804();
    virtual void OnUpdate(FlowServer* server, int id, unsigned int elapsed, unsigned int run,
                          unsigned int mask, int userData);
    virtual void OnUpdate2(FlowServer* server, int id, unsigned int elapsed, unsigned int run,
                           unsigned int a, unsigned int b, int userData);
    void Release(Traffic* traffic);
    void AddFree(Traffic* traffic);
    Traffic* PopFree();
    virtual void OnEnter(FlowServer* server, int id, unsigned int oldState, unsigned int newState,
                         int userData);
    void CreateModels();
    void DestroyModels();
    virtual void OnLeave(FlowServer* server, int id, unsigned int oldState, unsigned int newState,
                         int userData);
    void DeleteTraffic();
    void Populate();
    void SpawnAround(rmt::Vector* pos, rmt::Vector* center, float radius);
    static void SpawnCallback(void* context, CellObject* cell);
    bool CanSpawn(TrafficSpawnPoint* point);
    bool Spawn(Traffic* traffic, TrafficSpawnPoint* point);
    bool AssignModel(Traffic* traffic);
    TrafficModel* FindFree(int count, TrafficModel** models);

    virtual bool OnInput(FlowServer* server, int id, unsigned int oldState, unsigned int newState,
                         int userData) {
        return true;
    }
    virtual const char* GetName() { return "TrafficManager"; }

    inline void UpdatePlayers();

    // 0x0 Task vptr, 0x4 EventListener
    unsigned int m_elapsed;           // 0xC time since the last lane update
    unsigned int m_timer;             // 0x10 time since the last Populate
    Traffic* m_free;                  // 0x14 list of the parked cars (through Traffic+0x178/0x17C)
    int m_count;                      // 0x18 active (registered) traffic cars
    rmt::Vector m_positions[2];       // 0x1C per player: car position
    rmt::Vector m_velocities[2];      // 0x34 per player: car velocity
    tCamera* m_cameras[2];            // 0x4C per player
    rmt::Vector m_cameraPositions[2]; // 0x54 per player
    rmt::Matrix m_transforms[2];      // 0x6C per player: car transform
    int m_numPlayers;                 // 0xEC
    int m_player;                     // 0xF0 player being populated
    unsigned char m_padF4[0x4];
    DrawTraffic* m_drawTraffic;       // 0xF8
    unsigned int m_viewIds[2];        // 0xFC per player
    TrafficModel**** m_unk104;        // 0x104
    TrafficModel*** m_cars;           // 0x108 [7][count]
    TrafficModel**** m_unk10C;        // 0x10C
    TrafficModel*** m_vans;           // 0x110 [3][count]
    TrafficModel**** m_unk114;        // 0x114
    TrafficModel*** m_trucks;         // 0x118 [1][count]
    TrafficSettings* m_settings;      // 0x11C
    int m_spawned;                    // 0x120 cars spawned since the last Populate
};

extern "C" TrafficManager lbl_8026ABF0;

#endif
