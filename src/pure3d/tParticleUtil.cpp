// UNIT-NOTE: pure3d particle utility TU (random numbers, curve/channel sample tables, plane from
// three points): .text 0x80188520-0x80188A28 (__sinit 0x801889EC, .ctors 0x801FC578),
// .sdata2 0x802ABB90-0x802ABBA8, .bss 0x8029BB28-0x8029BB68, .sbss 0x802A9990-0x802A99AC.
// No .data.
#include "pure3d/tEmitter.h"
#include "radmath/radmath.hpp"
#include "radmath/random.hpp"

#pragma fp_contract off

// radmath library functions called here (src/radcore/radmath); names from behaviour
// @rename 0x801A35A8 __ct__Q23rmt10RandomizerFUi
// @rename 0x801A35D8 __dt__Q23rmt10RandomizerFv
// @rename 0x801A363C Int__Q23rmt10RandomizerFUi
// @rename 0x801A36F0 FloatSigned__Q23rmt10RandomizerFv
// @rename 0x801A3BC4 Transform__Q23rmt6VectorFRCQ23rmt6Matrix

// Header statics every pure3d/game TU constructs (see game/VehicleDB.cpp).
struct UnkHandle {
    UnkHandle() : m_id(-1) {}
    int m_id;
    int m_unk4;
};
static rmt::Vector s_unkVector0(0.0f, 1.0f, 0.0f);
static UnkHandle s_unkHandle;
static rmt::Vector s_unkVector1(0.0f, 0.0f, 0.0f), s_unkVector2(0.0f, 0.0f, 0.0f);

// 0x80188520
float fn_80188520(float centre, float spread) {
    static rmt::Randomizer random;
    return centre + spread * random.FloatSigned();
}

// 0x80188598
int fn_80188598(int base, int range) {
    static rmt::Randomizer random;
    if (range > 0) {
        unsigned int r = random.Int(range * 2) / 2;
        return r + base;
    }
    return 0;
}

// int -> float through an inline: the conversion temp gets its own 8-byte frame slot.
inline float ToFloat(int i) {
    return (float)i;
}

// 0x80188624
void fn_80188624(tGeneratorCurve* curve, float* out, int count, float frames, float def) {
    if (curve) {
        float frame = 0.0f;
        float step = frames / ToFloat(count);
        for (int i = 0; i < count; i++) {
            float value = curve->GetValue(frame);
            frame += step;
            out[i] = value;
        }
    } else {
        for (int i = 0; i < count; i++) {
            out[i] = def;
        }
    }
}

// 0x80188760
void fn_80188760(tColourChannel* channel, tColour* out, int count, float frames, const tColour& def) {
    if (channel) {
        unsigned int colour;
        float step = frames / ToFloat(count);
        float frame = 0.0f;
        for (int i = 0; i < count; i++) {
            channel->GetValue(frame, (tColour*)&colour);
            frame += step;
            out[i].c = colour;
        }
    } else {
        for (int i = 0; i < count; i++) {
            out[i] = def;
        }
    }
}

// 0x801888D4
// NONMATCHING: frame 0x68 vs target 0x58 (the target keeps no stack tPlane, but returning a
// constructed tPlane reschedules the tail) and CrossProduct argument / f3-f4 order
tPlane fn_801888D4(rmt::Matrix m, rmt::Vector a, rmt::Vector b, rmt::Vector c) {
    tPlane plane;
    a.Transform(m);
    b.Transform(m);
    c.Transform(m);
    c.Sub(a);
    b.Sub(a);
    rmt::Vector n;
    n.CrossProduct(b, c);
    n.Normalize();
    plane.normal.x = n.x;
    plane.normal.y = n.y;
    plane.normal.z = n.z;
    plane.d = n.x * -a.x + n.y * -a.y + n.z * -a.z;
    return plane;
}

// @rename 0x801889EC __sinit_tParticleUtil_cpp
