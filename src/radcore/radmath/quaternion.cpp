// UNIT-NOTE: real TU = radmath quaternion.cpp: .text 0x801A2E08-0x801A35A8,
// .sdata2 0x802ABD38-0x802ABD50 (1, 0, 0.5, -1, 1/360).
#include "radmath/quaternion.hpp"
#include "msl/math.h" // MSL float math (fn_801034A4 sinf & co.)

namespace rmt {

// 0x801A2E08
void Quaternion::Identity() {
    w = 1.0f;
    x = y = z = 0.0f;
}

// 0x801A2E24
// NONMATCHING: scheduling only: q.x is loaded before w in the target
void Quaternion::Mult(const Quaternion& q) {
    float r[4];
    r[0] = w * q.w - x * q.x - y * q.y - z * q.z;
    r[1] = w * q.x + x * q.w + y * q.z - z * q.y;
    r[2] = w * q.y + y * q.w + z * q.x - x * q.z;
    r[3] = w * q.z + z * q.w + x * q.y - y * q.x;
    w = r[0];
    x = r[1];
    y = r[2];
    z = r[3];
}

// 0x801A2EE0
Quaternion& Quaternion::Normalize() {
    float mag = Sqrt(w * w + x * x + y * y + z * z);
    float scale = 1.0f / mag;
    w *= scale;
    x *= scale;
    y *= scale;
    z *= scale;
    return *this;
}

// 0x801A2F74
Quaternion& Quaternion::BuildFromAngleXYZ(float ax, float ay, float az) {
    float hx = 0.5f * ax;
    float sx = fn_801034A4(hx);
    float cx = fn_80103310(hx);
    float hy = 0.5f * ay;
    float sy = fn_801034A4(hy);
    float cy = fn_80103310(hy);
    float hz = 0.5f * az;
    float sz = fn_801034A4(hz);
    float cz = fn_80103310(hz);
    float cycz = cy * cz;
    float sysz = sy * sz;
    float sycz = sy * cz;
    float cysz = cy * sz;
    w = cycz * cx + sysz * sx;
    x = cycz * sx - sysz * cx;
    y = sycz * cx - cysz * sx;
    z = cysz * cx + sycz * sx;
    return *this;
}

// 0x801A3084
// NONMATCHING: the target frame is 0x10 bigger (0x28) and the products are scheduled in a different order (yy/zz/wz first, wx/yz last); same values stored
Matrix* Quaternion::ConvertToMatrix(Matrix* m) const {
    float wx, wy, wz, xx, yy, yz, xy, xz, zz, x2, y2, z2;
    x2 = x + x;
    y2 = y + y;
    z2 = z + z;
    xx = x * x2;
    xy = x * y2;
    xz = x * z2;
    yy = y * y2;
    yz = z * y2;
    zz = z * z2;
    wx = w * x2;
    wy = w * y2;
    wz = w * z2;
    m->m[0][0] = 1.0f - (yy + zz);
    m->m[0][1] = xy + wz;
    m->m[0][2] = xz - wy;
    m->m[1][0] = xy - wz;
    m->m[1][1] = 1.0f - (xx + zz);
    m->m[1][2] = yz + wx;
    m->m[2][0] = xz + wy;
    m->m[2][1] = yz - wx;
    m->m[2][2] = 1.0f - (xx + yy);
    return m;
}

// 0x801A3134
// NONMATCHING: frame 0xC bigger in the target and float register/scheduling differences around the 0.5f * (1/sqrt) blocks
Quaternion& Quaternion::BuildFromMatrix(const Matrix& m) {
    float q[4];
    float s;
    float trace = m.m[0][0] + m.m[1][1] + m.m[2][2];
    if (m.m[0][0] > m.m[1][1] && m.m[0][0] > m.m[2][2] && m.m[0][0] > trace) {
        float t = 1.0f + (m.m[0][0] - m.m[1][1] - m.m[2][2]);
        q[0] = t;
        q[1] = m.m[1][0] + m.m[0][1];
        q[2] = m.m[2][0] + m.m[0][2];
        q[3] = m.m[1][2] - m.m[2][1];
        s = 0.5f * (1.0f / Sqrt(Abs(t)));
    } else if (m.m[1][1] > m.m[2][2] && m.m[1][1] > trace) {
        float t = 1.0f + (-m.m[0][0] + m.m[1][1] - m.m[2][2]);
        q[0] = m.m[1][0] + m.m[0][1];
        q[1] = t;
        q[2] = m.m[2][1] + m.m[1][2];
        q[3] = m.m[2][0] - m.m[0][2];
        s = 0.5f * (1.0f / Sqrt(Abs(t)));
    } else if (m.m[2][2] > trace) {
        float t = 1.0f + (-m.m[0][0] - m.m[1][1] + m.m[2][2]);
        q[0] = m.m[2][0] + m.m[0][2];
        q[1] = m.m[2][1] + m.m[1][2];
        q[2] = t;
        q[3] = m.m[0][1] - m.m[1][0];
        s = 0.5f * (1.0f / Sqrt(Abs(t)));
    } else {
        float t = 1.0f + (m.m[0][0] + m.m[1][1] + m.m[2][2]);
        q[0] = m.m[1][2] - m.m[2][1];
        q[1] = m.m[2][0] - m.m[0][2];
        q[2] = m.m[0][1] - m.m[1][0];
        q[3] = t;
        s = 0.5f * (1.0f / Sqrt(Abs(t)));
    }
    x = q[0] * s;
    y = q[1] * s;
    z = q[2] * s;
    w = q[3] * s;
    return *this;
}

// 0x801A3374
// NONMATCHING: float scheduling/register allocation only (same subtracts, squares and compare)
void Quaternion::MakeClosest(const Quaternion& q) {
    float nw = -w;
    float nx = -x;
    float ny = -y;
    float nz = -z;
    float dw = q.w - w;
    float sw = q.w - nw;
    float dx = q.x - x;
    float sx = q.x - nx;
    float dz = q.z - z;
    float dy = q.y - y;
    float sy = q.y - ny;
    float sz = q.z - nz;
    float distNeg = sw * sw + sx * sx + sy * sy + sz * sz;
    float distPos = dw * dw + dx * dx + dy * dy + dz * dz;
    if (distNeg < distPos) {
        x = -x;
        y = -y;
        z = -z;
        w = -w;
    }
}

// 0x801A3430
Quaternion& Quaternion::Slerp(const Quaternion& a, const Quaternion& b, float t) {
    float scaleA;
    float c = a.w * b.w + a.x * b.x + a.y * b.y + a.z * b.z;
    float scaleB = 1.0f;
    if (c < 0.0f) {
        scaleB = -1.0f;
        c = -c;
    }
    if (1.0f - c < 1.0f / 360.0f) {
        scaleA = 1.0f - t;
        scaleB *= t;
    } else {
        float angle = fn_80102EF4(c);
        float inv = 1.0f / fn_801034A4(angle);
        scaleA = inv * fn_801034A4((1.0f - t) * angle);
        scaleB *= inv * fn_801034A4(t * angle);
    }
    w = scaleA * a.w + scaleB * b.w;
    x = scaleA * a.x + scaleB * b.x;
    y = scaleA * a.y + scaleB * b.y;
    z = scaleA * a.z + scaleB * b.z;
    return *this;
}

} // namespace rmt
