// TEMP perf probe (PORT_MARKS=1): the game thread stores a section id in g_portMark (one store,
// no timer call, so it can sit in per-draw code); a sampler thread (gcDisplay.cpp) reads it about
// 1700 times a second and logs "[marks] <samples>: id:count ..." once a second - the share of
// wall time per section (exclusive: a section's time without the sections entered inside it).
// port/work/marks.py sums a log's lines over a time window.
//   0  outside the flows (GameLoop::Frame, ...)     1  render, not in a renderable
//   2  cGridCell::ForEach walks + the cached slices (callbacks without an id of their own count here)
//   3 / 4 / 5  cGridRenderable::DrawObject: scenery / trigger volumes / everything else
//   6  shader select    7  gcPrimBuffer::Display    8  state slot + Resolve    9  backend record
//   10 SwapBuffers (includes waiting for the submission thread)    11 sim flow, not in a client
//   12 DrawPrimBuffer: LoadMatrices + sphere cull    13 / 14  BeginPrims shader select / EndPrims
//   16..31  renderables by class, 32..55 flow clients by class: named by "[markname]" log lines
#ifndef PORT_MARK_H
#define PORT_MARK_H
#ifdef __cplusplus
extern "C" {
#endif
extern volatile unsigned char g_portMark;
#ifdef __cplusplus
}
struct PortMark {
    unsigned char prev;
    PortMark(unsigned char m) : prev(g_portMark) { g_portMark = m; }
    ~PortMark() { g_portMark = prev; }
};
#endif
#endif
