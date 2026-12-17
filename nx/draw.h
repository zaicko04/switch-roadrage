#pragma once
#include "gx_state.h"
typedef struct {float q[32][4];} NxParams;
const char *nx_params(const GfxState *s,NxParams *p);
// R10: GX lighting of COLOR0 (chans[0]) and ALPHA0 (chans[2]), vertex stage, uniform binding 1.
// c = 0 COLOR0, 1 ALPHA0:
//   l[0+c] config (enable, ambSrc, matSrc, attnFn)   l[2+2c], l[3+2c] light mask (lights 0-3, 4-7)
//   l[6+c] ambient register colour                   l[8+c]  material register colour
//   l[10+5i .. 14+5i] light i: pos, dir, a, k, colour (view space, as GfxLight)
enum { NX_LIGHT_VEC4 = 50 };
typedef struct {float l[NX_LIGHT_VEC4][4];} NxLights;
void nx_lights(const GfxState *s,NxLights *L);
void nx_record_init(DkDevice dev,unsigned width,unsigned height);
void nx_record_start(DkCmdBuf cmd,unsigned bank);
void nx_record_release(void);
void nx_record_set_queue(DkQueue q); // R14: GPU copies of tiled textures
// R19: the frame's programs: vs + the TEV interpreter (bound at frame start) and the specialised
// TEV programs of tev_variants.h (count 0: the interpreter for every draw).
void nx_record_programs(const DkShader *vs,const DkShader *interpreter,const DkShader *const *special,int count);
