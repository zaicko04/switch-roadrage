// A third SuperCam source file (the debug free-camera controls driven by SuperCam::m_buttons):
// .text 0x800A3618-0x800A427C (__sinit 0x800A425C), no .data, .sdata 0x802A32E8-0x802A32F8.
// UNIT-NOTE: game/unk_800A425C.cpp (0x800A425C-0x800A427C) is this TU's __sinit; it #includes
// this file. This TU only includes SuperCam.h (its __sinit builds the one SuperCam.h static).

// TODO(header): MSL math
extern "C" float sqrtf(float x);
// end TODO(header)

// TODO(header): rmt::Vector / rmt::Matrix (radmath)
namespace rmt {
class Vector {
public:
    Vector() {}
    Vector(float x_, float y_, float z_) : x(x_), y(y_), z(z_) {}
#ifndef PORT // PORT: keep Vector trivial for calls, as radmath/vector.hpp does
    Vector(const Vector& v) : x(v.x), y(v.y), z(v.z) {}
#endif
    void Add(const Vector& v) {
        x += v.x;
        y += v.y;
        z += v.z;
    }
    void Sub(const Vector& v) {
        x -= v.x;
        y -= v.y;
        z -= v.z;
    }
    void Sub(const Vector& a, const Vector& b) {
        x = a.x - b.x;
        y = a.y - b.y;
        z = a.z - b.z;
    }
    void Scale(float s) {
        x *= s;
        y *= s;
        z *= s;
    }
    float MagnitudeSqr() const { return x * x + y * y + z * z; }
    float Magnitude() const { return sqrtf(MagnitudeSqr()); }
#ifdef PORT
    // Port: this TU's inline Normalize (zero-safe) is not radmath's out-of-line one; renamed so
    // no emitted copy collides with rmt::Vector::Normalize() at link time.
    void NormalizeSafe() {
#else
    void Normalize() {
#endif
        float m = MagnitudeSqr();
        if (m > 0.0000001f) {
            Scale(1.0f / sqrtf(m));
        } else {
            x = y = z = 0.0f;
        }
    }
    float x, y, z;
};
class Matrix {
public:
    float m[4][4];
};
}
// end TODO(header)

// TODO(header): pure3d tPointCamera (pure3d/tPointCamera.cpp)
class tPointCamera {
public:
    virtual void vf08();
#ifdef PORT
    virtual void port_dtor_slot_vf08(); // GCC's second destructor slot
#endif
    virtual void vf0C();
    virtual void vf10();
    virtual void vf14();
    virtual void vf18();
    virtual void vf1C();
    virtual void vf20();
    virtual void vf24();
    virtual const rmt::Matrix* GetCameraToWorldMatrix(); // 0x28
};
extern "C" void fn_80155868(tPointCamera* self, rmt::Vector* position); // SetPosition
// end TODO(header)

// TODO(header): SuperCam (game/SuperCam.cpp; vtable __vt__8SuperCam, size 0x130)
class SuperCam {
public:
    virtual ~SuperCam();

    void fn_800A3618(bool forward);
    void fn_800A3794(bool positive, int axis);
    void fn_800A394C();
    inline void Yaw(float speed);
    inline void Pitch(float speed);
    inline void MoveOffset(bool positive, int axis);

    unsigned char m_pad4[0x4];
    tPointCamera* m_camera;  // 0x8
    unsigned char m_padC[0xC];
    rmt::Vector m_position;  // 0x18
    rmt::Vector m_target;    // 0x24
    rmt::Vector m_unk30;     // 0x30
    unsigned char m_pad3C[0x58];
    float m_unk94;           // 0x94
    float m_unk98;           // 0x98
    int m_unk9C;             // 0x9C
    unsigned char m_padA0[0x1C];
    int m_buttons;           // 0xBC
};
// Header-level static of SuperCam.h (every TU including it has its own copy).
static rmt::Vector s_superCamOffset(4.3f, 1.4f, -9.08f);
// end TODO(header)

// @data 0x802A32E8 s_debugCamMaxPitch
// @data 0x802A32EC s_debugCamTurnSpeed
// @data 0x802A32F0 s_debugCamMoveSpeed
float s_debugCamMaxPitch = 89.9f;
float s_debugCamTurnSpeed = 0.1f;
float s_debugCamMoveSpeed = 0.1f;

inline void SuperCam::Yaw(float speed) {
    float delta = 0.1f * speed;
    m_unk98 = m_unk98 + delta;
}

inline void SuperCam::Pitch(float speed) {
    float delta = 0.1f * speed;
    float pitch = m_unk94 + delta;
    if (pitch > s_debugCamMaxPitch) {
        m_unk94 = s_debugCamMaxPitch;
    } else if (pitch < -s_debugCamMaxPitch) {
        m_unk94 = -s_debugCamMaxPitch;
    } else {
        m_unk94 = pitch;
    }
}

inline void SuperCam::MoveOffset(bool positive, int axis) {
    rmt::Matrix matrix = *m_camera->GetCameraToWorldMatrix();
    rmt::Vector dir(*(rmt::Vector*)matrix.m[axis]);
    dir.Scale(s_debugCamMoveSpeed);
    rmt::Vector old(m_unk30);
    if (positive) {
        m_unk30.Add(dir);
    } else {
        m_unk30.Sub(dir);
    }
    if (m_unk30.Magnitude() < 1.0f) {
        m_unk30.x = old.x;
        m_unk30.y = old.y;
        m_unk30.z = old.z;
    }
}

// 0x800A3618
// NONMATCHING: frame 0x58 vs 0x70 and the scaled direction is kept in f1-f3 instead of being
// scaled in place in f29-f31 (the original's Vector temporaries are not reproduced yet)
void SuperCam::fn_800A3618(bool forward) {
    rmt::Vector pos(m_position);
    rmt::Vector dir;
    dir.Sub(m_target, pos);
#ifdef PORT
    dir.NormalizeSafe();
#else
    dir.Normalize();
#endif
    rmt::Vector step(dir);
    step.Scale(s_debugCamMoveSpeed);
    if (forward) {
        pos.Add(step);
        m_position.x = pos.x;
        m_position.y = pos.y;
        m_position.z = pos.z;
        fn_80155868(m_camera, &pos);
    } else {
        pos.Sub(step);
        m_position.x = pos.x;
        m_position.y = pos.y;
        m_position.z = pos.z;
        fn_80155868(m_camera, &pos);
    }
}

// 0x800A3794
// NONMATCHING: frame 0x90 vs 0x98 (the matrix copy sits 8 bytes lower); code otherwise identical
void SuperCam::fn_800A3794(bool positive, int axis) {
    rmt::Matrix matrix = *m_camera->GetCameraToWorldMatrix();
    rmt::Vector pos(m_position);
    rmt::Vector dir(*(rmt::Vector*)matrix.m[axis]);
    dir.Scale(s_debugCamMoveSpeed);
    if (positive) {
        pos.Add(dir);
    } else {
        pos.Sub(dir);
    }
    rmt::Vector target(m_target);
    if (pos.x != target.x && pos.y != target.y && pos.z != target.z) {
        m_position.x = pos.x;
        m_position.y = pos.y;
        m_position.z = pos.z;
        fn_80155868(m_camera, &pos);
    }
}

// 0x800A394C
// NONMATCHING: stack layout only (frame 0x258 vs 0x290; the six inlined matrix copies are at
// different offsets) and f2/f3 swapped in the first pitch clamp
void SuperCam::fn_800A394C() {
    if (m_buttons == 0) {
        return;
    }
    if (m_buttons & 0x100) {
        if (m_unk9C == 4) {
            m_unk98 = m_unk98 + 0.1f * s_debugCamTurnSpeed;
        } else if (m_unk9C == 5) {
            fn_800A3794(false, 0);
        } else {
            MoveOffset(true, 0);
        }
    }
    if (m_buttons & 0x200) {
        if (m_unk9C == 4) {
            fn_800A3618(true);
        } else if (m_unk9C == 5) {
            fn_800A3794(true, 2);
        } else {
            MoveOffset(true, 2);
        }
    }
    if (m_buttons & 0x400) {
        if (m_unk9C == 4) {
            float pitch = m_unk94 + 0.1f * -s_debugCamTurnSpeed;
            if (pitch > s_debugCamMaxPitch) {
                m_unk94 = s_debugCamMaxPitch;
            } else if (pitch < -s_debugCamMaxPitch) {
                m_unk94 = -s_debugCamMaxPitch;
            } else {
                m_unk94 = pitch;
            }
        } else if (m_unk9C == 5) {
            fn_800A3794(true, 1);
        } else {
            MoveOffset(true, 1);
        }
    }
    if (m_buttons & 0x800) {
        if (m_unk9C == 4) {
            m_unk98 = m_unk98 + 0.1f * -s_debugCamTurnSpeed;
        } else if (m_unk9C == 5) {
            fn_800A3794(true, 0);
        } else {
            MoveOffset(false, 0);
        }
    }
    if (m_buttons & 0x1000) {
        if (m_unk9C == 4) {
            fn_800A3618(false);
        } else if (m_unk9C == 5) {
            fn_800A3794(false, 2);
        } else {
            MoveOffset(false, 2);
        }
    }
    if (m_buttons & 0x2000) {
        if (m_unk9C == 4) {
            float pitch = m_unk94 + 0.1f * s_debugCamTurnSpeed;
            if (pitch > s_debugCamMaxPitch) {
                m_unk94 = s_debugCamMaxPitch;
            } else if (pitch < -s_debugCamMaxPitch) {
                m_unk94 = -s_debugCamMaxPitch;
            } else {
                m_unk94 = pitch;
            }
        } else if (m_unk9C == 5) {
            fn_800A3794(false, 1);
        } else {
            MoveOffset(false, 1);
        }
    }
}

// 0x800A425C

// (merged from game/unk_800A425C.cpp)
// @rename 0x800A425C __sinit_unk_800A3618_cpp
