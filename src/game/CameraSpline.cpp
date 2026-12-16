// The CameraSpline TU: .text 0x8007F8AC-0x8007FCE4, .data 0x80210C28-0x80210C70 (no header
// statics, no __sinit).
// UNIT-NOTE: the provisional unit's last function, 0x8007FCE4 (CameraSplineLoader::
// CameraSplineLoader), belongs to the next TU (src/game/CameraSplineLoader.cpp): the .data of
// this TU ends with __vt__12CameraSpline and the loader's .data (with its own tRefCounted RTTI
// copy) starts at 0x80210C70. Real ranges: CameraSpline 0x8007F8AC-0x8007FCE4, CameraSplineLoader
// 0x8007FCE4-0x8008010C.
#include "game/CameraSpline.h"

// TODO(header): rmt::Vector arithmetic (radmath)
inline void Scale(rmt::Vector* out, const rmt::Vector& v, float s) {
    out->x = v.x * s;
    out->y = v.y * s;
    out->z = v.z * s;
}
// end TODO(header)

// 0x8007F8AC
CameraSpline::CameraSpline() : m_unk10(rmt::Vector(0.0f, 0.0f, 0.0f)) {
    m_unk1C = false;
    m_unk20 = 0;
    m_numPoints = 0;
    m_points = 0;
}

// 0x8007F90C
CameraSpline::~CameraSpline() {
    if (m_points) {
        delete[] m_points;
    }
}

// 0x8007F984
void CameraSpline::SetPoints(rmt::Vector* points, unsigned int count) {
    if (m_points) {
        delete[] m_points;
    }
    m_points = points;
    m_numPoints = count;
}

// 0x8007F9E0
rmt::Vector* CameraSpline::GetPoint(unsigned int i) {
    if (i < m_numPoints) {
        return &m_points[i];
    }
    return 0;
}

// 0x8007FA04
bool CameraSpline::Evaluate(rmt::Vector* out, float t) {
    bool wrapped = false;
    unsigned int i = (unsigned int)t;
    t -= (float)i;
    i %= m_numPoints;
    if (i == 0) {
        Evaluate(out, t, m_numPoints - 1, i, i + 1, i + 2);
    } else if (i == m_numPoints - 2) {
        Evaluate(out, t, i - 1, i, i + 1, 0);
        wrapped = true;
    } else if (i == m_numPoints - 1) {
        Evaluate(out, t, i - 1, i, 0, 1);
        wrapped = true;
    } else {
        Evaluate(out, t, i - 1, i, i + 1, i + 2);
    }
    return wrapped;
}

// 0x8007FB24
// NONMATCHING: frame 0x58 vs 0x48: the original builds each scaled point straight into one shared stack slot (0x3C) that the add reads; here it is built in `tmp` and copied into the by-value operand
void CameraSpline::Evaluate(rmt::Vector* out, float t, unsigned int i0, unsigned int i1,
                            unsigned int i2, unsigned int i3) {
    float t2 = t * t;
    float t3 = t2 * t;
    float b0 = (1.0f + (-t3 + 3.0f * t2 - 3.0f * t)) / 6.0f;
    float b1 = (4.0f + (3.0f * t3 - 6.0f * t2)) / 6.0f;
    float b2 = (1.0f + (3.0f * t + (-3.0f * t3 + 3.0f * t2))) / 6.0f;
    float b3 = t3 / 6.0f;
    Scale(out, m_points[i0], b0);
    rmt::Vector tmp;
    Scale(&tmp, m_points[i1], b1);
    *out += tmp;
    Scale(&tmp, m_points[i2], b2);
    *out += tmp;
    Scale(&tmp, m_points[i3], b3);
    *out += tmp;
}
