// The SuperCam helper TU: .text 0x800A2E60-0x800A3618 (__sinit 0x800A35F8), .sdata2
// 0x802AAA78-0x802AAAA8, .bss 0x8027C890-0x8027C89C (its copy of the SuperCam.h static).
// UNIT-NOTE: the provisional unit game/unk_800A35F8.cpp holds only this TU's __sinit; the rest of
// the TU (0x800A2E60-0x800A35F8) sits at the tail of the provisional unit game/SuperCam.cpp. The
// functions are written here, in address order, ahead of the __sinit.
#include "game/SuperCam.h"
#include "game/cGridManager.h"

extern "C" float sqrtf(float x);
extern "C" cGridManager lbl_8026A92C;
extern "C" float lbl_802A9198; // .sbss float (world units per metre?)
extern "C" float lbl_802A2D74; // 2.0, PhizSim's .sdata

// The SuperCam TU's camera position / target (game/SuperCam.cpp)
extern rmt::Vector gSuperCamPosition;
extern rmt::Vector gSuperCamTarget;

// TODO(header): radmath helpers
extern "C" void fn_801A3E64(rmt::Vector* out, const rmt::Vector* a, const rmt::Vector* b); // CrossProduct
extern "C" void fn_801A3EA0(rmt::Vector* v);                                               // Normalize
// end TODO(header)

// TODO(header): pure3d tPointCamera
extern "C" void fn_80155868(tPointCamera* camera, rmt::Vector* pos);    // SetPosition
extern "C" void fn_80155844(tPointCamera* camera, rmt::Vector* target); // SetTarget
extern "C" void fn_8015588C(tPointCamera* camera, rmt::Vector* up);     // SetVUp
extern "C" void fn_801558B0(tPointCamera* camera, rmt::Vector* out);    // GetTarget
extern "C" void fn_801558CC(tPointCamera* camera, rmt::Vector* out);    // GetWorldPosition
// end TODO(header)

// TODO(header): Vehicle door positions (game/Vehicle.cpp)
extern "C" void fn_800B2A80(Vehicle* self, rmt::Vector* out); // left door
extern "C" void fn_800B2AF8(Vehicle* self, rmt::Vector* out); // right door
// end TODO(header)

// TODO(header): CameraChain (game/CameraChain.cpp)
extern "C" float fn_800C01A8(CameraChain* self); // trigger distance
// end TODO(header)

// TODO(header): TripManager / Passenger (game/TripManager.h, game/Passenger.h)
class Passenger {
public:
    virtual void vf08();
#ifdef PORT
    virtual void port_dtor_slot_vf08(); // GCC's second destructor slot
#endif
    virtual void vf0C();
    virtual void vf10();
    virtual void vf14();
    virtual rmt::Vector* GetPosition(); // 0x18
};
class TripManager {
public:
    Passenger* GetPassenger();
    unsigned char m_pad0[0x2C];
};
extern "C" TripManager lbl_8026A434;
// end TODO(header)

// TODO(header): physics collision (PhSphere / PhCollDetect / PhCollData, see game/Player.cpp)
struct SuperCamCollEl {
    unsigned char m_pad0[0x3C];
    int m_type; // 0x3C, 7 = the camera sphere
};
struct SuperCamContact {
    SuperCamCollEl* m_a;  // 0x0
    SuperCamCollEl* m_b;  // 0x4
    rmt::Vector m_normal; // 0x8
    float m_depth;        // 0x14
};
struct SuperCamCollData {
    unsigned char m_pad0[0xC];
    int m_count;                  // 0xC
    unsigned char m_pad10[0x4];
    SuperCamContact** m_contacts; // 0x14
};
struct SuperCamCollDetect {
    unsigned char m_pad0[0x8];
    SuperCamCollData* m_data; // 0x8
    unsigned char m_padC[0x8];
    float m_tolerance;        // 0x14
};
class PhSphere {
public:
    virtual ~PhSphere();
    rmt::Vector m_center; // 0x4
};
struct SuperCamPhObj {
    unsigned char m_pad0[0x3C];
    void* m_collEl; // 0x3C
};
struct SuperCamWorldObject {
    unsigned char m_pad0[0x18];
    SuperCamPhObj* m_physics; // 0x18
};
struct SuperCamPhiz {
    unsigned char m_pad0[0x28];
    SuperCamWorldObject** m_statics; // 0x28 [30]
};
struct SuperCamPhWorld {
    unsigned char m_pad0[0x40];
    SuperCamCollData* m_collData; // 0x40
};
extern "C" SuperCamCollDetect* fn_8013C6B0();
extern "C" void fn_801282C4(SuperCamCollData* data);
extern "C" void fn_8012312C(SuperCamCollDetect* detect, PhSphere* sphere, void* other);
// end TODO(header)

// TODO(header): Player (lbl_8026AA48[2], size 0x30)
struct SuperCamPlayer {
    unsigned char m_pad0[0x14];
    SuperCamPhiz* m_phiz;     // 0x14
    SuperCamPhWorld* m_world; // 0x18
    unsigned char m_pad1C[0x14];
};
extern "C" SuperCamPlayer lbl_8026AA48[2];
// end TODO(header)

inline float Fabs(float f) {
    int i = *(int*)&f & 0x7FFFFFFF;
    return *(float*)&i;
}

inline bool NearZero(float f) {
    bool result = false;
    if (f >= -0.01f && f <= 0.01f) {
        result = true;
    }
    return result;
}

// 0x800A2E60
void SuperCam::fn_800A2E60() {}

// 0x800A2E64
bool SuperCam::fn_800A2E64(CameraChain* chain, bool left) {
    Passenger* passenger = lbl_8026A434.GetPassenger();
    if (passenger) {
        rmt::Vector pos = *passenger->GetPosition();
        rmt::Vector door;
        if (left) {
            fn_800B2A80(m_vehicle, &door);
        } else {
            fn_800B2AF8(m_vehicle, &door);
        }
        rmt::Vector diff;
        diff.Sub(pos, door);
        float mag = diff.Magnitude();
        float dist = Fabs(mag / lbl_802A9198);
        if (1000.0f * dist >= fn_800C01A8(chain)) {
            return true;
        }
    }
    return false;
}

// 0x800A2F88
void SuperCam::fn_800A2F88(int numPlayers) {}

// 0x800A2F8C
void SuperCam::fn_800A2F8C() {}

// 0x800A2F90
void SuperCam::GetDirection(rmt::Vector* out) {
    fn_801558B0(m_camera, &gSuperCamTarget);
    fn_801558CC(m_camera, &gSuperCamPosition);
    out->x = gSuperCamTarget.x - gSuperCamPosition.x;
    out->y = gSuperCamTarget.y - gSuperCamPosition.y;
    out->z = gSuperCamTarget.z - gSuperCamPosition.z;
    fn_801A3EA0(out);
}

// 0x800A302C
tPointCamera* SuperCam::GetCamera() {
    return m_camera;
}

// 0x800A3034
// NONMATCHING: regalloc: the collision data pointer is r31 and the m_statics stride r30 in the original (swapped here); the Fabs slots sit 4 bytes higher (0x48/0x4C) (99.73% ignoring reloc names, measured against SuperCam.o)
void SuperCam::fn_800A3034() {
    SuperCamCollData* data;
    float height;
    rmt::Vector normal;
    cGridManager* grid = &lbl_8026A92C;
    if (grid->GetHeight(this, &height, &normal, 0, m_position.x, m_position.z)) {
        rmt::Vector ground(m_position.x, height, m_position.z);
        rmt::Vector d = m_position - ground;
        float dist = d.DotProduct(normal);
        if (dist < 1.0f) {
            m_collided = true;
            m_push.x = normal.x;
            m_push.y = normal.y;
            m_push.z = normal.z;
            m_push.Scale(1.1f * (1.0f - dist));
        }
    }
    PhSphere* sphere = m_sphere;
    sphere->m_center.x = m_position.x;
    sphere->m_center.y = m_position.y;
    sphere->m_center.z = m_position.z;
    SuperCamPlayer* player = &lbl_8026AA48[m_player];
    SuperCamPhiz* phiz = player->m_phiz;
    SuperCamPhWorld* world = player->m_world;
    SuperCamCollDetect* detect = fn_8013C6B0();
    detect->m_data = data = world->m_collData;
    detect->m_tolerance = 2.0f * (0.01f * lbl_802A2D74);
    for (int i = 0; i < 30; i++) {
        SuperCamWorldObject* object = phiz->m_statics[i];
        if (object) {
            void* other = object->m_physics->m_collEl;
            fn_801282C4(data);
            fn_8012312C(detect, m_sphere, other);
            int count = data->m_count;
            for (int j = 0; j < count; j++) {
                SuperCamContact* contact = data->m_contacts[j];
                float depth = contact->m_depth;
                rmt::Vector n(contact->m_normal.x, contact->m_normal.y, contact->m_normal.z);
                if (contact->m_a->m_type == 7) {
                    if (depth < 0.0f) {
                        n.Scale(2.0f * Fabs(depth));
                    } else {
                        n.Scale(depth);
                    }
                    m_push2.Add(n);
                    m_collided = true;
                } else if (contact->m_b->m_type == 7) {
                    if (depth < 0.0f) {
                        n.Scale(2.0f * depth);
                    } else {
                        n.Scale(-1.0f * depth);
                    }
                    m_push2.Add(n);
                    m_collided = true;
                }
            }
        }
    }
}

// 0x800A3304
// Critically damped step toward `target` (a cubic Hermite over t).
void SuperCam::Spring(float* pos, float* vel, float target, float t) {
    float p = *pos;
    float v = *vel;
    float a = v + 2.0f * (p - target);
    float b = 3.0f * (target - p) - 2.0f * v;
    float t2 = t * t;
    float t3 = t2 * t;
    *pos = p + (v * t + (a * t3 + b * t2));
    *vel = v + (3.0f * (a * t2) + 2.0f * (b * t));
}

// 0x800A3374
bool SuperCam::fn_800A3374() {
    if (m_unkA1) {
        return true;
    }
    if (m_mode == 3) {
        return false;
    }
    return true;
}

// 0x800A33A4
void SuperCam::SetPositionTarget(rmt::Vector pos, rmt::Vector target, rmt::Vector* up) {
    m_position.x = pos.x;
    m_position.y = pos.y;
    m_position.z = pos.z;
    m_target.x = target.x;
    m_target.y = target.y;
    m_target.z = target.z;
    fn_80155868(m_camera, &pos);
    fn_80155844(m_camera, &target);
    if (up) {
        fn_8015588C(m_camera, up);
    } else {
        fn_8015588C(m_camera, &GetUp(pos, target));
    }
}

// 0x800A349C
// The original frame has 8 more bytes at the bottom (an unidentified inline temporary); the filler stands in for it.
rmt::Vector SuperCam::GetUp(rmt::Vector pos, rmt::Vector target) {
    rmt::Vector side;
    rmt::Vector up;
    rmt::Vector dir;
    char filler[8]; // frame filler
    dir.x = target.x - pos.x;
    dir.y = target.y - pos.y;
    dir.z = target.z - pos.z;
    side.x = dir.z;
    side.y = 0.0f;
    side.z = -dir.x;
    if (NearZero(side.x) && NearZero(side.y) && NearZero(side.z)) {
        up.x = 0.0f;
        up.y = 0.0f;
        up.z = 1.0f;
    } else {
        fn_801A3E64(&up, &dir, &side);
        fn_801A3EA0(&up);
    }
    return up;
}

// 0x800A35F4
void SuperCam::fn_800A35F4() {}

// @rename 0x800A35F8 __sinit_unk_800A35F8_cpp
