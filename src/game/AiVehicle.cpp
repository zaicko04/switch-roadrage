// The AiVehicle TU: .text 0x800B9870-0x800B9A94, .data 0x80216A50-0x80216AA8 (RTTI glue,
// vtable), .sdata 0x802A3838-0x802A3858, .bss 0x8027CBC0 (header statics).
// UNIT-NOTE: one TU spans the provisional units game/AiVehicle.cpp (0x800B9870-0x800B9A38),
// game/AiVehicle_2.cpp (0x800B9A38-0x800B9A8C: __sinit) and game/AiVehicle_3.cpp
// (0x800B9A8C-0x800B9A94: the weak inline AiVehicle::vf14); the other two files include this one.
#include "game/AiVehicle.h"
#include "game/CGameSettings.h"

// TODO(header): pure3d camera (only the slots used here)
#ifndef PURE3D_TCAMERA_AI_TODO
#define PURE3D_TCAMERA_AI_TODO
class tAiCamera : public tEntity {
public:
    virtual void vf0C();
    virtual void vf10();
    virtual void vf14();
    virtual void vf18();
    virtual void SetFarPlane(float farPlane);                            // 0x1C
    virtual float GetFarPlane();                                         // 0x20
    virtual void vf24();
    virtual void vf28();
    virtual void vf2C();
    virtual void vf30();
    virtual void vf34();
    virtual void vf38();
    virtual void vf3C();
    virtual void vf40();
    virtual void vf44();
    virtual bool SphereVisible(const rmt::Vector* centre, float radius); // 0x48
};
#endif
// end TODO(header)

// TODO(header): Player / SuperCam (lbl_8026AA48[2], size 0x30; only the camera)
struct AiVehicleSuperCam {
    unsigned char m_pad0[0x8];
    tAiCamera* GetCamera() { return m_camera; }
    tAiCamera* m_camera; // 0x8
};
struct AiVehiclePlayer {
    unsigned char m_pad0[0xC];
    Vehicle* m_vehicle;          // 0xC
    AiVehicleSuperCam* m_camera; // 0x10
    unsigned char m_pad14[0x1C];
};
extern "C" AiVehiclePlayer lbl_8026AA48[2];
inline AiVehiclePlayer* GetPlayer(int index) {
    return &lbl_8026AA48[index];
}
inline CGameSettings* GetGameSettings() {
    return &lbl_80269DA4;
}
// end TODO(header)

// TODO(header): DriverAi (game/DriverAi.h; only the enabled flag)
struct AiVehicleDriver {
    unsigned char m_pad0[0x60];
    bool m_enabled; // 0x60
};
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
// Header-level static of SuperCam.h (every TU including it has its own copy).
static rmt::Vector s_superCamOffset(4.3f, 1.4f, -9.08f);

// 0x800B9870
AiVehicle::~AiVehicle() {
    if (m_unk3E0) {
        m_unk3E0->Release();
        m_unk3E0 = 0;
    }
}

// 0x800B98F8
void AiVehicle::HandleEvent(int id, void* data, unsigned int userData) {
    Vehicle::HandleEvent(id, data, userData);
}

// 0x800B9918
bool AiVehicle::IsDriveable() {
    return ((AiVehicleDriver*)m_driver)->m_enabled;
}

// 0x800B9924
bool AiVehicle::IsVisible() {
    if (!IsDriveable()) {
        return false;
    }
    int i;
    bool visible = false;
    for (i = 0; i < GetGameSettings()->fn_8001825C(); i++) {
        tAiCamera* camera = GetPlayer(i)->m_camera->GetCamera();
        rmt::Vector position;
        fn_800B29B4(this, &position);
        float farPlane = camera->GetFarPlane();
        camera->SetFarPlane(250.0f);
        visible = camera->SphereVisible(&position, 10.0f);
        camera->SetFarPlane(farPlane);
        if (visible) {
            break;
        }
    }
    return visible;
}

// (merged from game/AiVehicle_2.cpp)
// @rename 0x800B9A38 __sinit_AiVehicle_cpp
// (merged from game/AiVehicle_3.cpp)
// @rename 0x800B9A8C vf14__9AiVehicleFv
