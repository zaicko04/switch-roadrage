// UNIT-NOTE: TU gcDisplay.cpp = .text 0x801967E0-0x80196D9C (gcDisplay ctor, weak
// pddiDisplay::~pddiDisplay 0x80196848, gcDisplay members up to fn_80196D68), .data
// 0x80259BF4-0x80259CC8 (RTTI names, gcDisplay and pddiDisplay vtables), .sbss
// 0x802A99C0-0x802A99C8 (s_lastSwap), .sdata2 0x802ABC58-0x802ABC78. Note: gcSurface's .data
// (0x80259B50-0x80259BF4) sits *before* this TU's, although its .text follows it; with CW's
// reverse key-function vtable order that suggests gcSurface.cpp may really be part of this TU.
#include "pddi/gc/gcDisplay.h"
#include "pddi/gc/gcSurface.h"
#include "sdk/gx.h"
#include "sdk/os.h"
#include "sdk/vi.h"
#include "pddi/gc/gcSkinBuffer.h"

// @rename 0x801A1D94 __ct__10pddiObjectFv
// @rename 0x801A1DB4 __dt__10pddiObjectFv
// (reference name only: called from here, defined in another TU)
// @rename 0x80196D9C __ct__9gcSurfaceFiiP9gcDisplay


#define OS_BUS_CLOCK (*(u32*)0x800000F8)
#define OS_TIMER_CLOCK (OS_BUS_CLOCK / 4)
#define OSTicksToMicroseconds(ticks) (((ticks) * 8) / (OS_TIMER_CLOCK / 125000))

static OSTime s_lastSwap;

// 0x801967E0
gcDisplay::gcDisplay() {
    m_unk10 = 0;
    m_fifo = 0;
    m_fifoBuffer = 0;
    m_fifoSize = 0;
    m_frameBuffer = 0;
    m_frameBufferSize = 0;
    m_reconfigure = false;
}

// @rename 0x80196848 __dt__11pddiDisplayFv

// 0x801968AC
gcDisplay::~gcDisplay() {
    fn_801A1EC8(m_fifoBuffer);
    fn_801A1EC8(m_frameBuffer);
    m_unk10 = 0;
    m_fifo = 0;
    m_fifoBuffer = 0;
    m_fifoSize = 0;
    m_frameBuffer = 0;
    m_frameBufferSize = 0;
    m_reconfigure = false;
}

// 0x80196954
int gcDisplay::InitDisplay(int xres, int yres, int bpp) {
    return InitDisplay(xres, yres, bpp, 0, 2, 1, 0);
}

// 0x80196990
int gcDisplay::InitDisplay(int xres, int yres, int bpp, int displayMode, int bufferMask, int unk6,
                           int unk7) {
    m_displayMode = displayMode;
    if (m_displayMode == 0) {
        m_fifoSize = 0x40000;
        m_fifoBuffer = fn_801A1E68(m_fifoSize, 32);
        m_fifo = GXInit(m_fifoBuffer, m_fifoSize);

        fn_800D972C();
        fn_800DA06C(&lbl_80244818);
        fn_800DA990(1);
        m_frameBufferSize = 640 * 528 * 2;
        m_frameBuffer = fn_801A1E68(m_frameBufferSize, 32);
        fn_800DA924(m_frameBuffer);
        fn_800EBF04(0.0f, 0.0f, 640.0f, 528.0f, 0.0f, 1.0f);
        fn_800DA808();

        GXColor black = {0, 0, 0, 0};
        fn_800E7D10();
        fn_800E892C(black, 0xFFFFFF);
        SwapBuffers(true);
        fn_800E7D10();
        SwapBuffers(true);
        fn_800E7D10();
        fn_800EB87C(1, 0);
        fn_800EB98C(1);
        fn_800DA990(0);
        fn_800DA808();
        SwapBuffers(true);
        fn_800E7D10();
    } else {
        return 0;
    }
    return 0;
}

// 0x80196AF4
int gcDisplay::GetWidth() {
    return 640;
}

// 0x80196AFC
int gcDisplay::GetHeight() {
    return 528;
}

// 0x80196B04
int gcDisplay::GetDepth() {
    return 32;
}

// 0x80196B0C
int gcDisplay::vf38() {
    return -1;
}

// 0x80196B14
int gcDisplay::vf34() {
    return -1;
}

// 0x80196B1C
int gcDisplay::GetDisplayMode() {
    return 0;
}

// 0x80196B24
int gcDisplay::GetNumColourBuffer() {
    return 2;
}

// 0x80196B2C
// NONMATCHING: GC backend, regalloc/scheduling only (frame 8 bytes larger: 0x40 vs 0x38)
void gcDisplay::SwapBuffers(bool wait) {
    fn_800E7D10();
    OSTime now = OSGetTime();
    float elapsed = 0.001f * OSTicksToMicroseconds(now - s_lastSwap);

    if (m_reconfigure) {
        fn_800D9BA4();
        fn_800DA06C(&lbl_80244818);
        fn_800DA990(0);
        fn_800DA924(m_frameBuffer);
        fn_800DA808();
        fn_800D9BA4();
        m_reconfigure = false;
    }

    // wait for at least 16.5 ms since the previous swap
    u32 timerDivisor = OS_TIMER_CLOCK / 125000;
    while (elapsed < 16.5f) {
        fn_800D9BA4();
        now = OSGetTime();
        elapsed = 0.001f * (((now - s_lastSwap) * 8) / timerDivisor);
    }
    s_lastSwap = now;

    fn_800E847C(0, 0, 640, 528);
    fn_800E85FC(640, 528);
    fn_800E8BD8(m_frameBuffer, 1);
    gcExtHardwareSkinning::ResetBuffer();
}

// 0x80196CE8
int gcDisplay::Screenshot(pddiSurface* surface, pddiRect* rect) {
    return 0;
}

// 0x80196CF0
int gcDisplay::vf44() {
    return 0;
}

// 0x80196CF8
pddiSurface* gcDisplay::NewSurface(int width, int height) {
    return new gcSurface(width, height, this);
}

// 0x80196D68
void gcDisplay::fn_80196D68() {
    m_reconfigure = true;
    fn_800DA990(1);
    fn_800DA808();
    fn_800D9BA4();
}
