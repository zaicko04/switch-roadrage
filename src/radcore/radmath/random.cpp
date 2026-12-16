// UNIT-NOTE: real TU = radmath random.cpp: .text 0x801A35A8-0x801A3770, .sdata2 0x802ABD50-0x802ABD60.
#include "radmath/random.hpp"

namespace rmt {

// The next 32 random bits from the two 16-bit multiply-with-carry generators (written inline in
// each caller: an inline function changes the register allocation).
#define RMT_RANDOM_BITS()                                                        (((m_state0 = 36969 * (m_state0 & 0xFFFF) + (m_state0 >> 16)) << 16) +      ((m_state1 = 18000 * (m_state1 & 0xFFFF) + (m_state1 >> 16)) & 0xFFFF))

// 0x801A35A8
Randomizer::Randomizer(unsigned int seed) {
    Seed(seed);
}

// 0x801A35D8
Randomizer::~Randomizer() {
}

// 0x801A3618
void Randomizer::Seed(unsigned int seed) {
    if (seed == 0) {
        seed = 0xFC7D2BA2;
    }
    m_state0 = seed >> 16;
    m_state1 = seed & 0xFFFF;
}

// 0x801A363C
unsigned int Randomizer::Int(unsigned int n) {
    return (unsigned int)((float)n * Float());
}

// 0x801A3688
float Randomizer::Float() {
    union { unsigned int i; float f; } u;
    u.i = (RMT_RANDOM_BITS() & 0x7FFFFF) | 0x3F800000;
    return u.f - 1.0f;
}

// 0x801A36F0
float Randomizer::FloatSigned() {
    unsigned int r = RMT_RANDOM_BITS();
    union { unsigned int i; float f; } u;
    u.i = (r & 0x7FFFFF) | 0x3F800000;
    u.f -= 1.0f;
    u.i |= r & 0x80000000;
    float result = u.f;
    return result;
}

} // namespace rmt
