// UNIT-NOTE: the TriggerVolume TU is .text 0x800A7B34-0x800A86E0, .data 0x80215B68-0x80215C58.
// The weak tail of this TU (TriggerVolume dtor, then RectTriggerVolume's dtor and GetType, then
// SphereTriggerVolume's dtor and GetType) covers the provisional units
// game/RectTriggerVolume.cpp and game/SphereTriggerVolume.cpp, which #include this file.
#define RMT_VECTOR_ASSIGN // float-wise Vector copies (see radmath/vector.hpp)
#include "game/TriggerVolume.h"
#include "game/Locator.h"


// TODO(header): rmt::Matrix helpers (radmath)
extern "C" void fn_801A1FE4(rmt::Matrix* m);                   // clear the translation
// @rename 0x801A3BC4 Transform__Q23rmt6VectorFRCQ23rmt6Matrix
extern "C" void fn_801A2848(rmt::Matrix* m);                   // Invert
// end TODO(header)

// 0x800A7B34
bool TriggerVolume::IsActive() {
    if (m_locator == 0) {
        return false;
    }
    return (m_locator->m_flags & 1) >= 1;
}

// 0x800A7B64
SphereTriggerVolume::SphereTriggerVolume() {
    m_centre = rmt::Vector(0.0f, 0.0f, 0.0f);
    m_radius = 0.0f;
}

// 0x800A7BD4
SphereTriggerVolume::SphereTriggerVolume(rmt::Vector centre, float radius) {
    m_centre.x = centre.x;
    m_centre.y = centre.y;
    m_centre.z = centre.z;
    m_radius = radius;
}

// 0x800A7C64
bool SphereTriggerVolume::Contains(rmt::Vector point, float radius) {
    float dx = point.x - m_centre.x;
    float dy = point.y - m_centre.y;
    float dz = point.z - m_centre.z;
    return dx * dx + dy * dy + dz * dz <= m_radius * m_radius;
}

// 0x800A7CB8
bool SphereTriggerVolume::IntersectsBox(rmt::Vector p0, rmt::Vector p1, rmt::Vector p2,
                                        rmt::Vector p3) {
    rmt::Vector e0;
    e0.Sub(p1, p0);
    rmt::Vector e1;
    e1.Sub(p2, p1);
    rmt::Vector e2;
    e2.Sub(p3, p2);
    rmt::Vector e3;
    e3.Sub(p0, p3);
    if (IntersectsSegment(p0, e0) || IntersectsSegment(p1, e1) || IntersectsSegment(p2, e2) ||
        IntersectsSegment(p3, e3)) {
        return true;
    }
    return false;
}

// 0x800A7EC0
bool SphereTriggerVolume::GetBoundingBox(rmt::Vector* low, rmt::Vector* high) {
    *low = rmt::Vector(m_centre.x - m_radius, m_centre.y - m_radius, m_centre.z - m_radius);
    *high = rmt::Vector(m_centre.x + m_radius, m_centre.y + m_radius, m_centre.z + m_radius);
    return true;
}

// 0x800A7F18
bool SphereTriggerVolume::IntersectsSegment(rmt::Vector start, rmt::Vector delta) {
    // Only the segment's end point is tested; the length is computed but unused.
    rmt::Vector dir = delta;
    rmt::Vector d;
    d.Sub(m_centre, start);
    float lengthSqr = dir.Magnitude() * dir.Magnitude();
    d.Sub(d, delta);
    float dist = d.Magnitude() * d.Magnitude();
    float radius = m_radius * m_radius;
    bool result = dist <= radius;
    return result;
}

// 0x800A801C
RectTriggerVolume::RectTriggerVolume() {
    m_centre = rmt::Vector(0.0f, 0.0f, 0.0f);
    m_axisX = rmt::Vector(1.0f, 0.0f, 0.0f);
    m_axisY = rmt::Vector(0.0f, 1.0f, 0.0f);
    m_axisZ = rmt::Vector(0.0f, 0.0f, 1.0f);
    m_extents.x = 1.0f;
    m_extents.y = 1.0f;
    m_extents.z = 1.0f;
}

// 0x800A80BC
RectTriggerVolume::RectTriggerVolume(rmt::Vector centre, rmt::Vector axisX, rmt::Vector axisY,
                                     rmt::Vector axisZ, float extentX, float extentY,
                                     float extentZ)
    : m_centre(centre), m_axisX(axisX), m_axisY(axisY), m_axisZ(axisZ),
      m_extents(extentX, extentY, extentZ) {
    UpdateTransform();
}

// 0x800A81C8
bool RectTriggerVolume::Contains(rmt::Vector point, float radius) {
    rmt::Vector d;
    d.Sub(m_centre, point);
    rmt::Matrix m = m_localToWorld;
    fn_801A1FE4(&m);
    d.Transform(m);
    if (d.x >= -m_extents.x && d.x <= m_extents.x && d.y >= -m_extents.y &&
        d.y <= m_extents.y && d.z >= -m_extents.z && d.z <= m_extents.z) {
        return true;
    }
    return false;
}

// 0x800A832C
bool RectTriggerVolume::IntersectsBox(rmt::Vector p0, rmt::Vector p1, rmt::Vector p2,
                                      rmt::Vector p3) {
    if (Contains(p0, 0.0f) || Contains(p1, 0.0f) || Contains(p2, 0.0f) || Contains(p3, 0.0f)) {
        return true;
    }
    return false;
}

// 0x800A8474
bool RectTriggerVolume::GetBoundingBox(rmt::Vector* low, rmt::Vector* high) {
    return false;
}

// 0x800A847C
void RectTriggerVolume::UpdateTransform() {
    m_localToWorld.Row(0) = m_axisX;
    m_localToWorld.Row(1) = m_axisY;
    m_localToWorld.Row(2) = m_axisZ;
    m_localToWorld.Row(3) = m_centre;
    m_worldToLocal = m_localToWorld;
    fn_801A2848(&m_worldToLocal);
}

// 0x800A8584
TriggerVolume::~TriggerVolume() {}

// (merged from game/RectTriggerVolume.cpp)
// @rename 0x800A85E8 __dt__17RectTriggerVolumeFv
// @rename 0x800A865C GetType__17RectTriggerVolumeFv
// (merged from game/SphereTriggerVolume.cpp)
// @rename 0x800A8664 __dt__19SphereTriggerVolumeFv
// @rename 0x800A86D8 GetType__19SphereTriggerVolumeFv
