// UNIT-NOTE: pddi base shader TU (pddi/base/baseshader.cpp): .text 0x801A0E9C-0x801A18F4 (pddi math
// helpers, the pddiBaseShader parameter setters, the shader factory registry). .data
// 0x8025B568-0x8025BAC0 (registry 0x480, class names, base lists, __vt__14pddiBaseShader),
// .sdata2 0x802ABCE8-0x802ABD08, .sbss 0x802A9A00 (registry count). No .bss / .ctors.
#if defined(PORT) && (defined(__ARM_NEON) || defined(__ARM_NEON__))
#include <arm_neon.h>
#endif
#include "pddi/gc/gcShader.h"
#include "pddi/pddiRenderContext.h"
#include "pddi/pddiDevice.h"
#include "pddi/pddiPrimStream.h"
#include "radmath/matrix.hpp"

extern "C" char* strcpy(char* dst, const char* src);
extern "C" int strcmp(const char* a, const char* b);

// TODO(header): MSL math.h sqrtf body
extern "C" {
inline float sqrtf(float x) {
    static const double _half = .5;
    static const double _three = 3.0;
    volatile float y;
    if (x > 0.0f) {
        double guess = __frsqrte((double)x);
        guess = _half * guess * (_three - guess * guess * x);
        guess = _half * guess * (_three - guess * guess * x);
        guess = _half * guess * (_three - guess * guess * x);
        y = (float)(x * guess);
        return y;
    }
    return x;
}
}
// end TODO(header)

// ---------------------------------------------------------------------------------------------
// pddi math helpers (affine matrices: column 3 is taken as 0, 0, 0, 1 for a).

// 0x801A0E9C
// out = a * b (pddiBaseContext's matrix stack)
extern "C" void fn_801A0E9C(const rmt::Matrix* a, const rmt::Matrix* b, rmt::Matrix* out) {
#if defined(PORT) && (defined(__ARM_NEON) || defined(__ARM_NEON__))
    // NEON (the port, ~600 calls a frame): the same products and sums in the same order (ARMv7
    // NEON multiply-accumulate rounds the product, as the scalar code does). Not when out aliases
    // an input: the scalar code then reads values it already wrote.
    if (out != a && out != b) {
        float32x4_t b0 = vld1q_f32(b->m[0]), b1 = vld1q_f32(b->m[1]), b2 = vld1q_f32(b->m[2]), b3 = vld1q_f32(b->m[3]);
        for (int i = 0; i < 4; i++) {
            float32x4_t r = vmulq_n_f32(b0, a->m[i][0]);
            r = vmlaq_n_f32(r, b1, a->m[i][1]);
            r = vmlaq_n_f32(r, b2, a->m[i][2]);
            if (i == 3) {
                r = vaddq_f32(r, b3);
            }
            vst1q_f32(out->m[i], r);
        }
        return;
    }
#endif
    out->m[0][0] = a->m[0][0] * b->m[0][0] + a->m[0][1] * b->m[1][0] + a->m[0][2] * b->m[2][0];
    out->m[0][1] = a->m[0][0] * b->m[0][1] + a->m[0][1] * b->m[1][1] + a->m[0][2] * b->m[2][1];
    out->m[0][2] = a->m[0][0] * b->m[0][2] + a->m[0][1] * b->m[1][2] + a->m[0][2] * b->m[2][2];
    out->m[0][3] = a->m[0][0] * b->m[0][3] + a->m[0][1] * b->m[1][3] + a->m[0][2] * b->m[2][3];
    out->m[1][0] = a->m[1][0] * b->m[0][0] + a->m[1][1] * b->m[1][0] + a->m[1][2] * b->m[2][0];
    out->m[1][1] = a->m[1][0] * b->m[0][1] + a->m[1][1] * b->m[1][1] + a->m[1][2] * b->m[2][1];
    out->m[1][2] = a->m[1][0] * b->m[0][2] + a->m[1][1] * b->m[1][2] + a->m[1][2] * b->m[2][2];
    out->m[1][3] = a->m[1][0] * b->m[0][3] + a->m[1][1] * b->m[1][3] + a->m[1][2] * b->m[2][3];
    out->m[2][0] = a->m[2][0] * b->m[0][0] + a->m[2][1] * b->m[1][0] + a->m[2][2] * b->m[2][0];
    out->m[2][1] = a->m[2][0] * b->m[0][1] + a->m[2][1] * b->m[1][1] + a->m[2][2] * b->m[2][1];
    out->m[2][2] = a->m[2][0] * b->m[0][2] + a->m[2][1] * b->m[1][2] + a->m[2][2] * b->m[2][2];
    out->m[2][3] = a->m[2][0] * b->m[0][3] + a->m[2][1] * b->m[1][3] + a->m[2][2] * b->m[2][3];
    out->m[3][0] = a->m[3][0] * b->m[0][0] + a->m[3][1] * b->m[1][0] + a->m[3][2] * b->m[2][0] + b->m[3][0];
    out->m[3][1] = a->m[3][0] * b->m[0][1] + a->m[3][1] * b->m[1][1] + a->m[3][2] * b->m[2][1] + b->m[3][1];
    out->m[3][2] = a->m[3][0] * b->m[0][2] + a->m[3][1] * b->m[1][2] + a->m[3][2] * b->m[2][2] + b->m[3][2];
    out->m[3][3] = a->m[3][0] * b->m[0][3] + a->m[3][1] * b->m[1][3] + a->m[3][2] * b->m[2][3] + b->m[3][3];
}

// 0x801A11C0
// out = v * m (rotate + translate)
extern "C" void fn_801A11C0(const rmt::Vector* v, const rmt::Matrix* m, rmt::Vector* out) {
    out->x = v->x * m->m[0][0] + v->y * m->m[1][0] + v->z * m->m[2][0] + m->m[3][0];
    out->y = v->x * m->m[0][1] + v->y * m->m[1][1] + v->z * m->m[2][1] + m->m[3][1];
    out->z = v->x * m->m[0][2] + v->y * m->m[1][2] + v->z * m->m[2][2] + m->m[3][2];
}

// 0x801A126C
// out = v * m (rotate only)
extern "C" void fn_801A126C(const rmt::Vector* v, const rmt::Matrix* m, rmt::Vector* out) {
    out->x = v->x * m->m[0][0] + v->y * m->m[1][0] + v->z * m->m[2][0];
    out->y = v->x * m->m[0][1] + v->y * m->m[1][1] + v->z * m->m[2][1];
    out->z = v->x * m->m[0][2] + v->y * m->m[1][2] + v->z * m->m[2][2];
}

// 0x801A1300
static inline float pddiAbs(float x) {
    *(unsigned int*)&x &= 0x7FFFFFFF;
    return x;
}
extern "C" void fn_801A1300(rmt::Vector* v) {
    float length = sqrtf(v->x * v->x + v->y * v->y + v->z * v->z);
    if (pddiAbs(length) > 0.000001f) {
        float scale = 1.0f / length;
        v->x *= scale;
        v->y *= scale;
        v->z *= scale;
    }
}

// ---------------------------------------------------------------------------------------------
// pddiBaseShader generic parameter setters

// 0x801A13DC
int pddiBaseShader::SetTexture(unsigned int param, pddiTexture* texture) {
    pddiShaderTexParam* p = GetTextureParams();
    if (p) {
        for (; p->id != 0; p++) {
            if (p->id == param) {
                (this->*(p->func))(texture);
                m_id = lbl_802A99F8++;
                return 1;
            }
        }
    }
    return 0;
}

// 0x801A1480
int pddiBaseShader::SetInt(unsigned int param, int value) {
    pddiShaderIntParam* p = GetIntParams();
    if (p) {
        for (; p->id != 0; p++) {
            if (p->id == param) {
                (this->*(p->func))(value);
                m_id = lbl_802A99F8++;
                return 1;
            }
        }
    }
    return 0;
}

// 0x801A1524
int pddiBaseShader::SetFloat(unsigned int param, float value) {
    pddiShaderFloatParam* p = GetFloatParams();
    if (p) {
        for (; p->id != 0; p++) {
            if (p->id == param) {
                (this->*(p->func))(value);
                m_id = lbl_802A99F8++;
                return 1;
            }
        }
    }
    return 0;
}

// 0x801A15C8
int pddiBaseShader::SetColour(unsigned int param, pddiColour colour) {
    pddiShaderColourParam* p = GetColourParams();
    if (p) {
        for (; p->id != 0; p++) {
            if (p->id == param) {
                (this->*(p->func))(colour);
                m_id = lbl_802A99F8++;
                return 1;
            }
        }
    }
    return 0;
}

// 0x801A1674
int pddiBaseShader::SetVector(unsigned int param, const rmt::Vector& v) {
    pddiShaderVectorParam* p = (pddiShaderVectorParam*)GetVectorParams();
    if (p) {
        for (; p->id != 0; p++) {
            if (p->id == param) {
                (this->*(p->func))(v);
                m_id = lbl_802A99F8++;
                return 1;
            }
        }
    }
    return 0;
}

// 0x801A1718
int pddiBaseShader::SetMatrix(unsigned int param, const rmt::Matrix& m) {
    pddiShaderMatrixParam* p = (pddiShaderMatrixParam*)GetMatrixParams();
    if (p) {
        for (; p->id != 0; p++) {
            if (p->id == param) {
                (this->*(p->func))(m);
                m_id = lbl_802A99F8++;
                return 1;
            }
        }
    }
    return 0;
}

// ---------------------------------------------------------------------------------------------
// The shader factory registry (gcDevice::NewShader looks shaders up by type name).

struct pddiShaderFactory {
    char name[64];             // 0x0
    pddiShaderCreateFn create; // 0x40
    const char* aux;           // 0x44
};

static pddiShaderFactory s_shaderFactories[16] = {0}; // .data 0x8025B568
static int s_numShaderFactories;                    // .sbss 0x802A9A00

// 0x801A17BC
extern "C" void fn_801A17BC(const char* name, pddiShaderCreateFn create, const char* aux) {
    strcpy(s_shaderFactories[s_numShaderFactories].name, name);
    s_shaderFactories[s_numShaderFactories].create = create;
    s_shaderFactories[s_numShaderFactories].aux = aux;
    s_numShaderFactories++;
}

// 0x801A1834
// Unknown types get the first registered shader.
extern "C" pddiShader* fn_801A1834(pddiRenderContext* context, const char* name, const char* aux) {
    for (int i = 0; i < s_numShaderFactories; i++) {
        if (strcmp(name, s_shaderFactories[i].name) == 0) {
            return s_shaderFactories[i].create(context, name,
                                               s_shaderFactories[i].aux ? s_shaderFactories[i].aux : aux);
        }
    }
    return s_shaderFactories[0].create(context, name, aux);
}
