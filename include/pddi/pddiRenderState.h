#ifndef PDDI_PDDIRENDERSTATE_H
#define PDDI_PDDIRENDERSTATE_H

// The portable pddi render-state blocks a pddiBaseContext keeps (pddi/pddiBaseContext.h) and the
// stacks PushState / PopState save them on. Each block knows how to push itself into a render
// context in one go (Apply). All of it lives in pddiBaseContext's TU (game/pddiBaseContext.cpp,
// .text 0x8019E218-0x801A0D4C): the Apply functions first, then the context.
// The implicit ctors / dtors / assignment operators are emitted weak there.
#include "pddi/pddiDisplay.h"
#include "radmath/matrix.hpp"

class pddiRenderContext;

// Abstract state block (vtable 0x8025B168, Apply pure).
class pddiState {
public:
    virtual void Apply(pddiRenderContext* context) = 0;
};

// Culling / z-buffer / alpha test (pddiBaseContext +0x4C). vtable 0x8025B4D0. size 0x20
class pddiRenderState : public pddiState {
public:
    virtual void Apply(pddiRenderContext* context); // 0x8019E218

    int m_cullMode;        // 0x4
    bool m_zBuffer;        // 0x8
    int m_zCompare;        // 0xC
    bool m_zWrite;         // 0x10
    int m_unk14;           // 0x14 (render-context slot 0x140)
    float m_alphaRef;      // 0x18
    bool m_colourWriteR;   // 0x1C
    bool m_colourWriteG;   // 0x1D
    bool m_colourWriteB;   // 0x1E
    bool m_colourWriteA;   // 0x1F
};

// View / projection state (pddiBaseContext +0x48). vtable 0x8025B4A8. size 0xC8
class pddiViewState : public pddiState {
public:
    virtual void Apply(pddiRenderContext* context); // 0x8019E300

    unsigned int m_clearColour; // 0x4 (tColour)
    float m_clearDepth;         // 0x8
    int m_unkC;                 // 0xC clear stencil
    int m_projectionMode;       // 0x10 (0 perspective, 1 orthographic, 2 pixel orthographic)
    // The window and camera are copied as blocks in the original, hence the structs.
    struct Window {
        void Set(float l, float t, float r, float b) {
            left = l;
            top = t;
            right = r;
            bottom = b;
        }
        float left, top, right, bottom;
    } m_window;                 // 0x14
    struct Camera {
        void Set(float n, float f, float v, float a) {
            nearPlane = n;
            farPlane = f;
            fov = v;
            aspect = a;
        }
        float nearPlane, farPlane, fov, aspect;
    } m_camera;                 // 0x24
    struct {
        unsigned char m_data[0x78];
    } m_unk34;                  // 0x34 (cleared by DefaultState, otherwise unused here)
    float m_unkAC;              // 0xAC (render-context slot 0xF8)
    struct {
        float a, b;
    } m_unkB0;                  // 0xB0 (render-context slot 0x100)
    pddiRect m_scissor;         // 0xB8
};

// One light of the lighting state (stride 0x60).
struct pddiLight {
    rmt::Vector position;      // 0x0
    rmt::Vector m_unkC;        // 0xC
    rmt::Vector direction;     // 0x18
    rmt::Vector m_unk24;       // 0x24
    unsigned char m_pad30[0x4]; // 0x30
    bool enabled;              // 0x34
    int type;                  // 0x38 (0 directional, 1 point, 2 spot)
    unsigned int colour;       // 0x3C (tColour)
    float range;               // 0x40
    float attenuation[3];      // 0x44 (constant, linear, quadratic)
    float phi;                 // 0x50
    float theta;               // 0x54
    float falloff;             // 0x58
    unsigned char m_pad5C[0x4]; // 0x5C
};

// Lighting state (pddiBaseContext +0x50). vtable 0x8025B480. size 0x18C
class pddiLightingState : public pddiState {
public:
    virtual void Apply(pddiRenderContext* context); // 0x8019E430

    unsigned int m_ambient; // 0x4 (tColour)
    int m_unk8;             // 0x8
    pddiLight lights[4];    // 0xC
};

// Fog state (pddiBaseContext +0x54). vtable 0x8025B454. size 0x14
class pddiFogState : public pddiState {
public:
    virtual void Apply(pddiRenderContext* context); // 0x8019E5AC

    bool m_enabled;         // 0x4
    unsigned int m_colour;  // 0x8 (tColour)
    float m_start;          // 0xC
    float m_end;            // 0x10
};

// Stencil state (pddiBaseContext +0x58). vtable 0x8025B42C. size 0x24
class pddiStencilState : public pddiState {
public:
    virtual void Apply(pddiRenderContext* context); // 0x8019E620

    bool m_enabled;           // 0x4
    int m_compare;            // 0x8
    int m_ref;                // 0xC
    unsigned int m_mask;      // 0x10
    unsigned int m_writeMask; // 0x14
    int m_failOp;             // 0x18
    int m_zFailOp;            // 0x1C
    int m_zPassOp;            // 0x20
};

// pddi's own 4x4 matrix (no ctor, so stacks of it are plain new[]).
class pddiMatrix {
public:
    void Identity();

    float m[4][4];
};

// A fixed-size stack of T (RTTI "pddiStack<T>"); m_stack[m_top] is the current entry.
template <class T>
class pddiStack {
public:
    pddiStack(int size) {
        m_stack = new T[size];
        m_top = 0;
        m_size = size;
    }
    virtual ~pddiStack() { delete[] m_stack; }

    T* Top() { return &m_stack[m_top]; }
    void Push() {
        m_top++;
        m_stack[m_top] = m_stack[m_top - 1];
    }
    void Pop() { m_top--; }

    int m_size;   // 0x4
    int m_top;    // 0x8
    T* m_stack;   // 0xC
};

// A matrix stack (pddiBaseContext +0x20, one per matrix type). vtable 0x8025B1B4.
class pddiMatrixStack : public pddiStack<pddiMatrix> {
public:
    pddiMatrixStack(int size) : pddiStack<pddiMatrix>(size) {
        for (int i = 0; i < m_size; i++) {
            m_stack[i].Identity();
        }
    }

    rmt::Matrix* Top() { return (rmt::Matrix*)&m_stack[m_top]; }
};

#endif
