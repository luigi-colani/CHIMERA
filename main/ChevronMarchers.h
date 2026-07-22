#pragma once
#include "FieldGenerator.h"
#include "GeoObject.h"

// Triangle-ramp objects (bright center, linear falloff) march in both
// directions around the ring; where two ramps overlap their colors add and
// the intensity peaks, forming moving diamonds/chevrons that brighten toward
// white at the crossings. RGB generator.
class ChevronMarchers : public FieldGenerator {
public:
    void reset(uint16_t n, uint32_t seed) override;
    void step(uint8_t*, float, uint32_t) override {}
    bool isRgb() const override { return true; }
    void stepRgb(Rgb* out, const Rgb* lut256, float speed, uint32_t t_ms) override;
    const char* name() const override { return "geo-chevron"; }
private:
    static constexpr int NOBJ = 6;
    uint16_t  _n = 0;
    uint32_t  _rng = 1;
    GeoObject _o[NOBJ];
};
