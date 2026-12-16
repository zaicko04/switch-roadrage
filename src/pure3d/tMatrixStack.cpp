// UNIT-NOTE: the matrix stack TU: .text 0x801537EC-0x801545B4 (tBasicMatrixStack 0x801537EC-
// 0x80153F28, tPddiMatrixStack 0x80153F28-0x801545B0, then the empty __sinit 0x801545B0, .ctors
// 0x801FC558); .data 0x8024F760-0x8024F8A0 ("tPddiMatrixStack", "tMatrixStack", RTTI records,
// vtables 0x8024F790 tPddiMatrixStack, 0x8024F800 tBasicMatrixStack, then 0x50 zero bytes = the
// stripped duplicate of the weak tMatrixStack vtable); .bss 0x8029B948-0x8029B9E0 (the four
// scratch statics below; the __sinit "constructs" them with their empty inline ctors).
#include "pure3d/tMatrixStack.h"

// TODO(header): pddiRenderContext (only the matrix slots)
#ifndef PDDI_RENDERCONTEXT_MATRIX_TODO
#define PDDI_RENDERCONTEXT_MATRIX_TODO
class pddiRenderContext {
public:
    virtual void vf08();
    virtual void vf0C();
    virtual void vf10();
    virtual void vf14();
#ifdef PORT
    virtual void port_dtor_slot_vf14(); // GCC's second destructor slot
#endif
    virtual void vf18();
    virtual void vf1C();
    virtual void vf20();
    virtual void vf24();
    virtual void vf28();
    virtual void vf2C();
    virtual void vf30();
    virtual void vf34();
    virtual void vf38();
    virtual void IdentityMatrix(int type);                       // 0x3C
    virtual void LoadMatrix(int type, const rmt::Matrix& m);     // 0x40
    virtual void PushMatrix(int type);                           // 0x44
    virtual void PopMatrix(int type);                            // 0x48
    virtual void MultMatrix(int type, const rmt::Matrix& m);     // 0x4C
    virtual rmt::Matrix* GetMatrix(int type);                    // 0x50
};
#endif
// end TODO(header)

// radmath (out of line, another TU)
// @rename 0x801A23BC FillRotateYZX__Q23rmt6MatrixFfff

static rmt::Matrix sBasicMatrix;
static rmt::Vector sBasicVector;
static rmt::Matrix sPddiMatrix;
static rmt::Vector sPddiVector;

// 0x801537EC
tBasicMatrixStack::~tBasicMatrixStack() {
    delete[] m_stack;
}

// 0x80153864
void tBasicMatrixStack::Load(const rmt::Matrix& m) {
    m_stack[m_top] = m;
}

// 0x801538F8
void tBasicMatrixStack::LoadIdentity() {
    m_stack[m_top].Identity();
}

// 0x80153928
void tBasicMatrixStack::Push() {
    m_top++;
    m_stack[m_top] = m_stack[m_top - 1];
}

// 0x801539C8
void tBasicMatrixStack::Pop() {
    m_top--;
}

// 0x801539D8
void tBasicMatrixStack::Multiply(const rmt::Matrix& m) {
    sBasicMatrix.Mult(m, m_stack[m_top]);
    m_stack[m_top] = sBasicMatrix;
}

// 0x80153AB8
void tBasicMatrixStack::RotateX(float angle) {
    sBasicMatrix.Identity();
    sBasicMatrix.FillRotateX(angle);
    Multiply(sBasicMatrix);
}

// 0x80153B28
void tBasicMatrixStack::RotateY(float angle) {
    sBasicMatrix.Identity();
    sBasicMatrix.FillRotateY(angle);
    Multiply(sBasicMatrix);
}

// 0x80153B98
void tBasicMatrixStack::RotateZ(float angle) {
    sBasicMatrix.Identity();
    sBasicMatrix.FillRotateZ(angle);
    Multiply(sBasicMatrix);
}

// 0x80153C08
void tBasicMatrixStack::RotateXYZ(float x, float y, float z) {
    sBasicMatrix.Identity();
    sBasicMatrix.FillRotateXYZ(x, y, z);
    Multiply(sBasicMatrix);
}

// 0x80153C98
void tBasicMatrixStack::RotateXYZ2(float x, float y, float z) {
    sBasicMatrix.Identity();
    sBasicMatrix.FillRotateYZX(x, y, z);
    Multiply(sBasicMatrix);
}

// 0x80153D28
void tBasicMatrixStack::Translate(const rmt::Vector& v) {
    m_stack[m_top].Transform(v, &sBasicVector);
    rmt::Vector& row = m_stack[m_top].Row(3);
    row.x = sBasicVector.x;
    row.y = sBasicVector.y;
    row.z = sBasicVector.z;
}

// 0x80153DA4
void tBasicMatrixStack::Translate(float x, float y, float z) {
    sBasicVector.x = x;
    sBasicVector.y = y;
    sBasicVector.z = z;
    Translate(sBasicVector);
}

// 0x80153DE8
void tBasicMatrixStack::Scale(float x, float y, float z) {
    sBasicMatrix.Identity();
    sBasicMatrix.FillScale(x, y, z);
    Multiply(sBasicMatrix);
}

// 0x80153E78
void tBasicMatrixStack::Scale(const rmt::Vector& v) {
    Scale(v.x, v.y, v.z);
}

// 0x80153EB0
void tBasicMatrixStack::Scale(float s) {
    Scale(s, s, s);
}

// 0x80153EE4
rmt::Matrix* tBasicMatrixStack::Top() {
    return &m_stack[m_top];
}

// 0x80153EF8
void tBasicMatrixStack::Transform(const rmt::Vector& in, rmt::Vector* out) {
    m_stack[m_top].Transform(in, out);
}

// 0x80153F28
tPddiMatrixStack::tPddiMatrixStack(pddiRenderContext* context, int type) {
    m_context = context;
    m_type = type;
    LoadIdentity();
}

// 0x80153F8C
tPddiMatrixStack::~tPddiMatrixStack() {}

// 0x80153FE8
void tPddiMatrixStack::Load(const rmt::Matrix& m) {
    m_context->LoadMatrix(m_type, m);
}

// 0x80154024
void tPddiMatrixStack::LoadIdentity() {
    m_context->IdentityMatrix(0);
}

// 0x80154058
void tPddiMatrixStack::Push() {
    m_context->PushMatrix(0);
}

// 0x8015408C
void tPddiMatrixStack::Pop() {
    m_context->PopMatrix(0);
}

// 0x801540C0
void tPddiMatrixStack::Multiply(const rmt::Matrix& m) {
    m_context->MultMatrix(0, m);
}

// 0x801540F8
void tPddiMatrixStack::RotateX(float angle) {
    sPddiMatrix.Identity();
    sPddiMatrix.FillRotateX(angle);
    Multiply(sPddiMatrix);
}

// 0x80154168
void tPddiMatrixStack::RotateY(float angle) {
    sPddiMatrix.Identity();
    sPddiMatrix.FillRotateY(angle);
    Multiply(sPddiMatrix);
}

// 0x801541D8
void tPddiMatrixStack::RotateZ(float angle) {
    sPddiMatrix.Identity();
    sPddiMatrix.FillRotateZ(angle);
    Multiply(sPddiMatrix);
}

// 0x80154248
void tPddiMatrixStack::RotateXYZ(float x, float y, float z) {
    sPddiMatrix.Identity();
    sPddiMatrix.FillRotateXYZ(x, y, z);
    Multiply(sPddiMatrix);
}

// 0x801542D8
void tPddiMatrixStack::RotateXYZ2(float x, float y, float z) {
    sPddiMatrix.Identity();
    sPddiMatrix.FillRotateYZX(x, y, z);
    Multiply(sPddiMatrix);
}

// 0x80154368
void tPddiMatrixStack::Translate(const rmt::Vector& v) {
    sPddiMatrix.Identity();
    sPddiMatrix.Row(3).x = v.x;
    sPddiMatrix.Row(3).y = v.y;
    sPddiMatrix.Row(3).z = v.z;
    Multiply(sPddiMatrix);
}

// 0x801543E4
void tPddiMatrixStack::Translate(float x, float y, float z) {
    sPddiVector.x = x;
    sPddiVector.y = y;
    sPddiVector.z = z;
    Translate(sPddiVector);
}

// 0x80154428
void tPddiMatrixStack::Scale(float x, float y, float z) {
    sPddiMatrix.Identity();
    sPddiMatrix.FillScale(x, y, z);
    Multiply(sPddiMatrix);
}

// 0x801544B8
void tPddiMatrixStack::Scale(const rmt::Vector& v) {
    Scale(v.x, v.y, v.z);
}

// 0x801544F0
void tPddiMatrixStack::Scale(float s) {
    Scale(s, s, s);
}

// 0x80154524
rmt::Matrix* tPddiMatrixStack::Top() {
    return m_context->GetMatrix(0);
}

// 0x80154558
void tPddiMatrixStack::Transform(const rmt::Vector& in, rmt::Vector* out) {
    m_context->GetMatrix(0)->Transform(in, out);
}

// 0x801545B0 is the empty __sinit_tMatrixStack_cpp.
// @rename 0x801545B0 __sinit_tMatrixStack_cpp
