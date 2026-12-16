// UNIT-NOTE: radcore debug communication stubs (the GameCube build has no host link): .text
// 0x801E40D8-0x801E40E8, no data.
#include "radcore/IRadDbgComChannel.h" // fn_801E40DC

extern "C" void fn_801E40D8();

// @rename 0x801E40D8 fn_801E40D8
void fn_801E40D8() {}

// @rename 0x801E40DC fn_801E40DC
void fn_801E40DC(unsigned int port, IRadDbgComChannel** channel, int allocator) {
    *channel = 0;
}
