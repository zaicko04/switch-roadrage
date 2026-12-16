// Helpers shared by the host backends (port/src/pc, port/src/vita). Built with the toolchain's
// default ABI, like the backends.
#ifndef PORT_HOST_H
#define PORT_HOST_H

#include "port/platform.h"

#ifdef __cplusplus
extern "C" {
#endif

// GameCube pad button bits (sdk/pad.h), for the backends' controller mapping.
#define PAD_BUTTON_LEFT 0x0001
#define PAD_BUTTON_RIGHT 0x0002
#define PAD_BUTTON_DOWN 0x0004
#define PAD_BUTTON_UP 0x0008
#define PAD_TRIGGER_Z 0x0010
#define PAD_TRIGGER_R 0x0020
#define PAD_TRIGGER_L 0x0040
#define PAD_BUTTON_A 0x0100
#define PAD_BUTTON_B 0x0200
#define PAD_BUTTON_X 0x0400
#define PAD_BUTTON_Y 0x0800
#define PAD_BUTTON_START 0x1000

// Development aid: PORT_INPUT="<seconds>:<button>,..." taps buttons on pad 0 for 0.25 s at those
// times after the first call (buttons: start a b x y z up down left right), e.g. "86:start,90:a".
// "<seconds>:<button>:<holdsecs>" holds longer (and does not delay later events), and
// "<seconds>:sx=<v>:<holdsecs>" / "sy=" hold the main stick axis at v (-128..127); also l, r.
// ORs the scripted buttons into pad.
void port_input_script(PortPad* pad);

// PORT_WORLD_PATH test autopilot (world.c): steers pad 0 along a list of points.
void port_world_autopilot(PortPad* pad);

#ifdef __cplusplus
}
#endif

#endif
