// UNIT-NOTE: TU gcDevice.cpp = .text 0x801963DC-0x801967E0 (pddiCreate, weak
// pddiDevice::~pddiDevice 0x80196410, gcDevice members, __sinit 0x80196764), .ctors 0x801FC58C,
// .data 0x80259A34-0x80259B50 (RTTI names incl. gcContext's for the dynamic_cast, gcDevice and
// pddiDevice vtables), .bss 0x8029BD20-0x8029BD40 (the static device's destructor-chain node 0xC
// and the device itself 0x14).
#include "pddi/gc/gcDevice.h"
#include "pddi/gc/gcDisplay.h"
#include "pddi/pddiRenderContext.h"
#include "pddi/pddiTexture.h"
#include "pddi/gc/gcContext.h"
#include "pddi/gc/gcPrimBuffer.h"

// @rename 0x801A1D94 __ct__10pddiObjectFv
// @rename 0x801A1DB4 __dt__10pddiObjectFv
// @rename 0x80196410 __dt__10pddiDeviceFv
// (reference name only: called from here, defined in another TU)
// @rename 0x801967E0 __ct__9gcDisplayFv

#include "pddi/gc/gcTexture.h"
#include "pddi/pddiBaseShader.h"
// TODO(header): the shader types' registration functions (SimpleShader, ShadowShader, ... TUs)
extern "C" void fn_8019BA90();
extern "C" void fn_8019CA40();
extern "C" void fn_8019CFE8();
extern "C" void fn_8019E074();
// end TODO(header)

static gcDevice s_device;

inline gcDevice::gcDevice() {
    fn_8019BA90();
    fn_8019CA40();
    fn_8019CFE8();
    fn_8019E074();
}

// 0x801963DC
int pddiCreate(int versionMajor, int versionMinor, pddiDevice** device) {
    if (versionMajor != 14 || versionMinor != 5) {
        *device = 0;
        return 100;
    }
    *device = &s_device;
    return 1;
}

// 0x80196474
gcDevice::~gcDevice() {}

// 0x801964E8
void gcDevice::GetVersionInfo(pddiVersionInfo* info) {
    info->major = 14;
    info->minor = 5;
    info->m_unk8 = 1;
    info->m_unkC = 9;
}

// 0x8019650C
pddiDisplay* gcDevice::NewDisplay(int id) {
    gcDisplay* display = new gcDisplay;
    if (display->GetLastError() != 1) {
        delete display;
        return 0;
    }
    return display;
}

// 0x80196590
pddiRenderContext* gcDevice::NewRenderContext(pddiDisplay* display) {
    gcContext* context = new gcContext(this, display);
    if (context->GetLastError() != 1) {
        delete context;
        return 0;
    }
    return context;
}

// 0x80196634
pddiTexture* gcDevice::NewTexture(pddiRenderContext* context) {
    gcTexture* texture = new gcTexture((gcContext*)context);
    if (texture->GetLastError() != 1) {
        delete texture;
        return 0;
    }
    return texture;
}

// 0x801966C8
pddiShader* gcDevice::NewShader(pddiRenderContext* context, const char* type, const char* param) {
    return fn_801A1834(context, type, 0);
}

// 0x801966F4
pddiPrimBuffer* gcDevice::NewPrimBuffer(pddiRenderContext* context) {
    gcContext* gc = dynamic_cast<gcContext*>(context);
    return new gcPrimBuffer(gc);
}

// 0x8019675C
void gcDevice::AddShaderDefinition(const char* name, const char* source) {}

// 0x80196760
void gcDevice::Release() {}

// 0x80196764
// (__sinit_gcDevice_cpp: constructs s_device)
