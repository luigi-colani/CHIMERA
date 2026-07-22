#pragma once
#include "FieldGenerator.h"
#include "GeoObject.h"

// Translucent colored blocks that glide THROUGH each other on a ring; where
// they overlap their colors mix in true RGB (screen blend), then they separate
// and un-mix. The canonical "objects move through each other and change color
// while mixed" scene. RGB generator (emits final color directly).
class PassThroughMixers : public FieldGenerator {
public:
    void reset(uint16_t n, uint32_t seed) override;
    void step(uint8_t*, float, uint32_t) override {}   // unused (RGB path)
    bool isRgb() const override { return true; }
    void stepRgb(Rgb* out, const Rgb* lut256, float speed, uint32_t t_ms) override;
    const char* name() const override { return "geo-mixers"; }
private:
    static constexpr int NOBJ = 5;
    uint16_t  _n = 0;
    uint32_t  _rng = 1;
    GeoObject _o[NOBJ];
};
