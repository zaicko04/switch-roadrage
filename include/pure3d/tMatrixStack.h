#ifndef PURE3D_TMATRIXSTACK_H
#define PURE3D_TMATRIXSTACK_H

// pure3d tMatrixStack: the abstract matrix stack a tContext owns, and its two implementations
// tBasicMatrixStack / tPddiMatrixStack (one TU, .text 0x801537EC-0x801545B4, src/pure3d/
// tMatrixStack.cpp).
//
// vtable = dtor + 17 slots (0x50 bytes; the word
// after the tContext TU's copy at 0x8024DFBC is padding: both implementations have 18 entries).
// The dtor is an inline `{}`: the matrix stack TU inlines it into both derived dtors, and its own
// (stripped) duplicate of the weak vtable is the 0x50 zero bytes at 0x8024F850. The tContext TU
// emits the out-of-line copy 0x80142E98 (from its dead-stripped ~tContext's `delete m_matrixStack`).
// PURE3D_TMATRIXSTACK_REAL, still defined by some users, no longer selects anything.
#include "radmath/radmath.hpp"

class pddiRenderContext;

class tMatrixStack {
public:
    virtual ~tMatrixStack() {}
    virtual void Load(const rmt::Matrix& m) = 0;                         // 0xC
    virtual void LoadIdentity() = 0;                                     // 0x10
    virtual void Push() = 0;                                             // 0x14
    virtual void Pop() = 0;                                              // 0x18
    virtual void Multiply(const rmt::Matrix& m) = 0;                     // 0x1C
    virtual void RotateX(float angle) = 0;                               // 0x20
    virtual void RotateY(float angle) = 0;                               // 0x24
    virtual void RotateZ(float angle) = 0;                               // 0x28
    virtual void RotateXYZ(float x, float y, float z) = 0;               // 0x2C
    virtual void RotateXYZ2(float x, float y, float z) = 0;              // 0x30 (rmt 0x801A23BC)
    virtual void Translate(const rmt::Vector& v) = 0;                    // 0x34
    virtual void Translate(float x, float y, float z) = 0;               // 0x38
    virtual void Scale(float x, float y, float z) = 0;                   // 0x3C
    virtual void Scale(const rmt::Vector& v) = 0;                        // 0x40
    virtual void Scale(float s) = 0;                                     // 0x44
    virtual rmt::Matrix* Top() = 0;                                      // 0x48
    virtual void Transform(const rmt::Vector& in, rmt::Vector* out) = 0; // 0x4C
};

// A software stack of matrices. vtable 0x8024F800. Its ctor was dead-stripped. size 0x10
class tBasicMatrixStack : public tMatrixStack {
public:
    virtual ~tBasicMatrixStack();
    virtual void Load(const rmt::Matrix& m);
    virtual void LoadIdentity();
    virtual void Push();
    virtual void Pop();
    virtual void Multiply(const rmt::Matrix& m);
    virtual void RotateX(float angle);
    virtual void RotateY(float angle);
    virtual void RotateZ(float angle);
    virtual void RotateXYZ(float x, float y, float z);
    virtual void RotateXYZ2(float x, float y, float z);
    virtual void Translate(const rmt::Vector& v);
    virtual void Translate(float x, float y, float z);
    virtual void Scale(float x, float y, float z);
    virtual void Scale(const rmt::Vector& v);
    virtual void Scale(float s);
    virtual rmt::Matrix* Top();
    virtual void Transform(const rmt::Vector& in, rmt::Vector* out);

    int m_size;           // 0x4
    int m_top;            // 0x8 index of the current matrix
    rmt::Matrix* m_stack; // 0xC new[]
};

// Forwards to the pddi render context's matrix stack. vtable 0x8024F790. size 0xC
class tPddiMatrixStack : public tMatrixStack {
public:
    tPddiMatrixStack(pddiRenderContext* context, int type); // 0x80153F28
    virtual ~tPddiMatrixStack();
    virtual void Load(const rmt::Matrix& m);
    virtual void LoadIdentity();
    virtual void Push();
    virtual void Pop();
    virtual void Multiply(const rmt::Matrix& m);
    virtual void RotateX(float angle);
    virtual void RotateY(float angle);
    virtual void RotateZ(float angle);
    virtual void RotateXYZ(float x, float y, float z);
    virtual void RotateXYZ2(float x, float y, float z);
    virtual void Translate(const rmt::Vector& v);
    virtual void Translate(float x, float y, float z);
    virtual void Scale(float x, float y, float z);
    virtual void Scale(const rmt::Vector& v);
    virtual void Scale(float s);
    virtual rmt::Matrix* Top();
    virtual void Transform(const rmt::Vector& in, rmt::Vector* out);

    pddiRenderContext* m_context; // 0x4
    int m_type;                   // 0x8 (only Load passes it on)
};

#endif
