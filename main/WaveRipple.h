#pragma once
#include "FieldGenerator.h"
class WaveRipple : public FieldGenerator {
public:
    ~WaveRipple() override;
    void reset(uint16_t n, uint32_t seed) override;
    void step(uint8_t* field, float speed, uint32_t t_ms) override;
    const char* name() const override { return "ripple"; }
    size_t stateBytes() const override { return _n ? (size_t)_n*6 : 0; }
private:
    uint16_t _n = 0;
    int16_t* _u  = nullptr;   // current displacement
    int16_t* _up = nullptr;   // previous
    int16_t* _un = nullptr;   // next
    uint32_t _rng = 1;
    uint32_t _frame = 0;
    uint32_t _next_pluck = 0;
};
