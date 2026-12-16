// UNIT-NOTE: the tMoveableObject TU: .text 0x800827B0-0x80082D44 (no __sinit; weak tail 0x80082D14-0x80082D44:
// PhObj::Update, PhObj::GetPosition, tMoveableObject::vf5C, tWorldObject::vf38), .data
// 0x80211090-0x80211160 (tMoveableObject RTTI and __vt__15tMoveableObject), .sbss 0x802A9140
// (s_count), .sdata2 0x802AA610-0x802AA618.
#include "game/tMoveableObject.h"
#include "game/CellObject.h"
#include "game/CGameSettings.h"

// TODO(header): cGridManager (only the cell bookkeeping used here; see game/cGridManager.h)
class cGridManager {
public:
    bool GetHeight(void* owner, float* height, rmt::Vector* normal, int* surface, float x, float z);
    void Add(CellObject* object, rmt::Vector* pos);
    void Remove(CellObject* object);
    void Add(CellObject* object, rmt::Vector pos) {
        rmt::Vector* p = &pos;
        Add(object, p);
    }
    unsigned char m_pad0[0x94];
    void Move(CellObject* object, rmt::Vector pos) {
        cGridCell* cell = object->m_cell;
        if (cell) {
            Remove(object);
            Add(object, pos);
        } else {
            Add(object, pos);
        }
    }
};
extern "C" cGridManager lbl_8026A92C;
// end TODO(header)

extern "C" CGameSettings lbl_80269DA4;

int tMoveableObject::s_count;

// 0x800827B0
tMoveableObject::tMoveableObject() {
    m_controller = 0;
    m_initialTransform = 0;
    m_cellObject = 0;
    m_typeUID = 0;
    s_count++;
}

// 0x80082810
tMoveableObject::~tMoveableObject() {
    if (m_cellObject) {
        fn_8015A4C0(m_cellObject);
        m_cellObject = 0;
    }
    if (m_initialTransform) {
        delete m_initialTransform;
    }
}

// 0x8008289C
void tMoveableObject::fn_8008289C() {
    fn_8008A8C8(GetPose(), this);
}

// 0x800828D0
void tMoveableObject::SetInitialTransform(const rmt::Matrix* matrix) {
    if (lbl_80269DA4.m_unk4 == 4 || lbl_80269DA4.m_unk4 == 5) {
        rmt::Matrix* m = new rmt::Matrix;
        m_initialTransform = m;
        *m_initialTransform = *matrix;
    }
}

// 0x800829B0
void tMoveableObject::Update(float dt) {
    if (m_physics->GetType() == 12) {
        m_physics->Update(dt);
        fn_801332B8(m_physics);
        CheckRest(m_physics);
        SyncTransform();
        cGridManager* grid = &lbl_8026A92C;
        grid->Move(m_cellObject, m_position);
    }
}

// 0x80082AE0
void tMoveableObject::SyncTransform() {
    m_physics->GetTransform(&m_transform);
    m_physics->GetPosition(&m_position);
}

// 0x80082B38
bool tMoveableObject::CheckRest(PhObj* physics) {
    tPoseController* controller = GetController();
    rmt::Vector velocity = physics->m_velocity;
    float speed = velocity.Magnitude();
    fn_8008A64C(controller, speed);
    if (fn_8008A67C(controller) < 0.3f) {
        physics->SetMode(2);
        return true;
    }
    return false;
}

// 0x80082BD4
void tMoveableObject::SetCellObject(CellObject* object) {
    if (m_cellObject) {
        fn_8015A4C0(m_cellObject);
    }
    m_cellObject = object;
    m_cellObject->AddRef();
}

// 0x80082C2C
int tMoveableObject::vf4C() {
    return fn_8008BE5C(this, 0x20000000);
}

// 0x80082C50
void tMoveableObject::vf50() {
    fn_8008BE30(this, 0x20000000, true);
}

// 0x80082C78
void tMoveableObject::fn_80082C78() {
    fn_8008BE30(this, 0x20000000, false);
}

// 0x80082CA0
void tMoveableObject::SetController(tPoseController* controller) {
    m_controller = controller;
    if (m_controller) {
        fn_8008A624(m_controller);
    }
}

// 0x80082CD0
tPoseController* tMoveableObject::fn_80082CD0() {
    return m_controller;
}

// 0x80082CD8
tPoseController* tMoveableObject::GetController() {
    return m_controller;
}

// 0x80082CE0
void* tMoveableObject::GetPose() {
    return m_controller->m_unk2C;
}

// 0x80082CEC
void tMoveableObject::fn_80082CEC() {
    fn_8008A8C0(m_controller->m_unk2C);
}

// @rename 0x80082D14 Update__5PhObjFf
// @rename 0x80082D18 GetPosition__5PhObjFPQ23rmt6Vector
// @rename 0x80082D34 vf5C__15tMoveableObjectFv
// @rename 0x80082D3C vf38__12tWorldObjectFv
