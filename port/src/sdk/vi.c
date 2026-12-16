// Dolphin VI for the port: the retrace is a 60 Hz host timer. Presenting frames belongs to the
// port's renderer (it replaces the game's GX display code), so VI only remembers which external
// framebuffer the game asked for; the movie player and error screens write theirs directly.
#include "port/platform.h"
#include "sdk/vi.h"
#include "port/gfx.h"

#include <stdlib.h>
#include <string.h>

#define RETRACE_US 16667u // 60 Hz (the Vita target; the PAL disc also offers 60 Hz)

static uint64_t s_nextRetrace;
static void* s_nextFrameBuffer;
static void* s_frameBuffer;
static GXBool s_black = 1;
static uint64_t s_retraceEnd; // when the last VIWaitForRetrace returned (PORT_FMVTIME)

void* port_vi_framebuffer(void) { return s_black ? 0 : s_frameBuffer; }

void fn_800D972C(void) { // VIInit
    s_nextRetrace = port_time_us() + RETRACE_US;
}

void fn_800D9BA4(void) { // VIWaitForRetrace
    uint64_t now = port_time_us();
    if (now < s_nextRetrace) {
        port_sleep_us((uint32_t)(s_nextRetrace - now));
        s_nextRetrace += RETRACE_US;
    } else {
        // Late: wait for the next retrace after now, as the hardware would.
        s_nextRetrace += ((now - s_nextRetrace) / RETRACE_US + 1) * RETRACE_US;
    }
    if (port_fmvtime_on()) {
        s_retraceEnd = port_time_us();
        port_fmvtime_add(FMV_VIWAIT, s_retraceEnd - now);
    }
}

void fn_800DA06C(const GXRenderModeObj* rm) { (void)rm; } // VIConfigure

// VIFlush: the new framebuffer shows from the next retrace. Only the movie player hands VI a
// framebuffer (the port's renderer presents GX frames itself), so it is shown right away.
void fn_800DA808(void) {
    s_frameBuffer = s_nextFrameBuffer;
    if (s_frameBuffer && !s_black) {
        uint64_t t0 = port_fmvtime_on() ? port_time_us() : 0;
        if (t0 && s_retraceEnd) {
            port_fmvtime_add(FMV_PACK, t0 - s_retraceEnd); // MoviePlayerUtil::CopyFrame, after the wait
            s_retraceEnd = 0;
        }
        gfx_present_xfb((const uint32_t*)s_frameBuffer, 640, 528, 640 / 2); // the movie XFB
        if (t0) {
            port_fmvtime_add(FMV_PRESENT, port_time_us() - t0);
        }
    }
}

// MoviePlayer::DisplayFrame (PORT): a decoded planar frame (Y, U, V) handed to the renderer as it
// is, in place of the YUY2 packing, the retrace wait and VIFlush. 0: the renderer has no such
// path, and the player goes the GameCube's way.
int port_movie_frame(const void* yuv, int width, int height) {
    uint64_t t0 = port_fmvtime_on() ? port_time_us() : 0;
    if (!gfx_present_yuv420((const uint8_t*)yuv, width, height)) {
        return 0;
    }
    if (t0) {
        port_fmvtime_add(FMV_PRESENT, port_time_us() - t0);
    }
    return 1;
}

void fn_800DA924(void* fb) { s_nextFrameBuffer = fb; } // VISetNextFrameBuffer
// Renderers that keep textures for movie frames free them here; the default does nothing.
__attribute__((weak)) void gfx_movie_idle(void) {}

void fn_800DA990(GXBool black) { // VISetBlack
    if (black && !s_black) {
        gfx_movie_idle(); // the movie player is done with VI: its frame textures can go
    }
    s_black = black;
}

// --- PORT_FMVTIME ------------------------------------------------------------------------------
static int s_fmvOn = -1;
static uint64_t s_fmvStart, s_fmvSum[FMV_STAGES];
static unsigned s_fmvCount[FMV_STAGES];

int port_fmvtime_on(void) {
    if (s_fmvOn < 0) {
        const char* e = getenv("PORT_FMVTIME");
        s_fmvOn = e && *e && *e != '0';
    }
    return s_fmvOn;
}

static double Ms(int stage) {
    return s_fmvCount[stage] ? (double)s_fmvSum[stage] / 1000.0 / s_fmvCount[stage] : 0.0;
}

void port_fmvtime_add(int stage, uint64_t us) {
    if (!port_fmvtime_on()) {
        return;
    }
    uint64_t now = port_time_us();
    if (!s_fmvStart) {
        s_fmvStart = now;
    }
    s_fmvSum[stage] += us;
    s_fmvCount[stage]++;
    uint64_t span = now - s_fmvStart;
    if (span < 2000000) {
        return;
    }
    unsigned dec = s_fmvCount[FMV_I_PIX] + s_fmvCount[FMV_P_PIX] + s_fmvCount[FMV_B_PIX];
    if (dec || s_fmvCount[FMV_PRESENT]) {
        double secs = (double)span / 1e6;
        port_log("[fmv] %.1f s: shown %.1f fps, decoded %.1f fps (I %u P %u B %u), skipped %u, discarded %u",
                 secs, s_fmvCount[FMV_PRESENT] / secs, dec / secs, s_fmvCount[FMV_I_PIX], s_fmvCount[FMV_P_PIX],
                 s_fmvCount[FMV_B_PIX], s_fmvCount[FMV_SKIP], s_fmvCount[FMV_DISCARD]);
        port_log("[fmv] ms per frame: I %.2f+%.2f, P %.2f+%.2f, B %.2f+%.2f (bits+pixels) | retrace wait %.2f (x%u), "
                 "pack %.2f, convert %.2f, present %.2f | decode busy %.0f%%, display busy %.0f%%",
                 Ms(FMV_I_BITS), Ms(FMV_I_PIX), Ms(FMV_P_BITS), Ms(FMV_P_PIX), Ms(FMV_B_BITS), Ms(FMV_B_PIX),
                 Ms(FMV_VIWAIT), s_fmvCount[FMV_VIWAIT], Ms(FMV_PACK), Ms(FMV_CONVERT), Ms(FMV_PRESENT),
                 (double)(s_fmvSum[FMV_I_BITS] + s_fmvSum[FMV_I_PIX] + s_fmvSum[FMV_P_BITS] + s_fmvSum[FMV_P_PIX] +
                          s_fmvSum[FMV_B_BITS] + s_fmvSum[FMV_B_PIX]) * 100.0 / (double)span,
                 (double)(s_fmvSum[FMV_VIWAIT] + s_fmvSum[FMV_PACK] + s_fmvSum[FMV_PRESENT]) * 100.0 / (double)span);
    }
    memset(s_fmvSum, 0, sizeof(s_fmvSum));
    memset(s_fmvCount, 0, sizeof(s_fmvCount));
    s_fmvStart = now;
}
