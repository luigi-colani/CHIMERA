#pragma once
#include "FieldGenerator.h"
class Particles : public FieldGenerator {
public:
    void reset(uint16_t n, uint32_t seed) override;
    void step(uint8_t* field, float speed, uint32_t t_ms) override;
    const char* name() const override { return "particles"; }
private:
    static constexpr int NP = 8;
    uint16_t _n = 0;
    bool _init = false;
    int32_t _pos[NP];   // Q16.16 position in [0, n<<16)
    int32_t _vel[NP];   // Q16.16 per-frame velocity
};
