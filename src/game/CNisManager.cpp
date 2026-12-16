// UNIT-NOTE: the real TU is .text 0x8004D8E0-0x8004E470: it also covers game/CNisManager_2.cpp
// (0x8004E3F4: the AsyncDone-in-CNisManager thunk to Done, 0x8004E3FC: the weak GetName) and
// pure3d/tSafeEntityCaster_tCameraAnimationController_.cpp (the weak
// tSafeEntityCaster<tCameraAnimationController>::Cast 0x8004E408 and
// tSafeEntityCaster<tDrawable>::Cast 0x8004E43C). .data 0x8020B8C8-0x8020BAE0, .ctors
// 0x801FC3D0. The weak tFrameControllerLoader::Handler dtor 0x8004DAC8 is emitted straight
// after Init, the first function that needs its vtable.
#include "game/CNisManager.h"

// 0x8004D8E0
CNisManager::CNisManager()
    : m_view(0), m_nis(0), m_renderHandle(-1), m_setupCallback(0), m_loadCallback(0), m_playCallback(0),
      m_loading(false), m_playState(0), m_elapsed(0), m_initialised(false) {}

// 0x8004D940
CNisManager::~CNisManager() {}

// 0x8004D9A4
void CNisManager::Init() {
    fn_80150090(P3dContext()->GetInventory(), lbl_801FCC58);

    void* loader = ::operator new(0x20);
    if (loader) {
        fn_80192324(loader);
    }
    fn_80151FF8(fn_80152B44(P3dContext()->GetLoadManager()), loader);

    loader = ::operator new(0x18);
    if (loader) {
        fn_801901F8(loader);
    }
    fn_80151FF8(fn_80152B44(P3dContext()->GetLoadManager()), loader);

    loader = ::operator new(0x20);
    if (loader) {
        fn_80165DCC(loader);
    }
    fn_80165F20(loader, new Scenegraph::TransformFrameControllerLoader);
    fn_80151FF8(fn_80152B44(P3dContext()->GetLoadManager()), loader);

    m_initialised = true;
}

// @rename 0x8004DAC8 __dt__Q222tFrameControllerLoader7HandlerFv

// 0x8004DB2C
void CNisManager::OnUpdate(FlowServer*, int, unsigned int elapsedMs, unsigned int update, unsigned int, int) {
    m_elapsed += elapsedMs;
    bool doUpdate = (unsigned char)update;
    if (doUpdate) {
        if (m_nis && m_playState == kNisPlaying) {
            m_nis->Update(m_elapsed);
            if (m_nis->IsDone() && m_playCallback) {
                m_playCallback->OnNisDone();
            }
        }
        m_elapsed = 0;
    }
}

// 0x8004DBBC
void CNisManager::OnUpdate2(FlowServer*, int, unsigned int, unsigned int, unsigned int, unsigned int, int) {}

// 0x8004DBC0
void CNisManager::OnEnter(FlowServer*, int, unsigned int, unsigned int, int) {}

// 0x8004DBC4
bool CNisManager::OnInput(FlowServer*, int, unsigned int, unsigned int, int) {
    return true;
}

// 0x8004DBCC
void CNisManager::OnLeave(FlowServer*, int, unsigned int, unsigned int oldState, int) {
    if (oldState == 1 && m_initialised) {
        tInventory* inventory = P3dContext()->GetInventory();
        if (inventory) {
            P3dPddi()->EndTiming();
            fn_801503B8(inventory, lbl_801FCC58);
            fn_80150154(inventory, lbl_801FCC58);
        }
    }
}

// 0x8004DC60
void CNisManager::Load(const char* file, const char* drawable, const char* controller, const char* camera,
                       const char* cameraController, const char* lights, INisLoadAsyncCallback* loadCallback,
                       INisSetupCallback* setupCallback) {
    m_drawableUID = fn_80146F38(drawable);
    m_controllerUID = fn_80146F38(controller);
    m_cameraUID = fn_80146F38(camera);
    m_cameraControllerUID = fn_80146F38(cameraController);
    m_lightsUID = fn_80146F38(lights);
    m_setupCallback = setupCallback;
    m_loadCallback = loadCallback;
    tFileStream* stream = new tFileStream(file, false);
    m_loadRequest = fn_80152708(P3dContext()->GetLoadManager(), (tFile*)stream, lbl_801FCC58, this, 0, 0);
    m_loading = true;
}

// 0x8004DD64
// NONMATCHING: stack frame only (0x110 vs 0x128; the casters sit at 0xEC..0xCC in the original,
// 0xE4..0xC4 here). A find inline with a named result (`T* r = ...Find<T>(uid); return r;`) gives
// the 0x128 frame, but the casters stay 8 bytes low: the original has 8 more bytes of caller-level
// slots above them (not found: fillers and named uid copies don't land there). Code otherwise identical.
void CNisManager::Done(int) {
    m_loading = false;

    tMultiController* controller = P3dFind<tMultiController>(m_controllerUID);
    controller->AddRef();
    controller->m_cycle = false;
    controller->SetFrame(0.0f);

    tDrawable* drawable = P3dFind<tDrawable>(m_drawableUID);
    drawable->AddRef();

    if (m_nis) {
        Stop();
    }
    m_nis = new CNis(controller, drawable, 0);

    tCamera* camera = P3dFind<tCamera>(m_cameraUID);
    if (camera) {
        camera->AddRef();
        m_nis->m_camera = camera;
    }

    tCameraAnimationController* cameraController = P3dFind<tCameraAnimationController>(m_cameraControllerUID);
    if (cameraController) {
        cameraController->AddRef();
        m_nis->m_cameraController = cameraController;
    }
    if (m_setupCallback) {
        m_setupCallback->OnNisSetup(m_nis);
    }

    tLightGroup* lights = P3dFind<tLightGroup>(m_lightsUID);
    if (lights) {
        lights->AddRef();
        m_nis->m_lights = lights;
    }
    if (m_setupCallback) {
        m_setupCallback->OnNisSetup(m_nis);
    }

    m_loadCallback->OnNisLoaded();
}

// 0x8004E018
void CNisManager::CancelLoad() {
    if (m_loading) {
        fn_80152870(P3dContext()->GetLoadManager(), m_loadRequest, 0);
        m_loading = false;
    }
}

// 0x8004E06C
void CNisManager::SetViewport(int left, int top, int right, int bottom) {
    float width = lbl_8026A700.GetWidth();
    float height = lbl_8026A700.GetHeight();
    float x = left / width;
    float w = (right - left) / width;
    float y = (height - bottom) / height;
    float h = (bottom - top) / height;
    m_view->SetWindow(x, y, x + w, y + h);
}

// 0x8004E148
void CNisManager::SetFullViewport() {
    m_view->SetWindow(0.0f, 0.0f, 1.0f, 1.0f);
}

// 0x8004E180
bool CNisManager::Play(rmt::Vector position, bool cycle, INisPlayCallback* callback) {
    if (!m_nis) {
        return false;
    }
    m_playCallback = callback;
    m_playState = kNisPlaying;
    m_savedCamera = m_view->GetCamera();
    m_savedCamera->AddRef();
    if (m_nis->GetCamera() && m_view->GetCamera() != m_nis->GetCamera()) {
        fn_8005E7CC(m_view, m_nis->GetCamera());
    }
    if (m_nis->GetLights()) {
        fn_80150FA0(m_nis->GetLights(), m_view->GetView());
    }
    m_nis->SetCycle(cycle);
    m_nis->SetPosition(position);
    m_nis->Start();
    if (m_renderHandle == (unsigned int)-1) {
        m_renderHandle = fn_8005EA30(m_view, m_nis, 2, -1);
    }
    return true;
}

// 0x8004E288
bool CNisManager::Finish() {
    if (m_nis) {
        m_playState = kNisStopped;
        return true;
    }
    return false;
}

// 0x8004E2AC
bool CNisManager::Stop() {
    if (m_nis) {
        m_playState = kNisStopped;
        if (m_renderHandle != (unsigned int)-1) {
            P3dPddi()->EndTiming();
            fn_8005EAAC(m_view, m_renderHandle);
            m_renderHandle = -1;
        }
        if (m_nis->GetLights()) {
            fn_801646D8(m_view->GetView());
        }
        delete m_nis;
        m_nis = 0;
        if (m_savedCamera) {
            fn_8005E7CC(m_view, m_savedCamera);
            m_savedCamera->Release();
            m_savedCamera = 0;
        }
        fn_801503B8(P3dContext()->GetInventory(), lbl_801FCC58);
        return true;
    }
    return false;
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

// 0x8004E3B8
// (__sinit_CNisManager_cpp)

// @rename 0x8004E3F4 @4@Done__11CNisManagerFi
// @rename 0x8004E3FC GetName__11CNisManagerFv
// @rename 0x8004E408 Cast__47tSafeEntityCaster<26tCameraAnimationController>FP7tEntity
// @rename 0x8004E43C Cast__29tSafeEntityCaster<9tDrawable>FP7tEntity
