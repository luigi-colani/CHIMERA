#pragma once
#include "FieldGenerator.h"

// Two hard-edged block combs at slightly different pitches drift past each
// other; where a cell of comb A overlaps a cell of comb B their colors add.
// The pitch mismatch produces a slow travelling moiré beat — emergent geometric
// structure from two trivial rules. RGB generator, per-LED.
class MoireCombs : public FieldGenerator {
public:
    void reset(uint16_t n, uint32_t seed) override;
    void step(uint8_t*, float, uint32_t) override {}
    bool isRgb() const override { return true; }
    void stepRgb(Rgb* out, const Rgb* lut256, float speed, uint32_t t_ms) override;
    const char* name() const override { return "geo-moire"; }
private:
    uint16_t _n = 0;
    uint32_t _rng = 1;
    int32_t  _p1 = 0, _p2 = 0;       // Q16.16 comb periods (LEDs)
    int32_t  _d1 = 0, _d2 = 0;       // Q16.16 block width (duty) per comb
    int32_t  _ph1 = 0, _ph2 = 0;     // Q16.16 phase
    int32_t  _dph1 = 0, _dph2 = 0;   // Q16.16 phase drift per frame
    uint8_t  _hue1 = 0, _hue2 = 0;
};
