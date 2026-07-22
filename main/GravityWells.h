#pragma once
#include "FieldGenerator.h"
#include "GeoObject.h"

// A few invisible (faintly-glowing) attractor points drift along the ring;
// blocks feel an inverse-distance pull toward them, so they accelerate,
// slingshot, orbit, and clump — self-organizing motion that never repeats.
// RGB generator; strip treated as a ring.
class GravityWells : public FieldGenerator {
public:
    void reset(uint16_t n, uint32_t seed) override;
    void step(uint8_t*, float, uint32_t) override {}
    bool isRgb() const override { return true; }
    void stepRgb(Rgb* out, const Rgb* lut256, float speed, uint32_t t_ms) override;
    const char* name() const override { return "geo-gravity"; }
private:
    static constexpr int NOBJ  = 10;
    static constexpr int NWELL = 2;
    uint16_t  _n = 0;
    uint32_t  _rng = 1;
    GeoObject _o[NOBJ];
    int32_t   _wpos[NWELL];   // Q16.16 well position
    int32_t   _wvel[NWELL];   // Q16.16 well drift
    int32_t   _wstr[NWELL];   // pull strength (>0 attract)
};
