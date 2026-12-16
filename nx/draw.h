#pragma once
#include "gx_state.h"
typedef struct {float q[32][4];} NxParams;
const char *nx_params(const GfxState *s,NxParams *p);
void nx_record_init(DkDevice dev,unsigned width,unsigned height);
void nx_record_start(DkCmdBuf cmd,unsigned bank);
void nx_record_release(void);
