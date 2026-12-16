#ifndef RADCORE_RADSOUNDOBJECTGCN_H
#define RADCORE_RADSOUNDOBJECTGCN_H

// radsound GameCube backend: radSoundObjectGcn, the ref-counted base of every GameCube HAL object.
// Each instance holds a reference on the HAL system. All inline: the one out-of-line copy of the
// destructor (0x801F5354) and the vtable are the ones radSoundBufferGcn.cpp emitted.
#include "radcore/radsoundhal.h" // radRefCount, fn_801F799C (radSoundHalSystemGet)
#include "radcore/ref.hpp"

class radSoundObjectGcn : public radRefCount {
public:
    radSoundObjectGcn() : radRefCount(0) { fn_801F799C()->AddRef(); }
    virtual ~radSoundObjectGcn() { fn_801F799C()->Release(); }
};

#endif
