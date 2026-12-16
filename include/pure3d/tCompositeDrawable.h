#ifndef PURE3D_TCOMPOSITEDRAWABLE_H
#define PURE3D_TCOMPOSITEDRAWABLE_H

// pure3d tCompositeDrawable: a skeleton pose plus a list of elements (skinned drawables, props
// attached to joints, effects attached to joints), with a depth-sorted draw list for the
// translucent ones. Loaded by tCompositeDrawableLoader (chunk 0x4512).
// The TU is .text 0x8016B028-0x8016C7AC (the ctor 0x8016B028 sits in provisional unit
// pure3d/tCompoundMesh_2.cpp; code in src/pure3d/tCompositeDrawable_2.cpp), .data
// 0x80252BC0-0x80253048, .sdata2 0x802AB9C0-0x802AB9D0.
// vtables: tCompositeDrawable 0x80252FDC, DrawableElement 0x80252F74, DrawablePoseElement
// 0x80252F14, DrawablePropElement 0x80252F3C, DrawableEffectElement 0x80252EEC, DisplayListDrawable
// 0x80252F64 (weak), tCompositeDrawableLoader 0x80252E74.
#include "pure3d/tDrawablePose.h"
#include "pure3d/tChunkHandler.h"
#include "radmath/radmath.hpp"

#include "pure3d/tDrawList.h" // tDrawList, DisplayListDrawable

// vtable 0x80252FDC, size 0x68
class tCompositeDrawable : public tDrawablePose {
public:
    // vtable 0x80252F74, size 0x10
    class DrawableElement : public DisplayListDrawable {
    public:
        virtual ~DrawableElement();                  // 0x10 0x8016B230
        virtual void Display();                      // 0x14 0x8016B358
        virtual void SetPose(tPose* pose);           // 0x18 0x8016B39C
        virtual tUID GetUID() = 0;                   // 0x1C
        virtual void SetDrawable(tDrawable* d) = 0;  // 0x20
        virtual void Display(tPose* pose) = 0;       // 0x24
        bool IsTranslucent() { return m_translucent; }
        bool IsVisible() { return m_visible; }

        bool m_visible;     // 0x4
        bool m_translucent; // 0x5 displayed through the draw list
        tPose* m_pose;      // 0x8
    };

    // vtable 0x80252F14, size 0x10
    class DrawablePoseElement : public DrawableElement {
    public:
        virtual tDrawable* GetDrawable();              // 0x08 0x8016B590
        virtual const rmt::Matrix* GetMatrix() { return 0; } // 0x0C weak 0x8016C74C
        virtual ~DrawablePoseElement();                // 0x10 0x8016B808
        virtual void SetPose(tPose* pose);             // 0x18 0x8016B7D4
        virtual tUID GetUID() { return m_drawable->GetUID(); } // 0x1C weak 0x8012D3D0
        virtual void SetDrawable(tDrawable* d);        // 0x20 0x8016B760
        virtual void Display(tPose* pose);             // 0x24 0x8016B730

        tDrawablePose* m_drawable; // 0xC
    };

    // vtable 0x80252F3C, size 0x14
    class DrawablePropElement : public DrawableElement {
    public:
        virtual tDrawable* GetDrawable();              // 0x08 0x8016B598
        inline virtual const rmt::Matrix* GetMatrix(); // 0x0C weak 0x8016C730 (needs tPose)
        virtual ~DrawablePropElement();                // 0x10 0x8016B6B4
        virtual tUID GetUID() { return m_drawable->GetUID(); } // 0x1C weak 0x8012D400
        virtual void SetDrawable(tDrawable* d);        // 0x20 0x8016B65C
        virtual void Display(tPose* pose);             // 0x24 0x8016B5A0

        tDrawable* m_drawable; // 0xC
        int m_joint;           // 0x10
    };

    // vtable 0x80252EEC, size 0x14
    class DrawableEffectElement : public DrawablePropElement {
    public:
        virtual void Display() {                       // 0x14 weak 0x8016C6F8
            if (m_pose) {
                Display(m_pose);
            }
        }
        virtual void Display(tPose* pose);             // 0x24 0x8016B884
    };

    tCompositeDrawable(int capacity);                 // 0x8016B028
    virtual ~tCompositeDrawable();                    // 0x08 0x8016B14C
    virtual void Display() { tDrawablePose::Display(); } // 0x0C weak 0x800AE394
    virtual void GetBoundingBox(tBox3D* box) {        // 0x18 weak 0x8016C754
        box->m_low[0] = m_box.m_low[0];
        box->m_low[1] = m_box.m_low[1];
        box->m_low[2] = m_box.m_low[2];
        box->m_high[0] = m_box.m_high[0];
        box->m_high[1] = m_box.m_high[1];
        box->m_high[2] = m_box.m_high[2];
    }
    virtual void GetBoundingSphere(tSphere* sphere) { // 0x1C weak 0x8016C788
        sphere->m_centre[0] = m_sphere.m_centre[0];
        sphere->m_centre[1] = m_sphere.m_centre[1];
        sphere->m_centre[2] = m_sphere.m_centre[2];
        sphere->m_radius = m_sphere.m_radius;
    }
    virtual void Display(tPose* pose);                // 0x2C 0x8016B27C
    virtual void SetPose(tPose* pose);                // 0x30 0x8016B3A4
    DrawableElement* FindElement(tUID uid);           // 0x8016B450
    void Grow();                                      // 0x8016B4DC
    inline DrawableElement* AddPose(tDrawablePose* d);
    inline DrawableElement* AddProp(tDrawable* d, int joint);
    inline DrawableElement* AddEffect(tDrawable* d, int joint);

    int m_unk1C;                    // 0x1C
    tBox3D m_box;                   // 0x20
    tSphere m_sphere;               // 0x38
    int m_capacity;                 // 0x48
    int m_count;                    // 0x4C
    DrawableElement** m_elements;   // 0x50
    tDrawList m_drawList;           // 0x54
    int m_unk64;                    // 0x64
};

// vtable 0x80252E74
class tCompositeDrawableLoader : public tSimpleChunkHandler {
public:
    tCompositeDrawableLoader();                                         // 0x8016B984
    virtual tEntity* LoadObject(tChunkFile* file, tEntityStore* store); // 0x8016B9E0
};

#endif
