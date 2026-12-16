#include "gx_state.h"

static DkBlendFactor factor(unsigned n, bool dst) {
    static const DkBlendFactor factors[] = {
        DkBlendFactor_Zero, DkBlendFactor_One, DkBlendFactor_DstColor,
        DkBlendFactor_InvDstColor, DkBlendFactor_SrcAlpha, DkBlendFactor_InvSrcAlpha,
        DkBlendFactor_DstAlpha, DkBlendFactor_InvDstAlpha
    };
    if (dst && n == 2) return DkBlendFactor_SrcColor;
    if (dst && n == 3) return DkBlendFactor_InvSrcColor;
    return factors[n];
}

// Only output merger state. Alpha testing belongs to the TEV fragment shader.
NxResult nx_output(const GfxState *s, NxOutput *o) {
    if (!s || !o || s->blendType > 3 || s->zFunc > 7 ||
        (s->blendType == 1 && (s->blendSrc > 7 || s->blendDst > 7))) return NX_INVALID;
    if (s->blendType == 2) return NX_LOGIC_UNSUPPORTED;
    if (s->stencilFunc > 7 || s->stencilPass > 3 || s->stencilZFail > 3) return NX_INVALID;
    static const DkStencilOp ops[] = {DkStencilOp_Keep, DkStencilOp_Replace, DkStencilOp_Incr, DkStencilOp_Decr};
    dkColorStateDefaults(&o->color);
    dkColorWriteStateDefaults(&o->write);
    dkBlendStateDefaults(&o->blend);
    dkDepthStencilStateDefaults(&o->depth);
    dkColorWriteStateSetMask(&o->write, 0, (s->colourWrite ? DkColorMask_RGB : 0) |
                                           (s->alphaWrite ? DkColorMask_A : 0));
    o->ref = s->stencilRef;
    o->depth.stencilTestEnable = s->stencilFunc != 7 || s->stencilPass || s->stencilZFail;
    o->depth.stencilFrontPassOp = o->depth.stencilBackPassOp = ops[s->stencilPass];
    o->depth.stencilFrontDepthFailOp = o->depth.stencilBackDepthFailOp = ops[s->stencilZFail];
    o->depth.stencilFrontCompareOp = o->depth.stencilBackCompareOp = DkCompareOp_Never + s->stencilFunc;
    o->depth.depthTestEnable = !!s->zEnable;
    o->depth.depthWriteEnable = s->zEnable && s->zWrite;
    o->depth.depthCompareOp = DkCompareOp_Never + s->zFunc;
    o->color.blendEnableMask = s->blendType != 0;
    if (s->blendType == 3) {
        o->blend.colorBlendOp = o->blend.alphaBlendOp = DkBlendOp_RevSub;
        o->blend.srcColorBlendFactor = o->blend.dstColorBlendFactor = DkBlendFactor_One;
        o->blend.srcAlphaBlendFactor = o->blend.dstAlphaBlendFactor = DkBlendFactor_One;
    } else if (s->blendType == 1) {
        o->blend.srcColorBlendFactor = o->blend.srcAlphaBlendFactor = factor(s->blendSrc, false);
        o->blend.dstColorBlendFactor = o->blend.dstAlphaBlendFactor = factor(s->blendDst, true);
    }
    return NX_OK;
}

void nx_bind_output(DkCmdBuf cmd, const NxOutput *o) {
    dkCmdBufBindColorState(cmd, &o->color);
    dkCmdBufBindColorWriteState(cmd, &o->write);
    dkCmdBufBindBlendState(cmd, 0, &o->blend);
    dkCmdBufBindDepthStencilState(cmd, &o->depth);
    if (o->depth.stencilTestEnable)
        dkCmdBufSetStencil(cmd, DkFace_FrontAndBack, 255, o->ref, 255);
}
