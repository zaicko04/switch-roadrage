#pragma once
#include <deko3d.h>
#include "port/gfx.h"

typedef struct {
    DkColorState color;
    DkColorWriteState write;
    DkBlendState blend;
    DkDepthStencilState depth;
    uint8_t ref;
} NxOutput;

typedef enum { NX_OK, NX_INVALID, NX_LOGIC_UNSUPPORTED } NxResult;
NxResult nx_output(const GfxState *s, NxOutput *o);
void nx_bind_output(DkCmdBuf cmd, const NxOutput *o);
