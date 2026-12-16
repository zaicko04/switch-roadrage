// UNIT-NOTE: TU pure3d/sgTransformAnimation.cpp = .text 0x8018FC1C-0x801907B0: TransformAnimation,
// TransformAnimationController, TransformAnimationLoader, TransformFrameControllerLoader, ending
// with the weak loader dtors and tSafeEntityCaster<TransformAnimation>::Cast. .sdata2
// 0x802ABC00-0x802ABC08. No .ctors/.bss.
#define PURE3D_TCHUNKFILE_IMPL
#define RMT_VECTOR_ASSIGN
#define RMT_VECTOR_COPY_CTOR
#include "pure3d/scenegraph.h"
#include "pure3d/tChannel.h"
#include "pure3d/tChunkFile.h"
#include "pure3d/tEntityStore.h"

extern "C" unsigned int strlen(const char* s);
extern "C" char* strcpy(char* dst, const char* src);

namespace Scenegraph {

// 0x8018FC1C
TransformAnimation::~TransformAnimation() {
    delete m_rotation;
    delete m_translation;
    delete[] m_nodeName;
}

// 0x8018FCDC
TransformAnimationController::~TransformAnimationController() {
    tRefCounted::Release(m_scenegraph);
}

// stands in for the controller's GetScenegraph() accessor (a pointer-returning inline: one 4-byte slot)
inline Scenegraph* SourceScenegraph(const TransformAnimationController& c) { return c.m_scenegraph; }

inline TransformAnimationController::TransformAnimationController(
    const TransformAnimationController& c) {
    SetNameObject(*(const tName*)&c);
    SetScenegraph(SourceScenegraph(c));
    m_speed = c.m_speed;
}

// 0x8018FD58
tFrameController* TransformAnimationController::Clone() {
    return new TransformAnimationController(*this);
}

// 0x8018FE4C
bool TransformAnimationController::ValidAnimation(tAnimation* anim) {
    if (dynamic_cast<TransformAnimation*>(anim)) {
        return true;
    }
    return false;
}

// 0x8018FE94
void TransformAnimationController::UpdateSingle() {
    TransformAnimation* anim = (TransformAnimation*)m_layers[0].anim;
    float frame = anim->RelativeFrame(m_layers[0].frame, -1.0f, -1.0f);
    Transform* t = dynamic_cast<Transform*>(m_scenegraph->Find(anim->GetNodeName()));
    if (t) {
        tVectorChannel* translation = anim->GetTranslation();
        if (translation) {
            translation->GetValue(frame, &t->GetMatrixForWrite()->Row(3));
        }
        // the original tests the translation channel again here (same slip as UpdateBlended)
        tRotationChannel* rotation = anim->GetRotation();
        if (translation) {
            rotation->GetMatrix(frame, t->GetMatrixForWrite());
        }
    }
}

// NONMATCHING: regalloc (this/anim/t/channel rotated) and slot offsets (+4 for every local); the
// translation add loads v.z late in the target; ScaleAdd gives fmadds and a 0x20 smaller frame
// 0x8018FF78
void TransformAnimationController::UpdateBlended() {
    rmt::Vector translation(0.0f, 0.0f, 0.0f);
    TransformAnimation* anim = (TransformAnimation*)m_layers[0].anim;
    Transform* t = dynamic_cast<Transform*>(m_scenegraph->Find(anim->m_nodeName));
    tVectorChannel* channel = anim->m_translation;
    if (channel) {
        channel->GetValue(anim->RelativeFrame(m_layers[0].frame, -1.0f, -1.0f), &translation);
    }
    int i;
    for (i = 1; i < m_numLayers; i++) {
        tVectorChannel* c = ((TransformAnimation*)m_layers[i].anim)->m_translation;
        if (c) {
            float frame = m_layers[i].anim->RelativeFrame(m_layers[i].frame, -1.0f, -1.0f);
            rmt::Vector v;
            translation.Scale(1.0f - m_layers[i].weight);
            c->GetValue(frame, &v);
            translation += v * m_layers[i].weight;
        }
    }
    t->GetMatrixForWrite()->Row(3) = translation;

    rmt::Quaternion q;
    q.w = 0.0f;
    q.x = 0.0f;
    q.y = 0.0f;
    q.z = 1.0f;
    tRotationChannel* rotation = ((TransformAnimation*)m_layers[0].anim)->m_rotation;
    if (channel) {
        rotation->GetQuaternion(m_layers[0].anim->RelativeFrame(m_layers[0].frame, -1.0f, -1.0f), &q);
    }
    for (i = 1; i < m_numLayers; i++) {
        tRotationChannel* r = ((TransformAnimation*)m_layers[i].anim)->m_rotation;
        if (channel) {
            rmt::Quaternion qi;
            r->GetQuaternion(m_layers[i].anim->RelativeFrame(m_layers[i].frame, -1.0f, -1.0f), &qi);
            float w = m_layers[i].weight;
            rmt::Quaternion a = q;
            q.Slerp(a, qi, w);
        }
    }
    q.ConvertToMatrix(t->GetMatrixForWrite());
}

// 0x801901F8
TransformAnimationLoader::TransformAnimationLoader() : tSimpleChunkHandler(0x9150) {}

// 0x80190258
tEntity* TransformAnimationLoader::LoadObject(tChunkFile* file, tEntityStore* store) {
    char name[256];
    file->GetString(name);
    int version = file->GetLong();
    TransformAnimation* anim = new TransformAnimation;
    anim->SetName(name);
    file->GetString(name);
    anim->m_nodeName = new char[strlen(name) + 1];
    strcpy(anim->m_nodeName, name);
    anim->m_numFrames = file->GetLong();
    anim->m_frameRate = 30.0f;
    file->GetFloat();
    anim->m_cyclic = file->GetLong() == 1;

    tVectorChannelLoader translationLoader;
    tRotationChannelLoader rotationLoader;
    translationLoader.m_version = 0;
    rotationLoader.m_version = 0;
    while (file->ChunksRemaining()) {
        file->BeginChunk();
        if (translationLoader.CheckChunkID(file->GetCurrentID())) {
            anim->m_translation = translationLoader.LoadChannel(file);
        } else if (rotationLoader.CheckChunkID(file->GetCurrentID())) {
            anim->m_rotation = rotationLoader.LoadChannel(file);
        }
        file->EndChunk();
    }
    return anim;
}

// 0x80190494
bool TransformFrameControllerLoader::CheckType(int type) {
    return type == 9;
}

// Named-result lookup (one 4-byte frame slot). The original's first lookup costs this slot and the
// second doesn't, so only the Scenegraph lookup goes through it.
template <class T> inline T* FindByName(tEntityStore* s, const char* name) {
    T* r = s->FindUID<T>(tName::MakeUID(name));
    return r;
}

// 0x801904A4
tFrameController* TransformFrameControllerLoader::Load(const char* name, int version, int type,
                                                       tChunkFile* file, tEntityStore* store) {
    char animName[256];
    char sceneName[256];
    file->GetString(animName);
    file->GetString(sceneName);
    if (type == 9) {
        Scenegraph* sg = FindByName<Scenegraph>(store, animName);
        TransformAnimation* anim = store->Find<TransformAnimation>(sceneName);
        if (!sg || !anim) {
            return 0;
        }
        TransformAnimationController* c = new TransformAnimationController;
        c->SetName(name);
        if (sg) {
            sg->AddRef();
        }
        if (c->m_scenegraph) {
            fn_8015A4C0(c->m_scenegraph);
        }
        c->m_scenegraph = sg;
        c->SetAnimation(anim);
        return c;
    }
    return 0;
}

} // namespace Scenegraph

// weak functions emitted in this TU
// @rename 0x8018FDE8 tRefAssign<Q210Scenegraph10Scenegraph>__10ScenegraphFRPQ210Scenegraph10ScenegraphRCPQ210Scenegraph10Scenegraph
// @rename 0x80190684 __dt__Q210Scenegraph30TransformFrameControllerLoaderFv
// @rename 0x801906F8 __dt__Q210Scenegraph24TransformAnimationLoaderFv
// @rename 0x8019077C Cast__53tSafeEntityCaster<Q210Scenegraph18TransformAnimation>FP7tEntity
