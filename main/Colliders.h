#pragma once
#include "FieldGenerator.h"
#include "GeoObject.h"

// Solid colored blocks with real momentum that bounce off the strip ends and
// elastically collide with each other (equal mass -> velocity exchange). Where
// blocks touch at impact their colors add. Your core "blocks move up/down and
// bounce back" scene. RGB generator.
class Colliders : public FieldGenerator {
public:
    void reset(uint16_t n, uint32_t seed) override;
    void step(uint8_t*, float, uint32_t) override {}   // unused (RGB path)
    bool isRgb() const override { return true; }
    void stepRgb(Rgb* out, const Rgb* lut256, float speed, uint32_t t_ms) override;
    const char* name() const override { return "geo-colliders"; }
private:
    static constexpr int NOBJ = 6;
    uint16_t  _n = 0;
    uint32_t  _rng = 1;
    GeoObject _o[NOBJ];
};
