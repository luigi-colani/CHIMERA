#pragma once
#include "FieldGenerator.h"
#include "GeoObject.h"

// Newton's cradle: a row of touching equal-mass balls confined between the two
// strip ends. Momentum ripples through the chain (equal-mass elastic collisions
// = velocity hand-off), so an end ball swings out, returns off the wall, and
// kicks the far ball out. Perpetual; re-kicked if it ever stalls. RGB generator.
class NewtonsCradle : public FieldGenerator {
public:
    void reset(uint16_t n, uint32_t seed) override;
    void step(uint8_t*, float, uint32_t) override {}
    bool isRgb() const override { return true; }
    void stepRgb(Rgb* out, const Rgb* lut256, float speed, uint32_t t_ms) override;
    const char* name() const override { return "geo-cradle"; }
private:
    static constexpr int NBALL = 7;
    uint16_t  _n = 0;
    uint32_t  _rng = 1;
    uint32_t  _quiet = 0;
    GeoObject _o[NBALL];
    void kick();
};
