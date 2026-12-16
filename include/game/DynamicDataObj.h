#ifndef GAME_DYNAMICDATAOBJ_H
#define GAME_DYNAMICDATAOBJ_H

// The DynamicDataObj TU (src/game/DynamicDataObj.cpp): objects placed in the world grid whose
// data (an inventory section named by lbl_8027CDD0[m_dataUID], loaded from "<name>.p3d") is
// streamed in and out by the DataLoadManager as the player moves.

#include "game/tWorldObject.h"
#include "msl/map"
#include "msl/string"

class CellObject;

// The section names of the dynamic data, by data UID (std::map<u64, std::string>, defined in
// the DynamicDataObj TU; cGridLoader fills it).
extern std::map<unsigned long long, std::string> lbl_8027CDD0;

// vtable 0x802177A4 { dtor, IsDisplayed, Load (pure), Unload (pure) }, size 0x38
class DynamicDataObj : public tEntity {
public:
    enum State {
        LOADED = 0,
        LOADING = 1,
        UNLOADED = 2
    };

    DynamicDataObj() : m_dataUID(0), m_object(0), m_distance(0.0f), m_flags(0), m_unk30(0), m_unk34(0) {
        m_pos.x = 0.0f;
        m_pos.y = 0.0f;
        m_pos.z = 0.0f;
        m_flags |= 2;
    }
    virtual ~DynamicDataObj();
    // Inline: DataLoadManager's TU emits the weak copy (0x800C23D0).
    virtual int IsDisplayed() { return m_flags & 0x10; }
    virtual void Load() = 0;
    virtual void Unload() = 0;

    void SetCandidate(bool set);
    int GetState();
    void SetState(int state);

    void GetPosition(rmt::Vector* pos) {
        pos->x = m_pos.x;
        pos->y = m_pos.y;
        pos->z = m_pos.z;
    }
    const char* GetDataName() { return lbl_8027CDD0[m_dataUID].c_str(); }

    unsigned long long m_dataUID; // 0x10 key of lbl_8027CDD0
    tRefCounted* m_object;        // 0x18 the loaded object
    rmt::Vector m_pos;            // 0x1C
    float m_distance;             // 0x28 distance to the player (DataLoadManager)
    unsigned int m_flags;         // 0x2C 0x2 unloaded, 0x4 loaded, 0x8 loading, 0x40 candidate
    int m_unk30;                  // 0x30
    int m_unk34;                  // 0x34
};

// vtable 0x8021778C, size 0x38
class LoadableIntersectMesh : public DynamicDataObj {
public:
    LoadableIntersectMesh();
    virtual ~LoadableIntersectMesh();
    virtual void Load();
    virtual void Unload();
};

// vtable 0x802176F8, size 0x38
class LoadableStaticMesh : public DynamicDataObj {
public:
    LoadableStaticMesh();
    virtual ~LoadableStaticMesh();
    virtual void Load();
    virtual void Unload();
    void Display();
};

class tWorldObjectCollisionSound;

// vtable 0x80217678, size 0x78
class LoadableStaticPhObj : public DynamicDataObj {
public:
    LoadableStaticPhObj();
    virtual ~LoadableStaticPhObj();
    virtual int IsDisplayed();
    virtual void Load();
    virtual void Unload();

    static tWorldObjectCollisionSound* s_collisionSound; // lbl_802A9384

    rmt::Matrix m_matrix; // 0x38
};

class tWorldObjectParticleSystemInstance;

// vtable 0x80217630, size 0x98
class LoadableMoveableObject : public DynamicDataObj {
public:
    LoadableMoveableObject();
    virtual ~LoadableMoveableObject();
    virtual int IsDisplayed();
    virtual void Load();
    virtual void Unload();
    void Display();
    bool GetPosition(rmt::Vector* pos);

    static int s_count; // lbl_802A9388

    rmt::Matrix m_matrix;                            // 0x38
    unsigned long long m_uid2;                       // 0x78 physics / drawable UID
    tWorldObjectParticleSystemInstance* m_particles; // 0x80
    tWorldObjectCollisionSound* m_collisionSound;    // 0x84
    unsigned long long m_typeUID;                    // 0x88
    CellObject* m_cellObject;                        // 0x90
    unsigned char m_pad94[0x4];
};

#endif
