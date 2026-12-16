// UNIT-NOTE: TU = the GameCube error shader (gcErrorShader): .text 0x8019DFD8-0x8019E218 = the
// ctor, register/create functions, the class's slots and the weak pddiBaseShader parameter
// getters 0x8019E1F8-0x8019E218. .data 0x8025AE38-0x8025AF40 (RTTI, vtable), .sdata "error" x2
// (0x802A6FE0/0x802A6FE8), .sdata2 0x802ABCB0. No .bss/.ctors. pddiRenderState::Apply at
// 0x8019E218 starts the next TU (game/pddiRenderState.cpp). GameCube-only backend (DECOMP.md).
#include "pddi/pddiBaseShader.h"
#include "pddi/gc/gcContext.h"
#include "pddi/gc/gcShader.h"
#include "sdk/gx.h"

// @rename 0x801A1D94 __ct__10pddiObjectFv
// @rename 0x801A1DB4 __dt__10pddiObjectFv

// Draws everything in flat magenta.
class gcErrorShader : public pddiBaseShader {
public:
    gcErrorShader(gcContext* context) { m_context = context; }
    virtual ~gcErrorShader();
    virtual const char* GetType();
    virtual int GetPasses();
    virtual void SetPass(int pass);
    void Setup();

    gcContext* m_context; // 0x10
};

// 0x8019DFD8
gcErrorShader::~gcErrorShader() {}

static pddiBaseShader* CreateErrorShader(pddiRenderContext* context, const char* name,
                                         const char* aux);

// 0x8019E074
extern "C" void fn_8019E074() {
    fn_801A17BC("error", CreateErrorShader, 0);
}

// 0x8019E0A4
static pddiBaseShader* CreateErrorShader(pddiRenderContext* context, const char* name,
                                         const char* aux) {
    return new gcErrorShader((gcContext*)context);
}

// 0x8019E128
const char* gcErrorShader::GetType() {
    return "error";
}

// 0x8019E130
int gcErrorShader::GetPasses() {
    return 1;
}

// 0x8019E138
void gcErrorShader::SetPass(int pass) {
    Setup();
}

// NONMATCHING: GC backend, regalloc/scheduling only (the colour argument copy sits at sp+0xC
// instead of sp+0x10)
// 0x8019E158
void gcErrorShader::Setup() {
    GXColor colour = {0xFF, 0x80, 0xFF, 0x00};
    fn_800EAE68(0, colour);
    fn_800EB35C(1);
    fn_800EABE4(0, 15, 15, 15, 0);
    fn_800EAC64(0, 7, 7, 7, 7);
    fn_800EACE8(0, 0, 0, 0, 1, 0);
    fn_800EADA8(0, 0, 0, 0, 1, 0);
}

// @rename 0x8019E1F8 GetTextureParams__14pddiBaseShaderFv
// @rename 0x8019E200 GetIntParams__14pddiBaseShaderFv
// @rename 0x8019E208 GetFloatParams__14pddiBaseShaderFv
// @rename 0x8019E210 GetColourParams__14pddiBaseShaderFv
