// UNIT-NOTE: the light TU: .text 0x80150CD8-0x80151BF0 (tLight, the light loaders, then the weak
// loader dtors and tSafeEntityCaster<tLight>::Cast).
#include "pure3d/tLight.h"
#include "radmath/vector.hpp"

#include "pddi/pddiRenderContext.h"

inline tContext* GetContext() {
    tContext* c = p3dContext();
    return c;
}
inline pddiRenderContext* GetRenderContext() {
    pddiRenderContext* rc = GetContext()->m_renderContext;
    return rc;
}

// 0x80150CD8
tLight::tLight() {
    m_active = false;
    m_enabled = true;
    m_handle = -1;
    m_colour.c = 0xFFFFFFFF;
}

// 0x80150D30
tLight::~tLight() {}

// 0x80150D94
void tLight::Activate(int handle) {
    m_active = true;
    m_handle = handle;
    vf14();
}

// 0x80150DCC
void tLight::Deactivate() {
    if (m_handle != 0xFFFFFFFF) {
        GetRenderContext()->EnableLight(m_handle, false);
        m_active = false;
        m_handle = -1;
    }
}

#pragma dont_inline on
// 0x80150E38
void tLight::SetColour(tColour colour) {
    m_colour = colour;
    vf14();
}

// 0x80150E6C
void tLight::Enable(bool enable) {
    m_enabled = enable;
    vf14();
}

// 0x80150E9C
tLightGroup::tLightGroup() {
    m_count = 0;
    m_lights = 0;
}
#pragma dont_inline reset

// 0x80150EE4
tLightGroup::~tLightGroup() {
    for (int i = 0; i < m_count; i++) {
        if (m_lights[i]) {
            m_lights[i]->Release();
        }
    }
    m_count = 0;
    delete[] m_lights;
    m_lights = 0;
}

// 0x80150FA0
void tLightGroup::fn_80150FA0(tView* view) {
    fn_801646D8(view);
    for (int i = 0; i < m_count; i++) {
        if (m_lights[i]) {
            fn_80164644(view, m_lights[i]);
        }
    }
}

// 0x80151024
tNewLightLoader::tNewLightLoader() : tSimpleChunkHandler(0x13000) {}

// 0x80151084
// NONMATCHING: stack layout only (name buffer / colour 4 bytes lower than the target).
tEntity* tNewLightLoader::LoadObject(tChunkFile* file, tEntityStore* store) {
    char name[256];
    file->GetPString(name);
    file->GetLong();
    int type = file->GetLong();
    tColour colour(file->GetLong());
    rmt::Vector dir;
    rmt::Vector pos;
    float ax = file->GetFloat();
    float ay = file->GetFloat();
    float az = file->GetFloat();
    bool enabled = file->GetLong() != 0;
    float cy = 0.0f, cx = 0.0f, cw = 0.0f, cz = 0.0f;
    tLight* light = 0;
    while (file->ChunksRemaining()) {
        file->BeginChunk();
        switch (file->GetCurrentID()) {
        case 0x13001:
            dir.x = file->GetFloat();
            dir.y = file->GetFloat();
            dir.z = file->GetFloat();
            break;
        case 0x13002:
            pos.x = file->GetFloat();
            pos.y = file->GetFloat();
            pos.z = file->GetFloat();
            break;
        case 0x13003:
            cx = file->GetFloat();
            cy = file->GetFloat();
            cz = file->GetFloat();
            cw = file->GetFloat();
            break;
        }
        file->EndChunk();
    }
    switch (type) {
    case 0:
        break;
    case 1: {
        tPointLight* point = new tPointLight;
        point->SetName(name);
        point->SetColour(colour);
        point->SetPosition(pos.x, pos.y, pos.z);
        point->Enable(enabled);
        point->SetAttenuation(ax, ay, az);
        light = point;
        break;
    }
    case 2: {
        tDirectionalLight* directional = new tDirectionalLight;
        directional->SetName(name);
        directional->SetColour(colour);
        directional->SetDirection(dir.x, dir.y, dir.z);
        directional->Enable(enabled);
        light = directional;
        break;
    }
    case 3: {
        tSpotLight* spot = new tSpotLight;
        spot->SetName(name);
        spot->SetColour(colour);
        spot->SetDirection(dir.x, dir.y, dir.z);
        spot->SetPosition(pos.x, pos.y, pos.z);
        spot->SetCone(cx, cy, cz);
        spot->SetRange(cw);
        spot->Enable(enabled);
        spot->SetAttenuation(ax, ay, az);
        light = spot;
        break;
    }
    }
    return light;
}

// 0x80151554
tLightLoader::tLightLoader() : tSimpleChunkHandler(0x2300) {}

// 0x801515B0
// NONMATCHING: stack layout only (the target has 8 more bytes below the name buffer).
tEntity* tLightLoader::LoadObject(tChunkFile* file, tEntityStore* store) {
    char name[256];
    file->GetPString(name);
    file->GetLong();
    int type = file->GetLong();
    float x = file->GetFloat();
    float y = file->GetFloat();
    float z = file->GetFloat();
    tColour colour(file->GetLong());
    float a = file->GetFloat();
    float b = file->GetFloat();
    float c = file->GetFloat();
    bool enabled = file->GetLong() != 0;
    tLight* light = 0;
    switch (type) {
    case 0:
        break;
    case 1: {
        tPointLight* point = new tPointLight;
        point->SetName(name);
        point->SetColour(colour);
        point->SetPosition(x, y, z);
        point->Enable(enabled);
        point->SetAttenuation(a, b, c);
        light = point;
        break;
    }
    case 2: {
        tDirectionalLight* dir = new tDirectionalLight;
        dir->SetName(name);
        dir->SetColour(colour);
        dir->SetDirection(x, y, z);
        dir->Enable(enabled);
        light = dir;
        break;
    }
    }
    return light;
}

// 0x80151850
tLightGroupLoader::tLightGroupLoader() : tSimpleChunkHandler(0x2380) {}

// 0x801518AC
tEntity* tLightGroupLoader::LoadObject(tChunkFile* file, tEntityStore* store) {
    char name[256];
    tLightGroup* group = new tLightGroup;
    file->GetPString(name);
    group->SetName(name);
    group->m_count = file->GetLong();
    group->m_lights = new tLight*[group->m_count];
    for (int i = 0; i < group->m_count; i++) {
        file->GetPString(name);
        group->m_lights[i] = store->FindUID<tLight>(fn_80146F38(name));
        if (group->m_lights[i]) {
            group->m_lights[i]->AddRef();
        }
    }
    return group;
}

// @rename 0x80151A30 __dt__17tLightGroupLoaderFv
// @rename 0x80151AB4 __dt__12tLightLoaderFv
// @rename 0x80151B38 __dt__15tNewLightLoaderFv
// @rename 0x80151BBC Cast__26tSafeEntityCaster<6tLight>FP7tEntity
// @rename 0x80155ADC __ct__11tPointLightFv
// @rename 0x8015B94C __ct__10tSpotLightFv
// @data 0x8024F288 __vt__26tSafeEntityCaster<6tLight>

// @rename 0x80151084 LoadObject__15tNewLightLoaderFP10tChunkFileP12tEntityStore
// @rename 0x80151554 __ct__12tLightLoaderFv
// @rename 0x801515B0 LoadObject__12tLightLoaderFP10tChunkFileP12tEntityStore
// @rename 0x80151850 __ct__17tLightGroupLoaderFv
// @rename 0x801518AC LoadObject__17tLightGroupLoaderFP10tChunkFileP12tEntityStore
// @data 0x8020646C __vt__21tSafeEntityCasterBase
