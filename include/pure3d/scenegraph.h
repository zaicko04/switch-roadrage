#ifndef PURE3D_SCENEGRAPH_H
#define PURE3D_SCENEGRAPH_H

// pure3d scenegraph (namespace Scenegraph), round 19.
//
// TUs:
//   pure3d/sgTransformAnimation.cpp  .text 0x8018FC1C-0x801907B0: TransformAnimation,
//                        TransformAnimationController, TransformAnimationLoader (chunk 0x9150),
//                        TransformFrameControllerLoader (tFrameControllerLoader handler, type 9)
//   pure3d/scenegraph.cpp  .text 0x801907B0-0x80193550: the node classes, the visitors, the chunk
//                        loaders (pure3d/scenegraphLoader.h), __sinit 0x801934D8. .bss 0x8029BBB8
//                        (s_identity, built by the __sinit) and 0x8029BBF8 (the scratch matrix
//                        Transform::Display loads).
//
// vtables (.data): Node 0x80258464, Branch 0x80258428, Leaf 0x802583F8, Transform 0x802583BC,
// Drawable 0x80258320 (+0x30 DisplayListDrawable), Attachment 0x802582E4, Visibility 0x8025826C,
// Camera 0x80258200, LightGroup 0x80258198, Scenegraph 0x80258564, DrawableCounter 0x80258504,
// TranslucentDrawableCounter 0x802584F8, TransformAnimation 0x80257DB8,
// TransformAnimationController 0x80257D1C, TransformAnimationLoader 0x80257BF8,
// TransformFrameControllerLoader 0x80257B30.
//
// Node flags (m_flags, 0x14): bit 0 = needs Update, bit 1 = world matrix stale, bit 2 = world
// matrix set explicitly (not recomputed from the local one).
#include "pure3d/tEntity.h"
#include "pure3d/tDrawable.h"
#include "pure3d/tAnimation.h"
#include "pure3d/tFrameController.h"
#include "pure3d/tChunkHandler.h"
#include "radmath/radmath.hpp"

#include "pure3d/tDrawList.h"

#include "pure3d/tCompositeDrawable.h"
#include "pure3d/tCamera.h"
#include "pure3d/tLight.h"
#include "pure3d/tDrawablePose.h"

class tRotationChannel;
class tVectorChannel;

namespace Scenegraph {

// vtable 0x80258464 (slots 0x0C, 0x10, 0x24, 0x28 pure). size 0x18
// Slot 0x1C is called GetLocalMatrix here (real name unknown): Drawable also derives from
// DisplayListDrawable, whose GetMatrix (Drawable slot 0x34) would otherwise override both.
class Node : public tEntity {
public:
    enum {
        DIRTY_UPDATE = 1, // the subtree needs Update()
        DIRTY_WORLD = 2,  // the world matrix must be recomputed
        WORLD_FIXED = 4   // the world matrix was set explicitly
    };

    Node() : m_parent(0), m_flags(3) {}
    virtual ~Node();                                                // 0x08 0x80190D58
    virtual unsigned int GetNumChildren() = 0;                      // 0x0C
    virtual Node* GetChild(unsigned int i) = 0;                     // 0x10
    virtual void SetParent(Node* parent);                           // 0x14 0x80190DBC
    virtual Node* GetParent();                                      // 0x18 0x80190DC4
    virtual const rmt::Matrix* GetLocalMatrix();                    // 0x1C 0x80190DCC
    virtual const rmt::Matrix* GetWorldMatrix();                    // 0x20 0x80190E10
    virtual void Display(const rmt::Matrix* world, tDrawList* list) = 0; // 0x24
    virtual void Update(const rmt::Matrix* world) = 0;              // 0x28
    // mode 1: also propagate to the parents, mode 2: to the children; with `test` the walk stops
    // at a node whose flags already have the requested state.
    virtual void SetDirty(bool set, unsigned int flags, int mode, bool test); // 0x2C 0x80190E60

    // marks this node's matrices stale and its parent as needing an update
    void Invalidate() {
        SetDirty(true, DIRTY_UPDATE | DIRTY_WORLD, 2, true);
        if (m_parent) {
            m_parent->SetDirty(true, DIRTY_UPDATE, 1, true);
        }
    }
    bool NeedsUpdate() { return m_flags & DIRTY_UPDATE; }
    unsigned int GetFlags() {
        unsigned int flags = m_flags;
        return flags;
    }

    Node* m_parent;       // 0x10 (not referenced)
    unsigned int m_flags; // 0x14
};

// vtable 0x80258428. size 0x28
class Branch : public Node {
public:
    Branch(int maxChildren);                                        // 0x80190F28
    virtual ~Branch();                                              // 0x08 0x80190FDC
    virtual unsigned int GetNumChildren() { return m_numChildren; } // 0x0C 0x801910B8
    virtual Node* GetChild(unsigned int i);                         // 0x10 0x801910C0
    virtual void Display(const rmt::Matrix* world, tDrawList* list); // 0x24 0x801912C4
    virtual void Update(const rmt::Matrix* world);                  // 0x28 0x8019133C
    virtual void SetDirty(bool set, unsigned int flags, int mode, bool test); // 0x2C 0x801913DC
    virtual void AddChild(Node* node);                              // 0x30 0x80191118
    virtual void RemoveChild(Node* node);                           // 0x34 0x8019120C
    virtual void Resize(int maxChildren);                           // 0x38 0x801914BC

    int m_numChildren;   // 0x18
    int m_maxChildren;   // 0x1C
    Node** m_children;   // 0x20 new[m_maxChildren], referenced, NULL = free slot
    unsigned int m_unk24; // 0x24 (never set)
};

// vtable 0x802583F8. size 0x18
class Leaf : public Node {
public:
    Leaf() {}
    virtual ~Leaf();                                                // 0x08 0x80191530
    virtual unsigned int GetNumChildren() { return 0; }             // 0x0C 0x801915A4 (weak)
    virtual Node* GetChild(unsigned int i) { return 0; }            // 0x10 0x801915AC (weak)
    virtual void Display(const rmt::Matrix* world, tDrawList* list) {} // 0x24 0x801915B8 (weak)
    virtual void Update(const rmt::Matrix* world) {}                // 0x28 0x801915B4 (weak)
};

// vtable 0x802583BC. size 0xA8
class Transform : public Branch {
public:
    Transform(int maxChildren) : Branch(maxChildren) {
        m_matrix.Identity();
        m_worldMatrix.Identity();
    }
    virtual ~Transform();                                           // 0x08 0x801915BC
    virtual const rmt::Matrix* GetLocalMatrix();                    // 0x1C 0x801916A8
    virtual const rmt::Matrix* GetWorldMatrix();                    // 0x20 0x801916B0
    virtual void Display(const rmt::Matrix* world, tDrawList* list); // 0x24 0x8019181C
    virtual void Update(const rmt::Matrix* world);                  // 0x28 0x80191910

    rmt::Matrix* GetMatrixForWrite();                               // 0x80191720 (invalidates)
    void SetWorldMatrix(const rmt::Matrix& m);                      // 0x80191798

    rmt::Matrix m_matrix;      // 0x28 local
    rmt::Matrix m_worldMatrix; // 0x68
};

// vtable 0x8025826C. size 0x30
class Visibility : public Branch {
public:
    Visibility() : Branch(2) { m_visible = true; }
    virtual ~Visibility() {}                                        // 0x08 0x801933C0 (weak)
    virtual void Display(const rmt::Matrix* world, tDrawList* list); // 0x24 0x801920DC
    bool IsVisible() { return m_visible; }
    void SetVisible(bool visible) { m_visible = visible; }

    bool m_visible;       // 0x28
    unsigned int m_unk2C; // 0x2C (never set; the loader allocates 0x30)
};

// vtable 0x80258320 (+0x30 DisplayListDrawable). size 0x28
class Drawable : public Leaf, public DisplayListDrawable {
public:
    Drawable(tDrawable* drawable) {
        m_drawable = 0;
        SetDrawable(drawable);
    }
    virtual ~Drawable();                                            // 0x08 0x801919CC
    virtual void Display(const rmt::Matrix* world, tDrawList* list); // 0x24 0x80191A74
    virtual tDrawable* GetDrawable() { return m_drawable; }        // 0x30 weak 0x8013E680 (thunk 0x80193548)
    virtual const rmt::Matrix* GetMatrix() { return GetWorldMatrix(); } // 0x34 weak 0x801934AC (thunk 0x80193540)

    void SetDrawable(tDrawable* drawable) {
        if (drawable) {
            drawable->AddRef();
        }
        if (m_drawable) {
            m_drawable->Release();
        }
        m_drawable = drawable;
    }
    void SetTranslucent(bool translucent) { m_translucent = translucent; }

    tDrawable* m_drawable; // 0x1C referenced
    bool m_translucent;    // 0x20 displayed through the draw list
    unsigned int m_unk24;  // 0x24 (never set; the loader allocates 0x28)
};

// vtable 0x802582E4. size 0x30. A pose-driven branch: child i is wrapped in a Transform that
// follows joint m_joints[i] of m_drawable's pose.
class Attachment : public Branch {
public:
    Attachment(int maxChildren, tDrawablePose* drawable) : Branch(maxChildren) {
        m_drawable = 0;
        SetDrawable(drawable);
        m_joints = new int[m_maxChildren];
    }
    virtual ~Attachment();                                          // 0x08 0x80191AE4
    virtual void Display(const rmt::Matrix* world, tDrawList* list); // 0x24 0x80191D6C
    virtual void Update(const rmt::Matrix* world);                  // 0x28 0x80191E50
    virtual void AddChild(Node* node);                              // 0x30 0x80191BF4
    virtual void Resize(int maxChildren);                           // 0x38 0x8019203C

    void AddChild(int joint, Node* node);                           // 0x80191C1C
    void SetDrawable(tDrawablePose* drawable) {
        if (drawable) {
            drawable->AddRef();
        }
        if (m_drawable) {
            m_drawable->Release();
        }
        m_drawable = drawable;
    }

    tDrawablePose* m_drawable; // 0x28 referenced
    int* m_joints;             // 0x2C new[m_maxChildren]
};

// vtable 0x80258200. size 0x20
class Camera : public Leaf {
public:
    Camera(tCamera* camera) {
        m_camera = 0;
        SetCamera(camera);
    }
    virtual ~Camera(); // 0x08 0x80192160
    void SetCamera(tCamera* camera) {
        if (camera) {
            camera->AddRef();
        }
        if (m_camera) {
            m_camera->Release();
        }
        m_camera = camera;
    }

    tCamera* m_camera;    // 0x18 referenced
    unsigned int m_unk1C; // 0x1C (never set; the loader allocates 0x20)
};

// vtable 0x80258198. size 0x20
class LightGroup : public Leaf {
public:
    LightGroup(tLightGroup* lightGroup) {
        m_lightGroup = 0;
        SetLightGroup(lightGroup);
    }
    virtual ~LightGroup(); // 0x08 0x80192200
    void SetLightGroup(tLightGroup* lightGroup) {
        if (lightGroup) {
            lightGroup->AddRef();
        }
        if (m_lightGroup) {
            m_lightGroup->Release();
        }
        m_lightGroup = lightGroup;
    }

    tLightGroup* m_lightGroup; // 0x18 referenced
    unsigned int m_unk1C;      // 0x1C (never set; the loader allocates 0x20)
};

// No virtual dtor: vtable = { Visit } (weak vtable 0x8025803C).
class SceneGraphVisitor {
public:
    virtual void Visit(Node* node) = 0; // 0x08
};

// vtable 0x80258504. Counts the Drawable nodes.
class DrawableCounter : public SceneGraphVisitor {
public:
    DrawableCounter() : m_count(0) {}
    virtual void Visit(Node* node); // 0x80190B60
    int m_count;                    // 0x4
};

// vtable 0x802584F8. Counts the translucent Drawable nodes. Derives from DrawableCounter (RTTI
// bases; its inline ctor stores all three vtables).
class TranslucentDrawableCounter : public DrawableCounter {
public:
    TranslucentDrawableCounter() {}
    virtual void Visit(Node* node); // 0x80190BB4
};

// vtable 0x80258564. size 0x28
class Scenegraph : public tDrawable {
public:
    Scenegraph(Node* root) : m_root(root) {}
    virtual ~Scenegraph();                                   // 0x08 0x801907B0
    virtual void Display();                                  // 0x0C 0x8019084C

    Node* Find(const char* name);                            // 0x801909CC
    Node* FindSubNode(Node* root, tUID uid);                 // 0x80190A10
    static void Traverse(Node* node, SceneGraphVisitor* v);  // 0x80190C14 (pre-order)
    Node* GetRoot() { return m_root; }
    void SetRoot(Node* root) {
        if (root) {
            root->AddRef();
        }
        if (m_root) {
            fn_8015A4C0(m_root); // tRefCounted::Release (out of line; the inline wrapper reloads differently)
        }
        m_root = root;
    }

    Node* m_root;          // 0x10 referenced
    tDrawList m_drawList;  // 0x14 the translucent drawables
    unsigned int m_unk24;  // 0x24 (never set; the loader allocates 0x28)
};

// ---- transform animation ----

// vtable 0x80257DB8. size 0x38. Animates the Transform named m_nodeName.
class TransformAnimation : public tAnimation {
public:
    TransformAnimation() : m_rotation(0), m_translation(0), m_nodeName(0), m_unk30(0) {}
    virtual ~TransformAnimation(); // 0x8018FC1C

    tRotationChannel* GetRotation() { return m_rotation; }
    tVectorChannel* GetTranslation() { return m_translation; }
    const char* GetNodeName() { return m_nodeName; }

    unsigned int m_unk1C;           // 0x1C
    tRotationChannel* m_rotation;   // 0x20 owned
    tVectorChannel* m_translation;  // 0x24 owned
    char* m_nodeName;               // 0x28 new[]
    unsigned long long m_unk30;     // 0x30
};

// pure3d's ref-counted pointer assignment (weak copy 0x8018FDE8 in the transform animation TU).
template <class T> void tRefAssign(T*& dst, T* const& src) {
    if (src) {
        src->AddRef();
    }
    if (dst) {
        dst->Release();
    }
    dst = src;
}

// vtable 0x80257D1C. size 0xC8
class TransformAnimationController : public tBlendFrameController {
public:
    TransformAnimationController() { m_scenegraph = 0; }
    TransformAnimationController(const TransformAnimationController& c);
    virtual ~TransformAnimationController();      // 0x8018FCDC
    virtual tFrameController* Clone();            // 0x20 0x8018FD58
    virtual bool ValidAnimation(tAnimation* anim); // 0x38 0x8018FE4C
    virtual void UpdateSingle();                  // 0x44 0x8018FE94
    virtual void UpdateBlended();                 // 0x48 0x8018FF78

    void SetScenegraph(Scenegraph* sg) { tRefAssign(m_scenegraph, sg); }

    Scenegraph* m_scenegraph; // 0xC0 referenced
    unsigned int m_unkC4;     // 0xC4
};

// vtable 0x80257BF8. chunk 0x9150
class TransformAnimationLoader : public tSimpleChunkHandler {
public:
    TransformAnimationLoader();                                         // 0x801901F8
    virtual ~TransformAnimationLoader() {}                              // 0x801906F8 (weak)
    virtual tEntity* LoadObject(tChunkFile* file, tEntityStore* store); // 0x80190258
};

// vtable 0x80257B30. Creates TransformAnimationControllers (frame controller type 9).
class TransformFrameControllerLoader : public tFrameControllerLoader::Handler {
public:
    TransformFrameControllerLoader() {}
    virtual ~TransformFrameControllerLoader() {}                       // 0x80190684 (weak)
    virtual bool CheckType(int type);                                  // 0x80190494
    virtual tFrameController* Load(const char* name, int version, int type, tChunkFile* file,
                                   tEntityStore* store);               // 0x801904A4
};

} // namespace Scenegraph

#endif
