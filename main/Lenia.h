#pragma once
#include "FieldGenerator.h"

// 1-D continuous cellular automaton (Lenia-style): convolve with a smooth
// off-center ring kernel, pass the local average through a bell growth
// function, integrate with a small dt. Produces smooth pulsing/traveling
// blobs. Integer-only at runtime (float allowed only in reset()).
// Includes stall-detection: when motion dies (the pattern reaches a fixed point
// or dies out), a fresh glider is respawned, so it never freezes.
class Lenia : public FieldGenerator {
public:
    ~Lenia() override;
    void reset(uint16_t n, uint32_t seed) override;
    void step(uint8_t* field, float speed, uint32_t t_ms) override;
    const char* name() const override { return "lenia"; }
    size_t stateBytes() const override { return _n ? (size_t)_n : 0; }
private:
    static constexpr int R = 12;             // kernel radius
    uint16_t _n = 0;
    uint8_t* _state = nullptr;
    uint8_t* _next  = nullptr;
    uint16_t _kernel[2*R+1];                 // kernel weights
    uint32_t _ksum = 1;                      // sum of kernel weights
    uint8_t  _growth[256];                   // growth LUT (maps local avg 0..255 -> signed via +128 bias)
    uint32_t _rng = 1;                        // seeded RNG for reproducible (re)spawns
    uint32_t _quiet = 0;                      // consecutive near-motionless frames
    void spawn(int center);                   // inject a fresh glider bump at `center`
};
