// Dolphin PAD for the port, on port_pad_read.
#include "port/platform.h"
#include "sdk/pad.h"

#include <string.h>

void fn_800DB824(void) {} // PADInit
void fn_800DB620(u32 mask) { (void)mask; } // PADReset
void fn_800DB720(u32 mask) { (void)mask; } // PADRecalibrate

void fn_800DBA34(PADStatus* status) { // PADRead (fills 4 channels)
    for (int chan = 0; chan < PAD_MAX_CONTROLLERS; chan++) {
        PortPad pad;
        PADStatus* s = &status[chan];
        memset(s, 0, sizeof(*s));
        if (!port_pad_read(chan, &pad)) {
            s->err = PAD_ERR_NO_CONTROLLER;
            continue;
        }
        s->button = pad.buttons;
        s->stickX = pad.stick_x;
        s->stickY = pad.stick_y;
        s->substickX = pad.substick_x;
        s->substickY = pad.substick_y;
        s->triggerLeft = pad.trigger_l;
        s->triggerRight = pad.trigger_r;
        s->err = PAD_ERR_NONE;
    }
}

// PADClamp: the console clamps the raw stick to an octagon (main 72, C 59) past a dead zone, and
// the triggers past 30. Host pads arrive already scaled, so only rescale into those ranges.
static s8 Scale(s8 v, int max) {
    return (s8)((int)v * max / 127);
}

void fn_800DACB8(PADStatus* status) { // PADClamp
    for (int chan = 0; chan < PAD_MAX_CONTROLLERS; chan++) {
        PADStatus* s = &status[chan];
        if (s->err != PAD_ERR_NONE) {
            continue;
        }
        s->stickX = Scale(s->stickX, 72);
        s->stickY = Scale(s->stickY, 72);
        s->substickX = Scale(s->substickX, 59);
        s->substickY = Scale(s->substickY, 59);
        s->triggerLeft = (u8)(s->triggerLeft * 150 / 255);
        s->triggerRight = (u8)(s->triggerRight * 150 / 255);
    }
}

void fn_800DBDE0(s32 chan, u32 command) { // PADControlMotor
    port_pad_rumble(chan, command == PAD_MOTOR_RUMBLE);
}
