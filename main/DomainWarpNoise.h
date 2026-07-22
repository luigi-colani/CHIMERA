#pragma once
#include "FieldGenerator.h"
class DomainWarpNoise : public FieldGenerator {
public:
    void reset(uint16_t n, uint32_t seed) override;
    void step(uint8_t* field, float speed, uint32_t t_ms) override;
    const char* name() const override { return "warp"; }
private:
    uint16_t _n = 0;
    uint32_t _seed = 0;
    uint32_t _scroll = 0;   // time scroll of the field
    uint32_t _wscroll = 0;  // time scroll of the warp
};
