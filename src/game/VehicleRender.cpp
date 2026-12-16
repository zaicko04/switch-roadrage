// UNIT-NOTE: the real TU is .text 0x8005E048-0x8005E280, .data 0x8020D768-0x8020D7B0: the
// provisional unit game/unk_8005E22C.cpp (0x8005E22C-0x8005E280) is this TU's __sinit (the
// header-level statics below); it #includes this file.
#include "game/VehicleRender.h"

// TODO(header): rmt::Vector (radmath)
#include "radmath/radmath.hpp"
// end TODO(header)

// TODO(header): Player (lbl_8026AA48, size 0x30) / AiPlayer (lbl_8026AE20, size 0x38)
struct VRVehicle {
    void* GetModel() { return m_model; }
    unsigned char m_pad[0x120];
    void* m_model; // 0x120
};
struct VRPlayer {
    unsigned char m_pad[0xC];
    VRVehicle* m_vehicle; // 0xC
    unsigned char m_pad10[0x20];
};
struct VRAiPlayer {
    unsigned char m_pad[0x38];
};
extern "C" VRPlayer lbl_8026AA48[2];
extern "C" VRAiPlayer lbl_8026AE20[2];
extern "C" void fn_800AC4F8(void* model);   // draw a vehicle model
extern "C" void fn_800B61E0(VRAiPlayer* ai); // draw an AI player
// end TODO(header)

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
static rmt::Vector s_unkVector3(4.3f, 1.4f, -9.08f);

// 0x8005E048
VehicleRender::VehicleRender() {
    m_count = 0;
    m_models = 0;
}

// 0x8005E070
VehicleRender::~VehicleRender() {
    Release(m_count);
}

// 0x8005E0E8
void VehicleRender::Setup(int count) {
    m_count = count;
    m_models = new void*[m_count];
    for (int i = 0; i < m_count; i++) {
        m_models[i] = lbl_8026AA48[i].m_vehicle->GetModel();
    }
}

// 0x8005E160
void VehicleRender::Release(int count) {
    delete[] m_models;
    m_models = 0;
}

// 0x8005E198
void VehicleRender::fn_8005E198() {}

// 0x8005E19C
void VehicleRender::Display() {
    for (int i = 0; i < m_count; i++) {
        fn_800AC4F8(m_models[i]);
    }
    for (int j = 0; j < 2; j++) {
        fn_800B61E0(&lbl_8026AE20[j]);
    }
}

// @rename 0x8005E22C __sinit_VehicleRender_cpp

// (merged from game/unk_8005E22C.cpp)
// @rename 0x8005E22C __sinit_VehicleRender_cpp
