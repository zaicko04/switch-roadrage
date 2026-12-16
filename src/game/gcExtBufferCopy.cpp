// UNIT-NOTE: TU = the GameCube buffer-copy extension (pddi gc "extbuffercopy"): .text
// 0x8019AFB4-0x8019B7D4 = the gcExtBufferCopy ctor, the weak ~pddiExtBufferCopy and
// ~gcExtBufferCopy, and the six extension slots. .data 0x8025A3FC-0x8025A4A0 (RTTI names, type
// infos, gcExtBufferCopy + pddiExtBufferCopy vtables), .sdata 0x802A6F40-0x802A6F50
// (__RTTI__17pddiExtBufferCopy, __RTTI__15gcExtBufferCopy). No .bss/.ctors. GameCube-only
// backend (DECOMP.md).
#include "pddi/gc/gcExtBufferCopy.h"
#include "pddi/gc/gcContext.h"
#include "pddi/pddiDevice.h"
#include "pddi/pddiDisplay.h"
#include "pddi/gc/gcTexture.h"
#include "sdk/gx.h"


// @rename 0x801A1D94 __ct__10pddiObjectFv
// @rename 0x801A1DB4 __dt__10pddiObjectFv
// @rename 0x8019B01C __dt__17pddiExtBufferCopyFv
// @rename 0x8019B080 __dt__15gcExtBufferCopyFv

// 0x8019AFB4
gcExtBufferCopy::gcExtBufferCopy(gcContext* context, pddiDevice* device) {
    m_context = context;
    m_device = device;
}

// 0x8019B0F4
pddiTexture* gcExtBufferCopy::CreateTexture(int width, int height, int bpp) {
    pddiTexture* texture = m_device->NewTexture(m_context);
    if (texture == 0) {
        return 0;
    }
    bool ok = texture->Create(width, height, bpp, 0, 0, 10, 0);
    ((gcTexture*)texture)->SetConvert(false);
    if (!ok) {
        texture->Release();
        return 0;
    }
    texture->Lock(0, 0);
    texture->Unlock(0);
    return texture;
}

// 0x8019B204
pddiTexture* gcExtBufferCopy::CreateAlphaTexture(int width, int height, int bpp, bool alpha) {
    pddiTexture* texture = m_device->NewTexture(m_context);
    if (texture == 0) {
        return 0;
    }
    int alphaDepth = 0;
    if (alpha) {
        if (bpp == 32) {
            alphaDepth = 8;
        } else {
            alphaDepth = 1;
        }
    }
    bool ok = texture->Create(width, height, bpp, alphaDepth, 0, 0, 0);
    ((gcTexture*)texture)->SetConvert(false);
    if (!ok) {
        texture->Release();
        return 0;
    }
    texture->Lock(0, 0);
    texture->Unlock(0);
    return texture;
}

// 0x8019B31C
pddiTexture* gcExtBufferCopy::CreateDepthTexture(int width, int height, int bpp) {
    pddiTexture* texture = m_device->NewTexture(m_context);
    if (texture == 0) {
        return 0;
    }
    bool ok = texture->Create(width, height, bpp, bpp, 0, 2, 0);
    ((gcTexture*)texture)->SetConvert(false);
    if (!ok) {
        texture->Release();
        return 0;
    }
    texture->Lock(0, 0);
    texture->Unlock(0);
    return texture;
}

// 0x8019B42C
bool gcExtBufferCopy::CopyBuffer(pddiTexture* texture, bool clear) {
    gcTexture* gcTex = dynamic_cast<gcTexture*>(texture);
    if (gcTex == 0) {
        return false;
    }
    u16 width = gcTex->GetWidth();
    u16 height = gcTex->GetHeight();
    pddiLockInfo* lock = gcTex->Lock(0, 0);
    fn_800E853C(0, 0, width, height);
    switch (gcTex->GetDepth()) {
    case 24:
        fn_800E8640(width, height, 0x16, 0);
        break;
    case 16:
        fn_800E8640(width, height, 0x13, 0);
        break;
    case 8:
        fn_800E8640(width, height, 0x11, 0);
        break;
    }
    fn_800E8D48(lock->bits, clear);
    fn_800E7D90();
    fn_800EA174();
    gcTex->Unlock(0);
    return true;
}

// 0x8019B58C
bool gcExtBufferCopy::CopyBufferNative(pddiTexture* texture, bool clear) {
    gcTexture* gcTex = dynamic_cast<gcTexture*>(texture);
    if (gcTex == 0) {
        return false;
    }
    u16 width = gcTex->GetWidth();
    u16 height = gcTex->GetHeight();
    pddiLockInfo* lock = gcTex->Lock(0, 0);
    fn_800E853C(0, 0, width, height);
    fn_800E8640(width, height, gcTex->GetGXFormat(), 0);
    fn_800E8D48(lock->bits, clear);
    fn_800E7D90();
    fn_800EA174();
    gcTex->Unlock(0);
    return true;
}

// 0x8019B68C
bool gcExtBufferCopy::CopyDepth(pddiTexture* texture, bool clear, int bits, int usedBits) {
    if (bits > 8) {
        return false;
    }
    if (usedBits > bits) {
        return false;
    }
    if (usedBits == 0) {
        return false;
    }
    gcTexture* gcTex = dynamic_cast<gcTexture*>(texture);
    if (gcTex == 0) {
        return false;
    }
    u16 width = gcTex->GetWidth();
    u16 height = gcTex->GetHeight();
    pddiLockInfo* lock = gcTex->Lock(0, 0);
    int format = 0x27;
    if (bits == 8 && usedBits == 4) {
        format = 2;
    }
    fn_800E853C(0, 0, width, height);
    fn_800E8640(width, height, format, 0);
    fn_800E8D48(lock->bits, clear);
    fn_800E7D90();
    fn_800EA174();
    gcTex->Unlock(0);
    return true;
}
