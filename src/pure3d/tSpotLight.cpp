// UNIT-NOTE: the tSpotLight TU: .text 0x8015B94C-0x8015BCD8 (ctor, setters, the hardware update,
// the implicit dtor), .data 0x80250D98-0x80250E08.
#include "pure3d/tLight.h"

#include "pddi/pddiRenderContext.h"

inline pddiRenderContext* p3dPddi() {
    pddiRenderContext* pddi = p3dContext()->GetRenderContext();
    return pddi;
}

// 0x8015B94C
tSpotLight::tSpotLight() {
    m_direction.x = 0.0f;
    m_direction.y = 0.0f;
    m_direction.z = 1.0f;
    m_position.x = 0.0f;
    m_position.y = 0.0f;
    m_position.z = 1.0f;
    m_attenuation[0] = 1.0f;
    m_attenuation[1] = 0.0f;
    m_attenuation[2] = 0.0f;
    m_range = 1000000.0f;
    m_cone[0] = 1.5707964f;
    m_cone[1] = 0.7853982f;
    m_cone[2] = 1.0f;
    vf14();
}

// 0x8015B9EC
void tSpotLight::SetDirection(float x, float y, float z) {
    m_direction.x = x;
    m_direction.y = y;
    m_direction.z = z;
    vf14();
}

// 0x8015BA24
void tSpotLight::SetPosition(float x, float y, float z) {
    m_position.x = x;
    m_position.y = y;
    m_position.z = z;
    vf14();
}

// 0x8015BA5C
void tSpotLight::SetRange(float range) {
    m_range = range;
    vf14();
}

// 0x8015BA8C
void tSpotLight::SetAttenuation(float c, float l, float q) {
    m_attenuation[0] = c;
    m_attenuation[1] = l;
    m_attenuation[2] = q;
    vf14();
}

// 0x8015BAC4
void tSpotLight::SetCone(float phi, float theta, float falloff) {
    m_cone[0] = phi;
    m_cone[1] = theta;
    m_cone[2] = falloff;
    vf14();
}

// 0x8015BAFC
void tSpotLight::vf14() {
    if (m_active) {
        p3dPddi()->EnableLight(m_handle, m_enabled);
        p3dPddi()->SetLightType(m_handle, 2);
        p3dPddi()->SetLightColour(m_handle, m_colour);
        p3dPddi()->SetLightDirection(m_handle, m_direction);
        p3dPddi()->SetLightPosition(m_handle, m_position);
        p3dPddi()->SetLightAttenuation(m_handle, m_attenuation[0], m_attenuation[1], m_attenuation[2]);
        p3dPddi()->SetLightRange(m_handle, m_range);
        p3dPddi()->SetLightCone(m_handle, m_cone[0], m_cone[1], m_cone[2]);
    }
}

// @rename 0x8015BC74 __dt__10tSpotLightFv
