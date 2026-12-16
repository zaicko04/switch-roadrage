#ifndef SCROOBY_DRAWABLE_H
#define SCROOBY_DRAWABLE_H

// NOTE for scrooby/ sources: the Scrooby library was built optimised for size (2-register saves
// use stmw/lmw) and without fused multiply-add. Start every scrooby .cpp with
// `#pragma optimize_for_size on` and `#pragma fp_contract off` (until configure.py
// gives scrooby/ its own flags); with it FeEntity matched at once.

// Scrooby::Drawable: the public interface of every front-end element. Pure interface (vptr only);
// all classes derive from it virtually, so as a virtual base it takes 8 bytes (vptr + the CW
// displacement word that the compiler adds after a virtual base whose functions are overridden).
// Its vtable (all slots pure) is 0x802465C0, emitted in the FeBoundedDrawable TU.
// Slot offsets are those of the vtable (+0x8 is the first function). Names are from behaviour
// (FeDrawable's implementations, scrooby/FeDrawable.cpp); the order is almost alphabetical.

#include "radmath/radmath.hpp"

// TODO(header): pure3d tColour (packed ARGB word: alpha in the top byte)
#ifndef PURE3D_TCOLOUR_TODO_SCROOBY
#define PURE3D_TCOLOUR_TODO_SCROOBY
struct tColour {
    tColour() {}
    tColour(int r, int g, int b, int a = 255) {
        c = ((r & 0xFF) << 16) | ((g & 0xFF) << 8) | (b & 0xFF) | (a << 24);
    }
    void Set(int r, int g, int b, int a) { c = ((r & 0xFF) << 16) | ((b & 0xFF) | ((g & 0xFF) << 8)) | (a << 24); }
    int Alpha() const { return c >> 24; }
    int Red() const { return (c >> 16) & 0xFF; }
    int Green() const { return (c >> 8) & 0xFF; }
    int Blue() const { return c & 0xFF; }
    void SetAlpha(int a) { c = (a << 24) | (c & 0x00FFFFFF); }
    void SetRed(int r) { c = (c & 0xFF00FFFF) | ((r & 0xFF) << 16); }
    void SetGreen(int g) { c = (c & 0xFFFF00FF) | ((g & 0xFF) << 8); }
    void SetBlue(int b) { c = (c & 0xFFFFFF00) | (b & 0xFF); }
    unsigned int c;
};
#endif
// end TODO(header)

namespace Scrooby {

class Drawable {
public:
    virtual float GetAlpha() = 0;                                              // +0x08
    virtual const tColour& GetColour() = 0;                                    // +0x0C
    virtual void GetPosition(int& x, int& y) = 0;                              // +0x10
    virtual void GetBoundingBoxSize(int& width, int& height) = 0;              // +0x14
    virtual void GetBoundingBox(int& x1, int& y1, int& x2, int& y2) = 0;       // +0x18
    virtual rmt::Matrix& GetMatrix() = 0;                                      // +0x1C
    virtual bool IsVisible() = 0;                                              // +0x20
    virtual void ResetTransformation() = 0;                                    // +0x24
    virtual void Rotate(float axisX, float axisY, float axisZ, float degrees) = 0; // +0x28
    virtual void RotateX(float degrees) = 0;                                   // +0x2C
    virtual void RotateY(float degrees) = 0;                                   // +0x30
    virtual void RotateZ(float degrees) = 0;                                   // +0x34
    virtual void Scale(float scale) = 0;                                       // +0x38
    virtual void Scale(float x, float y, float z) = 0;                         // +0x3C
    virtual void SetAlpha(float alpha) = 0;                                    // +0x40
    virtual void SetColour(tColour colour) = 0;                                // +0x44
    virtual void SetPosition(int x, int y) = 0;                                // +0x48
    virtual void SetTransform(const rmt::Matrix& matrix) = 0;                  // +0x4C
    virtual void SetTranslation(int x, int y) = 0;                             // +0x50 (name guessed)
    virtual void SetVisible(bool visible) = 0;                                 // +0x54
    virtual void Translate(int x, int y) = 0;                                  // +0x58
#ifdef PORT
    // Spellings from the game's stand-in declarations (see port/include/port/scrooby_iface.h).
    void ResetTransform() { ResetTransformation(); }
    void SetScale(float x, float y, float z) { Scale(x, y, z); }
    void GetBounds(int& x1, int& y1, int& x2, int& y2) { GetBoundingBox(x1, y1, x2, y2); }
#endif
};

} // namespace Scrooby

#endif
