#ifndef GAME_CNAVARROW_H
#define GAME_CNAVARROW_H

// TODO(header): IRenderable (vtable 0x80205A94; weak dtor 0x800174E4 lives in GameLoopInfo)
#ifndef GAME_IRENDERABLE_DECLARED
#define GAME_IRENDERABLE_DECLARED
class IRenderable {
public:
    virtual ~IRenderable() {}
    virtual void Display() = 0;
};
#endif
// end TODO(header)

// TODO(header): rmt::Vector / rmt::Matrix (radmath)
#include "radmath/radmath.hpp"
// end TODO(header)

class tDrawable;

// TODO(header): the players (lbl_8026AA48, stride 0x30), their vehicles and cameras
class NavCamera {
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
    virtual rmt::Matrix* GetCameraToWorld(); // 0x28
};
struct NavVehicle;
struct NavCameraOwner;
extern "C" NavCamera* fn_800A302C(NavCameraOwner* owner); // camera
struct NavPlayer {
    unsigned char m_pad0[0x8];
    int m_index;                    // 0x8
    NavVehicle* m_vehicle;          // 0xC
    NavCameraOwner* m_cameraOwner;  // 0x10
    unsigned char m_pad14[0x1C];

    NavCamera* GetCamera() {
        NavCamera* camera = fn_800A302C(m_cameraOwner);
        return camera;
    }
    NavVehicle* GetVehicle() { return m_vehicle; }
};
extern "C" void fn_800B29B4(NavVehicle* vehicle, rmt::Vector* out);   // vehicle position
extern "C" void fn_801558E8(NavCamera* camera, rmt::Vector* out);     // camera up/position
// end TODO(header)
extern "C" NavPlayer lbl_8026AA48[2]; // the players


// The 3D arrow drawn above a player's car that points to the current destination.
// The CNavArrow TU: .text 0x8007B690-0x8007BBD4 (the __sinit is the provisional unit
// game/unk_8007BBB4.cpp), .data 0x80210748-0x80210830, .sdata 0x802A2650-0x802A2688.
// vtable 0x80210778, size 0x60
class CNavArrow : public IRenderable {
public:
    CNavArrow(NavPlayer* player);
    virtual ~CNavArrow();
    virtual void Display();
    void Update();
    void SetTarget(rmt::Vector* target);
    void GetDirection(rmt::Vector* out);

    NavPlayer* m_player;     // 0x4
    rmt::Vector m_target;    // 0x8 smoothed destination
    float m_unk14;           // 0x14
    rmt::Matrix m_transform; // 0x18
    tDrawable* m_shape;      // 0x58 "ArrowShape"
    bool m_visible;          // 0x5C
    bool m_reset;            // 0x5D the next SetTarget snaps instead of smoothing
};

#endif
