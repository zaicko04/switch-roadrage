#ifndef PDDI_PDDITYPES_H
#define PDDI_PDDITYPES_H

// pddi value types and the pddiObject base shared by the pddi interfaces (pddi/*.h).
// The GameCube pddi itself (pddi/gc) is linked from the library and not decompiled; these headers
// only declare what pure3d and the game call.

namespace rmt {
class Vector;
class Matrix;
}

// Pure virtual slots: the GameCube vtables hold 0 there. The port declares them pure so that no
// unit is expected to own the class's vtable and RTTI (on ARM a non-pure, never-defined virtual
// is a key function, and nothing would emit them).
#ifdef PORT
#define PDDI_PURE = 0
#else
#define PDDI_PURE
#endif

class tColour; // pure3d's packed ARGB colour (the same thing as pddiColour in the original)

class pddiObject;
class pddiDevice;
class pddiDisplay;
class pddiRenderContext;
class pddiShader;
class pddiTexture;
class pddiPrimStream;
class gcPrimStream;
class pddiPrimBuffer;
class pddiPrimBufferStream;
class pddiExtHardwareSkinning;
struct pddiLockInfo;
struct pddiRect;

// Packed A8R8G8B8 colour, passed by value.
struct pddiColour {
    pddiColour() {}
    pddiColour(unsigned int colour) : c(colour) {}
    pddiColour(int r, int g, int b, int a = 255) { c = b | (g << 8) | (r << 16) | (a << 24); }
    int Red() const {
        int v = (c >> 16) & 0xFF;
        return v;
    }
    int Green() const {
        int v = (c >> 8) & 0xFF;
        return v;
    }
    int Blue() const {
        int v = c & 0xFF;
        return v;
    }
    int Alpha() const {
        int v = (c >> 24) & 0xFF;
        return v;
    }
    unsigned int c; // 0x0
};

// Texture coordinate. The default ctor is emitted weak where arrays of it are new'ed
// (tVertexList's TU, 0x801638C0).
class pddiVector2 {
public:
    pddiVector2() {}
    void Set(float u_, float v_) {
        u = u_;
        v = v_;
    }
    float u, v;
};

// Reference-counted base of the pddi interfaces (device, display, render context, shader, texture,
// prim buffer): the first four vtable slots. vtable 0x8025C67C; the out-of-line members live in
// game/pddiObject.cpp (pddiObject TU): ctor 0x801A1D94, AddRef 0x801A1E00, Release 0x801A1E10 (deletes through
// the virtual destructor when the count drops to 0), GetLastError 0x801A1E60, dtor 0x801A1DB4.
class pddiObject {
public:
    pddiObject();               // refCount 0, lastError 1 (ok)
    virtual void AddRef();      // 0x08
    virtual void Release();     // 0x0C
    virtual int GetLastError(); // 0x10
    virtual ~pddiObject();      // 0x14

    int m_refCount;  // 0x4
    int m_lastError; // 0x8
};

// The pddi aligned allocator (pddiObject TU, game/pddiObject.cpp; real names unknown): the block
// start is kept in the word before the aligned pointer.
extern "C" void* fn_801A1E68(unsigned int size, unsigned int alignment); // 0x801A1E68 aligned alloc
extern "C" void fn_801A1EC8(void* memory);                                // 0x801A1EC8 aligned free

#endif
