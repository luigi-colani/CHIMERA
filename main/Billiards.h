#pragma once
#include "FieldGenerator.h"
#include "GeoObject.h"

// Variable-mass billiards: blocks of different masses (rendered wider for
// heavier) collide with proper 1-D momentum transfer, so heavy blocks barely
// flinch while light ones ricochet fast. Bounce off the ends; colors add on
// contact. RGB generator.
class Billiards : public FieldGenerator {
public:
    void reset(uint16_t n, uint32_t seed) override;
    void step(uint8_t*, float, uint32_t) override {}
    bool isRgb() const override { return true; }
    void stepRgb(Rgb* out, const Rgb* lut256, float speed, uint32_t t_ms) override;
    const char* name() const override { return "geo-billiards"; }
private:
    static constexpr int NOBJ = 6;
    uint16_t  _n = 0;
    uint32_t  _rng = 1;
    GeoObject _o[NOBJ];
};
