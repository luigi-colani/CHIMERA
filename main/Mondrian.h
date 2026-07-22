#pragma once
#include "FieldGenerator.h"

// Seeded recursive subdivision of the strip into flat bold color blocks of
// varied widths, separated by thin black gutters — an animated 1-D Mondrian.
// Boundaries wobble slowly so the composition breathes without losing its
// hard-edged structure. RGB generator, per-LED fill.
class Mondrian : public FieldGenerator {
public:
    void reset(uint16_t n, uint32_t seed) override;
    void step(uint8_t*, float, uint32_t) override {}
    bool isRgb() const override { return true; }
    void stepRgb(Rgb* out, const Rgb* lut256, float speed, uint32_t t_ms) override;
    const char* name() const override { return "geo-mondrian"; }
private:
    static constexpr int NLEAF = 9;
    uint16_t _n = 0;
    uint32_t _rng = 1;
    int32_t  _base[NLEAF + 1];    // Q16.16 base boundaries
    int32_t  _wamp[NLEAF + 1];    // Q16.16 wobble amplitude
    uint16_t _wphase[NLEAF + 1];  // wobble phase
    uint16_t _wrate[NLEAF + 1];   // wobble rate
    uint8_t  _hue[NLEAF];
};
