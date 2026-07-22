#pragma once
#include "FieldGenerator.h"

// Several hard square waves at different spatial frequencies, each carrying its
// own palette color, summed with saturating add. The crisp, blocky geometric
// counterpart to the smooth organic Plasma. Phases drift so the interference
// pattern travels and beats. RGB generator, per-LED.
class SquareInterference : public FieldGenerator {
public:
    void reset(uint16_t n, uint32_t seed) override;
    void step(uint8_t*, float, uint32_t) override {}
    bool isRgb() const override { return true; }
    void stepRgb(Rgb* out, const Rgb* lut256, float speed, uint32_t t_ms) override;
    const char* name() const override { return "geo-squarewave"; }
private:
    static constexpr int NW = 4;
    uint16_t _n = 0;
    uint32_t _rng = 1;
    uint16_t _freq[NW];    // phase increment per LED (sets spatial period)
    uint16_t _phase[NW];   // current phase
    int16_t  _dphase[NW];  // phase drift per frame
    uint8_t  _hue[NW];
};
