// UNIT-NOTE: the visibility animation TU: .text 0x8017B180-0x8017BDB0 (tVisibilityAnimation,
// tVisibilityAnimationController, tCompDrawVisibilityAnimationController, tVisibilityAnimationLoader,
// then the weak ~tVisibilityAnimationLoader), .data 0x80255BD0-0x80255F68, .sdata2 0x802ABA90-0x802ABAA0.
#pragma fp_contract off
#define PURE3D_TCHUNKFILE_IMPL
#include "pure3d/tVisibilityAnimation.h"
#include "pure3d/tCompositeDrawable.h"
#include "pure3d/tChunkFile.h"

#include "pure3d/scenegraph.h"

// 0x8017B180
tUID tVisibilityAnimation::GetSceneGraphUID() {
    return m_sceneGraphUID;
}

// 0x8017B190
tVisibilityAnimation::~tVisibilityAnimation() {
    delete[] m_channels;
}

// 0x8017B218
tVisibilityAnimationController::tVisibilityAnimationController() {
    m_sceneGraph = 0;
    m_nodes = 0;
}

// 0x8017B260
void tVisibilityAnimationController::SetSceneGraph(Scenegraph::Scenegraph* sg) {
    float pad[2];
    if (sg) {
        sg->AddRef();
    }
    if (m_sceneGraph) {
        m_sceneGraph->Release();
    }
    m_sceneGraph = sg;
}

// 0x8017B2B8
tFrameController* tVisibilityAnimationController::Clone() {
    return new tVisibilityAnimationController(*this);
}

// 0x8017B334
bool tVisibilityAnimationController::ValidAnimation(tAnimation* anim) {
    return dynamic_cast<tVisibilityAnimation*>(anim) != 0;
}

// 0x8017B374
// NONMATCHING: stack frame 8 bytes too small; count / loop counter registers swap
void tVisibilityAnimationController::SetAnimation(tVisibilityAnimation* anim) {
    if (m_sceneGraph) {
        tSimpleFrameController::SetAnimation(anim);
        int i;
        int count = anim->GetNumChannels();
        if (m_nodes) {
            delete[] m_nodes;
        }
        m_nodes = new Scenegraph::Visibility*[count];
        for (i = 0; i < count; i++) {
            m_nodes[i] = dynamic_cast<Scenegraph::Visibility*>(
                m_sceneGraph->FindSubNode(m_sceneGraph->m_root, anim->GetChannel(i)->GetUID()));
        }
    }
}

// 0x8017B438
// NONMATCHING: stack frame 0x18 too small; register allocation of the loop variables
void tVisibilityAnimationController::Update() {
    unsigned int count;
    tVisibilityAnimation* anim = (tVisibilityAnimation*)GetAnimation();
    if (anim) {
        float frame = anim->RelativeFrame(GetFrame(), -1.0f, -1.0f);
        count = anim->m_numChannels;
        if (m_sceneGraph) {
            for (unsigned int i = 0; i < count; i++) {
                tVisibilityChannel* channel = &anim->m_channels[i];
                unsigned int numFrames = channel->m_numFrames;
                unsigned int j = 0;
                bool done = false;
                int last = -1;
                while (!done && j < numFrames) {
                    if (frame >= (float)(unsigned int)channel->GetFrame(j)) {
                        last = j;
                    } else {
                        done = true;
                    }
                    j++;
                }
                if (last & 1) {
                    m_nodes[i]->m_visible = !channel->m_visible;
                } else {
                    m_nodes[i]->m_visible = channel->m_visible;
                }
            }
        }
    }
}

// 0x8017B584
tVisibilityAnimationController::~tVisibilityAnimationController() {
    if (m_sceneGraph) {
        m_sceneGraph->Release();
        m_sceneGraph = 0;
    }
    if (m_nodes) {
        delete[] m_nodes;
    }
    m_nodes = 0;
}

// 0x8017B618
tCompDrawVisibilityAnimationController::tCompDrawVisibilityAnimationController() {
    m_drawable = 0;
    m_elements = 0;
}

// 0x8017B660
tFrameController* tCompDrawVisibilityAnimationController::Clone() {
    return new tCompDrawVisibilityAnimationController(*this);
}

// 0x8017B6DC
bool tCompDrawVisibilityAnimationController::ValidAnimation(tAnimation* anim) {
    return dynamic_cast<tVisibilityAnimation*>(anim) != 0;
}

// 0x8017B71C
void tCompDrawVisibilityAnimationController::SetDrawable(tCompositeDrawable* drawable) {
    float pad[2];
    if (drawable) {
        drawable->AddRef();
    }
    if (m_drawable) {
        m_drawable->Release();
    }
    m_drawable = drawable;
}

// 0x8017B774
// NONMATCHING: stack frame 8 bytes too small; count / loop counter registers swap
void tCompDrawVisibilityAnimationController::SetAnimation(tVisibilityAnimation* anim) {
    int i;
    if (m_drawable) {
        tSimpleFrameController::SetAnimation(anim);
        int count = anim->GetNumChannels();
        if (m_elements) {
            delete[] m_elements;
        }
        m_elements = new tCompositeDrawable::DrawableElement*[count];
        for (i = 0; i < count; i++) {
            m_elements[i] = m_drawable->FindElement(anim->GetChannel(i)->GetUID());
        }
    }
}

// 0x8017B820
// NONMATCHING: stack frame 0x18 too small; register allocation of the loop variables
void tCompDrawVisibilityAnimationController::Update() {
    unsigned int count;
    tVisibilityAnimation* anim = (tVisibilityAnimation*)GetAnimation();
    if (anim) {
        float frame = anim->RelativeFrame(GetFrame(), -1.0f, -1.0f);
        count = anim->m_numChannels;
        if (m_drawable) {
            for (unsigned int i = 0; i < count; i++) {
                tVisibilityChannel* channel = &anim->m_channels[i];
                unsigned int numFrames = channel->m_numFrames;
                unsigned int j = 0;
                bool done = false;
                int last = -1;
                while (!done && j < numFrames) {
                    if (frame >= (float)(unsigned int)channel->GetFrame(j)) {
                        last = j;
                    } else {
                        done = true;
                    }
                    j++;
                }
                if (last & 1) {
                    m_elements[i]->m_visible = !channel->m_visible;
                } else {
                    m_elements[i]->m_visible = channel->m_visible;
                }
            }
        }
    }
}

// 0x8017B96C
tCompDrawVisibilityAnimationController::~tCompDrawVisibilityAnimationController() {
    if (m_drawable) {
        m_drawable->Release();
        m_drawable = 0;
    }
    if (m_elements) {
        delete[] m_elements;
    }
    m_elements = 0;
}

// 0x8017BA00
// NONMATCHING: registers of the channel pointer / frame count / key loop counter rotate
tEntity* tVisibilityAnimationLoader::LoadObject(tChunkFile* file, tEntityStore* store) {
    tVisibilityAnimation* anim = new tVisibilityAnimation;
    char name[256];
    file->GetPString(name);
    anim->SetName(name);
    file->GetPString(name);
    anim->m_sceneGraphUID = tName::MakeUID(name);
    file->GetLong();
    anim->m_numFrames = file->GetLong();
    file->GetFloat();
    anim->m_numChannels = file->GetLong();
    delete[] anim->m_channels;
    if (anim->m_numChannels) {
        anim->m_channels = new tVisibilityChannel[anim->m_numChannels];
    }
    int i = 0;
    while (file->ChunksRemaining()) {
        switch (file->BeginChunk()) {
        case 0x4291: {
            int j;
            tVisibilityChannel* channel = &anim->m_channels[i];
            file->GetPString(name);
            channel->SetUID(tName::MakeUID(name));
            channel->SetVisible(file->GetUWord());
            int numFrames = file->GetLong();
            channel->SetNumFrames(numFrames);
            for (j = 0; j < numFrames; j++) {
                channel->SetFrame(j, file->GetLong());
            }
            i++;
            break;
        }
        }
        file->EndChunk();
    }
    return anim;
}

// 0x8017BCD0
tVisibilityAnimationLoader::tVisibilityAnimationLoader() : tSimpleChunkHandler(0x4290) {}

// @rename 0x8017BD2C __dt__26tVisibilityAnimationLoaderFv
