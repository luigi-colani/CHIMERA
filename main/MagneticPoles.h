#pragma once
#include "FieldGenerator.h"
#include "GeoObject.h"

// Charged blocks on a ring: opposite charges attract, like charges repel
// (Coulomb-ish, inverse-distance). Transient chains snap together and fly
// apart. + poles take a warm palette band, - poles a cool one. RGB generator.
class MagneticPoles : public FieldGenerator {
public:
    void reset(uint16_t n, uint32_t seed) override;
    void step(uint8_t*, float, uint32_t) override {}
    bool isRgb() const override { return true; }
    void stepRgb(Rgb* out, const Rgb* lut256, float speed, uint32_t t_ms) override;
    const char* name() const override { return "geo-magnets"; }
private:
    static constexpr int NOBJ = 10;
    uint16_t  _n = 0;
    uint32_t  _rng = 1;
    GeoObject _o[NOBJ];
};
