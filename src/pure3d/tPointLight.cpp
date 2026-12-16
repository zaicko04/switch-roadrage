// UNIT-NOTE: the tPointLight TU: .text 0x80155ADC-0x80155D3C (ctor, SetPosition, SetAttenuation,
// the hardware update, dtor).
#include "pure3d/tLight.h"

#include "pddi/pddiRenderContext.h"

inline pddiRenderContext* p3dPddi() {
    pddiRenderContext* pddi = p3dContext()->GetRenderContext();
    return pddi;
}

// 0x80155ADC
tPointLight::tPointLight() {
    m_position.x = 0.0f;
    m_position.y = 0.0f;
    m_position.z = 1.0f;
    m_range = 1000000.0f;
    m_attenuation[0] = 1.0f;
    m_attenuation[1] = 0.0f;
    m_attenuation[2] = 0.0f;
}

// 0x80155B40
void tPointLight::SetPosition(float x, float y, float z) {
    m_position.x = x;
    m_position.y = y;
    m_position.z = z;
    vf14();
}

// 0x80155B78
void tPointLight::SetAttenuation(float c, float l, float q) {
    m_attenuation[0] = c;
    m_attenuation[1] = l;
    m_attenuation[2] = q;
    vf14();
}

// 0x80155BB0
void tPointLight::vf14() {
    if (m_active) {
        p3dPddi()->EnableLight(m_handle, m_enabled);
        p3dPddi()->SetLightType(m_handle, 1);
        p3dPddi()->SetLightColour(m_handle, m_colour);
        p3dPddi()->SetLightPosition(m_handle, m_position);
        p3dPddi()->SetLightAttenuation(m_handle, m_attenuation[0], m_attenuation[1], m_attenuation[2]);
        p3dPddi()->SetLightRange(m_handle, m_range);
    }
}

// 0x80155CD8
tPointLight::~tPointLight() {}
