#ifndef PURE3D_TLIGHT_H
#define PURE3D_TLIGHT_H

// pure3d lights and their chunk loaders. The light TU is .text 0x80150CD8-0x80151BF0
// (provisional units pure3d/tLight.cpp .. pure3d/tSafeEntityCaster_tLight_.cpp).
//   tLight        vtable 0x8024F230 { dtor, Activate, Deactivate, vf14 (pure) }, size 0x1C
//   tLightGroup   vtable 0x8024F210 { dtor }, size 0x18
//   tNewLightLoader 0x8024F3E4 (chunk 0x13000), tLightLoader 0x8024F394 (chunk 0x2300),
//   tLightGroupLoader 0x8024F344 (chunk 0x2380)
#include "pure3d/tChunkHandler.h"
#include "pure3d/tChunkFile.h"
#include "pure3d/tEntityStore.h"
#include "radmath/radmath.hpp"

#ifndef PURE3D_TCOLOUR_TODO
#define PURE3D_TCOLOUR_TODO
// pure3d tColour (packed ARGB, passed by value)
struct tColour {
    tColour() {}
    tColour(unsigned int v) : c(v) {}
    int Red() const { return (c >> 16) & 0xFF; }
    int Green() const { return (c >> 8) & 0xFF; }
    int Blue() const { return c & 0xFF; }
    int Alpha() const { return c >> 24; }
    unsigned int c; // 0x0
};
#endif

class tLight : public tEntity {
public:
    tLight();
    virtual ~tLight();
    virtual void Activate(int handle); // 0xC
    virtual void Deactivate();         // 0x10
    virtual void vf14() = 0;           // 0x14 (pushes the light's state to pddi)

    void SetColour(tColour colour);
    void Enable(bool enable);

    tColour m_colour; // 0x10
    unsigned int m_handle; // 0x14 pddi light slot, -1 when inactive
    bool m_active;    // 0x18
    bool m_enabled;   // 0x19
#ifdef PORT
    // 0x1A-0x1C is tail padding: CodeWarrior never reuses it, GCC would.
    unsigned char port_tail1A[2];
#endif
};

// The other light classes (tDirectionalLight is still a TODO(header) view: its TU is
// pure3d/tDirectionalLight.cpp, 0x80145608).
// tPointLight: TU pure3d/tPointLight.cpp, .text 0x80155ADC-0x80155D3C. size 0x40.
class tPointLight : public tLight {
public:
    tPointLight();
    virtual ~tPointLight();
    virtual void vf14();

    void SetPosition(float x, float y, float z);           // 0x80155B40
    void SetAttenuation(float c, float l, float q);        // 0x80155B78

    unsigned int m_unk1C;    // 0x1C
    rmt::Vector m_position;  // 0x20
    float m_attenuation[3];  // 0x2C constant, linear, quadratic
    float m_range;           // 0x38
    unsigned int m_unk3C;    // 0x3C
};

class tDirectionalLight : public tLight {
public:
    tDirectionalLight(); // 0x80145608
    virtual void vf14();

    void SetDirection(float x, float y, float z); // 0x80145658
    unsigned char m_pad1C[0x14]; // size 0x30
};
extern "C" void fn_80145658(tDirectionalLight* light, float x, float y, float z); // direction

// tSpotLight: TU pure3d/tSpotLight.cpp, .text 0x8015B94C-0x8015BCD8, .data 0x80250D98-0x80250E08.
// size 0x58.
class tSpotLight : public tLight {
public:
    tSpotLight(); // 0x8015B94C
    virtual void vf14(); // 0x8015BAFC

    void SetDirection(float x, float y, float z);        // 0x8015B9EC
    void SetPosition(float x, float y, float z);         // 0x8015BA24
    void SetRange(float range);                          // 0x8015BA5C
    void SetAttenuation(float c, float l, float q);      // 0x8015BA8C
    void SetCone(float phi, float theta, float falloff); // 0x8015BAC4

    unsigned int m_unk1C;    // 0x1C
    rmt::Vector m_direction; // 0x20
    rmt::Vector m_position;  // 0x2C
    float m_attenuation[3];  // 0x38 constant, linear, quadratic
    float m_range;           // 0x44
    float m_cone[3];         // 0x48 phi (PI/2), theta (PI/4), falloff
    unsigned int m_unk54;    // 0x54
};
// end TODO(header)

// TODO(header): the view the light group is applied to (0x801646D8 / 0x80164644)
class tView;
extern "C" void fn_801646D8(tView* view);                // remove all lights
extern "C" void fn_80164644(tView* view, tLight* light); // add light
extern "C" void fn_80164638(tView* view, tColour colour); // set ambient colour
// end TODO(header)

class tLightGroup : public tEntity {
public:
    tLightGroup();
    virtual ~tLightGroup();
    void fn_80150FA0(tView* view);

    int m_count;       // 0x10
    tLight** m_lights; // 0x14
};

class tNewLightLoader : public tSimpleChunkHandler {
public:
    tNewLightLoader();
    virtual ~tNewLightLoader() {}
    virtual tEntity* LoadObject(tChunkFile* file, tEntityStore* store);
};

class tLightLoader : public tSimpleChunkHandler {
public:
    tLightLoader();
    virtual ~tLightLoader() {}
    virtual tEntity* LoadObject(tChunkFile* file, tEntityStore* store);
};

class tLightGroupLoader : public tSimpleChunkHandler {
public:
    tLightGroupLoader();
    virtual ~tLightGroupLoader() {}
    virtual tEntity* LoadObject(tChunkFile* file, tEntityStore* store);
};

#endif
