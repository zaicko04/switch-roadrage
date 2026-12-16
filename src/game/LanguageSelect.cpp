// The LanguageSelect TU: .text 0x800C8298-0x800C8E14 (the __sinit is 0x800C8DC8), .data
// 0x8023A578-0x8023A6A8, .sdata 0x802A3C70-0x802A3CB8.
// UNIT-NOTE: the provisional units LanguageSelect.cpp (0x800C8298-0x800C8E04) and
// LanguageSelect_2.cpp (0x800C8E04-0x800C8E14: the in-class OnUpdate2 / GetName emitted weak after
// the __sinit) are this one TU. LanguageSelect_2.cpp includes this file so the tool can check its
// range.
#include "game/LanguageSelect.h"
#include "game/GameLoopInfo.h"
#include "radmath/radmath.hpp"

// pure3d: context, view, point camera, sprite, inventory, load manager, png handler, file
#define PURE3D_SAFECASTER_CTOR_OUTOFLINE // the tSafeEntityCasterBase ctor is called out of line
#include "pure3d/tColour.h"
#include "pure3d/tEntityStore.h"
#include "pure3d/tLoadManager.h"
#include "pure3d/tImageHandler.h"
#include "pure3d/tFileFTT.h"
#include "pure3d/tSprite.h"
#include "pure3d/tView.h"
#include "pure3d/tPointCamera.h"
#include "pure3d/tMatrixStack.h"
#include "pddi/pddiRenderContext.h"

// The p3d::context-style inlines this TU goes through (each named local is a stack slot).
inline tContext* p3dData() {
    tPlatform* platform = tPlatform::Get();
    tContext* context = platform->m_context;
    return context;
}
inline pddiRenderContext* p3dPddi() {
    pddiRenderContext* pddi = p3dData()->m_renderContext;
    return pddi;
}
inline pddiRenderContext* p3dPddiD() { return p3dData()->m_renderContext; }
inline tInventory* p3dInventory() {
    tInventory* inventory = p3dData()->m_inventory;
    return inventory;
}
inline tLoadManager* p3dLoadManager() {
    tLoadManager* manager = p3dData()->m_loadManager;
    return manager;
}
inline tMatrixStack* p3dStack() { return p3dData()->GetMatrixStack(0); }


// TODO(header): IRadCementLibrary (radcore)
class IRadCementLibrary {
public:
    virtual void vf08();
    virtual void Release(); // 0xC
    virtual void vf10();
    virtual void vf14();
    virtual void vf18();
    virtual void vf1C();
    virtual void vf20();
    virtual void WaitForCompletion(); // 0x24
};
extern "C" void fn_801DA9AC(IRadCementLibrary** library, const char* fileName, int cacheSize,
                            int unk1, int unk2);
// end TODO(header)

extern "C" GameLoop lbl_80269D14;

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

// TODO(header): header-level constants of an unknown header (CGameSettings, TireSFX, CGuiScreenOptions
// have the same ones)
static const unsigned int s_unkFlags[8] = {
    0x1, 0x4, 0x20, 0x40, 0x800, 0x1000, 0x2000, 0x4000,
};
static const char s_unkBuffer[256] = {0};
// end TODO(header)

// The inventory section the flags are loaded into (dtk mislabels it __RTTI__14LanguageSelect).
// @data 0x802A3C70 s_section
static const char* s_section = "LanguageSelect";

template <class T>
inline void tRelease(T*& object) {
    if (object) {
        fn_8015A4C0(object);
        object = 0;
    }
}

// 0x800C8298
LanguageSelect::LanguageSelect() : m_view(0), m_camera(0), m_selection(0), m_done(false), m_time(0) {
    for (int i = 0; i < 5; i++) {
        m_flags[i] = 0;
    }
}

// 0x800C82E0
LanguageSelect::~LanguageSelect() {}

// 0x800C833C
// NONMATCHING: code identical; reloc names only (p3dPddiD call sites pick the accessor slot count)
void LanguageSelect::OnUpdate(FlowServer*, int, unsigned int elapsedMs, unsigned int, unsigned int, int) {
    m_time += elapsedMs;
    if (m_done) {
        lbl_80269D14.ResetState(0x8000, false);
    } else if (m_time > 1000) {
        p3dData()->BeginFrame();
        m_view->BeginRender();
        p3dPddi()->PushState(1);
        p3dPddi()->PushState(2);
        p3dPddi()->EnableZBuffer(false);
        p3dPddi()->SetProjectionMode(1);
        p3dPddi()->SetAlphaRef(1.0f / 127.0f);
        p3dPddiD()->SetCullMode(0);
        p3dPddi()->SetProjection(0.4f, 10.0f, 1.5707f, 1.33f);
        p3dStack()->Push();
        p3dStack()->LoadIdentity();
        p3dStack()->Translate(0.0f, 0.0f, 0.5f);
        tBox3D box;
        char pad[4]; // frame filler
        m_flags[m_selection]->GetBoundingBox(&box);
        p3dStack()->Translate(-((box.m_high[0] - box.m_low[0]) / 2.0f),
                              -((box.m_high[1] - box.m_low[1]) / 2.0f), 0.0f);
        m_flags[m_selection]->Display();
        p3dStack()->Pop();
        p3dPddiD()->PopState(1);
        p3dPddiD()->PopState(2);
        m_view->EndRender();
        p3dData()->EndFrame(true);
    }
}

// 0x800C861C
void LanguageSelect::OnEnter(FlowServer*, int, unsigned int, unsigned int, int) {}

// 0x800C8620
// NONMATCHING: frame 0x260 vs 0x280; stack offsets only: Find<tSprite> casters 0xC apart vs 8 (FindUID u64 param slot), caller locals 0x1C lower, 4 unexplained bytes above `library` (OnUpdate has the same top gap); code otherwise identical
bool LanguageSelect::OnInput(FlowServer*, int, unsigned int, unsigned int newState, int) {
    if (newState & 0x10000) {
        IRadCementLibrary* library;
        fn_801DA9AC(&library, "loading.rcf", 0, 0, 0);
        library->WaitForCompletion();
        fn_80150090(p3dInventory(), s_section);
        fn_80150674(p3dInventory(), s_section);
        tImageHandler* handler = (tImageHandler*)p3dLoadManager()->GetHandler("png");
        int format = handler->GetLoadType();
        handler->SetLoadType(2);
        handler->SetFullPath(true);

        m_view = new tView;
        m_view->AddRef();
        m_view->SetClearColour(tColour(0, 0, 0, 0xFF));
        m_view->SetBackgroundColour(tColour(0x80, 0x80, 0x80, 0xFF));
        m_view->m_clearMask = 7;
        rmt::Vector position(0.0f, 0.0f, -300.0f);
        m_camera = new tPointCamera;
        m_camera->AddRef();
        m_camera->SetPosition(position);
        m_view->SetCamera(m_camera);

        char english[] = "cflage.png";
        char french[] = "cflagf.png";
        char german[] = "cflagg.png";
        char italian[] = "cflagi.png";
        char spanish[] = "cflags.png";

        tFileFTT* file = new tFileFTT(english, true);
        file->AddRef();
        p3dLoadManager()->Load(file, 0);
        file->Release();
        m_flags[0] = p3dInventory()->tEntityStore::Find<tSprite>(english);
        m_flags[0]->AddRef();

        file = new tFileFTT(french, true);
        file->AddRef();
        p3dLoadManager()->Load(file, 0);
        file->Release();
        m_flags[1] = p3dInventory()->tEntityStore::Find<tSprite>(french);
        m_flags[1]->AddRef();

        file = new tFileFTT(german, true);
        file->AddRef();
        p3dLoadManager()->Load(file, 0);
        file->Release();
        m_flags[2] = p3dInventory()->tEntityStore::Find<tSprite>(german);
        m_flags[2]->AddRef();

        file = new tFileFTT(italian, true);
        file->AddRef();
        p3dLoadManager()->Load(file, 0);
        file->Release();
        m_flags[3] = p3dInventory()->tEntityStore::Find<tSprite>(italian);
        m_flags[3]->AddRef();

        file = new tFileFTT(spanish, true);
        file->AddRef();
        p3dLoadManager()->Load(file, 0);
        file->Release();
        m_flags[4] = p3dInventory()->tEntityStore::Find<tSprite>(spanish);
        m_flags[4]->AddRef();

        handler->SetLoadType(format);
        fn_80150754(p3dInventory());
        library->Release();
    }
    return true;
}

// 0x800C8C88
void LanguageSelect::OnLeave(FlowServer*, int, unsigned int oldState, unsigned int, int) {
    if (oldState & 0x10000) {
        if (m_view) {
            fn_8015A4C0(m_view);
            m_view = 0;
        }
        if (m_camera) {
            fn_8015A4C0(m_camera);
            m_camera = 0;
        }
        for (int i = 0; i < 5; i++) {
            if (m_flags[i]) {
                fn_8015A4C0(m_flags[i]);
                m_flags[i] = 0;
            }
        }
        fn_801503B8(p3dInventory(), s_section);
        fn_80150154(p3dInventory(), s_section);
    }
}

// 0x800C8D50
void LanguageSelect::Next() {
    if (m_time >= 1000) {
        m_selection++;
        if (m_selection == 5) {
            m_selection = 0;
        }
    }
}

// 0x800C8D80
void LanguageSelect::Previous() {
    if (m_time >= 1000) {
        if (m_selection == 0) {
            m_selection = 4;
        } else {
            m_selection--;
        }
    }
}

// 0x800C8DB0
void LanguageSelect::Select() {
    if (m_time >= 1000) {
        m_done = true;
    }
}

// 0x800C8DC8
// @rename 0x800C8DC8 __sinit_LanguageSelect_cpp

// (merged from game/LanguageSelect_2.cpp)
// @rename 0x800C8E04 OnUpdate2__14LanguageSelectFP10FlowServeriUiUiUiUii
// @rename 0x800C8E08 GetName__14LanguageSelectFv

// (merged from game/LanguageSelect_2.cpp)
// @rename 0x800C8E04 OnUpdate2__14LanguageSelectFP10FlowServeriUiUiUiUii
// @rename 0x800C8E08 GetName__14LanguageSelectFv
