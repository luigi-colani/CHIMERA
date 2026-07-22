#pragma once
#include "FieldGenerator.h"
class JuliaOrbitTrap : public FieldGenerator {
public:
    void reset(uint16_t n, uint32_t seed) override;
    void step(uint8_t* field, float speed, uint32_t t_ms) override;
    const char* name() const override { return "julia"; }
private:
    static constexpr int MAX_ITER = 16;
    uint16_t _n = 0;
    float _c_angle = 0.0f;      // Julia c rotates on |c|=0.75
    float _fractal_y = 0.0f;    // slowly scanned imaginary offset
    float _scan_vel = 0.4f;
};
