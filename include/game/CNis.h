#ifndef GAME_CNIS_H
#define GAME_CNIS_H

// The CNis TU: .text 0x8004C6C4-0x8004CD18, .data 0x8020B3B0-0x8020B420.
// A NIS ("non-interactive sequence", the in-engine cutscenes) instance: a multi-controller
// animating a drawable, plus optional event/camera/light objects.

// TODO(header): rmt::Vector / rmt::Matrix (radmath)
#include "radmath/radmath.hpp"
extern "C" void fn_801A24CC(rmt::Matrix* matrix, const rmt::Vector& v); // FillTranslate
// end TODO(header)

// TODO(header): pure3d stand-ins used by the NIS code
#ifndef NIS_PURE3D_TODO
#define NIS_PURE3D_TODO
#include "pure3d/tRefCounted.h"

class tEntity : public tRefCounted {
public:
    unsigned long long GetUID() const { return m_uid; }
    unsigned long long m_uid; // 0x8
};

class tDrawable : public tEntity {
public:
    virtual void Display(); // +0xC
};

class tFrameController : public tEntity {
public:
    virtual void Advance(float deltaTime, bool update); // +0xC
    virtual void vf10();
    virtual void vf14();
    virtual void SetFrame(float frame); // +0x18
    virtual float GetFrame();           // +0x1C
    float GetNumFrames() const { return m_numFrames; }
    float GetFramerate() const { return m_framerate; }
    bool GetCycle() const { return m_cycle; }

    unsigned char m_pad10[0x4];
    float m_numFrames;          // 0x14
    unsigned char m_pad18[0x8];
    float m_framerate;          // 0x20
    unsigned char m_pad24[0x4];
    bool m_cycle;               // 0x28
};

class tMultiController : public tFrameController {};
class tAnimationFrameController : public tFrameController {};
class tBlendFrameController : public tFrameController {};
class tCameraAnimationController : public tFrameController {};
class tCamera : public tEntity {};
class tLightGroup : public tEntity {};

class tSafeEntityCasterBase {
public:
    tSafeEntityCasterBase() {}
    virtual tEntity* Cast(tEntity* entity) = 0;
};

template <class T>
class tSafeEntityCaster : public tSafeEntityCasterBase {
public:
    virtual tEntity* Cast(tEntity* entity) { return dynamic_cast<T*>(entity); }
};

class tInventory {
public:
    virtual void vf08();
#ifdef PORT
    virtual void port_dtor_slot_vf08(); // GCC's second destructor slot
#endif
    virtual tEntity* Find(tSafeEntityCasterBase* caster, unsigned long long uid); // +0xC

    template <class T>
    T* Find(unsigned long long uid) {
        tSafeEntityCaster<T> caster;
        return (T*)Find(&caster, uid);
    }
};

class tLoadManager {
public:
    class AsyncDone {
    public:
        virtual void Done(int status) = 0;
    };
};

class tFile;
extern "C" int fn_80152708(tLoadManager* manager, tFile* file, const char* section,
                           tLoadManager::AsyncDone* done, int, int); // load async
extern "C" void fn_80152870(tLoadManager* manager, int request, int);  // cancel

class pddiRenderContext {
public:
    virtual void vf08();
    virtual void vf0C();
    virtual void vf10();
    virtual void vf14();
#ifdef PORT
    virtual void port_dtor_slot_vf14(); // GCC's second destructor slot
#endif
    virtual void vf18();
    virtual void vf1C();
    virtual void vf20();
    virtual void vf24();
    virtual void vf28();
    virtual void vf2C();
    virtual void vf30();
    virtual void vf34();
    virtual void vf38();
    virtual void vf3C();
    virtual void vf40();
    virtual void vf44();
    virtual void vf48();
    virtual void vf4C();
    virtual void vf50();
    virtual void vf54();
    virtual void vf58();
    virtual void vf5C();
    virtual void vf60();
    virtual void vf64();
    virtual void vf68();
    virtual void vf6C();
    virtual void vf70();
    virtual void vf74();
    virtual void vf78();
    virtual void vf7C();
    virtual void vf80();
    virtual void vf84();
    virtual void vf88();
    virtual void vf8C();
    virtual void vf90();
    virtual void vf94();
    virtual void vf98();
    virtual void vf9C();
    virtual void vfA0();
    virtual void vfA4();
    virtual void vfA8();
    virtual void vfAC();
    virtual void vfB0();
    virtual void vfB4();
    virtual void vfB8();
    virtual void vfBC();
    virtual void vfC0();
    virtual void vfC4();
    virtual void vfC8();
    virtual void vfCC();
    virtual void SetZWrite(int enable);   // +0xD0
    virtual int GetZWrite();              // +0xD4
    virtual void vfD8();
    virtual void vfDC();
    virtual void SetZCompare(int mode);   // +0xE0
    virtual void vfE4();
    virtual void vfE8();
    virtual void vfEC();
    virtual void vfF0();
    virtual void vfF4();
    virtual void vfF8();
    virtual void vfFC();
    virtual void vf100();
    virtual void vf104();
    virtual void vf108();
    virtual void vf10C();
    virtual void vf110();
    virtual void vf114();
    virtual void vf118();
    virtual void vf11C();
    virtual void vf120();
    virtual void vf124();
    virtual void vf128();
    virtual void vf12C();
    virtual void vf130();
    virtual void vf134();
    virtual void vf138();
    virtual void vf13C();
    virtual void vf140();
    virtual void vf144();
    virtual void SetCullMode(int mode);   // +0x148
    virtual void vf14C();
    virtual void vf150();
    virtual void vf154();
    virtual void vf158();
    virtual void vf15C();
    virtual void vf160();
    virtual void vf164();
    virtual void vf168();
    virtual void PushState(int state);    // +0x16C
    virtual void PopState(int state);     // +0x170
    virtual void vf174();
    virtual void vf178();
    virtual void EndTiming();             // +0x17C (meaning guessed)
};

class tMatrixStack {
public:
    virtual void vf08();
#ifdef PORT
    virtual void port_dtor_slot_vf08(); // GCC's second destructor slot
#endif
    virtual void vf0C();
    virtual void LoadIdentity();                  // +0x10
    virtual void Push();                          // +0x14
    virtual void Pop();                           // +0x18
    virtual void Multiply(const rmt::Matrix& m);  // +0x1C
};

struct tContextData;
extern "C" tMatrixStack* fn_80143198(tContextData* ctx, int i); // matrix stack accessor
struct tContextData {
    pddiRenderContext* GetPddi() { return m_renderContext; }
    tMatrixStack* GetStack() { return fn_80143198(this, 0); }
    tInventory* GetInventory() { return m_inventory; }
    tLoadManager* GetLoadManager() { return m_loadManager; }

    tInventory* m_inventory;             // 0x0
    tLoadManager* m_loadManager;         // 0x4
    unsigned char m_pad8[0xE4];          // 0x8
    pddiRenderContext* m_renderContext;  // 0xEC
};

struct tContext {
    tContextData* GetData() { return m_data; }

    tContextData* m_data; // 0x0
};

extern "C" tContext* fn_801402F0();                             // p3d context accessor
inline pddiRenderContext* P3dPddi() { return fn_801402F0()->GetData()->GetPddi(); }
inline tMatrixStack* P3dStack() { return fn_80143198(fn_801402F0()->GetData(), 0); }
inline tContextData* P3dContext() { return fn_801402F0()->GetData(); }

template <class T>
inline T* P3dFind(unsigned long long uid) {
    return fn_801402F0()->GetData()->GetInventory()->Find<T>(uid);
}
#endif
// end TODO(header)

extern "C" unsigned int fn_801E389C(); // radTimeGetMilliseconds
extern "C" void fn_8016CED4(tFrameController* controller, class tEventOrigin* origin);

// TODO(header): IRenderable (vtable { dtor, Display })
#ifndef GAME_IRENDERABLE_DECLARED
#define GAME_IRENDERABLE_DECLARED
class IRenderable {
public:
    virtual ~IRenderable() {}
    virtual void Display() = 0;
};
#endif
// end TODO(header)

// TODO(header): tEventOrigin (pure3d); its one virtual is the weak 0x8004CD10
class tEventOrigin {
public:
    virtual int vf08() { return 0; }
};
// end TODO(header)

// vtable 0x8020B3E0: { dtor, Display } + tEventOrigin part { vf08 }. size 0x70
class CNis : public IRenderable, public tEventOrigin {
public:
    CNis(tMultiController* controller, tDrawable* drawable, tFrameController* eventController); // 0x8004C6C4
    virtual ~CNis();                                       // 0x8004C774
    void Start();                                          // 0x8004C880
    void SetPosition(const rmt::Vector& position);         // 0x8004C95C
    virtual void Display();                                // 0x8004C980
    void Update(unsigned int elapsed);                     // 0x8004CB14
    bool IsDone();                                         // 0x8004CC3C
    void Advance(float dt) {
        if (m_controller) {
            m_controller->Advance(dt, true);
        }
    }
    void SetCycle(bool cycle);                             // 0x8004CCB8
    tCamera* GetCamera() { return m_camera; }
    tLightGroup* GetLights() { return m_lights; }
    virtual int vf08() { return 0; }                       // 0x8004CD08

    // 0x0 IRenderable vptr, 0x4 tEventOrigin vptr
    rmt::Matrix m_transform;                    // 0x8
    tDrawable* m_drawable;                      // 0x48
    tMultiController* m_controller;             // 0x4C
    tFrameController* m_eventController;        // 0x50
    tCamera* m_camera;                          // 0x54
    tCameraAnimationController* m_cameraController; // 0x58
    tLightGroup* m_lights;                      // 0x5C
    unsigned long long m_uid;                   // 0x60
    unsigned int m_startTime;                   // 0x68
};

#endif
