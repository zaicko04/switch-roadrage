#ifndef RADMATH_GEOMETRY_HPP
#define RADMATH_GEOMETRY_HPP

// radmath value types used by pure3d and the game for bounds and planes: rmt::Vector4,
// rmt::Box3D, rmt::Sphere (names from the symbol map: GetBoundingBox__9tDrawableFPQ23rmt5Box3D,
// GetBoundingSphere__9tDrawableFPQ23rmt6Sphere). No out-of-line code of their own.
// Not part of the radmath.hpp umbrella; include it where needed.

#include "radmath/vector.hpp"

namespace rmt {

// A plane (x, y, z = normal, w = distance) or homogeneous point. An aggregate (brace-initialised
// by the shadow code).
class Vector4 {
public:
    float x, y, z, w;
};

// Axis-aligned box.
class Box3D {
public:
    Vector low;  // 0x0
    Vector high; // 0xC
};

class Sphere {
public:
    Sphere() {}
    // radius first, then the centre component-wise (DrawTrigger's inlined copies show this order)
    Sphere(const Vector& c, float r) : radius(r) {
        centre.x = c.x;
        centre.y = c.y;
        centre.z = c.z;
    }

    Vector centre; // 0x0
    float radius;  // 0xC
};

} // namespace rmt

#endif
