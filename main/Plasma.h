#pragma once
#include "FieldGenerator.h"

class Plasma : public FieldGenerator {
public:
    void reset(uint16_t n, uint32_t seed) override;
    void step(uint8_t* field, float speed, uint32_t t_ms) override;
    const char* name() const override { return "plasma"; }
private:
    uint16_t _n;
    uint16_t _p1, _p2, _p3;      // phase accumulators
    uint8_t  _k1, _k2, _k3;      // spatial frequencies
};
