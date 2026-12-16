// UNIT-NOTE: radcore/radmovie.cpp: .text 0x801F9D84-0x801F9E1C (the two C entry points, then the
// static init of movieplayerutil.h's coefficients), .ctors 0x801FC5C4-0x801FC5C8,
// .sbss 0x802A9B80-0x802A9B8A, .sdata2 0x802AC008-0x802AC01C.
#include "radcore/radmovie.h"
#include "radcore/movieplayerutil.h"

extern "C" {

void fn_801FA684(IRadMoviePlayer** player, radMemoryAllocator allocator);
void fn_801FA6DC();

// radMovieCreate2
void fn_801F9D84(IRadMoviePlayer** player, radMemoryAllocator allocator) {
    fn_801FA684(player, allocator);
}

// radMovieService2
void fn_801F9DA4() {
    fn_801FA6DC();
}

} // extern "C"

// @rename 0x801F9D84 fn_801F9D84
// @rename 0x801F9DA4 fn_801F9DA4
// @rename 0x801F9DC4 __sinit_radmovie_cpp
// @data 0x802A9B80 s_crv
// @data 0x802A9B82 s_cgu
// @data 0x802A9B84 s_cgv
// @data 0x802A9B86 s_cbu
// @data 0x802A9B88 s_cy
// @rename 0x801FA34C fn_801FA34C__Ff
