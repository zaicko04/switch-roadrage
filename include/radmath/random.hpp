#ifndef RADMATH_RANDOM_HPP
#define RADMATH_RANDOM_HPP

// radmath rmt::Randomizer: 8-byte multiply-with-carry generator (two 16-bit lag states, seeded
// from the high/low halves of the seed; seed 0 means 0xFC7D2BA2). Out-of-line code in
// src/radcore/radmath/random.cpp (0x801A35A8-0x801A3770); names are from behaviour.

namespace rmt {

class Randomizer {
public:
    Randomizer(unsigned int seed = 0); // 0x801A35A8 (calls Seed)
    ~Randomizer();                     // 0x801A35D8
    void Seed(unsigned int seed);      // 0x801A3618
    unsigned int Int(unsigned int n);  // 0x801A363C random in [0, n)
    float Float();                     // 0x801A3688 random in [0, 1)
    float FloatSigned();               // 0x801A36F0 random in (-1, 1)

    unsigned int m_state0; // 0x0
    unsigned int m_state1; // 0x4
};

} // namespace rmt

#endif
