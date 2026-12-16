#ifndef GAME_CNISMANAGER_H
#define GAME_CNISMANAGER_H

// The CNisManager TU: .text 0x8004D8E0-0x8004E470 (it also covers game/CNisManager_2.cpp and
// pure3d/tSafeEntityCaster_tCameraAnimationController_.cpp), .data 0x8020B8C8-0x8020BC80.
// Loads a NIS file asynchronously, builds the CNis from the loaded objects and plays it in a
// render view. The single instance is the global lbl_8026A260.

#include "game/CNis.h"

#include "game/Task.h"

// TODO(header): pure3d loaders and file stream used by CNisManager
class tFileStream {
public:
    tFileStream(const char* name, bool sync); // 0x801482F0
    unsigned char m_pad0[0x74];
};

class tFrameControllerLoader {
public:
    class Handler : public tRefCounted {
    public:
        Handler() {}
        virtual ~Handler() {} // 0x8004DAC8 (weak)
        virtual void vf0C() = 0;
        virtual void vf10() = 0;
    };
};

namespace Scenegraph {
class TransformFrameControllerLoader : public tFrameControllerLoader::Handler {
public:
    TransformFrameControllerLoader() {}
    virtual ~TransformFrameControllerLoader();
    virtual void vf0C();
    virtual void vf10();
};
}

extern "C" unsigned long long fn_80146F38(const char* name);       // tName::MakeUID
extern "C" void fn_80150090(tInventory* inventory, const char* section); // add section
extern "C" void fn_80150154(tInventory* inventory, const char* section); // delete section
extern "C" void fn_801503B8(tInventory* inventory, const char* section); // remove section elements
extern "C" void* fn_80152B44(tLoadManager* manager);                // P3D file handler
extern "C" void fn_80151FF8(void* fileHandler, void* chunkHandler); // add chunk handler
extern "C" void fn_80192324(void* self);  // chunk loader ctor (size 0x20)
extern "C" void fn_801901F8(void* self);  // chunk loader ctor (size 0x18)
extern "C" void fn_80165DCC(void* self);  // tFrameControllerLoader ctor (size 0x20)
extern "C" void fn_80165F20(void* loader, tFrameControllerLoader::Handler* handler); // AddHandler
// end TODO(header)

// TODO(header): render view (lbl_8026A700.m_view0 / m_view1)
struct tView;
extern "C" void fn_80164624(tView* view, float x0, float y0, float x1, float y1); // set window
struct cRenderView {
    unsigned char m_pad0[0x4];
    tView* m_view;     // 0x4
    tCamera* m_camera; // 0x8
    unsigned char m_padC[0x98];
    bool m_unkA4;      // 0xA4

    tView* GetView() { return m_view; }
    void SetUnkA4(bool b) { m_unkA4 = b; }
    tCamera* GetCamera() { return m_camera; }
    void SetWindow(float x0, float y0, float x1, float y1) { fn_80164624(m_view, x0, y0, x1, y1); }
};
extern "C" unsigned int fn_8005EA30(cRenderView* view, IRenderable* renderable, int pass, int priority);
extern "C" void fn_8005EAAC(cRenderView* view, unsigned int handle);
extern "C" void fn_8005E7CC(cRenderView* view, tCamera* camera); // set camera
extern "C" void fn_801646D8(tView* view);                         // remove the light group
extern "C" void fn_80150FA0(tLightGroup* lights, tView* view);    // add the light group

// render engine (global lbl_8026A700, size 0x22C)
struct cRenderEngine {
    unsigned char m_pad0[0x14];
    cRenderView* m_view0;       // 0x14 (full screen)
    cRenderView* m_view1;       // 0x18
    unsigned char m_pad1C[0xF0];
    int m_width;                // 0x10C
    int m_height;               // 0x110
    unsigned char m_pad114[0x118];

    cRenderView* GetFullView() { return m_view0; }
    cRenderView* GetSplitView() { return m_view1; }
    int GetWidth() { return m_width; }
    int GetHeight() { return m_height; }
};
extern "C" cRenderEngine lbl_8026A700;
extern "C" void fn_8005B3F8(cRenderEngine* engine); // single view layout
extern "C" void fn_8005B444(cRenderEngine* engine); // second view layout
// end TODO(header)

// Called once a NIS file has been loaded and its CNis built.
class INisLoadAsyncCallback {
public:
    virtual void OnNisLoaded() = 0;
};

// Called once a NIS has played to its end.
class INisPlayCallback {
public:
    virtual void OnNisDone() = 0;
};

// Receives the CNis while it is being built (real name unknown).
class INisSetupCallback {
public:
    virtual void OnNisSetup(CNis* nis) = 0;
};

// Play states (m_playState)
enum {
    kNisPlaying = 1,
    kNisStopped = 2
};

// vtable 0x8020BA98: Task part { dtor, Update, ..., GetName } + AsyncDone part { Done }. size 0x60
class CNisManager : public Task, public tLoadManager::AsyncDone {
public:
    CNisManager();                                         // 0x8004D8E0
    virtual ~CNisManager();                                // 0x8004D940
    void Init();                                           // 0x8004D9A4
    virtual void OnUpdate(FlowServer* server, int id, unsigned int elapsedMs, unsigned int update, unsigned int mask, int userData); // 0x8004DB2C
    virtual void OnUpdate2(FlowServer* server, int id, unsigned int x, unsigned int y, unsigned int a, unsigned int b, int userData);                            // 0x8004DBBC
    virtual void OnEnter(FlowServer* server, int id, unsigned int oldState, unsigned int newState, int userData);                            // 0x8004DBC0
    virtual bool OnInput(FlowServer* server, int id, unsigned int newState, unsigned int oldState, int userData); // 0x8004DBC4
    virtual void OnLeave(FlowServer* server, int id, unsigned int newState, unsigned int oldState, int userData); // 0x8004DBCC
    void Load(const char* file, const char* drawable, const char* controller, const char* camera,
              const char* cameraController, const char* lights, INisLoadAsyncCallback* loadCallback,
              INisSetupCallback* setupCallback);       // 0x8004DC60
    virtual void Done(int status);                         // 0x8004DD64
    void CancelLoad();                                     // 0x8004E018
    void SetViewport(int left, int top, int right, int bottom); // 0x8004E06C
    void SetFullViewport();                                // 0x8004E148
    bool Play(rmt::Vector position, bool cycle, INisPlayCallback* callback); // 0x8004E180
    bool Finish();                                         // 0x8004E288
    void SetView(cRenderView* view) { m_view = view; }
    bool Stop();                                           // 0x8004E2AC
    virtual const char* GetName() { return "NIS Manager"; }

    // 0x0 Task vptr, 0x4 AsyncDone vptr
    cRenderView* m_view;                      // 0x8
    CNis* m_nis;                              // 0xC
    unsigned int m_renderHandle;              // 0x10 (-1: not in the render view)
    INisSetupCallback* m_setupCallback;       // 0x14
    INisLoadAsyncCallback* m_loadCallback;    // 0x18
    INisPlayCallback* m_playCallback;         // 0x1C
    unsigned long long m_drawableUID;         // 0x20
    unsigned long long m_controllerUID;       // 0x28
    unsigned long long m_cameraUID;           // 0x30
    unsigned long long m_cameraControllerUID; // 0x38
    unsigned long long m_lightsUID;           // 0x40
    bool m_loading;                           // 0x48
    int m_loadRequest;                        // 0x4C
    int m_playState;                          // 0x50
    unsigned int m_elapsed;                   // 0x54
    tCamera* m_savedCamera;                   // 0x58
    bool m_initialised;                       // 0x5C
};

extern "C" CNisManager lbl_8026A260;
extern "C" const char lbl_801FCC58[]; // inventory section name

#endif
