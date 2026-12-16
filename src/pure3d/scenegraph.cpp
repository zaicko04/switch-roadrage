// UNIT-NOTE: TU pure3d/scenegraph.cpp = .text 0x801907B0-0x80193550: Scenegraph, the visitors,
// Node, Branch, Leaf, Transform, Drawable, Attachment (0x801907B0-0x801920DC), Visibility::Display,
// the Camera/LightGroup dtors, the two chunk loaders and their reader (pure3d/scenegraphLoader.h),
// then the weak tail (loader dtors, ~Visibility, Drawable::GetMatrix), the __sinit 0x801934D8
// (builds s_identity) and the Drawable DisplayListDrawable thunks 0x80193540/0x80193548.
// .ctors 0x801FC584. .data ~0x80257F7C-0x802585F8 (the weak SceneGraphVisitor vtable 0x8025803C,
// vtables Loader 0x802580D4 .. Scenegraph 0x80258564). .bss 0x8029BBB8-0x8029BC38 (s_identity,
// s_scratch). .sdata2 0x802ABC10-0x802ABC18.
#include "pure3d/scenegraph.h"
#include "pure3d/scenegraphLoader.h"
#include "pure3d/tPose.h"
#include "pure3d/tPlatform.h"
#include "pure3d/tContext.h"
#include "pure3d/tMatrixStack.h"
#include "pure3d/tChunkFile.h"
#include "pure3d/tEntityStore.h"
#include "pure3d/tCamera.h"
#include "pure3d/tLight.h"
#include "pure3d/tDrawablePose.h"
#include "pure3d/tCompositeDrawable.h"
#include "radmath/radmath.hpp"

extern "C" void* memset(void* dst, int c, unsigned int n);
extern "C" void* memcpy(void* dst, const void* src, unsigned int n);


// the identity matrix Node::GetLocalMatrix/GetWorldMatrix return for root nodes
static rmt::Matrix s_identity(1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f,
                              0.0f, 0.0f, 0.0f, 0.0f, 1.0f);
// Transform::Display's scratch matrix
static rmt::Matrix s_scratch;
// @data 0x8029BBB8 s_identity
// @data 0x8029BBF8 s_scratch
// @data 0x8025803C __vt__Q210Scenegraph17SceneGraphVisitor

inline tMatrixStack* p3dStack() {
    tMatrixStack* stack = tPlatform::Get()->m_context->GetMatrixStack(0);
    return stack;
}

namespace Scenegraph {

template <class T> inline void AssignChild(T*& dst, T* src) {
    T* p = src;
    if (p) {
        src->AddRef();
    }
    if (dst) {
        dst->Release();
    }
    dst = src;
}

// 0x801907B0
Scenegraph::~Scenegraph() {
    tRefCounted::Release(m_root);
}

// 0x8019084C
void Scenegraph::Display() {
    if (m_root->m_flags & Node::DIRTY_UPDATE) {
        m_root->Update(&s_identity);
    }
    p3dStack()->Push();
    rmt::Matrix m = *p3dStack()->Top();
    p3dStack()->Load(s_identity);
    m_root->Display(&m, &m_drawList);
    m_drawList.Display(&m);
    p3dStack()->Pop();
}

// 0x801909CC
Node* Scenegraph::Find(const char* name) {
    return FindSubNode(m_root, tName::MakeUID(name));
}

// 0x80190A10
Node* Scenegraph::FindSubNode(Node* root, tUID uid) {
    if (!root) {
        return 0;
    }
    if (root->GetUID() == uid) {
        return root;
    }
    unsigned int n = root->GetNumChildren();
    for (unsigned int i = 0; i < n; i++) {
        Node* found = FindSubNode(root->GetChild(i), uid);
        if (found) {
            return found;
        }
    }
    return 0;
}

// 0x80190B60
void DrawableCounter::Visit(Node* node) {
    if (dynamic_cast<Drawable*>(node)) {
        m_count++;
    }
}

// 0x80190BB4
void TranslucentDrawableCounter::Visit(Node* node) {
    Drawable* d = dynamic_cast<Drawable*>(node);
    if (d && d->m_translucent) {
        m_count++;
    }
}

// 0x80190C14
void Scenegraph::Traverse(Node* node, SceneGraphVisitor* v) {
    unsigned int n = node->GetNumChildren();
    v->Visit(node);
    for (unsigned int i = 0; i < n; i++) {
        Traverse(node->GetChild(i), v);
    }
}

// 0x80190D58
Node::~Node() {}

// 0x80190DBC
void Node::SetParent(Node* parent) {
    m_parent = parent;
}

// 0x80190DC4
Node* Node::GetParent() {
    return m_parent;
}

// 0x80190DCC
const rmt::Matrix* Node::GetLocalMatrix() {
    if (m_parent) {
        return m_parent->GetLocalMatrix();
    }
    return &s_identity;
}

// 0x80190E10
const rmt::Matrix* Node::GetWorldMatrix() {
    m_flags &= ~DIRTY_WORLD;
    if (m_parent) {
        return m_parent->GetWorldMatrix();
    }
    return &s_identity;
}

// 0x80190E60
void Node::SetDirty(bool set, unsigned int flags, int mode, bool test) {
    if (mode == 1 && m_parent) {
        if (set) {
            if (test && (flags & m_flags) == flags) {
                return;
            }
        } else {
            if (test && (m_flags & flags) == 0) {
                return;
            }
        }
        m_parent->SetDirty(set, flags, mode, test);
    }
    if (set) {
        m_flags |= flags;
    } else {
        m_flags &= ~flags;
    }
}

// 0x80190F28
Branch::Branch(int maxChildren) {
    m_numChildren = 0;
    m_maxChildren = maxChildren;
    m_children = new Node*[m_maxChildren];
    for (int i = 0; i < m_maxChildren; i++) {
        m_children[i] = 0;
    }
}

// 0x80190FDC
Branch::~Branch() {
    int i;
    for (i = 0; i < m_maxChildren; i++) {
        if (m_children[i]) {
            m_children[i]->SetParent(0);
        }
        tRefCounted::Release(m_children[i]);
    }
    delete[] m_children;
}

// 0x801910C0
Node* Branch::GetChild(unsigned int i) {
    unsigned int n = 0;
    for (int j = 0; j < m_maxChildren; j++) {
        if (m_children[j]) {
            if (n == i) {
                return m_children[j];
            }
            n++;
        }
    }
    return 0;
}

// 0x80191118
void Branch::AddChild(Node* node) {
    if (!node) {
        return;
    }
    if (m_numChildren == m_maxChildren) {
        Resize(m_maxChildren * 2);
    }
    for (int i = 0; i < m_maxChildren; i++) {
        if (!m_children[i]) {
            AssignChild(m_children[i], node);
            node->SetParent(this);
            m_numChildren++;
            return;
        }
    }
}

// 0x8019120C
void Branch::RemoveChild(Node* node) {
    for (int i = 0; i < m_maxChildren; i++) {
        if (m_children[i] && m_children[i] == node) {
            m_children[i]->SetParent(0);
            tRefCounted::Release(m_children[i]);
            m_numChildren--;
            return;
        }
    }
}

// 0x801912C4
void Branch::Display(const rmt::Matrix* world, tDrawList* list) {
    for (int i = 0; i < m_maxChildren; i++) {
        if (m_children[i]) {
            m_children[i]->Display(world, list);
        }
    }
}

// 0x8019133C
void Branch::Update(const rmt::Matrix* world) {
    for (int i = 0; i < m_maxChildren; i++) {
        if (m_children[i] && (m_children[i]->GetFlags() & DIRTY_UPDATE)) {
            m_children[i]->Update(world);
        }
    }
    m_flags &= ~DIRTY_UPDATE;
}

// 0x801913DC
void Branch::SetDirty(bool set, unsigned int flags, int mode, bool test) {
    if (mode == 2) {
        if (set) {
            if (test && (flags & m_flags) == flags) {
                return;
            }
        } else {
            if (test && (m_flags & flags) == 0) {
                return;
            }
        }
        for (int i = 0; i < m_maxChildren; i++) {
            if (m_children[i]) {
                m_children[i]->SetDirty(set, flags, mode, test);
            }
        }
    }
    Node::SetDirty(set, flags, mode, test);
}

// 0x801914BC
void Branch::Resize(int maxChildren) {
    m_maxChildren = maxChildren;
    Node** children = new Node*[m_maxChildren];
    memset(children, 0, m_maxChildren * sizeof(Node*));
    memcpy(children, m_children, m_numChildren * sizeof(Node*));
    delete[] m_children;
    m_children = children;
}

// 0x80191530
Leaf::~Leaf() {}

// NONMATCHING: regalloc only in the inlined ~Branch loop (r26-r31 rotated)
// 0x801915BC
Transform::~Transform() {}

// 0x801916A8
const rmt::Matrix* Transform::GetLocalMatrix() {
    return &m_matrix;
}

// 0x801916B0
const rmt::Matrix* Transform::GetWorldMatrix() {
    unsigned int flags = m_flags;
    if ((flags & DIRTY_WORLD) && !(flags & WORLD_FIXED)) {
        m_worldMatrix.Mult(m_matrix, *m_parent->GetWorldMatrix());
        m_flags &= ~DIRTY_WORLD;
    }
    return &m_worldMatrix;
}

// 0x80191720
rmt::Matrix* Transform::GetMatrixForWrite() {
    Invalidate();
    return &m_matrix;
}

// 0x80191798
void Transform::SetWorldMatrix(const rmt::Matrix& m) {
    m_worldMatrix = m;
}

// 0x8019181C
void Transform::Display(const rmt::Matrix* world, tDrawList* list) {
    s_scratch.Mult(m_worldMatrix, *world);
    p3dStack()->Push();
    p3dStack()->Load(s_scratch);
    Branch::Display(world, list);
    p3dStack()->Pop();
}

// 0x80191910
void Transform::Update(const rmt::Matrix* world) {
    if (!(m_flags & WORLD_FIXED)) {
        m_worldMatrix.Mult(m_matrix, *world);
    }
    m_flags &= ~DIRTY_WORLD;
    Branch::Update(&m_worldMatrix);
}

// 0x801919CC
Drawable::~Drawable() {
    tRefCounted::Release(m_drawable);
}

// 0x80191A74
void Drawable::Display(const rmt::Matrix* world, tDrawList* list) {
    if (m_drawable) {
        if (m_translucent) {
            m_flags |= WORLD_FIXED;
            list->Add((tDrawListEntry*)(DisplayListDrawable*)this);
        } else {
            m_drawable->Display();
        }
    }
}

// 0x80191AE4
Attachment::~Attachment() {
    tRefCounted::Release(m_drawable);
    delete[] m_joints;
}

// 0x80191BF4
void Attachment::AddChild(Node* node) {
    AddChild(-1, node);
}

// 0x80191C1C
void Attachment::AddChild(int joint, Node* node) {
    if (!node) {
        return;
    }
    if (m_numChildren == m_maxChildren) {
        Resize(m_maxChildren * 2);
    }
    for (int i = 0; i < m_maxChildren; i++) {
        if (!m_children[i]) {
            Transform* t = new Transform(1);
            t->AddChild(node);
            AssignChild(m_children[i], (Node*)t);
            m_children[i]->SetParent(this);
            m_joints[i] = joint;
            m_numChildren++;
            return;
        }
    }
}

// 0x80191D6C
void Attachment::Display(const rmt::Matrix* world, tDrawList* list) {
    if (m_drawable) {
        m_drawable->Display();
    }
    Branch::Display(world, list);
    Invalidate();
}

// NONMATCHING: regalloc only (loop counter/offset registers swapped in both loops)
// 0x80191E50
void Attachment::Update(const rmt::Matrix* world) {
    Transform* t;
    if (m_drawable) {
        m_drawable->GetPose()->Evaluate(0);
        for (int i = 0; i < m_maxChildren; i++) {
            if (m_children[i]) {
                t = dynamic_cast<Transform*>(m_children[i]);
                t->Invalidate();
                t->m_matrix = m_drawable->GetPose()->GetJoint(m_joints[i])->worldMatrix;
            }
        }
    }
    Branch::Update(world);
}

// 0x8019203C
void Attachment::Resize(int maxChildren) {
    Branch::Resize(maxChildren);
    int* joints = new int[m_maxChildren];
    memcpy(joints, m_joints, m_numChildren * sizeof(int));
    delete[] m_joints;
    m_joints = joints;
}

// 0x801920DC
void Visibility::Display(const rmt::Matrix* world, tDrawList* list) {
    if (m_visible) {
        Branch::Display(world, list);
    }
}

// 0x80192160
Camera::~Camera() {
    tRefCounted::Release(m_camera);
}

// 0x80192200
LightGroup::~LightGroup() {
    tRefCounted::Release(m_lightGroup);
}

// 0x801922A0
Loader16::Loader16() : tSimpleChunkHandler(0x9100) {}

// 0x80192300
tEntity* Loader16::LoadObject(tChunkFile* file, tEntityStore* store) {
    return m_impl.LoadScenegraph(file, store);
}

// 0x80192324
Loader::Loader() : tSimpleChunkHandler(0x120100) {}

// 0x80192384
tEntity* Loader::LoadObject(tChunkFile* file, tEntityStore* store) {
    return m_impl.LoadScenegraph(file, store);
}

// NONMATCHING: frame 0x148 vs 0x150. Target slots: name 0x30, 4-byte gap 0x2C, counter 0x24,
// new-temp 0x20, 8 more bytes at 0x18; two unused int fillers (after name, before the Resize)
// reach 99.99% but the new-temp stays below them. Code otherwise identical
// 0x801923A8
Scenegraph* LoaderImpl::LoadScenegraph(tChunkFile* file, tEntityStore* store) {
    char name[256];
    file->GetPString(name);
    file->GetLong(); // version

    Scenegraph* sg = new Scenegraph(0);
    sg->SetName(name);

    while (file->ChunksRemaining()) {
        switch (file->BeginChunk()) {
        case 0x9101:
        case 0x120101: {
            file->BeginChunk();
            Node* root = LoadNode(file, store);
            sg->SetRoot(root);
            file->EndChunk();
            break;
        }
        }
        file->EndChunk();
    }

    TranslucentDrawableCounter counter;
    Scenegraph::Traverse(sg->GetRoot(), &counter);
    int count = counter.m_count;
    sg->m_drawList.Resize(count);
    return sg;
}

// NONMATCHING: stack slot offsets only (target has 4-byte gaps after the Attachment and
// translucent-Drawable name buffers, and different caster/new-temp slots); code identical
// 0x80192614
Node* LoaderImpl::LoadNode(tChunkFile* file, tEntityStore* store) {
    switch (file->GetCurrentID()) {
    case 0x9102:
    case 0x120102: {
        char name[256];
        file->GetPString(name);
        unsigned int numChildren = file->GetLong();
        Branch* branch = new Branch(numChildren);
        branch->SetName(name);
        for (unsigned int i = 0; i < numChildren; i++) {
            file->BeginChunk();
            branch->AddChild(LoadNode(file, store));
            file->EndChunk();
        }
        return branch;
    }
    case 0x9103:
    case 0x120103: {
        char name[256];
        file->GetPString(name);
        unsigned int numChildren = file->GetLong();
        Transform* transform = new Transform(numChildren);
        transform->SetName(name);
        file->GetData(transform->GetMatrixForWrite(), 16, 4);
        for (unsigned int i = 0; i < numChildren; i++) {
            file->BeginChunk();
            transform->AddChild(LoadNode(file, store));
            file->EndChunk();
        }
        return transform;
    }
    case 0x9107:
    case 0x120105: {
        char name[256];
        file->GetPString(name);
        char drawableName[256];
        file->GetPString(drawableName);
        unsigned int numChildren = file->GetLong();
        Attachment* attachment =
            new Attachment(numChildren, store->Find<tDrawablePose>(drawableName));
        attachment->SetName(name);
        for (unsigned int i = 0; i < numChildren; i++) {
            file->BeginChunk();
            file->GetCurrentID();
            int joint = file->GetLong();
            file->BeginChunk();
            attachment->AddChild(joint, LoadNode(file, store));
            file->EndChunk();
            file->EndChunk();
        }
        return attachment;
    }
    case 0x9109:
    case 0x120104: {
        char name[256];
        file->GetPString(name);
        unsigned int numChildren = file->GetLong();
        Visibility* visibility = new Visibility;
        visibility->SetName(name);
        visibility->SetVisible(file->GetLong() ? true : false);
        for (unsigned int i = 0; i < numChildren; i++) {
            file->BeginChunk();
            visibility->AddChild(LoadNode(file, store));
            file->EndChunk();
        }
        return visibility;
    }
    case 0x9104: {
        char name[256];
        file->GetPString(name);
        char drawableName[256];
        file->GetPString(drawableName);
        Drawable* drawable = new Drawable(store->Find<tDrawable>(drawableName));
        drawable->SetName(name);
        drawable->SetTranslucent(false);
        return drawable;
    }
    case 0x120107: {
        bool translucent = false;
        char name[256];
        file->GetPString(name);
        char drawableName[256];
        file->GetPString(drawableName);
        if (file->GetLong() == 1) {
            translucent = true;
        }
        Drawable* drawable = new Drawable(store->Find<tDrawable>(drawableName));
        drawable->SetName(name);
        drawable->SetTranslucent(translucent);
        return drawable;
    }
    case 0x9105:
    case 0x120108: {
        char name[256];
        file->GetPString(name);
        char cameraName[256];
        file->GetPString(cameraName);
        Camera* camera = new Camera(store->Find<tCamera>(cameraName));
        camera->SetName(name);
        return camera;
    }
    case 0x9106:
    case 0x120109: {
        char name[256];
        file->GetPString(name);
        char lightGroupName[256];
        file->GetPString(lightGroupName);
        LightGroup* lightGroup = new LightGroup(store->Find<tLightGroup>(lightGroupName));
        lightGroup->SetName(name);
        return lightGroup;
    }
    default:
        return 0;
    }
}

} // namespace Scenegraph

// weak functions emitted in this TU
// @rename 0x801910B8 GetNumChildren__Q210Scenegraph6BranchFv
// @rename 0x801915A4 GetNumChildren__Q210Scenegraph4LeafFv
// @rename 0x801915AC GetChild__Q210Scenegraph4LeafFUi
// @rename 0x801915B4 Update__Q210Scenegraph4LeafFPCQ23rmt6Matrix
// @rename 0x801915B8 Display__Q210Scenegraph4LeafFPCQ23rmt6MatrixP9tDrawList
// @rename 0x801932B8 __dt__Q210Scenegraph6LoaderFv
// @rename 0x8019333C __dt__Q210Scenegraph8Loader16Fv
// @rename 0x801933C0 __dt__Q210Scenegraph10VisibilityFv
// @rename 0x801934AC GetMatrix__Q210Scenegraph8DrawableFv

// 0x801934D8
// (__sinit_scenegraph_cpp: builds s_identity)

// the Drawable DisplayListDrawable thunks
// @rename 0x80193540 @24@GetMatrix__Q210Scenegraph8DrawableFv
// @rename 0x80193548 @24@GetDrawable__Q210Scenegraph8DrawableFv
