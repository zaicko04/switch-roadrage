#ifndef PDDI_PDDIDEVICE_H
#define PDDI_PDDIDEVICE_H

// pddiDevice (tContext +0xE8): the pddi object factory. vtable 0x80259B18; its implicit (weak)
// destructor is emitted in the gcDevice TU (0x80196410). The GameCube device is gcDevice
// (pddi/gc/gcDevice.h), a static object handed out by pddiCreate.
#include "pddi/pddiTypes.h"

// Filled by pddiDevice::GetVersionInfo (name guessed); gcDevice reports { 14, 5, 1, 9 } (14.5 is the version
// pddiCreate accepts).
struct pddiVersionInfo {
    int major;   // 0x0
    int minor;   // 0x4
    int m_unk8;  // 0x8
    int m_unkC;  // 0xC
};

class pddiDevice : public pddiObject {
public:
    virtual void GetVersionInfo(pddiVersionInfo* info) PDDI_PURE;                 // 0x18
    virtual pddiDisplay* NewDisplay(int id) PDDI_PURE;                            // 0x1C
    virtual pddiRenderContext* NewRenderContext(pddiDisplay* display) PDDI_PURE;  // 0x20
    virtual pddiTexture* NewTexture(pddiRenderContext* context) PDDI_PURE;        // 0x24
    virtual pddiPrimBuffer* NewPrimBuffer(pddiRenderContext* context) PDDI_PURE;  // 0x28 (uninitialised)
    virtual pddiShader* NewShader(pddiRenderContext* context, const char* type,
                                  const char* param) PDDI_PURE;                   // 0x2C
    virtual void AddShaderDefinition(const char* name, const char* source) PDDI_PURE; // 0x30
};

// pddiCreate (0x801963DC, the gcDevice TU): checks the requested version (14.5) and returns the
// static gcDevice. Returns 1 on success (the pddi "ok" error code, see pddiObject::GetLastError),
// 100 on a version mismatch.
int pddiCreate(int versionMajor, int versionMinor, pddiDevice** device);

#endif
