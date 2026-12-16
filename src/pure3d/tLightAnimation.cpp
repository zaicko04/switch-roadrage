// UNIT-NOTE: the light animation TU: .text 0x8016F630-0x8017020C (tLightAnimation,
// tLightAnimationController, tLightAnimationLoader, then the weak ~tLightAnimationLoader),
// .data 0x80253AD0-0x80253DD0, .sdata2 0x802ABA08-0x802ABA28.
#pragma fp_contract off
#define PURE3D_TCHUNKFILE_IMPL
#include "pure3d/tLightAnimation.h"
#include "pure3d/tContext.h"
#include "pure3d/tView.h"

// 0x8016F630
tLightAnimation::~tLightAnimation() {
    delete m_colour;
    delete m_position;
    delete m_enable;
}

// 0x8016F708
tLightAnimationController::tLightAnimationController() {
    m_light = 0;
    m_lightType = -1;
}

// 0x8016F754
tLightAnimationController::~tLightAnimationController() {
    if (m_light) {
        m_light->Release();
    }
}

// 0x8016F7C8
tFrameController* tLightAnimationController::Clone() {
    return new tLightAnimationController(*this);
}

// 0x8016F8D8
void tLightAnimationController::SetLight(tLight* light) {
    if (m_light) {
        m_light->Release();
    }
    m_light = light;
    m_lightType = -1;
    if (m_light) {
        m_light->AddRef();
        if (dynamic_cast<tDirectionalLight*>(light)) {
            m_lightType = TYPE_DIRECTIONAL;
        } else if (dynamic_cast<tPointLight*>(light)) {
            m_lightType = TYPE_POINT;
        } else {
            m_lightType = TYPE_AMBIENT;
        }
    } else {
        m_lightType = TYPE_AMBIENT;
    }
}

// 0x8016F9AC
bool tLightAnimationController::ValidAnimation(tAnimation* anim) {
    return dynamic_cast<tLightAnimation*>(anim) != 0;
}

// 0x8016F9EC
// NONMATCHING: stack slot offsets (colour/vector temporaries placed 0x4-0xC lower) and the
// anim/position/enable registers rotate (r30/r31)
void tLightAnimationController::UpdateSingle() {
    tLightAnimation* anim = (tLightAnimation*)m_layers[0].anim;
    float frame = anim->RelativeFrame(m_layers[0].frame, -1.0f, -1.0f);
    tColourChannel* colour = anim->m_colour;
    tVectorChannel* position = anim->m_position;
    tVectorChannel* enable = anim->m_enable;
    if (m_light) {
        if (colour) {
            tColour c;
            colour->GetValue(frame, &c);
            m_light->SetColour(c);
        }
        if (position) {
            rmt::Vector v;
            position->GetValue(frame, &v);
            if (m_lightType == TYPE_DIRECTIONAL) {
                ((tDirectionalLight*)m_light)->SetDirection(v.x, v.y, v.z);
            } else if (m_lightType == TYPE_POINT) {
                ((tPointLight*)m_light)->SetPosition(v.x, v.y, v.z);
            }
        }
        if (enable) {
            rmt::Vector v;
            enable->GetValue(frame, &v);
            if (v.x > 0.5f) {
                m_light->Enable(true);
            } else {
                m_light->Enable(false);
            }
        }
    } else if (m_lightType == TYPE_AMBIENT && colour) {
        tColour c;
        colour->GetValue(frame, &c);
        tView* view = p3dContext()->GetView();
        if (view) {
            view->SetBackgroundColour(c);
        }
    }
}

// 0x8016FB9C
// NONMATCHING: stack frame 0x38 too small (local layout) and loop counter / position channel registers swap
void tLightAnimationController::UpdateBlended() {
    if (m_light) {
        float px = 0.0f, py = 0.0f, pz = 0.0f;
        float ex = 0.0f, ey = 0.0f, ez = 0.0f;
        float red = 0.0f, green = 0.0f, blue = 0.0f;
        for (int i = 0; i < m_numLayers; i++) {
            tLightAnimation* anim = (tLightAnimation*)m_layers[i].anim;
            float frame = anim->RelativeFrame(m_layers[i].frame, -1.0f, -1.0f);
            float weight = m_layers[i].weight;
            if (i == 0) {
                weight = 1.0f;
            }
            tColourChannel* colour = anim->m_colour;
            tVectorChannel* position = anim->m_position;
            tVectorChannel* enable = anim->m_enable;
            rmt::Vector v;
            if (colour) {
                tColour c;
                colour->GetValue(frame, &c);
                v.x = (int)((c.c >> 16) & 0xFF);
                v.y = (int)((c.c >> 8) & 0xFF);
                v.z = (int)(c.c & 0xFF);
                red += v.x * weight;
                green += v.y * weight;
                blue += v.z * weight;
            }
            if (position) {
                position->GetValue(frame, &v);
                px += v.x * weight;
                py += v.y * weight;
                pz += v.z * weight;
            }
            if (enable) {
                enable->GetValue(frame, &v);
                ex += v.x * weight;
                ey += v.y * weight;
                ez += v.z * weight;
            }
        }
        if (m_lightType == TYPE_POINT) {
            ((tPointLight*)m_light)->SetPosition(px, py, pz);
        } else if (m_lightType == TYPE_DIRECTIONAL) {
            ((tDirectionalLight*)m_light)->SetDirection(px, py, pz);
        }
        if (ex > 0.5f) {
            m_light->Enable(true);
        } else {
            m_light->Enable(false);
        }
        int r = (int)red;
        int g = (int)green;
        int b = (int)blue;
        if (r > 255) {
            r = 255;
        }
        if (g > 255) {
            g = 255;
        }
        if (b > 255) {
            b = 255;
        }
        if (r < 0) {
            r = 0;
        }
        if (g < 0) {
            g = 0;
        }
        if (b < 0) {
            b = 0;
        }
        m_light->SetColour(tColour(b | (g << 8) | (r << 16) | 0xFF000000));
    }
}

// 0x8016FEEC
tLightAnimationLoader::tLightAnimationLoader() : tSimpleChunkHandler(0x4980) {}

// 0x8016FF48
// NONMATCHING: stack slots of the GetPString buffer (tChunkFile inline shape)
tEntity* tLightAnimationLoader::LoadObject(tChunkFile* file, tEntityStore* store) {
    char name[256];
    file->GetPString(name);
    file->GetLong();
    tLightAnimation* anim = new tLightAnimation;
    anim->SetName(name);
    anim->m_numFrames = file->GetLong();
    anim->m_frameRate = file->GetFloat();
    anim->m_cyclic = file->GetLong() != 0;
    while (file->ChunksRemaining()) {
        switch (file->BeginChunk()) {
        case 0x4981:
            while (file->ChunksRemaining()) {
                switch (file->BeginChunk()) {
                case 0x4982: {
                    file->BeginChunk();
                    tColourChannelLoader loader;
                    anim->m_colour = loader.Load(file, false);
                    file->EndChunk();
                    break;
                }
                case 0x4983: {
                    tVectorChannelLoader loader;
                    loader.m_version = 0;
                    file->BeginChunk();
                    anim->m_position = loader.LoadChannel(file);
                    file->EndChunk();
                    break;
                }
                case 0x4985: {
                    tVectorChannelLoader loader;
                    loader.m_version = 0;
                    file->BeginChunk();
                    anim->m_enable = loader.LoadChannel(file);
                    file->EndChunk();
                    break;
                }
                }
                file->EndChunk();
            }
            break;
        }
        file->EndChunk();
    }
    return anim;
}

// @rename 0x80170188 __dt__21tLightAnimationLoaderFv
// @rename 0x80165104 __ct__21tBlendFrameControllerFv
// @rename 0x801651AC __ct__21tBlendFrameControllerFRC21tBlendFrameController
// @rename 0x80165274 __dt__21tBlendFrameControllerFv
// @rename 0x80169EDC Load__20tColourChannelLoaderFP10tChunkFileb
// @rename 0x80169474 LoadChannel__20tVectorChannelLoaderFP10tChunkFile
// @rename 0x80164BB8 RelativeFrame__10tAnimationFfff
