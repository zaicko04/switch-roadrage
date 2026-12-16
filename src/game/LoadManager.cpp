// The LoadManager TU: .text 0x8004F888-0x80050E40, .data 0x8020C0D0-0x8020C2B8,
// .sdata 0x802A18D0-0x802A1924, .sdata2 0x802AA068-0x802AA0B8, .rodata 0x801FCC98-0x801FCCE0.
// UNIT-NOTE: the provisional units LoadManager.cpp (0x8004F888-0x80050DE8, ending with this TU's
// __sinit at 0x80050DAC), LoadManager_2.cpp (0x80050DE8-0x80050E00: the three this-adjusting
// thunks), pure3d/tSprite.cpp (0x80050E00-0x80050E34: the weak tSprite bounding-box inline,
// tSprite vtable slot 0x18) and LoadManager_3.cpp (0x80050E34-0x80050E40: the weak GetName) are
// this one TU. LoadManager_2.cpp and LoadManager_3.cpp include this file so the tool can check
// their ranges.
#include "game/LoadManager.h"
#include "game/GameLoopInfo.h"

extern "C" EventManager lbl_80269D84;
extern "C" GameLoop lbl_80269D14;
extern "C" CGuiSystem lbl_8026A1E4;
extern "C" int sprintf(char* s, const char* format, ...);

// TODO(header): rmt::Vector (radmath)
#include "radmath/radmath.hpp"

// pure3d: context, view, camera, sprite, multi-controller, inventory, load manager, png handler
#define PURE3D_SAFECASTER_CTOR_OUTOFLINE // the tSafeEntityCasterBase ctor is called out of line
#include "pure3d/tColour.h"
#include "pure3d/tEntityStore.h"
#include "pure3d/tLoadManager.h"
#include "pure3d/tImageHandler.h"
#include "pure3d/tFileFTT.h"
#include "pure3d/tSprite.h"
#include "pure3d/tView.h"
#include "pure3d/tCamera.h"
#include "pure3d/tMultiController.h"
#include "pure3d/tMatrixStack.h"
#include "pddi/pddiRenderContext.h"

inline tContext* GetContext() { return tPlatform::Get()->GetContext(); }
inline tMatrixStack* GetStack() { return GetContext()->GetMatrixStack(0); }

extern "C" void fn_801DA9AC(IRadCementLibrary** library, const char* fileName, int cacheSize, int unk1, int unk2);

// Header-level statics seen in many game TUs (each TU has its own copy).
struct UnkHandle {
    UnkHandle() : m_id(-1) {}
    int m_id;     // 0x0
    int m_unk4;   // 0x4
};
static rmt::Vector s_unkVector0(0.0f, 1.0f, 0.0f);
static UnkHandle s_unkHandle;
static rmt::Vector s_unkVector1(0.0f, 0.0f, 0.0f);
static rmt::Vector s_unkVector2(0.0f, 0.0f, 0.0f);

// @data 0x802A18D0 s_sectionName
static const char* s_sectionName = "LoadScreen";


// 0x8004F888
// NONMATCHING: frame/stack-slot layout only (the view temp sits 8 bytes lower); code identical
LoadManager::LoadManager()
    : m_active(false), m_elapsed(0), m_logosDone(false), m_guiLoaded(false), m_mode(0), m_view(0),
      m_camera(0), m_logo0(0), m_eaLogo(0), m_foxLogo(0), m_logo(0), m_loadText(0), m_shape(0),
      m_controller(0) {
    tView* view = new tView;
    m_view = view;
    m_view->AddRef();
    m_view->SetClearColour(tColour(0, 0, 0, 0));
    m_view->SetBackgroundColour(tColour(0x80, 0x80, 0x80, 0xFF));
    m_view->m_clearMask = 7;
    m_camera = new tCamera;
    m_camera->AddRef();
    m_camera->SetFarPlane(10.0f);
    m_camera->SetNearPlane(0.1f);
    m_camera->SetFOV(1.5707f, 1.33333f);
    m_view->SetCamera(m_camera);
}

// 0x8004FA30
LoadManager::~LoadManager() {
    fn_80150154(GetContext()->GetInventory(), s_sectionName);
    fn_8015A4C0(m_view);
    fn_8015A4C0(m_camera);
}

// 0x8004FADC
void LoadManager::Init() {
    fn_80150090(GetContext()->GetInventory(), s_sectionName);
    lbl_80269D84.AddListener(this, 1, 0);
    lbl_80269D84.AddListener(this, 2, 0);
    lbl_80269D84.AddListener(this, 0, 0);
    lbl_8026A1E4.SetUnk50((CGuiSystemUnk50*)static_cast<IGuiLoadingCallback*>(this));
}

// 0x8004FBA0
void LoadManager::OnUpdate(FlowServer*, int, unsigned int elapsedMs, unsigned int, unsigned int state, int) {
    if (state == 0x2000) {
        lbl_80269D14.ResetState(2, false);
    } else if (state == 0x800) {
        UpdateLoadScreen(elapsedMs);
    }
}

// 0x8004FBEC
void LoadManager::OnUpdate2(FlowServer*, int, unsigned int elapsedMs, unsigned int, unsigned int, unsigned int, int) {
    switch (m_mode) {
    case 1:
        UpdateLogos(elapsedMs);
        break;
    case 2:
    case 3:
        UpdateLoadScreen(elapsedMs);
        break;
    }
}

// 0x8004FC38
void LoadManager::OnEnter(FlowServer*, int, unsigned int, unsigned int, int) {}

// 0x8004FC3C
bool LoadManager::OnInput(FlowServer*, int, unsigned int oldState, unsigned int newState, int) {
    if (!(oldState & 0x2000) && (newState & 0x2000)) {
        if (m_logosDone && m_guiLoaded) {
            return true;
        }
        return false;
    }
    return true;
}

// 0x8004FC7C
void LoadManager::OnLeave(FlowServer*, int, unsigned int, unsigned int, int) {}

struct LoadStateEventData {
    unsigned int m_newState; // 0x0
    unsigned int m_oldState; // 0x4
};

// 0x8004FC80
void LoadManager::HandleEvent(int id, void* data, unsigned int) {
    LoadStateEventData* event = (LoadStateEventData*)data;
    switch (id) {
    case 1:
        if ((event->m_newState & 0x8000) && (event->m_oldState & 0x2000)) {
            m_mode = 1;
            LoadLogos();
        }
        if ((event->m_newState & 0x400c) && (event->m_oldState & 0x13f0)) {
            m_mode = 2;
            LoadLoadScreen();
        }
        break;
    case 0:
        if ((event->m_newState & 0x13f0) && (event->m_oldState & 0x480c)) {
            m_mode = 3;
            LoadLoadScreen();
        }
        if (m_mode != 0) {
            m_active = true;
        }
        break;
    case 2:
        if ((event->m_newState & 0x13f0) && (event->m_oldState & 0x800)) {
            m_mode = 2;
        } else if (m_mode != 0) {
            m_active = false;
            GetContext()->GetRenderContext()->vf17C();
            fn_801503B8(GetContext()->GetInventory(), s_sectionName);
            switch (m_mode) {
            case 1:
                UnloadLogos();
                break;
            case 2:
            case 3:
                UnloadLoadScreen();
                break;
            }
            m_mode = 0;
        }
        break;
    }
}

// 0x8004FE0C
void LoadManager::fn_8004AAB0(int) {
    m_guiLoaded = true;
}

// 0x8004FE18
// NONMATCHING: frame 0x110 vs 0x120 (two inline-temp slots missing); code identical
void LoadManager::LoadLogos() {
    IRadCementLibrary* library;
    fn_801DA9AC(&library, "loading.rcf", 0, 0, 0);
    library->WaitForCompletion();
    fn_80150674(GetContext()->GetInventory(), s_sectionName);
    tImageHandler* handler = (tImageHandler*)GetContext()->GetLoadManager()->GetHandler("png");
    int format = handler->GetLoadType();
    handler->SetLoadType(2);
    handler->SetFullPath(true);
    char eaName[] = "ea_logo.png";
    {
        tFileFTT* file = new tFileFTT(eaName, true);
        file->AddRef();
        GetContext()->GetLoadManager()->Load(file, 0);
        file->Release();
    }
    m_eaLogo = GetContext()->GetInventory()->tEntityStore::Find<tSprite>(eaName);
    m_eaLogo->AddRef();
    char foxName[] = "fox_logo.png";
    {
        tFileFTT* file = new tFileFTT(foxName, true);
        file->AddRef();
        GetContext()->GetLoadManager()->Load(file, 0);
        file->Release();
    }
    m_foxLogo = GetContext()->GetInventory()->tEntityStore::Find<tSprite>(foxName);
    m_foxLogo->AddRef();
    handler->SetLoadType(format);
    fn_80150754(GetContext()->GetInventory());
    library->Release();
}

// 0x800500F0
void LoadManager::UnloadLogos() {
    if (m_logo0) {
        fn_8015A4C0(m_logo0);
        m_logo0 = 0;
    }
    if (m_eaLogo) {
        fn_8015A4C0(m_eaLogo);
        m_eaLogo = 0;
    }
    if (m_foxLogo) {
        fn_8015A4C0(m_foxLogo);
        m_foxLogo = 0;
    }
}

// 0x80050160
void LoadManager::UpdateLogos(unsigned int elapsedMs) {
    if (m_active) {
        if (m_elapsed < 7650 || m_guiLoaded) {
            m_elapsed += elapsedMs;
        }
        DrawLogos();
    }
}

// 0x800501B0
// NONMATCHING: frame 0x78 vs 0xA8 and r30 saved but unused in the original (an inline helper
// whose argument was propagated away); the colour temps sit in 8-byte slots there
void LoadManager::DrawLogos() {
    tPlatform::Get()->m_context->BeginFrame();
    m_view->BeginRender();
    unsigned int t = m_elapsed;
    if (t < 3000) {
        if (t < 3350) {
            int alpha = (int)(255.0f * ((float)(t - 3000) / 350.0f));
            m_eaLogo->SetColour(tColour(0xFF, 0xFF, 0xFF, alpha));
        } else if (t > 2650) {
            int alpha = (int)(255.0f * (1.0f - (float)(t - 2650) / 350.0f));
            m_eaLogo->SetColour(tColour(0xFF, 0xFF, 0xFF, alpha));
        }
        DrawSprite(m_eaLogo, 0.0f, 0.0f);
    } else if (t < 5500) {
        if (t < 3350) {
            int alpha = (int)(255.0f * ((float)(t - 3000) / 350.0f));
            m_foxLogo->SetColour(tColour(0xFF, 0xFF, 0xFF, alpha));
        } else if (t > 5150) {
            int alpha = (int)(255.0f * (1.0f - (float)(t - 5150) / 350.0f));
            m_foxLogo->SetColour(tColour(0xFF, 0xFF, 0xFF, alpha));
        }
        DrawSprite(m_foxLogo, 0.0f, 0.0f);
    } else {
        m_logosDone = true;
    }
    m_view->EndRender();
    tPlatform::Get()->m_context->EndFrame(true);
    GetContext()->GetRenderContext()->vf17C();
}

// 0x8005041C
// NONMATCHING: frame 0x1C0 vs 0x1D0 (two inline-temp slots missing); code identical
void LoadManager::LoadLoadScreen() {
    IRadCementLibrary* library;
    fn_801DA9AC(&library, "loading.rcf", 0, 0, 0);
    library->WaitForCompletion();
    fn_80150674(GetContext()->GetInventory(), s_sectionName);
    {
        tFileFTT* file = new tFileFTT("load.p3d", true);
        file->AddRef();
        GetContext()->GetLoadManager()->Load(file, 0);
        file->Release();
    }
    m_controller = GetContext()->GetInventory()->tEntityStore::Find<tMultiController>("MasterController");
    m_controller->AddRef();
    m_controller->m_cycle = true;
    m_controller->SetFrame(0.0f);
    m_shape = GetContext()->GetInventory()->tEntityStore::Find<tDrawable>("loadscreenShape");
    m_shape->AddRef();
    tImageHandler* handler = (tImageHandler*)GetContext()->GetLoadManager()->GetHandler("png");
    int format = handler->GetLoadType();
    handler->SetLoadType(2);
    handler->SetFullPath(true);
    char logoName[] = "logo.png";
    {
        tFileFTT* file = new tFileFTT(logoName, true);
        file->AddRef();
        GetContext()->GetLoadManager()->Load(file, 0);
        file->Release();
    }
    m_logo = GetContext()->GetInventory()->tEntityStore::Find<tSprite>(logoName);
    m_logo->AddRef();
    const char* languages[] = { "e", "u", "g", "f", "s", "i", "j" };
    char textName[32];
    sprintf(textName, "loadtxt%s.png", languages[lbl_80269DA4.GetLanguage()]);
    {
        tFileFTT* file = new tFileFTT(textName, true);
        file->AddRef();
        GetContext()->GetLoadManager()->Load(file, 0);
        file->Release();
    }
    m_loadText = GetContext()->GetInventory()->tEntityStore::Find<tSprite>(textName);
    m_loadText->AddRef();
    handler->SetLoadType(format);
    fn_80150754(GetContext()->GetInventory());
    library->Release();
}

// 0x80050884
void LoadManager::UnloadLoadScreen() {
    if (m_controller) {
        fn_8015A4C0(m_controller);
        m_controller = 0;
    }
    if (m_shape) {
        fn_8015A4C0(m_shape);
        m_shape = 0;
    }
    if (m_logo) {
        fn_8015A4C0(m_logo);
        m_logo = 0;
    }
    if (m_loadText) {
        fn_8015A4C0(m_loadText);
        m_loadText = 0;
    }
}

// 0x8005090C
void LoadManager::UpdateLoadScreen(unsigned int elapsedMs) {
    if (m_active) {
        m_controller->Advance((float)elapsedMs, true);
        DrawLoadScreen();
    }
}

// 0x80050978
void LoadManager::DrawLoadScreen() {
    tPlatform::Get()->m_context->BeginFrame();
    m_view->BeginRender();
    DrawSprite(m_logo, 0.0f, 0.0f);
    DrawSprite(m_loadText, -0.25f, 0.2f);
    GetContext()->GetRenderContext()->PushState(-1);
    GetContext()->GetRenderContext()->EnableZBuffer(1);
    GetStack()->Push();
    GetStack()->Translate(2.0f, -2.0f, 5.0f);
    m_shape->Display();
    GetStack()->Pop();
    GetContext()->GetRenderContext()->PopState(-1);
    m_view->EndRender();
    tPlatform::Get()->m_context->EndFrame(true);
    GetContext()->GetRenderContext()->vf17C();
}

// 0x80050AF0
// NONMATCHING: frame 0x150 vs 0x138, and the half-extent multiply has its operands swapped
void LoadManager::DrawSprite(tSprite* sprite, float x, float y) {
    GetContext()->GetRenderContext()->PushState(1);
    GetContext()->GetRenderContext()->PushState(2);
    GetContext()->GetRenderContext()->EnableZBuffer(0);
    GetContext()->GetRenderContext()->SetProjectionMode(1);
    GetContext()->GetRenderContext()->SetAlphaRef(1.0f / 127.0f);
    int cullMode = GetContext()->GetRenderContext()->GetCullMode();
    GetContext()->GetRenderContext()->SetCullMode(0);
    GetContext()->GetRenderContext()->SetProjection(0.4f, 10.0f, 1.5707f, 1.33f);
    GetStack()->Push();
    GetStack()->LoadIdentity();
    GetStack()->Translate(x, y, 0.5f);
    tBox3D box;
    sprite->GetBoundingBox(&box);
    GetStack()->Translate(-((box.m_high[0] - box.m_low[0]) * 0.5f), -((box.m_high[1] - box.m_low[1]) * 0.5f), 0.0f);
    sprite->Display();
    GetStack()->Pop();
    GetContext()->GetRenderContext()->SetCullMode(cullMode);
    GetContext()->GetRenderContext()->PopState(1);
    GetContext()->GetRenderContext()->PopState(2);
}

// 0x80050DAC
// @rename 0x80050DAC __sinit_LoadManager_cpp

// (merged from game/LoadManager_2.cpp)
// @rename 0x80050DE8 @4@HandleEvent__11LoadManagerFiPvUi
// @rename 0x80050DF0 @4@__dt__11LoadManagerFv
// @rename 0x80050DF8 @12@fn_8004AAB0__11LoadManagerFi
// (merged from game/LoadManager_3.cpp)
// @rename 0x80050E34 GetName__11LoadManagerFv
