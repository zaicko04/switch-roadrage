// UNIT-NOTE: the frame controller TU: .text 0x80164B58-0x80166CBC, .data 0x80251878-0x8025220C,
// .sdata 0x802A5EE8-0x802A6008, .sdata2 0x802AB958-0x802AB978, .ctors 0x801FC55C (__sinit
// 0x80166C80), .bss 0x8029BA10 (0x28), .sbss 0x802A9948.
#define PURE3D_TCHUNKFILE_IMPL
#include "pure3d/tFrameController.h"
#include "pure3d/tAnimation.h"
#include "pure3d/tChunkFile.h"
#include "pure3d/tEntityStore.h"
#include "pure3d/tExpression.h"
#include "pure3d/tLightAnimation.h"
#include "pure3d/tPoseAnimation.h"
#include "pure3d/tPolySkin.h"
#include "pure3d/tCompoundMesh.h"
#include "pure3d/tCompositeDrawable.h"
#include "pure3d/tEffect.h"
#include "pure3d/tTextureAnimation.h"
#include "pure3d/tVisibilityAnimation.h"

#pragma fp_contract off

extern "C" void* memset(void* dst, int c, unsigned long n);

// TODO(header): msl s64 conversions used by the float modulo (no names yet)
extern "C" long long fn_800FB8A4(double x); // double -> long long
extern "C" float fn_800FB7F0(long long x);  // long long -> float
// end TODO(header)

#include "pure3d/scenegraph.h"

// Header statics every pure3d/game TU constructs (see game/VehicleDB.cpp).
struct UnkHandle {
    UnkHandle() : m_id(-1) {}
    int m_id;
    int m_unk4;
};
static rmt::Vector s_unkVector0(0.0f, 1.0f, 0.0f);
static UnkHandle s_unkHandle;
static rmt::Vector s_unkVector1(0.0f, 0.0f, 0.0f), s_unkVector2(0.0f, 0.0f, 0.0f);

#pragma dont_inline on
// 0x80164B58
static float FloatMod(float x, float y) {
    float pad[2]; // frame filler
    if (__fabs(y) > __fabs(x)) {
        return x;
    }
    return x - y * fn_800FB7F0(fn_800FB8A4(x / y));
}
#pragma dont_inline reset

// Clamps or wraps a frame into the animation (or the [start, end] sub-range).
inline float WrapFrame(tAnimation* anim, float frame, float start, float end) {
    float range;
    if (start < 0.0f || end < 0.0f) {
        range = (float)anim->m_numFrames;
    } else if (start == end) {
        return start;
    } else {
        range = end - start;
    }
    if (frame > range - 1.0f) {
        frame = anim->m_cyclic ? FloatMod(frame, range) : range - 1.0f;
    } else if (frame < 0.0f) {
        frame = anim->m_cyclic ? range - FloatMod(frame, range) : 0.0f;
    }
    return frame;
}

// Number of animation frames covered by deltaTime milliseconds.
inline float FramesFromTime(tAnimation* anim, float deltaTime) {
    return 0.001f * deltaTime * anim->GetFrameRate();
}

template <class T> inline void tRefAssign(T*& dst, T* src) {
    if (src) {
        src->AddRef();
    }
    if (dst) {
        dst->Release();
    }
    dst = src;
}

// 0x80164BB8
float tAnimation::RelativeFrame(float frame, float start, float end) {
    if (start < 0.0f || end < 0.0f) {
        return frame;
    }
    return frame + start;
}

// 0x80164BD8
void tAnimationFrameController::SetFrameRange(float start, float end) {
    m_rangeStart = start;
    m_rangeEnd = end;
}

// 0x80164C48
tSimpleFrameController::tSimpleFrameController() {
    m_animation = 0;
    m_frame = 0.0f;
    m_speed = 1.0f;
}

// 0x80164D34
tSimpleFrameController::~tSimpleFrameController() {
    tRefCounted::Release(m_animation);
}

// 0x80164DD4
void tSimpleFrameController::SetAnimation(tAnimation* anim) {
    float pad[2]; // frame filler
    tRefAssign(m_animation, anim);
    m_frame = 0.0f;
}

// 0x80164E34
void tSimpleFrameController::SetAnimation(tAnimation* anim, float frame, float blendFrames) {
    float pad[2]; // frame filler
    tRefAssign(m_animation, anim);
    m_frame = frame;
}

// 0x80164E9C
tAnimation* tSimpleFrameController::GetAnimation() {
    return m_animation;
}

// 0x80164EA4
void tSimpleFrameController::SetRelativeSpeed(float speed) {
    m_speed = speed;
}

// 0x80164EAC
float tSimpleFrameController::GetRelativeSpeed() {
    return m_speed;
}

// 0x80164EB4
void tSimpleFrameController::SetFrame(float frame) {
    m_frame = frame;
    if (m_animation) {
        m_frame = WrapFrame(m_animation, frame, m_rangeStart, m_rangeEnd);
    }
}

// 0x80164FA4
float tSimpleFrameController::GetFrame() {
    return m_frame;
}

// 0x80164FAC
void tSimpleFrameController::Advance(float deltaTime, bool update) {
    if (m_animation) {
        float pad[2]; // frame filler
        deltaTime = m_speed * (0.001f * deltaTime * m_animation->m_frameRate);
        SetFrame(m_frame + deltaTime);
        if (update) {
            Update();
        }
    }
}

// 0x8016503C
void tSimpleFrameController::Reset() {
    tRefCounted::Release(m_animation);
    m_speed = 1.0f;
    m_frame = 0.0f;
    m_rangeStart = -1.0f;
    m_rangeEnd = -1.0f;
}

// 0x80165098
bool tSimpleFrameController::LastFrameReached() {
    if (m_animation) {
        if (m_animation->GetCyclic() == true) {
            return false;
        }
        return m_frame >= (float)(m_animation->GetNumFrames() - 1);
    }
    return false;
}

// 0x80165104
tBlendFrameController::tBlendFrameController() : m_speed(1.0f), m_numLayers(0) {
    memset(m_layers, 0, sizeof(m_layers));
}

// 0x801651AC
tBlendFrameController::tBlendFrameController(const tBlendFrameController& c)
    : tAnimationFrameController(c), m_speed(c.m_speed), m_numLayers(c.m_numLayers) {
    memset(m_layers, 0, sizeof(m_layers));
}

// 0x80165274
tBlendFrameController::~tBlendFrameController() {}

// 0x80165314
void tBlendFrameController::SetAnimation(tAnimation* anim) {
    m_layers[0].Set(anim, m_rangeStart, m_rangeEnd);
    m_layers[0].frame = 0.0f;
    m_layers[0].blendTime = 0.0f;
    m_layers[0].invBlendTime = 0.0f;
    m_layers[0].elapsed = 0.0f;
    m_layers[0].weight = 1.0f;
    for (int i = 1; i < m_numLayers; i++) {
        m_layers[i].Set(0, -1.0f, -1.0f);
    }
    m_numLayers = 1;
}

// 0x801653B8
void tBlendFrameController::SetAnimationNoBlend(tAnimation* anim, float frame) {
    m_layers[0].Set(anim, m_rangeStart, m_rangeEnd);
    m_layers[0].frame = frame;
    m_layers[0].blendTime = 0.0f;
    m_layers[0].invBlendTime = 0.0f;
    m_layers[0].elapsed = 0.0f;
    m_layers[0].weight = 1.0f;
    for (int i = 1; i < m_numLayers; i++) {
        m_layers[i].Set(0, -1.0f, -1.0f);
    }
    m_numLayers = 1;
}

// 0x80165468
void tBlendFrameController::SetAnimation(tAnimation* anim, float frame, float blendFrames) {
    if (blendFrames <= 0.0f) {
        SetAnimationNoBlend(anim, frame);
        return;
    }
    if (m_numLayers == MAX_LAYERS) {
        RemoveOldestLayer();
    }
    m_layers[m_numLayers].Set(anim, m_rangeStart, m_rangeEnd);
    m_layers[m_numLayers].frame = WrapFrame(anim, frame, m_rangeStart, m_rangeEnd);
    m_layers[m_numLayers].blendTime = blendFrames;
    m_layers[m_numLayers].invBlendTime = 1.0f / blendFrames;
    m_layers[m_numLayers].elapsed = 0.0f;
    m_layers[m_numLayers].weight = 0.0f;
    m_numLayers++;
}

// 0x80165644
tAnimation* tBlendFrameController::GetAnimation() {
    if (m_numLayers != 0) {
        Layer& layer = m_layers[m_numLayers - 1];
        return layer.anim;
    }
    return 0;
}

// 0x8016566C
void tBlendFrameController::SetFrame(float frame) {
    float pad[4]; // frame filler
    if (m_numLayers != 0) {
        Layer& layer = m_layers[m_numLayers - 1];
        layer.frame = WrapFrame(layer.anim, frame, layer.rangeStart, layer.rangeEnd);
    }
}

// 0x80165768
float tBlendFrameController::GetFrame() {
    if (m_numLayers != 0) {
        return m_layers[m_numLayers - 1].frame;
    }
    return 0.0f;
}

// 0x80165788
void tBlendFrameController::Advance(float deltaTime, bool update) {
    float pad[10]; // frame filler
    if (m_numLayers == 0) {
        return;
    }
    if (m_layers[0].anim == 0) {
        return;
    }
    int active = 0;
    if (m_layers[0].anim) {
        tAnimation* anim = m_layers[0].anim;
        m_layers[0].frame =
            WrapFrame(anim, m_layers[0].frame + m_speed * (0.001f * deltaTime * anim->m_frameRate),
                      m_layers[0].rangeStart, m_layers[0].rangeEnd);
        active = 1;
    }
    float step = 0.001f * deltaTime;
    for (int i = 1; i < m_numLayers; i++) {
        tAnimation* anim = m_layers[i].anim;
        if (anim) {
            float delta = m_speed * (step * anim->m_frameRate);
            m_layers[i].elapsed += delta;
            if (m_layers[i].elapsed < m_layers[i].blendTime) {
                m_layers[i].frame = WrapFrame(anim, m_layers[i].frame + delta,
                                              m_layers[i].rangeStart, m_layers[i].rangeEnd);
                float t = m_layers[i].elapsed * m_layers[i].invBlendTime;
                float weight;
                if (t < 0.0f) {
                    weight = 0.0f;
                } else if (t > 1.0f) {
                    weight = 1.0f;
                } else {
                    weight = t * t * (3.0f - (t + t));
                }
                m_layers[i].weight = weight;
                active++;
            }
        }
    }
    while (active != m_numLayers) {
        RemoveOldestLayer();
    }
    if (update) {
        Update();
    }
}

// 0x80165A7C
void tBlendFrameController::Update() {
    if (m_numLayers < 2) {
        if (m_layers[0].anim) {
            UpdateSingle();
        }
    } else {
        UpdateBlended();
    }
}

// 0x80165AD4
void tBlendFrameController::RemoveOldestLayer() {
    m_layers[0].Set(0, -1.0f, -1.0f);
    for (int i = 1; i < m_numLayers; i++) {
        m_layers[i - 1] = m_layers[i];
    }
    if (m_numLayers > 0) {
        m_layers[m_numLayers - 1].Clear();
    }
    m_numLayers--;
}

// 0x80165B98
tBlendFrameController::Layer::Layer() {
    frame = 0.0f;
    blendTime = 0.0f;
    invBlendTime = 0.0f;
    elapsed = 0.0f;
    weight = 1.0f;
    anim = 0;
}

// 0x80165BC0
tBlendFrameController::Layer::~Layer() {
    tRefCounted::Release(anim);
}

// 0x80165C24
void tBlendFrameController::Layer::Set(tAnimation* a, float start, float end) {
    float pad[2]; // frame filler
    tRefAssign(anim, a);
    rangeStart = start;
    rangeEnd = end;
}

// 0x80165C9C
void tBlendFrameController::Layer::Clear() {
    anim = 0;
}

// 0x80165CA8
void tBlendFrameController::Reset() {
    m_speed = 1.0f;
    m_numLayers = 0;
    for (int i = 0; i < MAX_LAYERS; i++) {
        if (m_layers[i].anim) {
            m_layers[i].anim->Release();
        }
        m_layers[i].anim = 0;
        m_layers[i].frame = 0.0f;
        m_layers[i].blendTime = 1.0f;
        m_layers[i].invBlendTime = 1.0f;
        m_layers[i].elapsed = 0.0f;
        m_layers[i].weight = 0.0f;
        m_layers[i].rangeStart = -1.0f;
        m_layers[i].rangeEnd = -1.0f;
    }
}

// 0x80165D54
bool tBlendFrameController::LastFrameReached() {
    if (m_numLayers > 0) {
        tAnimation* anim = m_layers[m_numLayers - 1].anim;
        if (anim->GetCyclic() == true) {
            return false;
        }
        return m_layers[m_numLayers - 1].frame >= (float)(anim->GetNumFrames() - 1);
    }
    return false;
}

// 0x80165DCC
tFrameControllerLoader::tFrameControllerLoader() : tSimpleChunkHandler(0x4520) {
    m_handlers = new Handler*[4];
    for (int i = 0; i < 4; i++) {
        m_handlers[i] = 0;
    }
}

// 0x80165E60
tFrameControllerLoader::~tFrameControllerLoader() {
    for (int i = 0; i < 4; i++) {
        tRefCounted::Release(m_handlers[i]);
    }
    delete[] m_handlers;
}

// 0x80165F20
void tFrameControllerLoader::AddHandler(Handler* handler) {
    float pad[2]; // frame filler
    for (int i = 0; i < 4; i++) {
        if (m_handlers[i] == 0) {
            tRefAssign(m_handlers[i], handler);
            return;
        }
    }
}

// 0x80165FB0
tEntity* tFrameControllerLoader::LoadObject(tChunkFile* file, tEntityStore* store) {
    char name[256];
    file->GetString(name);
    int version = file->GetLong();
    int type = file->GetLong();
    if (CheckType(type)) {
        return Create(name, version, type, file, store);
    }
    for (int i = 0; i < 4; i++) {
        if (m_handlers[i]->CheckType(type)) {
            tFrameController* controller = m_handlers[i]->Load(name, version, type, file, store);
            m_status = controller == 0 ? 1 : 0;
            return controller;
        }
    }
    return 0;
}

// 0x80166134
bool tFrameControllerLoader::CheckType(int type) {
    switch (type) {
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
    case 8:
    case 13:
    case 14:
    case 15:
        return true;
    case 0:
    default:
        return false;
    }
}

// 0x80166170
tFrameController* tFrameControllerLoader::Create(const char* name, int version, int type,
                                                 tChunkFile* file, tEntityStore* store) {
    char objectName[256];
    char animName[256];
    file->GetString(objectName);
    file->GetString(animName);

    tFrameController* controller = 0;
    switch (type) {
    case CAMERA: {
        tCameraAnimationController* c = new tCameraAnimationController;
        c->SetName(name);
        c->SetCamera(store->Find<tVectorCamera>(objectName));
        tCameraAnimation* anim = store->Find<tCameraAnimation>(animName);
        if (anim) {
            c->SetAnimation(anim);
        }
        controller = c;
        break;
    }
    case EXPRESSION: {
        tExpressionAnimationController* c = new tExpressionAnimationController;
        c->SetName(name);
        tExpressionMixer* mixer = store->Find<tExpressionMixer>(objectName);
        if (!mixer) {
            c->Release();
            break;
        }
        c->SetMixer(mixer);
        tExpressionAnimation* anim = store->Find<tExpressionAnimation>(animName);
        if (anim) {
            c->SetAnimation(anim);
        }
        controller = c;
        break;
    }
    case LIGHT: {
        tLightAnimationController* c = new tLightAnimationController;
        c->SetName(name);
        c->SetLight(store->Find<tLight>(objectName));
        tLightAnimation* anim = store->Find<tLightAnimation>(animName);
        if (anim) {
            c->SetAnimation(anim);
        }
        controller = c;
        break;
    }
    case POLYSKIN_POSE: {
        tPolySkin* skin = store->Find<tPolySkin>(objectName);
        tPoseAnimation* anim = store->Find<tPoseAnimation>(animName);
        if (skin) {
            tPoseAnimationController* c = new tPoseAnimationController;
            c->SetName(name);
            c->SetPose(skin->GetPose());
            if (anim) {
                c->SetAnimation(anim);
            }
            controller = c;
        }
        break;
    }
    case COMPOUNDMESH_POSE: {
        tCompoundMesh* mesh = store->Find<tCompoundMesh>(objectName);
        tPoseAnimation* anim = store->Find<tPoseAnimation>(animName);
        if (mesh) {
            tPoseAnimationController* c = new tPoseAnimationController;
            c->SetName(name);
            c->SetPose(mesh->GetPose());
            if (anim) {
                c->SetAnimation(anim);
            }
            controller = c;
        }
        break;
    }
    case COMPOSITEDRAWABLE_POSE: {
        tCompositeDrawable* drawable = store->Find<tCompositeDrawable>(objectName);
        tPoseAnimation* anim = store->Find<tPoseAnimation>(animName);
        if (drawable) {
            tPoseAnimationController* c = new tPoseAnimationController;
            c->SetName(name);
            c->SetPose(drawable->GetPose());
            if (anim) {
                c->SetAnimation(anim);
            }
            controller = c;
        }
        break;
    }
    case SCENEGRAPH_VISIBILITY: {
        tVisibilityAnimation* anim = store->Find<tVisibilityAnimation>(animName);
        tVisibilityAnimationController* c = new tVisibilityAnimationController;
        c->SetName(name);
        if (anim) {
            Scenegraph::Scenegraph* sg =
                store->FindUID<Scenegraph::Scenegraph>(anim->GetSceneGraphUID());
            if (sg) {
                c->SetSceneGraph(sg);
            }
            c->SetAnimation(anim);
        }
        controller = c;
        break;
    }
    case COMPOSITEDRAWABLE_VISIBILITY: {
        tVisibilityAnimation* anim = store->Find<tVisibilityAnimation>(animName);
        tCompDrawVisibilityAnimationController* c = new tCompDrawVisibilityAnimationController;
        c->SetName(name);
        if (anim) {
            tCompositeDrawable* drawable =
                store->FindUID<tCompositeDrawable>(anim->GetSceneGraphUID());
            if (drawable) {
                c->SetDrawable(drawable);
            }
            c->SetAnimation(anim);
        }
        controller = c;
        break;
    }
    case TEXTURE: {
        tTextureAnimationController* c = new tTextureAnimationController;
        tTextureAnimation* anim = store->Find<tTextureAnimation>(animName);
        c->SetName(name);
        if (anim) {
            c->SetAnimation(anim);
            tShader* material = anim->m_material;
            c->SetMaterial(material);
        }
        controller = c;
        break;
    }
    case EFFECT: {
        tEffect* effect = store->Find<tEffect>(objectName);
        if (effect) {
            tEffectController* c = new tEffectController;
            c->SetName(name);
            c->SetEffect(effect);
            controller = c;
        }
        break;
    }
    }
    return controller;
}

// @rename 0x80164BE4 __dt__16tFrameControllerFv
// @rename 0x80164CC0 __dt__25tAnimationFrameControllerFv
// @rename 0x80166A9C SetRelativeSpeed__21tBlendFrameControllerFf
// @rename 0x80166AA4 GetRelativeSpeed__21tBlendFrameControllerFv
// @rename 0x80166AAC Cast__27tSafeEntityCaster<7tEffect>FP7tEntity
// @rename 0x80166AE0 Cast__38tSafeEntityCaster<17tTextureAnimation>FP7tEntity
// @rename 0x80166B14 Cast__41tSafeEntityCaster<20tVisibilityAnimation>FP7tEntity
// @rename 0x80166B48 Cast__34tSafeEntityCaster<13tCompoundMesh>FP7tEntity
// @rename 0x80166B7C Cast__36tSafeEntityCaster<15tLightAnimation>FP7tEntity
// @rename 0x80166BB0 Cast__41tSafeEntityCaster<20tExpressionAnimation>FP7tEntity
// @rename 0x80166BE4 Cast__37tSafeEntityCaster<16tExpressionMixer>FP7tEntity
// @rename 0x80166C18 Cast__37tSafeEntityCaster<16tCameraAnimation>FP7tEntity
// @rename 0x80166C4C Cast__34tSafeEntityCaster<13tVectorCamera>FP7tEntity
// @rename 0x80166C80 __sinit_tFrameController_cpp
