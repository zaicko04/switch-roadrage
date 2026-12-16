// UNIT-NOTE: the tCompositeDrawable TU: .text 0x8016B028-0x8016C7AC, .data 0x80252BC0-0x80253048,
// .sdata2 0x802AB9C0-0x802AB9D0. The weak functions after LoadObject (0x8016C5D8-0x8016C7AC) are
// the DisplayListDrawable ctor, the loader dtor, the DrawableEffectElement dtor/Display, the
// DrawablePropElement / DrawablePoseElement GetMatrix and tCompositeDrawable's bounding getters.
#define PURE3D_TCHUNKFILE_IMPL
#include "pure3d/tCompositeDrawable.h"
#include "pure3d/tChunkFile.h"
#include "pure3d/tEntityStore.h"
#include "pure3d/tMatrixStack.h"
#include "pure3d/tPose.h"
#include "pure3d/tEffect.h"



inline const rmt::Matrix* tCompositeDrawable::DrawablePropElement::GetMatrix() {
    return &m_pose->m_joints[m_joint].worldMatrix;
}

inline tMatrixStack* p3dStack() {
    tMatrixStack* stack = p3dContext()->GetMatrixStack(0);
    return stack;
}

template <class T>
inline void tRefAssign(T*& dst, T* src) {
    if (src) {
        src->AddRef();
    }
    if (dst) {
        dst->Release();
    }
    dst = src;
}

// 0x8016B028
tCompositeDrawable::tCompositeDrawable(int capacity) : m_capacity(capacity), m_count(0), m_elements(0) {
    m_elements = new DrawableElement*[m_capacity];
    for (int i = 0; i < m_capacity; i++) {
        m_elements[i] = 0;
    }
    m_box.m_low[0] = 0.0f;
    m_box.m_low[1] = 0.0f;
    m_box.m_low[2] = 0.0f;
    m_box.m_high[0] = 1.0f;
    m_box.m_high[1] = 1.0f;
    m_box.m_high[2] = 1.0f;
    m_sphere.m_centre[0] = 0.0f;
    m_sphere.m_centre[1] = 0.0f;
    m_sphere.m_centre[2] = 0.0f;
    m_sphere.m_radius = 1.0f;
    m_drawList.Resize(m_capacity);
}

// 0x8016B14C
tCompositeDrawable::~tCompositeDrawable() {
    for (int i = 0; i < m_count; i++) {
        delete m_elements[i];
    }
    delete[] m_elements;
    if (m_skeleton) {
        m_skeleton->Release();
    }
}

// 0x8016B230
tCompositeDrawable::DrawableElement::~DrawableElement() {}

// 0x8016B27C
void tCompositeDrawable::Display(tPose* pose) {
    pose->Evaluate();
    for (int i = 0; i < m_count; i++) {
        if (m_elements[i]) {
            m_elements[i]->SetPose(pose);
            if (m_elements[i]->IsTranslucent() && m_elements[i]->m_visible) {
                m_drawList.Add((tDrawListEntry*)m_elements[i]);
            } else {
                m_elements[i]->Display();
            }
        }
    }
    m_drawList.Display();
}

// 0x8016B358
void tCompositeDrawable::DrawableElement::Display() {
    if (m_visible && m_pose) {
        Display(m_pose);
    }
}

// 0x8016B39C
void tCompositeDrawable::DrawableElement::SetPose(tPose* pose) {
    m_pose = pose;
}

// 0x8016B3A4
void tCompositeDrawable::SetPose(tPose* pose) {
    tRefCounted* p = pose;
    if (p) {
        p->AddRef();
    }
    if (m_pose) {
        m_pose->Release();
    }
    m_pose = pose;
    for (int i = 0; i < m_count; i++) {
        if (m_elements[i]) {
            m_elements[i]->SetPose(pose);
        }
    }
}

// 0x8016B450
tCompositeDrawable::DrawableElement* tCompositeDrawable::FindElement(tUID uid) {
    for (int i = 0; i < m_count; i++) {
        if (m_elements[i]->GetUID() == uid) {
            return m_elements[i];
        }
    }
    return 0;
}

// 0x8016B4DC
void tCompositeDrawable::Grow() {
    m_capacity += 2;
    DrawableElement** elements = new DrawableElement*[m_capacity];
    int i;
    for (i = 0; i < m_capacity; i++) {
        elements[i] = 0;
    }
    for (i = 0; i < m_count; i++) {
        elements[i] = m_elements[i];
    }
    delete[] m_elements;
    m_elements = elements;
}

// 0x8016B590
tDrawable* tCompositeDrawable::DrawablePoseElement::GetDrawable() {
    return m_drawable;
}

// 0x8016B598
tDrawable* tCompositeDrawable::DrawablePropElement::GetDrawable() {
    return m_drawable;
}

// 0x8016B5A0
void tCompositeDrawable::DrawablePropElement::Display(tPose* pose) {
    p3dStack()->Push();
    tPose::Joint* joint = pose->GetJoint(m_joint);
    p3dStack()->Multiply(joint->worldMatrix);
    m_drawable->Display();
    p3dStack()->Pop();
}

// 0x8016B65C
void tCompositeDrawable::DrawablePropElement::SetDrawable(tDrawable* d) {
    if (m_drawable) {
        m_drawable->Release();
    }
    m_drawable = d;
    m_drawable->AddRef();
}

// 0x8016B6B4
tCompositeDrawable::DrawablePropElement::~DrawablePropElement() {
    if (m_drawable) {
        m_drawable->Release();
    }
}

// 0x8016B730
void tCompositeDrawable::DrawablePoseElement::Display(tPose* pose) {
    m_drawable->Display(pose);
}

// 0x8016B760
void tCompositeDrawable::DrawablePoseElement::SetDrawable(tDrawable* d) {
    tDrawablePose* pose = dynamic_cast<tDrawablePose*>(d);
    if (pose) {
        if (m_drawable) {
            m_drawable->Release();
        }
        m_drawable = pose;
        m_drawable->AddRef();
    }
}

// 0x8016B7D4
void tCompositeDrawable::DrawablePoseElement::SetPose(tPose* pose) {
    m_pose = pose;
    m_drawable->SetPose(pose);
}

// 0x8016B808
tCompositeDrawable::DrawablePoseElement::~DrawablePoseElement() {
    if (m_drawable) {
        m_drawable->Release();
    }
}

// 0x8016B884
void tCompositeDrawable::DrawableEffectElement::Display(tPose* pose) {
    tEffect* effect = dynamic_cast<tEffect*>(m_drawable);
    effect->SetVisible(m_visible);
    if (m_visible) {
        p3dStack()->Push();
        p3dStack()->Multiply(pose->GetJoint(m_joint)->worldMatrix);
        effect->Display();
        p3dStack()->Pop();
    }
}

// 0x8016B984
tCompositeDrawableLoader::tCompositeDrawableLoader() : tSimpleChunkHandler(0x4512) {}

inline tCompositeDrawable::DrawableElement* tCompositeDrawable::AddPose(tDrawablePose* d) {
    if (m_count >= m_capacity) {
        Grow();
    }
    DrawablePoseElement* e = new DrawablePoseElement;
    if (e) {
        m_count++;
        e->m_visible = true;
        d->AddRef();
        e->m_drawable = d;
        m_elements[m_count - 1] = e;
    }
    return e;
}

inline tCompositeDrawable::DrawableElement* tCompositeDrawable::AddProp(tDrawable* d, int joint) {
    if (m_count >= m_capacity) {
        Grow();
    }
    DrawablePropElement* e = new DrawablePropElement;
    if (e) {
        m_count++;
        e->m_visible = true;
        d->AddRef();
        e->m_drawable = d;
        e->m_joint = joint;
        m_elements[m_count - 1] = e;
    }
    return e;
}

inline tCompositeDrawable::DrawableElement* tCompositeDrawable::AddEffect(tDrawable* d, int joint) {
    if (m_count >= m_capacity) {
        Grow();
    }
    DrawableEffectElement* e = new DrawableEffectElement;
    if (e) {
        m_count++;
        e->m_visible = true;
        d->AddRef();
        e->m_drawable = d;
        e->m_joint = joint;
        m_elements[m_count - 1] = e;
    }
    return e;
}

template <class T>
inline T bmax(T a, T b) {
    return (a < b) ? b : a;
}
template <class T>
inline T bmin(T a, T b) {
    return (a < b) ? a : b;
}

// NONMATCHING: 98.7%: frame 0x550 vs 0x5B8 (0x68 fewer inline temporaries) and a register swap
// (translucent count r27 vs r26, per-chunk temporaries); the code shape is otherwise the same.
// 0x8016B9E0
tEntity* tCompositeDrawableLoader::LoadObject(tChunkFile* file, tEntityStore* store) {
    char name[128];
    char skeletonName[128];
    file->GetPString(name);
    file->GetPString(skeletonName);

    tCompositeDrawable* drawable = new tCompositeDrawable(5);
    drawable->SetName(name);
    tSkeleton* skeleton = store->Find<tSkeleton>(skeletonName);
    if (skeleton) {
        drawable->m_skeleton = skeleton;
        drawable->m_skeleton->AddRef();
    }
    drawable->m_box.m_high[0] = -3.4028235e38f;
    drawable->m_box.m_high[1] = -3.4028235e38f;
    drawable->m_box.m_high[2] = -3.4028235e38f;
    drawable->m_box.m_low[0] = 3.4028235e38f;
    drawable->m_box.m_low[1] = 3.4028235e38f;
    drawable->m_box.m_low[2] = 3.4028235e38f;

    int translucentCount = 0;
    while (file->ChunksRemaining()) {
        file->BeginChunk();
        if (file->GetCurrentID() == 0x4513) {
            int count = file->GetLong();
            for (int i = 0; i < count; i++) {
                file->BeginChunk();
                if (file->GetCurrentID() == 0x4515) {
                    file->GetPString(name);
                    bool translucent = file->GetLong() ? true : false;
                    tDrawablePose* pose = store->Find<tDrawablePose>(name);
                    tDrawablePose* d = pose;
                    if (pose) {
                        tCompositeDrawable::DrawableElement* e = drawable->AddPose(pose);
                        e->m_translucent = translucent;
                        if (translucent) {
                            translucentCount++;
                        }
                        tBox3D box;
                        d->GetBoundingBox(&box);
                        drawable->m_box.m_high[0] = bmax(box.m_high[0], drawable->m_box.m_high[0]);
                        drawable->m_box.m_high[1] = bmax(box.m_high[1], drawable->m_box.m_high[1]);
                        drawable->m_box.m_high[2] = bmax(box.m_high[2], drawable->m_box.m_high[2]);
                        drawable->m_box.m_low[0] = bmin(box.m_low[0], drawable->m_box.m_low[0]);
                        drawable->m_box.m_low[1] = bmin(box.m_low[1], drawable->m_box.m_low[1]);
                        drawable->m_box.m_low[2] = bmin(box.m_low[2], drawable->m_box.m_low[2]);
                    }
                }
                file->EndChunk();
            }
        } else if (file->GetCurrentID() == 0x4517) {
            int count = file->GetLong();
            for (int i = 0; i < count; i++) {
                file->BeginChunk();
                if (file->GetCurrentID() == 0x4518) {
                    file->GetPString(name);
                    bool translucent = file->GetLong() ? true : false;
                    int joint = file->GetLong();
                    tDrawable* d = store->Find<tDrawable>(name);
                    if (d) {
                        tCompositeDrawable::DrawableElement* e = drawable->AddEffect(d, joint);
                        e->m_translucent = translucent;
                        if (translucent) {
                            translucentCount++;
                        }
                        tBox3D box;
                        d->GetBoundingBox(&box);
                        rmt::Matrix high;
                        high.Identity();
                        high.FillScale(box.m_high[0], box.m_high[1], box.m_high[2]);
                        rmt::Matrix low;
                        low.Identity();
                        low.FillScale(box.m_low[0], box.m_low[1], box.m_low[2]);
                        tSkeleton::Joint* j = &skeleton->m_joints[joint];
                        rmt::Matrix highT;
                        highT.Mult(high, j->worldMatrix);
                        rmt::Matrix lowT;
                        lowT.Mult(low, j->worldMatrix);
                        int k;
                        for (k = 0; k < 3; k++) {
                            drawable->m_box.m_high[0] = bmax(highT.m[k][0], drawable->m_box.m_high[0]);
                            drawable->m_box.m_high[0] = bmax(lowT.m[k][0], drawable->m_box.m_high[0]);
                            drawable->m_box.m_low[0] = bmin(lowT.m[k][0], drawable->m_box.m_low[0]);
                            drawable->m_box.m_low[0] = bmin(lowT.m[k][0], drawable->m_box.m_low[0]);
                        }
                        for (k = 0; k < 3; k++) {
                            drawable->m_box.m_high[1] = bmax(highT.m[k][1], drawable->m_box.m_high[1]);
                            drawable->m_box.m_high[1] = bmax(lowT.m[k][1], drawable->m_box.m_high[1]);
                            drawable->m_box.m_low[1] = bmin(lowT.m[k][1], drawable->m_box.m_low[1]);
                            drawable->m_box.m_low[1] = bmin(lowT.m[k][1], drawable->m_box.m_low[1]);
                        }
                        for (k = 0; k < 3; k++) {
                            drawable->m_box.m_high[2] = bmax(highT.m[k][2], drawable->m_box.m_high[2]);
                            drawable->m_box.m_high[2] = bmax(lowT.m[k][2], drawable->m_box.m_high[2]);
                            drawable->m_box.m_low[2] = bmin(lowT.m[k][2], drawable->m_box.m_low[2]);
                            drawable->m_box.m_low[2] = bmin(lowT.m[k][2], drawable->m_box.m_low[2]);
                        }
                    }
                }
                file->EndChunk();
            }
        } else if (file->GetCurrentID() == 0x4514) {
            int count = file->GetLong();
            for (int i = 0; i < count; i++) {
                file->BeginChunk();
                if (file->GetCurrentID() == 0x4516) {
                    file->GetPString(name);
                    bool translucent = file->GetLong() ? true : false;
                    int joint = file->GetLong();
                    tDrawable* d = store->Find<tDrawable>(name);
                    if (d) {
                        tCompositeDrawable::DrawableElement* e = drawable->AddProp(d, joint);
                        e->m_translucent = translucent;
                        if (translucent) {
                            translucentCount++;
                        }
                        tBox3D box;
                        d->GetBoundingBox(&box);
                        rmt::Matrix high;
                        high.Identity();
                        high.FillScale(box.m_high[0], box.m_high[1], box.m_high[2]);
                        rmt::Matrix low;
                        low.Identity();
                        low.FillScale(box.m_low[0], box.m_low[1], box.m_low[2]);
                        tSkeleton::Joint* j = &skeleton->m_joints[joint];
                        rmt::Matrix highT;
                        highT.Mult(high, j->worldMatrix);
                        rmt::Matrix lowT;
                        lowT.Mult(low, j->worldMatrix);
                        int k;
                        for (k = 0; k < 3; k++) {
                            drawable->m_box.m_high[0] = bmax(highT.m[k][0], drawable->m_box.m_high[0]);
                            drawable->m_box.m_high[0] = bmax(lowT.m[k][0], drawable->m_box.m_high[0]);
                            drawable->m_box.m_low[0] = bmin(lowT.m[k][0], drawable->m_box.m_low[0]);
                            drawable->m_box.m_low[0] = bmin(lowT.m[k][0], drawable->m_box.m_low[0]);
                        }
                        for (k = 0; k < 3; k++) {
                            drawable->m_box.m_high[1] = bmax(highT.m[k][1], drawable->m_box.m_high[1]);
                            drawable->m_box.m_high[1] = bmax(lowT.m[k][1], drawable->m_box.m_high[1]);
                            drawable->m_box.m_low[1] = bmin(lowT.m[k][1], drawable->m_box.m_low[1]);
                            drawable->m_box.m_low[1] = bmin(lowT.m[k][1], drawable->m_box.m_low[1]);
                        }
                        for (k = 0; k < 3; k++) {
                            drawable->m_box.m_high[2] = bmax(highT.m[k][2], drawable->m_box.m_high[2]);
                            drawable->m_box.m_high[2] = bmax(lowT.m[k][2], drawable->m_box.m_high[2]);
                            drawable->m_box.m_low[2] = bmin(lowT.m[k][2], drawable->m_box.m_low[2]);
                            drawable->m_box.m_low[2] = bmin(lowT.m[k][2], drawable->m_box.m_low[2]);
                        }
                    }
                }
                file->EndChunk();
            }
        }
        file->EndChunk();
    }
    drawable->m_drawList.Resize(translucentCount);
    return drawable;
}

// @rename 0x8016C5D8 __ct__19DisplayListDrawableFv
// @rename 0x8016C5E8 __dt__24tCompositeDrawableLoaderFv
// @rename 0x8016C66C __dt__Q218tCompositeDrawable21DrawableEffectElementFv
// @rename 0x8016C6F8 Display__Q218tCompositeDrawable21DrawableEffectElementFv
// @rename 0x8016C730 GetMatrix__Q218tCompositeDrawable19DrawablePropElementFv
// @rename 0x8016C74C GetMatrix__Q218tCompositeDrawable19DrawablePoseElementFv
// @rename 0x8016C754 GetBoundingBox__18tCompositeDrawableFP6tBox3D
// @rename 0x8016C788 GetBoundingSphere__18tCompositeDrawableFP7tSphere
// @rename 0x8016C7AC __dt__13tDrawablePoseFv
