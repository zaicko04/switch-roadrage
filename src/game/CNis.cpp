// UNIT-NOTE: the CNis TU: .text 0x8004C6C4-0x8004CD18, i.e. it also covers game/CNis_2.cpp
// (0x8004CD00: the tEventOrigin-in-CNis thunk + the weak CNis::vf08 0x8004CD08) and
// pure3d/tEventOrigin.cpp (0x8004CD10: the weak tEventOrigin::vf08), .data
// 0x8020B3B0-0x8020B420.
#include "game/CNis.h"

inline float FramesToMs(float frames, float framerate) {
    return 1000.0f * frames / framerate;
}

// 0x8004C6C4
CNis::CNis(tMultiController* controller, tDrawable* drawable, tFrameController* eventController)
    : m_drawable(drawable), m_controller(controller), m_eventController(eventController), m_camera(0),
      m_cameraController(0), m_lights(0), m_uid(controller->GetUID()) {
    m_transform.Identity();
    if (m_eventController) {
        fn_8016CED4(m_eventController, this);
    }
}

// 0x8004C774
CNis::~CNis() {
    m_transform.Identity();
    tRefCounted::Release(m_drawable);
    tRefCounted::Release(m_controller);
    tRefCounted::Release(m_eventController);
    tRefCounted::Release(m_camera);
    tRefCounted::Release(m_cameraController);
    tRefCounted::Release(m_lights);
}

// 0x8004C880
void CNis::Start() {
    m_startTime = fn_801E389C();
    m_controller->SetFrame(0.0f);
    m_controller->Advance(0.0f, true);
    if (m_eventController) {
        m_eventController->SetFrame(0.0f);
        m_eventController->Advance(0.0f, true);
    }
    if (m_cameraController) {
        m_cameraController->SetFrame(0.0f);
        m_cameraController->Advance(0.0f, true);
    }
}

// 0x8004C95C
void CNis::SetPosition(const rmt::Vector& position) {
    fn_801A24CC(&m_transform, position);
}

// 0x8004C980
void CNis::Display() {
    if (m_drawable) {
        P3dPddi()->SetCullMode(0);
        P3dPddi()->PushState(-1);
        P3dPddi()->SetZCompare(1);
        int zwrite = P3dPddi()->GetZWrite();
        P3dPddi()->SetZWrite(1);
        P3dStack()->Push();
        P3dStack()->Multiply(m_transform);
        m_drawable->Display();
        P3dStack()->Pop();
        P3dPddi()->SetZWrite(zwrite);
        P3dPddi()->PopState(-1);
    }
}

// 0x8004CB14
void CNis::Update(unsigned int elapsed) {
    unsigned int now = fn_801E389C();
    float framerate = m_controller->GetFramerate();
    float frameTime = 1000.0f / framerate;
    float frames = (float)(now - m_startTime) / frameTime;
    int frame = (int)frames;
    if (frames - (float)frame > 0.5f) {
        frame++;
    }
    float delta = (float)frame - m_controller->GetFrame();
    float dt;
    if (delta >= 1.0f) {
        dt = FramesToMs(delta, framerate);
    } else {
        return;
    }
    if (m_controller) {
        m_controller->Advance(dt, true);
    }
}

// 0x8004CC3C
bool CNis::IsDone() {
    if (m_controller) {
        if (m_controller->GetCycle()) {
            return false;
        }
        float frame = m_controller->GetFrame();
        if (frame < m_controller->GetNumFrames() - 2.0f) {
            return false;
        }
    }
    return true;
}

// 0x8004CCB8
void CNis::SetCycle(bool cycle) {
    m_controller->m_cycle = cycle;
}

// TODO(header): unknown 8-byte type whose constructor sets its first word to -1
struct UnkHandle {
    UnkHandle() : m_id(-1) {}
    int m_id;   // 0x0
    int m_unk4; // 0x4
};
// end TODO(header)

// Header-level statics seen in many game TUs (each TU has its own copy).
static rmt::Vector s_unkVector0(0.0f, 1.0f, 0.0f);
static UnkHandle s_unkHandle;
static rmt::Vector s_unkVector1(0.0f, 0.0f, 0.0f);
static rmt::Vector s_unkVector2(0.0f, 0.0f, 0.0f);

// 0x8004CCC4
// (__sinit_CNis_cpp)

// The thunk 0x8004CD00 and the weak vf08s 0x8004CD08/0x8004CD10 are mapped in CNis_2.cpp.

// (merged from game/CNis_2.cpp)
// @rename 0x8004CD00 @4@vf08__4CNisFv
// @rename 0x8004CD08 vf08__4CNisFv
// @rename 0x8004CD10 vf08__12tEventOriginFv
// @rename 0x801A1F58 Identity__Q23rmt6MatrixFv
