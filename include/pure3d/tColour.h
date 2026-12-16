#ifndef PURE3D_TCOLOUR_H
#define PURE3D_TCOLOUR_H

// pure3d tColour: a packed A8R8G8B8 colour (c = b | g << 8 | r << 16 | a << 24), the same thing
// as pddiColour. The default ctor is a weak empty function (0x8010C29C, first emitted by an
// earlier TU); declaring it out of line keeps users from emitting their own copy, and arrays of
// tColour are built with __construct_array, as in the target.
//
// Older TODO(header) copies still in game / scrooby / pure3d .cpp files use one of the stand-in
// guards below; whichever comes first wins until they include this file.
#if !defined(P3D_TCOLOUR_TODO) && !defined(PURE3D_TCOLOUR_TODO) && !defined(PURE3D_TCOLOUR_P3D_TODO) &&     !defined(PURE3D_TCOLOUR_TODO_GUI2) && !defined(PURE3D_TCOLOUR_TODO_SCROOBY) &&                      !defined(TCOLOUR_TODO_DECLARED)
#define P3D_TCOLOUR_TODO
#define PURE3D_TCOLOUR_TODO
#define PURE3D_TCOLOUR_P3D_TODO
#define PURE3D_TCOLOUR_TODO_GUI2
#define PURE3D_TCOLOUR_TODO_SCROOBY
#define TCOLOUR_TODO_DECLARED
class tColour {
public:
    tColour(); // weak 0x8010C29C (empty)
    tColour(unsigned int v) : c(v) {}
    tColour(int r, int g, int b, int a = 255) { c = b | (g << 8) | (r << 16) | (a << 24); }

    int Alpha() const { return c >> 24; }
    int Red() const { return (c >> 16) & 0xFF; }
    int Green() const { return (c >> 8) & 0xFF; }
    int Blue() const { return c & 0xFF; }
    void Set(int r, int g, int b, int a = 255) { c = b | (g << 8) | (r << 16) | (a << 24); }
    void SetAlpha(int a) { c = (c & 0xFFFFFF) | (a << 24); }

    unsigned int c; // 0x0
};
#endif

#endif
