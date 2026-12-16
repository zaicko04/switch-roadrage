// UNIT-NOTE: the DynamicEventTriggerMaker TU is .text 0x800C3D44-0x800C4DC8, .data
// 0x80217888-0x802179F0. It starts with the ctor at 0x800C3D44 inside the provisional unit
// game/DynamicEventTriggerMaker.cpp (whose first part, 0x800C3AC4-0x800C3D44, is weak map/tree
// code that belongs to the DynamicDataObj TU before it) and covers game/EventLocator_2.cpp,
// game/CellObject_2.cpp, game/unk_800C4D70.cpp (the __sinit) and the first 0x1C bytes of
// game/CMemoryCardManager.cpp (0x800C4DAC-0x800C4DC8: the weak inline Task slots and GetName).
// CellObject_2.cpp and unk_800C4D70.cpp #include this file.
#include "game/DynamicEventTriggerMaker.h"
#include "game/CellObject.h"
#include "game/cGridManager.h"
#include "game/TriggerVolumeTracker.h"

extern "C" int sprintf(char* buf, const char* fmt, ...);

// TODO(header): pure3d tEntity::SetName (0x80146EEC)
extern "C" void fn_80146EEC(tEntity* entity, const char* name);
// end TODO(header)

// TODO(header): TriggerVolume. The target inlines ~TriggerVolume() into the slot dtors, so the
// original header defines it inline (its out-of-line copy 0x800A8584 is weak).
#ifdef PORT
// game/TriggerVolume.cpp defines it out of line
#else
inline TriggerVolume::~TriggerVolume() {}
#endif
// end TODO(header)

extern "C" cGridManager lbl_8026A92C;

inline void SetEventMask(EventLocator* locator, unsigned int mask) {
    locator->m_eventMask = mask;
}

inline void GridAdd(CellObject* cell, rmt::Vector pos) {
    rmt::Vector* p = &pos;
    lbl_8026A92C.Add(cell, p);
}
inline void MoveCell(CellObject* cell, rmt::Vector pos) {
    if (cell->m_cell) {
        lbl_8026A92C.Remove(cell);
        GridAdd(cell, pos);
    } else {
        GridAdd(cell, pos);
    }
}

inline void SetRadius(SphereTriggerVolume* volume, float radius) {
    volume->m_radius = radius;
}
inline void SetSound(AmbSoundLocator* locator, unsigned int hash) {
    locator->m_soundHash = hash;
    if (locator->m_soundName) {
        delete[] locator->m_soundName;
    }
    locator->m_soundName = 0;
}
inline void SetFlag2(Locator* locator) {
    locator->m_flags |= 2;
}
inline void ClearFlags(Locator* locator) {
    locator->m_flags &= ~4;
    locator->m_flags &= ~8;
}
inline void SetCentre(SphereTriggerVolume* volume, rmt::Vector centre) {
    volume->m_centre.x = centre.x;
    volume->m_centre.y = centre.y;
    volume->m_centre.z = centre.z;
}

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

// 0x800C3D44
DynamicEventTriggerMaker::DynamicEventTriggerMaker()
    : m_unk4(0), m_nextSphere(0), m_nextStaticSound(0), m_nextDynamicSound(0) {}

// 0x800C40C4
DynamicEventTriggerMaker::~DynamicEventTriggerMaker() {
#ifdef PORT
    // Only the global instance (lbl_80276FD8) exists, so this runs at exit, which the GameCube
    // never did. As written it frees each CellObject twice (Release drops the only reference and
    // deletes it, then the delete) and calls into the grid manager, another static that may
    // already be destroyed. The process is ending: leave the cells to the OS.
    return;
#endif
    int i;
    for (i = 0; i < 6; i++) {
        lbl_8026A92C.Remove(m_cells[i]);
        fn_8015A4C0(m_cells[i]);
        delete m_cells[i];
    }
    for (i = 0; i < 5; i++) {
        lbl_8026A92C.Remove(m_staticSoundCells[i]);
        fn_8015A4C0(m_staticSoundCells[i]);
        delete m_staticSoundCells[i];
    }
    for (i = 0; i < 5; i++) {
        lbl_8026A92C.Remove(m_dynamicSoundCells[i]);
        fn_8015A4C0(m_dynamicSoundCells[i]);
        delete m_dynamicSoundCells[i];
    }
}

// 0x800C4290
bool DynamicEventTriggerMaker::OnInput(FlowServer* server, int id, unsigned int oldState,
                                       unsigned int newState, int userData) {
    if (!(newState & 0x13F0) && (oldState & 0x13F0)) {
        unsigned int i;
        for (i = 0; i < 5; i++) {
            m_spheres[i].m_active = false;
            lbl_8026A92C.Remove(m_cells[i]);
            m_cells[i]->m_cell = 0;
            m_cells[i]->m_next = 0;
            m_cells[i]->m_prev = 0;
        }
        for (i = 0; i < 1; i++) {
            m_rects[i].m_active = false;
            lbl_8026A92C.Remove(m_cells[i + 5]);
            m_cells[i + 5]->m_cell = 0;
            m_cells[i + 5]->m_next = 0;
            m_cells[i + 5]->m_prev = 0;
        }
        for (i = 0; i < 5; i++) {
            m_staticSounds[i].m_active = false;
            lbl_8026A92C.Remove(m_staticSoundCells[i]);
            m_staticSoundCells[i]->m_cell = 0;
            m_staticSoundCells[i]->m_next = 0;
            m_staticSoundCells[i]->m_prev = 0;
        }
        for (i = 0; i < 5; i++) {
            m_dynamicSounds[i].m_active = false;
            lbl_8026A92C.Remove(m_dynamicSoundCells[i]);
            m_dynamicSoundCells[i]->m_cell = 0;
            m_dynamicSoundCells[i]->m_next = 0;
            m_dynamicSoundCells[i]->m_prev = 0;
        }
    }
    return true;
}

// 0x800C440C
void DynamicEventTriggerMaker::Init() {
    char name[256];
    int i;
    for (i = 0; i < 5; i++) {
        m_spheres[i].m_active = false;
        sprintf(name, "DynamicSphereLocator%d", i);
        fn_80146EEC(&m_spheres[i].m_locator, name);
        m_spheres[i].m_locator.AddRef();
        sprintf(name, "DynamicSphereTrigger%d", i);
        fn_80146EEC(&m_spheres[i].m_volume, name);
        m_spheres[i].m_volume.m_locator = &m_spheres[i].m_locator;
        m_spheres[i].m_volume.AddRef();
        m_cells[i] = new CellObject(&m_spheres[i].m_volume, 0x80);
        m_cells[i]->AddRef();
    }
    for (i = 0; i < 1; i++) {
        m_rects[i].m_active = false;
        sprintf(name, "DynamicRectLocator%d", i);
        fn_80146EEC(&m_rects[i].m_locator, name);
        m_rects[i].m_locator.AddRef();
        sprintf(name, "DynamicRectTrigger%d", i);
        fn_80146EEC(&m_rects[i].m_volume, name);
        m_rects[i].m_volume.m_locator = &m_rects[i].m_locator;
        m_rects[i].m_volume.AddRef();
        m_cells[i + 5] = new CellObject(&m_rects[i].m_volume, 0x80);
        m_cells[i + 5]->AddRef();
    }
    for (i = 0; i < 5; i++) {
        m_staticSounds[i].m_active = false;
        sprintf(name, "StaticSoundLocator%d", i);
        fn_80146EEC(&m_staticSounds[i].m_locator, name);
        m_staticSounds[i].m_locator.AddRef();
        sprintf(name, "StaticSoundTrigger%d", i);
        fn_80146EEC(&m_staticSounds[i].m_volume, name);
        m_staticSounds[i].m_volume.m_locator = &m_staticSounds[i].m_locator;
        m_staticSounds[i].m_volume.AddRef();
        m_staticSoundCells[i] = new CellObject(&m_staticSounds[i].m_volume, 0x80);
        m_staticSoundCells[i]->AddRef();
    }
    for (i = 0; i < 5; i++) {
        m_dynamicSounds[i].m_active = false;
        sprintf(name, "DynamicSoundLocator%d", i);
        fn_80146EEC(&m_dynamicSounds[i].m_locator, name);
        m_dynamicSounds[i].m_locator.AddRef();
        sprintf(name, "DynamicSoundTrigger%d", i);
        fn_80146EEC(&m_dynamicSounds[i].m_volume, name);
        m_dynamicSounds[i].m_volume.m_locator = &m_dynamicSounds[i].m_locator;
        m_dynamicSounds[i].m_volume.AddRef();
        m_dynamicSoundCells[i] = new CellObject(&m_dynamicSounds[i].m_volume, 0x80);
        m_dynamicSoundCells[i]->AddRef();
    }
}

// 0x800C478C
// NONMATCHING: code identical, but the stack temporaries sit 4 bytes lower in the target: its
// 4-byte slot is below the grid-add temporaries, ours (SetEventMask's parameter, needed for the
// stwx store) is above the SetPosition temporary. Same frame size (0x78).
// A direct m_eventMask store drops the slot (frame 0x70) and loses the stwx form; an EventLocator*
// local or a member SetEventMask keeps the slot above the temporaries.
int DynamicEventTriggerMaker::fn_800C478C(int type, unsigned int eventMask, rmt::Vector* position,
                                          float* radius) {
    int result = -1;
    switch (type) {
    case 0: {
        int index = m_nextSphere;
        for (int i = 0; i < 5 && m_spheres[index].m_active; i++) {
            index = (index + 1) % 5;
        }
        m_nextSphere = index;
        result = m_nextSphere;
        m_spheres[result].m_active = true;
        SetEventMask(&m_spheres[m_nextSphere].m_locator, eventMask);
        m_spheres[m_nextSphere].m_locator.SetPosition(*position);
        SetCentre(&m_spheres[m_nextSphere].m_volume, *position);
        SetRadius(&m_spheres[m_nextSphere].m_volume, *radius);
        MoveCell(m_cells[m_nextSphere], *position);
        m_nextSphere = (m_nextSphere + 1) % 5;
        break;
    }
    case 1:
        break;
    }
    return result;
}

// 0x800C49C0
bool DynamicEventTriggerMaker::fn_800C49C0(int index) {
    TriggerVolume* volume;
    if (index >= 0) {
        if (index < 5 && m_spheres[index].m_active) {
            m_spheres[index].m_active = false;
            volume = &m_spheres[index].m_volume;
        } else if (index < 6 && m_rects[index].m_active) {
            m_rects[index].m_active = false;
            volume = &m_rects[index].m_volume;
        } else {
            return false;
        }
        if (volume) {
            RemoveFromTrackers(volume);
            lbl_8026A92C.Remove(m_cells[index]);
        }
        return true;
    }
    return false;
}

// 0x800C4A98
TriggerVolume* DynamicEventTriggerMaker::GetVolume(int index) {
    TriggerVolume* volume = 0;
    if (index >= 0) {
        if (index < 5 && m_spheres[index].m_active) {
            volume = &m_spheres[index].m_volume;
        } else if (index < 6 && m_rects[index].m_active) {
            volume = &m_rects[index].m_volume;
        }
    }
    return volume;
}

// 0x800C4AF8
int DynamicEventTriggerMaker::fn_800C4AF8(unsigned int soundHash, rmt::Vector* position,
                                          float* radius) {
    int result = m_nextDynamicSound;
    m_dynamicSounds[result].m_active = true;
    SetSound(&m_dynamicSounds[m_nextDynamicSound].m_locator, soundHash);
    m_dynamicSounds[m_nextDynamicSound].m_locator.SetPosition(*position);
    SetFlag2(&m_dynamicSounds[m_nextDynamicSound].m_locator);
    ClearFlags(&m_dynamicSounds[m_nextDynamicSound].m_locator);
    SetCentre(&m_dynamicSounds[m_nextDynamicSound].m_volume, *position);
    SetRadius(&m_dynamicSounds[m_nextDynamicSound].m_volume, *radius);
    MoveCell(m_dynamicSoundCells[m_nextDynamicSound], *position);
    m_nextDynamicSound = (m_nextDynamicSound + 1) % 5;
    return result;
}

// 0x800C4D08
void DynamicEventTriggerMaker::RemoveFromTrackers(TriggerVolume* volume) {
    for (int i = 0; i < 4; i++) {
        lbl_8026AE9C[i].RemoveVolume(volume);
    }
}

// __sinit_DynamicEventTriggerMaker_cpp (the header statics above)
// 0x800C4D70

// The implicit slot ctors/dtors used by __construct_array / __destroy_arr in the ctor and dtor.
// @rename 0x800C3E38 __dt__16DynamicSoundSlotFv
// @rename 0x800C3EC4 __ct__16DynamicSoundSlotFv
// @rename 0x800C3F04 __dt__17DynamicSphereSlotFv
// @rename 0x800C3FA4 __ct__17DynamicSphereSlotFv
// @rename 0x800C3FE4 __dt__15DynamicRectSlotFv
// @rename 0x800C4084 __ct__15DynamicRectSlotFv
// Weak inline Task slots (in the provisional unit game/CMemoryCardManager.cpp).
// @rename 0x800C4DAC OnUpdate__24DynamicEventTriggerMakerFP10FlowServeriUiUiUii
// @rename 0x800C4DB0 OnUpdate2__24DynamicEventTriggerMakerFP10FlowServeriUiUiUiUii
// @rename 0x800C4DB4 OnEnter__24DynamicEventTriggerMakerFP10FlowServeriUiUii
// @rename 0x800C4DB8 OnLeave__24DynamicEventTriggerMakerFP10FlowServeriUiUii
// @rename 0x800C4DBC GetName__24DynamicEventTriggerMakerFv

// (merged from game/CellObject_2.cpp)
// @rename 0x800C440C Init__24DynamicEventTriggerMakerFv
// @rename 0x800C478C fn_800C478C__24DynamicEventTriggerMakerFiUiPQ23rmt6VectorPf
// @rename 0x800C49C0 fn_800C49C0__24DynamicEventTriggerMakerFi
// @rename 0x800C4A98 GetVolume__24DynamicEventTriggerMakerFi
// @rename 0x800C4AF8 fn_800C4AF8__24DynamicEventTriggerMakerFUiPQ23rmt6VectorPf
// @rename 0x800C4D08 RemoveFromTrackers__24DynamicEventTriggerMakerFP13TriggerVolume
// (merged from game/unk_800C4D70.cpp)
// @rename 0x800C4D70 __sinit_DynamicEventTriggerMaker_cpp
