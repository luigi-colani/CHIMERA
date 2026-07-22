#pragma once
#include "FieldGenerator.h"

// The strip is divided into colored cells whose internal boundaries slide back
// and forth (bouncing off their neighbors, never crossing), so cells grow,
// shrink, and swap dominance — a living geometric tiling. Cells slowly recolor.
// RGB generator, per-LED fill.
class KinematicPartitions : public FieldGenerator {
public:
    void reset(uint16_t n, uint32_t seed) override;
    void step(uint8_t*, float, uint32_t) override {}
    bool isRgb() const override { return true; }
    void stepRgb(Rgb* out, const Rgb* lut256, float speed, uint32_t t_ms) override;
    const char* name() const override { return "geo-partitions"; }
private:
    static constexpr int NCELL = 6;
    uint16_t _n = 0;
    uint32_t _rng = 1;
    uint32_t _frame = 0;
    int32_t  _b[NCELL + 1];    // Q16.16 boundary positions (b[0]=0, b[NCELL]=n)
    int32_t  _bv[NCELL + 1];   // Q16.16 boundary velocities (internal only)
    uint8_t  _hue[NCELL];
};
