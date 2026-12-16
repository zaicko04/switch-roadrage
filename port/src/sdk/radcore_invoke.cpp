// Port replacement for the GameCube asm trampoline fn_801EA22C (radcore typeinfodistributor.cpp).
// The original loaded int arguments into r4-r10 and float arguments into f1-f8 and branched to a
// vtable slot, which only works with the PowerPC calling convention. Here the arguments are kept
// in declared order and the call is made through a function pointer of the matching type, built
// at compile time for every int/float pattern up to kMaxArgs arguments.
//
// Slot numbering: CodeWarrior vtables start with two header words (RTTI, offset), so the
// original called word slot + 2. GCC's vtable pointer already points at the first function.
// The script interfaces are COM-style (no virtual destructors), so slots line up otherwise.
#include <cstdio>
#include <cstdlib>

union radTypeInfoArg {
    int m_int;
    float m_float;
};

namespace {

constexpr unsigned int kMaxArgs = 6;

template <class... A>
int CallSlot(void* object, unsigned int slot, A... a) {
    typedef int (*Fn)(void*, A...); // members take `this` first (see -mabi=sysv in CMakeLists.txt)
    void** vtable = *(void***)object;
    return ((Fn)vtable[slot])(object, a...);
}

template <unsigned int Depth, class... A>
int Build(void* object, unsigned int slot, const radTypeInfoArg* args, unsigned int numArgs,
          unsigned int floatMask, A... a) {
    if (Depth == numArgs) {
        return CallSlot(object, slot, a...);
    }
    if constexpr (Depth < kMaxArgs) {
        if (floatMask & (1u << Depth)) {
            return Build<Depth + 1>(object, slot, args, numArgs, floatMask, a..., args[Depth].m_float);
        }
        return Build<Depth + 1>(object, slot, args, numArgs, floatMask, a..., args[Depth].m_int);
    }
    std::fprintf(stderr, "PortInvokeMethod: %u arguments not supported\n", numArgs);
    std::abort();
}

} // namespace

extern "C" int PortInvokeMethod(void* object, unsigned int slot, const radTypeInfoArg* args,
                                unsigned int numArgs, unsigned int floatMask) {
    return Build<0>(object, slot, args, numArgs, floatMask);
}
