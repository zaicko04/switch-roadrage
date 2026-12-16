// The CGuiSystem TU: .text 0x80049A48-0x8004B278, .data 0x8020AC18-0x8020B0F8.
// UNIT-NOTE: the provisional units CGuiForegroundRenderer.cpp (0x80049A48), CGui3DRenderer.cpp
// (0x80049AD8), CGuiBackgroundRenderer.cpp (0x80049B6C), this file (0x80049BFC, the CGuiSystem
// ctor), CGuiBackgroundRenderer_2.cpp / CGui3DRenderer_2.cpp / CGuiForegroundRenderer_2.cpp
// (0x80049D20-0x80049E34, the renderers' implicit dtors), CGuiSystem_2.cpp
// (0x80049E34-0x8004B114), CGuiSystem_3.cpp (0x8004B114, the __sinit), CGuiSystem_4.cpp
// (0x8004B150-0x8004B1B8, the MI thunks), scrooby/Scrooby_ResourceManagerCallback.cpp
// (0x8004B1B8, the weak Scrooby::ResourceManagerCallback dtor), CGuiSystem_5.cpp (0x8004B204, the
// weak inline CGuiSystem::GetName) and the first 0x68 bytes of pure3d/tSafeEntityCaster_tCamera_.cpp
// (0x8004B210-0x8004B278, the weak tSafeEntityCaster<tCamera> / <tLightGroup>::Cast) are all
// this one TU. The other unit files #include this one. (0x8004B278-0x8004B7F8 is the CNameEntry
// TU, whose __sinit is unk_8004B7BC.cpp.) The tSafeEntityCaster<Scenegraph::Scenegraph> vtable
// it uses is the copy kept from the CGuiHudTimer TU (0x802064EC).
#include "game/CGuiSystem.h"
#include "game/GameLoopInfo.h"
#include "game/CGameSettings.h"

extern "C" int sprintf(char* buf, const char* fmt, ...);

// TODO(header): rmt::Vector (radmath)
#include "radmath/radmath.hpp"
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

#define PURE3D_SAFECASTER_CTOR_OUTOFLINE
#include "pure3d/tEntityStore.h"
#include "pure3d/tLight.h"
#include "pure3d/tCamera.h"
#include "pure3d/tLoadManager.h"
#include "pure3d/utility.h"
#include "pure3d/scenegraph.h"
#include "pddi/pddiRenderContext.h"

template <class T>
inline T* p3dFind(const char* name) {
    return tPlatform::Get()->m_context->m_inventory->tEntityStore::Find<T>(name);
}

// TODO(header): render engine (global lbl_8026A700)
struct cRenderView;
extern "C" void fn_8005B3F8(void* engine);
extern "C" void fn_8005E994(cRenderView* view, tLight* light);
extern "C" void fn_8005E7CC(cRenderView* view, tCamera* camera);
extern "C" void fn_8005E9B8(cRenderView* view);
struct cRenderEngine {
    unsigned char m_pad0[0x14];
    cRenderView* m_view; // 0x14
};
extern "C" cRenderEngine lbl_8026A700;
// end TODO(header)

// TODO(header): radcore file system
extern "C" void fn_801DA9AC(IRadCementLibrary** library, const char* fileName, int cacheSize, int unk1, int unk2);
// end TODO(header)

extern "C" GameLoop lbl_80269D14;
extern "C" EventManager lbl_80269D84;
extern "C" CGuiSystem lbl_8026A1E4;

static bool s_foregroundZWrite;
static bool s_3dZWrite;
static bool s_backgroundZWrite;

// 0x80049A48
void CGuiForegroundRenderer::Display() {
    s_foregroundZWrite = tPlatform::Get()->m_context->m_renderContext->IsFogEnabled();
    tPlatform::Get()->m_context->m_renderContext->EnableFog(false);
    fn_8011C568()->DrawForeground();
    tPlatform::Get()->m_context->m_renderContext->EnableFog(s_foregroundZWrite);
}

// 0x80049AD8
void CGui3DRenderer::Display() {
    if (m_enabled) {
        s_3dZWrite = tPlatform::Get()->m_context->m_renderContext->IsFogEnabled();
        tPlatform::Get()->m_context->m_renderContext->EnableFog(false);
        lbl_8026A1E4.DrawScene();
        tPlatform::Get()->m_context->m_renderContext->EnableFog(s_3dZWrite);
    }
}

// 0x80049B6C
void CGuiBackgroundRenderer::Display() {
    s_backgroundZWrite = tPlatform::Get()->m_context->m_renderContext->IsFogEnabled();
    tPlatform::Get()->m_context->m_renderContext->EnableFog(false);
    fn_8011C568()->DrawBackground();
    tPlatform::Get()->m_context->m_renderContext->EnableFog(s_backgroundZWrite);
}

// 0x80049BFC
CGuiSystem::CGuiSystem()
    : CGuiEntity(0),
      m_scene(0),
      m_lights(0),
      m_camera(0),
      m_state(0),
      m_frontEnd(0),
      m_inGame(0),
      m_project(0),
      m_unk50(0),
      m_unk54(0),
      m_elapsed(0),
      m_unk68(false) {
    for (int i = 0; i < 3; i++) {
        m_libraries[i] = 0;
    }
}

// @rename 0x80049D20 __dt__22CGuiBackgroundRendererFv
// @rename 0x80049D7C __dt__14CGui3DRendererFv
// @rename 0x80049DD8 __dt__22CGuiForegroundRendererFv

// 0x80049E34
CGuiSystem::~CGuiSystem() {
    if (m_frontEnd) {
        delete m_frontEnd;
    }
    if (m_inGame) {
        delete m_inGame;
    }
}

// 0x80049FB4
void CGuiSystem::fn_80049FB4() {
    m_app = fn_8011C568();
    lbl_80269D84.AddListener(this, 1, 0);
}

// 0x8004A008
void CGuiSystem::HandleMessage(int message, unsigned int param1, unsigned int param2) {
    switch (message) {
    case 0:
        fn_8004AD60(param1);
        break;
    case 0x14:
        m_frontEnd = new CGuiManagerFrontEnd(m_project, (CGuiManagerUnk24*)static_cast<IGuiLoadingCallback*>(this), this);
        m_frontEnd->Populate();
        m_frontEnd->RegisterEvents();
        m_frontEnd->HandleMessage(0x14, 0, 0);
        break;
    case 0x11:
        LoadFrontEnd();
        break;
    case 0x12:
        ReloadFrontEnd();
        break;
    case 0x13:
        LoadInGame();
        break;
    case 0x1B:
        m_state = 5;
        break;
    case 0x1C:
        m_state = 8;
        break;
    case 0x1D:
        m_state = 9;
        break;
    case 0x1F:
        if (m_inGame) {
            m_inGame->HandleMessage(0x1F, param1, 0);
        }
        break;
    case 0x20:
        if (m_inGame) {
            m_inGame->HandleMessage(0x20, param1, 0);
        }
        break;
    default:
        if (m_state == 3 && m_frontEnd) {
            m_frontEnd->HandleMessage(message, param1, param2);
        }
        if (m_state == 7 && m_inGame) {
            m_inGame->HandleMessage(message, param1, param2);
        }
        break;
    }
}

// TODO(header): GameLoop accessor
static inline GameLoop* GetGameLoop() {
    return &lbl_80269D14;
}
// end TODO(header)

// 0x8004A200
void CGuiSystem::OnUpdate(FlowServer*, int, unsigned int elapsedMs, unsigned int flush, unsigned int state, int) {
    if ((state & 0x800) && !m_unk68) {
        m_unk68 = true;
        GetGameLoop()->ResetState(0x10, false);
    } else if (!(state & 0x800)) {
        m_unk68 = false;
    }
    if (m_state == 5) {
        delete m_frontEnd;
        m_frontEnd = 0;
        lbl_80269D14.ResetState(0x10, false);
    } else if (m_state == 8) {
        delete m_inGame;
        m_inGame = 0;
        lbl_80269D14.ResetState(0x8, false);
    } else if (m_state == 9) {
        delete m_inGame;
        m_inGame = 0;
        lbl_80269D14.ResetState(0x800, false);
    } else {
        m_elapsed += elapsedMs;
        if ((unsigned char)flush) {
            HandleMessage(0, m_elapsed, 0);
            m_elapsed = 0;
        }
    }
}

// 0x8004A39C
void CGuiSystem::OnUpdate2(FlowServer*, int, unsigned int param, unsigned int, unsigned int, unsigned int, int) {
    HandleMessage(0, param, 0);
}

// 0x8004A3D4
// NONMATCHING: stack layout only (frame 0x140 vs 0xA0; the casters sit at 0xE8/0xE4/0xE0 in the
// original). The pure3d find/load inlines had more dead locals (like CGuiHudTimer's ctor); adding
// a tName-like temp per find moves it partway but not to the original layout. Code is identical.
void CGuiSystem::OnEnter(FlowServer*, int, unsigned int oldState, unsigned int newState, int) {
    if (oldState == 0x4000 || newState == 0x4000) {
        return;
    }
    if (!(oldState & 0x480C) && (newState & 0x480C)) {
        tPlatform::Get()->m_context->m_inventory->AddSection("FERoad");
        tPlatform::Get()->m_context->m_inventory->PushSection("FERoad");
        tLoadManager* loadManager = tPlatform::Get()->m_context->m_loadManager;
        loadManager->Load(fn_80163438("road.p3d", 1), 0);
        tPlatform::Get()->m_context->m_inventory->PopSection();
        m_scene = p3dFind<Scenegraph::Scenegraph>("RoadScene");
        if (m_scene) {
            m_scene->AddRef();
            fn_8005B3F8(&lbl_8026A700);
            m_lights = p3dFind<tLightGroup>("RoadLight");
            if (m_lights) {
                m_lights->AddRef();
                for (int i = 0; i < m_lights->m_count; i++) {
                    tLight* light = m_lights->m_lights[i];
                    if (light) {
                        fn_8005E994(lbl_8026A700.m_view, light);
                    }
                }
            }
            m_camera = p3dFind<tCamera>("RoadCamera");
            if (m_camera) {
                m_camera->AddRef();
                fn_8005E7CC(lbl_8026A700.m_view, m_camera);
            }
        }
    }
    if (!(oldState & 0x4) && (newState & 0x4)) {
        HandleMessage(0x14, 0, 0);
    }
}

// 0x8004A668
bool CGuiSystem::OnInput(FlowServer*, int, unsigned int oldState, unsigned int newState, int) {
    if (oldState == 0x4000 || newState == 0x4000) {
        return true;
    }
    if (!(oldState & 0x2000) && (newState & 0x2000)) {
        switch (m_state) {
        case 4:
            return true;
        case 1:
            return false;
        default:
            HandleMessage(0x11, 0, 0);
            return false;
        }
    }
    if (!(oldState & 0x13F0) && (newState & 0x13F0)) {
        switch (m_state) {
        case 7:
            return true;
        case 6:
            return false;
        default:
            HandleMessage(0x13, 0, 0);
            return false;
        }
    }
    if (!(oldState & 0x8) && (newState & 0x8)) {
        switch (m_state) {
        case 3:
            return true;
        case 2:
            return false;
        default:
            HandleMessage(0x12, 0, 0);
            return false;
        }
    }
    if (!(oldState & 0x800) && (newState & 0x800)) {
        m_state = 10;
        return true;
    }
    return true;
}

// 0x8004A7E0
// NONMATCHING: frame 0xA8 vs 0x30 (0x78 bytes of dead locals in the original) and register
// assignment (original: this r29, oldState r30, newState r31; here this r31). Instructions are
// otherwise identical. Inline UnloadProject / tRefCounted::Release helpers changed neither.
void CGuiSystem::OnLeave(FlowServer*, int, unsigned int oldState, unsigned int newState, int) {
    if (oldState == 0x4000 || newState == 0x4000) {
        return;
    }
    if (newState == 1) {
        fn_8011C59C();
    } else if (!(oldState & 0x13F0) && (newState & 0x13F0)) {
        if (m_project) {
            tPlatform::Get()->m_context->m_renderContext->vf17C();
            m_app->UnloadProject(m_project);
            m_project = 0;
        }
    } else if (!(oldState & 0x8) && (newState & 0x8)) {
        if (m_project) {
            tPlatform::Get()->m_context->m_renderContext->vf17C();
            m_app->UnloadProject(m_project);
            m_project = 0;
        }
    } else if (!(oldState & 0x800) && (newState & 0x800)) {
        if (m_project) {
            tPlatform::Get()->m_context->m_renderContext->vf17C();
            m_app->UnloadProject(m_project);
            m_project = 0;
        }
    }
    if ((oldState & 0x480C) && !(newState & 0x480C)) {
        tPlatform::Get()->m_context->m_renderContext->vf17C();
        fn_8005E9B8(lbl_8026A700.m_view);
        if (m_scene) {
            m_scene->Release();
            m_scene = 0;
        }
        if (m_lights) {
            m_lights->Release();
            m_lights = 0;
        }
        if (m_camera) {
            m_camera->Release();
            m_camera = 0;
        }
        tPlatform::Get()->m_context->m_inventory->RemoveSectionElements("FERoad");
        tPlatform::Get()->m_context->m_inventory->DeleteSection("FERoad");
    }
}

// 0x8004AA00
void CGuiSystem::HandleEvent(int id, void* data, unsigned int userData) {
    switch (id) {
    case 1:
        unsigned int* states = (unsigned int*)data;
        if (states[0] != 0x40 && states[1] == 0x40) {
            HandleMessage(0x17, 0, 0);
        }
        if (states[0] == 0x40 && states[1] != 0x40) {
            HandleMessage(0x18, 0, 0);
        }
        break;
    }
}

// 0x8004AAB0
void CGuiSystem::fn_8004AAB0(int state) {
    switch (state) {
    case 0:
        m_state = 3;
        break;
    case 1:
        m_state = 7;
        break;
    case 2:
        m_state = 3;
        break;
    }
}

// 0x8004AAF8
void CGuiSystem::OnProjectLoadComplete(Scrooby::Project* project) {
    m_project = project;
    m_app->GetResourceManager()->LoadResources(m_project, this);
}

// 0x8004AB64
void CGuiSystem::OnResourceLoadComplete() {
    for (int i = 0; i < 3; i++) {
        if (m_libraries[i]) {
            m_libraries[i]->Release();
            m_libraries[i] = 0;
        }
    }
    switch (m_state) {
    case 1:
        if (m_unk50) {
            m_unk50->vf08(0);
        }
        m_state = 4;
        break;
    case 2:
        m_state = 3;
        m_frontEnd = new CGuiManagerFrontEnd(m_project, (CGuiManagerUnk24*)static_cast<IGuiLoadingCallback*>(this), this);
        m_frontEnd->Populate();
        m_frontEnd->RegisterEvents();
        m_frontEnd->HandleMessage(0x15, 0, 0);
        break;
    case 6:
        m_state = 7;
        m_inGame = new CGuiManagerInGame(m_project, (CGuiManagerUnk24*)static_cast<IGuiLoadingCallback*>(this), this);
        m_inGame->Populate();
        m_inGame->HandleMessage(0x16, 0, 0);
        break;
    }
}

// 0x8004AD20
void CGuiSystem::SetUnk50(CGuiSystemUnk50* p) {
    m_unk50 = p;
}

// 0x8004AD28
void CGuiSystem::DrawScene() {
    if (m_scene) {
        m_scene->Display();
    }
}

// 0x8004AD60
void CGuiSystem::fn_8004AD60(int param) {
    switch (m_state) {
    case 3:
        if (m_frontEnd) {
            m_frontEnd->HandleMessage(0, param, 0);
        }
        break;
    case 7:
        if (m_inGame) {
            m_inGame->HandleMessage(0, param, 0);
        }
        break;
    }
}

// 0x8004ADEC
void CGuiSystem::LoadFrontEnd() {
    m_state = 1;
    m_app->LoadProject("gui\\frontend.p3d", this);
}

// 0x8004AE3C
void CGuiSystem::ReloadFrontEnd() {
    m_state = 2;
    m_app->LoadProject("gui\\frontend.p3d", this);
}

// 0x8004AE8C
void CGuiSystem::LoadInGame() {
    m_state = 6;
    if (lbl_80269DA4.fn_8001825C() == 1) {
        m_app->LoadProject("ingame\\ingame.p3d", this);
    } else {
        m_app->LoadProject("ingame\\ctfgame.p3d", this);
    }
}

// 0x8004AF2C
void CGuiSystem::fn_8004AF2C() {
    char fileName[64];
    char language = 'e';
    switch (lbl_80269DA4.GetLanguage()) {
    case 0:
        language = 'e';
        break;
    case 1:
        break;
    case 2:
        language = 'g';
        break;
    case 3:
        language = 'f';
        break;
    case 4:
        language = 's';
        break;
    case 5:
        language = 'i';
        break;
    }
    for (int i = 0; i < 3; i++) {
        sprintf(fileName, "art\\gui\\%cfe%d.rcf", language, i + 1);
        fn_801DA9AC(&m_libraries[i], fileName, 600000, 0, 0);
        m_libraries[i]->WaitForCompletion();
    }
}

// 0x8004B030
void CGuiSystem::fn_8004B030() {
    char fileName[64];
    char language = 'e';
    switch (lbl_80269DA4.GetLanguage()) {
    case 0:
        language = 'e';
        break;
    case 1:
        break;
    case 2:
        language = 'g';
        break;
    case 3:
        language = 'f';
        break;
    case 4:
        language = 's';
        break;
    case 5:
        language = 'i';
        break;
    }
    sprintf(fileName, "art\\gui\\%cig.rcf", language);
    fn_801DA9AC(&m_libraries[0], fileName, 0x4B000, 0, 0);
    m_libraries[0]->WaitForCompletion();
}

// (0x8004B114: the __sinit, checked via CGuiSystem_3.cpp)

// @rename 0x8004B114 __sinit_CGuiSystem_cpp

// MI thunks (checked via CGuiSystem_4.cpp)
// @rename 0x8004B150 @8@GetName__10CGuiSystemFv
// @rename 0x8004B158 @8@OnLeave__10CGuiSystemFP10FlowServeriUiUii
// @rename 0x8004B160 @8@OnInput__10CGuiSystemFP10FlowServeriUiUii
// @rename 0x8004B168 @8@OnEnter__10CGuiSystemFP10FlowServeriUiUii
// @rename 0x8004B170 @8@OnUpdate2__10CGuiSystemFP10FlowServeriUiUiUiUii
// @rename 0x8004B178 @8@OnUpdate__10CGuiSystemFP10FlowServeriUiUiUii
// @rename 0x8004B180 @8@__dt__10CGuiSystemFv
// @rename 0x8004B188 @12@HandleEvent__10CGuiSystemFiPvUi
// @rename 0x8004B190 @12@__dt__10CGuiSystemFv
// @rename 0x8004B198 @20@fn_8004AAB0__10CGuiSystemFi
// @rename 0x8004B1A0 @24@OnProjectLoadComplete__10CGuiSystemFPQ27Scrooby7Project
// @rename 0x8004B1A8 @28@OnResourceLoadComplete__10CGuiSystemFv
// @rename 0x8004B1B0 @28@__dt__10CGuiSystemFv

// Weak functions emitted after the thunks
// @rename 0x8004B1B8 __dt__Q27Scrooby23ResourceManagerCallbackFv
// @rename 0x8004B204 GetName__10CGuiSystemFv
// @rename 0x8004B210 Cast__27tSafeEntityCaster<7tCamera>FP7tEntity
// @rename 0x8004B244 Cast__32tSafeEntityCaster<11tLightGroup>FP7tEntity

// (merged from game/CGuiForegroundRenderer.cpp)
// @rename 0x80049A48 Display__22CGuiForegroundRendererFv
// (merged from game/CGui3DRenderer.cpp)
// @rename 0x80049AD8 Display__14CGui3DRendererFv
// (merged from game/CGuiBackgroundRenderer.cpp)
// @rename 0x80049B6C Display__22CGuiBackgroundRendererFv
// (merged from game/CGuiBackgroundRenderer_2.cpp)
// @rename 0x80049D20 __dt__22CGuiBackgroundRendererFv
// (merged from game/CGui3DRenderer_2.cpp)
// @rename 0x80049D7C __dt__14CGui3DRendererFv
// (merged from game/CGuiForegroundRenderer_2.cpp)
// @rename 0x80049DD8 __dt__22CGuiForegroundRendererFv
// (merged from game/CGuiSystem_2.cpp)
// @rename 0x80049E34 __dt__10CGuiSystemFv
// @rename 0x80049FB4 fn_80049FB4__10CGuiSystemFv
// @rename 0x8004A008 HandleMessage__10CGuiSystemFiUiUi
// @rename 0x8004A200 OnUpdate__10CGuiSystemFP10FlowServeriUiUiUii
// @rename 0x8004A39C OnUpdate2__10CGuiSystemFP10FlowServeriUiUiUiUii
// @rename 0x8004A3D4 OnEnter__10CGuiSystemFP10FlowServeriUiUii
// @rename 0x8004A668 OnInput__10CGuiSystemFP10FlowServeriUiUii
// @rename 0x8004A7E0 OnLeave__10CGuiSystemFP10FlowServeriUiUii
// @rename 0x8004AA00 HandleEvent__10CGuiSystemFiPvUi
// @rename 0x8004AAB0 fn_8004AAB0__10CGuiSystemFi
// @rename 0x8004AAF8 OnProjectLoadComplete__10CGuiSystemFPQ27Scrooby7Project
// @rename 0x8004AB64 OnResourceLoadComplete__10CGuiSystemFv
// @rename 0x8004AD20 SetUnk50__10CGuiSystemFP15CGuiSystemUnk50
// @rename 0x8004AD28 DrawScene__10CGuiSystemFv
// @rename 0x8004AD60 fn_8004AD60__10CGuiSystemFi
// @rename 0x8004ADEC LoadFrontEnd__10CGuiSystemFv
// @rename 0x8004AE3C ReloadFrontEnd__10CGuiSystemFv
// @rename 0x8004AE8C LoadInGame__10CGuiSystemFv
// @rename 0x8004AF2C fn_8004AF2C__10CGuiSystemFv
// @rename 0x8004B030 fn_8004B030__10CGuiSystemFv
// (merged from game/CGuiSystem_3.cpp)
// @rename 0x8004B114 __sinit_CGuiSystem_cpp
// (merged from game/CGuiSystem_4.cpp)
// @rename 0x8004B150 @8@GetName__10CGuiSystemFv
// @rename 0x8004B158 @8@OnLeave__10CGuiSystemFP10FlowServeriUiUii
// @rename 0x8004B160 @8@OnInput__10CGuiSystemFP10FlowServeriUiUii
// @rename 0x8004B168 @8@OnEnter__10CGuiSystemFP10FlowServeriUiUii
// @rename 0x8004B170 @8@OnUpdate2__10CGuiSystemFP10FlowServeriUiUiUiUii
// @rename 0x8004B178 @8@OnUpdate__10CGuiSystemFP10FlowServeriUiUiUii
// @rename 0x8004B180 @8@__dt__10CGuiSystemFv
// @rename 0x8004B188 @12@HandleEvent__10CGuiSystemFiPvUi
// @rename 0x8004B190 @12@__dt__10CGuiSystemFv
// @rename 0x8004B198 @20@fn_8004AAB0__10CGuiSystemFi
// @rename 0x8004B1A0 @24@OnProjectLoadComplete__10CGuiSystemFPQ27Scrooby7Project
// @rename 0x8004B1A8 @28@OnResourceLoadComplete__10CGuiSystemFv
// @rename 0x8004B1B0 @28@__dt__10CGuiSystemFv
// (merged from game/CGuiSystem_5.cpp)
// @rename 0x8004B204 GetName__10CGuiSystemFv
