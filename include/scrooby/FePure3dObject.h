#ifndef SCROOBY_FEPURE3DOBJECT_H
#define SCROOBY_FEPURE3DOBJECT_H

// FePure3dObject: implementation of Scrooby::Pure3dObject. Its first child is an FeResourceEntry
// naming a Pure3D file resource; the drawable, camera and animation come from that file unless
// set explicitly.
// TU .text 0x8011022C-0x80111208 (scrooby/FePure3dObject.cpp, virtual-base thunks at the end),
// vtable __vt__14FePure3dObject 0x80248F80 (main 35 slots, FeParent part +0x94 with the new
// virtuals, Drawable +0xB8, BoundedDrawable +0x114, Pure3dObject +0x130).
// Layout: FeBoundedDrawable 0x0-0xB8, FeParent 0xB8-0xC4, vbptr to Scrooby::Pure3dObject 0xC4,
// own data 0xC8-0xE4, then the virtual bases Drawable 0xE4, BoundedDrawable 0xEC,
// Pure3dObject 0xF8, FeAllocatesMemory 0x104; size 0x108.

#include "scrooby/FeBoundedDrawable.h"
#include "scrooby/FeParent.h"
#include "scrooby/Pure3dObject.h"

class tFrameController;

class FePure3dObject : public virtual Scrooby::Pure3dObject, public FeBoundedDrawable, public FeParent {
public:
    FePure3dObject(const char* name, int x, int y); // 0x8011022C
    virtual ~FePure3dObject();                      // 0x801103D4

    // FeDrawable overrides.
    virtual void fn_80107E04();               // +0x78 0x801104EC (reset)
    virtual void Refresh();                   // +0x0C 0x80110544 (re-resolve the Pure3D objects)
    void AddPure3dFile(int resource);         // 0x80110818 (non-virtual)
    virtual void SetAlpha(float alpha);       // +0x18 0x80110874
    void SetAlphaValue(float alpha);          // 0x801108B4

    // New virtuals (they go to the FeParent part of the vtable, +0x9C on).
    virtual tCamera* GetCamera();                      // 0x80110A34
    virtual void SetCamera(tCamera* camera);           // 0x801108F0
    virtual void SetColour(int r, int g, int b);       // 0x80110940
    virtual void RestartAnimation();                   // 0x80110B98
    virtual tDrawable* GetDrawable();                  // 0x80110AA4
    virtual void SetDrawable(tDrawable* drawable);     // 0x80110F8C

    virtual void SetColour(tColour colour);   // +0x20 0x80110980
    virtual void fn_80108264(tColour colour); // +0x24 0x801109D8
    void SetColourValue(int r, int g, int b); // 0x80110A08
    virtual float GetAlpha();                 // +0x14 0x80110A2C
    tFrameController* GetAnimation();         // 0x80110B1C
    virtual const tColour& GetColour();       // +0x1C 0x80110B90
    void DrawWithCamera();                    // 0x80110BD4 (unreferenced; name guessed)
    virtual rmt::Matrix* fn_80107A34();       // +0x70 0x80110E64
    virtual rmt::Matrix* fn_80107A3C();       // +0x74 0x80110EAC
    void UpdateBoundingBox();                 // 0x80110EB4
    virtual void Translate(int x, int y);     // +0x60 0x80110F14
    virtual void SetTranslation(int x, int y); // +0x5C 0x80110F38
    virtual void ResetTransformation();       // +0x40 0x80110F4C

    virtual void DrawDirect(tColour colour);  // +0x10 0x80110640

    // vbptr 0xC4
    float m_alpha;                  // 0xC8
    tColour m_colour;               // 0xCC
    int m_translateX;               // 0xD0
    int m_translateY;               // 0xD4
    tCamera* m_camera;              // 0xD8 (ref-counted)
    tFrameController* m_animation;  // 0xDC (ref-counted)
    tDrawable* m_drawable;          // 0xE0
};

#endif
