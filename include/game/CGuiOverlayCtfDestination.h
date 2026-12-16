#ifndef GAME_CGUIOVERLAYCTFDESTINATION_H
#define GAME_CGUIOVERLAYCTFDESTINATION_H

// The TODO(header) blocks below are shared by the CGuiOverlay* headers of this group
// (CtfDestination, CtfGameOver, Destination, MissionOver, OnePlayerCountdown, OnePlayerGameOver).
#include "game/CGameSettings.h"
#include "game/EventListener.h"

extern "C" EventManager lbl_80269D84;

// TODO(header): rmt::Vector (radmath)
#include "radmath/radmath.hpp"
// end TODO(header)

#include "game/CGuiWindow.h"

// TODO(header): front-end flow state (lbl_8026A1E4); only the field written by the overlays
#ifndef GAME_GUIFLOW_TODO_OVL
#define GAME_GUIFLOW_TODO_OVL
struct GuiFlowView {
    unsigned char m_pad0[0x54];
    int m_nextScreen; // 0x54
};
extern "C" GuiFlowView lbl_8026A1E4;
#endif
// end TODO(header)

// The Scrooby / sequencer stand-ins in game/CGuiOverlay.h lack some of the slots these overlays
// use, so this file provides fuller versions under the same guards (included first).
// TODO(header): Scrooby (front-end library) stand-ins. Page elements use virtual inheritance:
// word 0 is the virtual-base pointer and the element's own vtable pointer is at +4 (Group, Text
// and Sprite reach Drawable in two hops, Layer, Polygon and Page in one).
#ifndef SCROOBY_OVERLAY_TODO_GUI2
#define SCROOBY_OVERLAY_TODO_GUI2
#ifndef PURE3D_TCOLOUR_TODO_GUI2
#define PURE3D_TCOLOUR_TODO_GUI2
struct tColour {
    tColour() {}
    tColour(int r, int g, int b, int a = 255) { c = (a << 24) | (r << 16) | (g << 8) | b; }
    unsigned int c;
};
#endif
#ifdef PORT
#include "port/scrooby_iface.h"
#else
namespace Scrooby {
class Drawable {
public:
    virtual void vf08();
    virtual void vf0C();
    virtual void vf10();
    virtual void vf14();
    virtual void GetBounds(int& x1, int& y1, int& x2, int& y2); // +0x18
    virtual void vf1C();
    virtual void vf20();
    virtual void vf24();
    virtual void vf28();
    virtual void vf2C();
    virtual void vf30();
    virtual void vf34();
    virtual void vf38();
    virtual void vf3C();
    virtual void SetAlpha(float alpha);    // +0x40
    virtual void vf44();
    virtual void vf48();
    virtual void vf4C();
    virtual void vf50();
    virtual void SetVisible(bool visible); // +0x54
    virtual void Translate(int x, int y);  // +0x58
};

class BoundedDrawable : public virtual Drawable {
public:
    virtual void bvf08();
};

class Text : public virtual BoundedDrawable {
public:
    virtual void tvf08();
    virtual void SetColour(tColour colour);               // +0xC
    virtual void tvf10();
    virtual void tvf14();
    virtual void tvf18(bool unk);                         // +0x18
    virtual void tvf1C();
    virtual void tvf20();
    virtual void tvf24();
    virtual void SetString(int index, const char* str);   // +0x28
    virtual void SetShadow(int unk1, int unk2, int unk3); // +0x2C (meaning unknown)
};

class Sprite : public virtual BoundedDrawable {
public:
    virtual void svf08();
};

class Group : public virtual BoundedDrawable {
public:
    virtual void gvf08();
};

class Layer : public virtual Drawable {
public:
    virtual void lvf08();
};

class Polygon : public virtual Drawable {
public:
    virtual void yvf08();
};

class PageBase {};

class Page : public virtual Drawable {
public:
    virtual void pvf08();
    virtual Sprite* GetSprite(const char* name);   // +0xC
    virtual void pvf10();
    virtual Text* GetText(const char* name);       // +0x14
    virtual void pvf18();
    virtual Group* GetGroup(const char* name);     // +0x1C
    virtual void pvf20();
    virtual Polygon* GetPolygon(const char* name); // +0x24
    virtual void pvf28();
    virtual void pvf2C();
    virtual void pvf30();
    virtual void pvf34();
    virtual void pvf38();
    virtual void pvf3C();
    virtual Layer* GetLayer(const char* name);     // +0x40
};

class Screen : public virtual PageBase {
public:
    virtual void svf08();
    virtual void svf0C();
    virtual Page* GetPage(const char* name); // +0x10
};
} // namespace Scrooby
#endif // PORT
#endif
// end TODO(header)

// TODO(header): GUI sequencer (CGuiSequencerAction unit, 0x80048218-0x80048E68)
#ifndef GAME_CGUISEQUENCER_TODO_GUI2
#define GAME_CGUISEQUENCER_TODO_GUI2
class CGuiWindow;
class IGuiSequencerCallback {
public:
#ifdef PORT
// PORT: CGuiSequencerAction calls CGuiSequencerCallback::OnUpdate(unsigned elapsed, unsigned duration,
// float progress). PowerPC passes the float in f1 whatever the order; ARM softfp passes all three in
// core registers in order, so the provisional order read `elapsed` as the progress.
    virtual void OnUpdate(unsigned int elapsed, unsigned int duration, float t) = 0; // slot 0
#else
    virtual void OnUpdate(float t) = 0; // slot 0
#endif
    virtual void OnComplete() = 0;      // slot 1
};

class CGuiSequencerStep;
class CGuiSequencer {
public:
    CGuiSequencer(CGuiWindow* owner);      // 0x80048218
    void AddStep(CGuiSequencerStep* step); // 0x80048474

    unsigned char m_pad0[0x20];
    int m_unk20; // 0x20
    int m_unk24; // 0x24
    unsigned char m_pad28[4];
};

class CGuiSequencerStep {
public:
    CGuiSequencerStep(Scrooby::Drawable* drawable, int duration, CGuiSequencer* sequencer); // 0x80048758
    void Move(int x0, int y0, int x1, int y1);                      // 0x800488A4
    void fn_800488E4(float a, float b, float c, float d);           // 0x800488E4
    void SetVisible(bool visible);                                  // 0x8004891C
    void Fade(float from, float to);                                // 0x80048930
    void fn_80048948(int unk);                                      // 0x80048948
    void SetCallback(IGuiSequencerCallback* callback);              // 0x80048970

    unsigned char m_pad0[0x74];
};
#endif
// end TODO(header)

#include "game/CGuiOverlay.h"

extern "C" int sprintf(char* buf, const char* fmt, ...);

// TODO(header): sound wrapper (CSoundWrapper_2 unit); plays a front-end sound
extern "C" void fn_8006F3C8(int sound);
// end TODO(header)


// pure3d: sprite, inventory, load manager (the png handler is a tImageHandler), context
#include "pure3d/tSprite.h"
#include "pure3d/tEntityStore.h"
#include "pure3d/tLoadManager.h"
#include "pure3d/tImageHandler.h"
#include "pure3d/tFileFTT.h"
#include "pddi/pddiRenderContext.h"

// The p3d::context / p3d::inventory-style inline accessors these overlays go through.
inline tContext* GetP3dContext() { return tPlatform::Get()->GetContext(); }
inline tInventory* GetP3dInventory() { return GetP3dContext()->m_inventory; }

template <class T>
inline T* p3dFind(const char* name) {
    // tInventory's own Find(caster, uid) hides the tEntityStore template
    tEntityStore* store = tPlatform::Get()->m_context->m_inventory;
    return store->Find<T>(name);
}

// TODO(header): IRenderable / CGuiSprite (CGuiSprite unit, 0x800496CC-0x80049A0C)
#ifndef GAME_IRENDERABLE_DECLARED
#define GAME_IRENDERABLE_DECLARED
class IRenderable {
public:
    virtual ~IRenderable() {}
    virtual void Display() = 0;
};
#endif
class CGuiSprite;
extern "C" void fn_80049790(CGuiSprite* self, tSprite* sprite); // set the sprite (AddRef)
extern "C" void fn_800497EC(CGuiSprite* self);                  // release the sprite
class CGuiSprite : public IRenderable {
public:
    CGuiSprite();          // 0x800496CC
    virtual ~CGuiSprite(); // 0x80049710
    virtual void Display();
#ifdef PORT
    void SetSprite(tSprite* sprite); // game/CGuiSprite.cpp
    void ReleaseSprite();
#else
    void SetSprite(tSprite* sprite) { fn_80049790(this, sprite); }
    void ReleaseSprite() { fn_800497EC(this); }
#endif

    tSprite* m_sprite; // 0x4
    bool m_visible;    // 0x8
};
// end TODO(header)

// TODO(header): render engine (global lbl_8026A700)
struct cRenderLayer;
extern "C" int fn_8005EA30(cRenderLayer* layer, IRenderable* renderable, int pass, int priority);
extern "C" void fn_8005EAAC(cRenderLayer* layer, int handle);
struct cRenderEngineView {
    unsigned char m_pad0[0x10];
    cRenderLayer* m_layer;      // 0x10
    unsigned char m_pad14[0xF8];
    int m_width;                // 0x10C
    int m_height;               // 0x110
};
extern "C" cRenderEngineView lbl_8026A700;
// end TODO(header)

// TODO(header): CTF game manager (lbl_8026A4B8); only the fields read by the overlays
#ifndef GAME_CTFMANAGER_TODO_OVL
#define GAME_CTFMANAGER_TODO_OVL
struct CtfFlagView {
    unsigned char m_pad0[0x10];
    int m_unk10; // 0x10 (destination id)
};
struct CtfManagerView {
    unsigned char m_pad0[0x30];
    int m_scores[2];          // 0x30
    bool m_unk38;             // 0x38
    unsigned char m_pad39[7];
    int m_flagCarrier;        // 0x40
    unsigned char m_pad44[4];
    CtfFlagView* m_flag;      // 0x48
};
extern "C" CtfManagerView lbl_8026A4B8;
#endif
// end TODO(header)

// "Capture the flag" destination overlay (page "CtfDest"): slides in a frame showing the
// destination's name and a picture loaded on demand ("<id>.1.png", section "Dest").
// size 0x88
class CGuiOverlayCtfDestination : public CGuiOverlay,
                                  public EventListener,
                                  public tLoadManager::AsyncDone,
                                  public IGuiSequencerCallback {
public:
    CGuiOverlayCtfDestination(Scrooby::Screen* screen, CGuiEntity* parent);
    virtual ~CGuiOverlayCtfDestination();
    virtual void HandleMessage(int message, unsigned int param1, unsigned int param2);
    virtual void Reset();
    virtual void Show();
    virtual void Hide();
    virtual void HandleEvent(int id, void* data, unsigned int userData);
    virtual void Done(int status, unsigned int id, void* user);
    virtual void OnComplete();
#ifdef PORT
    virtual void OnUpdate(unsigned int, unsigned int, float t) { OnUpdate(t); }
    void OnUpdate(float t);
#else
    virtual void OnUpdate(float t);
#endif
    void LoadPicture();

    Scrooby::Text* m_name;            // 0x38
    Scrooby::Text* m_nameShadow;      // 0x3C
    Scrooby::Text* m_name2;           // 0x40
    Scrooby::Text* m_nameShadow2;     // 0x44
    Scrooby::Group* m_frame;          // 0x48
    Scrooby::Polygon* m_placeholder;  // 0x4C
    float m_startX;                   // 0x50
    float m_endX;                     // 0x54
    float m_startY;                   // 0x58
    float m_endY;                     // 0x5C
    CGuiSprite m_picture;             // 0x60 (its m_visible, 0x68, is toggled directly)
    float m_x;                        // 0x6C
    float m_y;                        // 0x70
    int m_renderHandle;               // 0x74
    unsigned long long m_pictureUID;  // 0x78
    int m_loadState;                  // 0x80 (0 idle, 1 loading, 2 loaded)
};

#endif
