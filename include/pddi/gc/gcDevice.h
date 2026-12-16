#ifndef PDDI_GC_GCDEVICE_H
#define PDDI_GC_GCDEVICE_H

// gcDevice: the GameCube pddiDevice (vtable 0x80259AE4, size 0x14). A single static instance
// (.bss 0x8029BD2C) is constructed by the TU's __sinit and returned by pddiCreate; Release() is
// a no-op. TU game/gcDevice.cpp (.text 0x801963DC-0x801967E0).
#include "pddi/pddiDevice.h"

class gcDevice : public pddiDevice {
public:
    gcDevice();
    virtual void Release();                                             // 0x0C (no-op)
    virtual ~gcDevice();                                                // 0x14
    virtual void GetVersionInfo(pddiVersionInfo* info);                 // 0x18
    virtual pddiDisplay* NewDisplay(int id);                            // 0x1C
    virtual pddiRenderContext* NewRenderContext(pddiDisplay* display);  // 0x20
    virtual pddiTexture* NewTexture(pddiRenderContext* context);        // 0x24
    virtual pddiPrimBuffer* NewPrimBuffer(pddiRenderContext* context);  // 0x28
    virtual pddiShader* NewShader(pddiRenderContext* context, const char* type,
                                  const char* param);                   // 0x2C
    virtual void AddShaderDefinition(const char* name, const char* source); // 0x30 (no-op)

    int m_unkC;  // 0xC (never initialised)
    int m_unk10; // 0x10 (never initialised)
};

#endif
