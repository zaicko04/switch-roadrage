// UNIT-NOTE: TU gcSurface.cpp = .text 0x80196D9C-0x80196FF0 (gcSurface ctor, weak
// pddiSurface::~pddiSurface 0x80196EE0, gcSurface members), .data 0x80259B50-0x80259BF4 (RTTI
// names, gcSurface and pddiSurface vtables; it precedes gcDisplay's .data, see gcDisplay.cpp).
#include "pddi/gc/gcSurface.h"

// @rename 0x801A1D94 __ct__10pddiObjectFv
// @rename 0x801A1DB4 __dt__10pddiObjectFv
// @rename 0x80196D9C __ct__9gcSurfaceFiiP9gcDisplay
// @rename 0x80196EE0 __dt__11pddiSurfaceFv

// 0x80196D9C
gcSurface::gcSurface(int width, int height, gcDisplay* display) {
    m_display = display;
    m_width = width;
    m_height = height;
    m_pixels = new unsigned int[width * height];

    // 32-bit, red in the low byte (A8B8G8R8)
    m_lockInfo.width = width;
    m_lockInfo.height = height;
    m_lockInfo.pitch = width * 4;
    m_lockInfo.bits = m_pixels;
    m_lockInfo.depth = 32;
    m_lockInfo.format = 6;
    m_lockInfo.native = false;
    m_lockInfo.rShift = 16;
    m_lockInfo.bPos = 16;
    m_lockInfo.rPos = 0;
    m_lockInfo.gPos = 0;
    m_lockInfo.gShift = 0;
    m_lockInfo.bShift = 0;
    m_lockInfo.aPos = 0;
    m_lockInfo.aShift = 0;
    m_lockInfo.rMask = 0x000000FF;
    m_lockInfo.gMask = 0x0000FF00;
    m_lockInfo.bMask = 0x00FF0000;
    m_lockInfo.aMask = 0xFF000000;
}

// 0x80196F44
gcSurface::~gcSurface() {
    delete m_pixels;
}

// 0x80196FC4
pddiLockInfo* gcSurface::Lock(int mode) {
    return &m_lockInfo;
}

// 0x80196FCC
void gcSurface::Unlock() {}

// 0x80196FD0
int gcSurface::GetPixelFormat() {
    return 6;
}

// 0x80196FD8
int gcSurface::GetWidth() {
    return m_width;
}

// 0x80196FE0
int gcSurface::GetHeight() {
    return m_height;
}

// 0x80196FE8
int gcSurface::GetDepth() {
    return 32;
}
