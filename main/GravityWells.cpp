#include "GravityWells.h"
#include "GeoKit.h"
#include "MathLUT.h"
#include <string.h>

static constexpr int32_t VMAX = 90000;   // ~1.4 LED/frame speed cap

void GravityWells::reset(uint16_t n, uint32_t seed) {
    _n = n;
    _rng = seed ? seed : 1;
    for (int k = 0; k < NOBJ; k++) {
        GeoObject& o = _o[k];
        o.pos    = (int32_t)(xrng(_rng) % n) << 16;
        o.vel    = (int32_t)(xrng(_rng) % 20000) - 10000;
        o.halfw  = (int32_t)(2 + (xrng(_rng) % 3)) << 16;      // 4..8 LEDs
        o.mass   = 1;
        o.charge = 0;
        o.hue    = (uint8_t)((k * 256) / NOBJ + (xrng(_rng) % 16));
    }
    for (int w = 0; w < NWELL; w++) {
        _wpos[w] = (int32_t)(xrng(_rng) % n) << 16;
        _wvel[w] = (int32_t)(xrng(_rng) % 12000) - 6000;       // slow drift
        _wstr[w] = 200 + (int32_t)(xrng(_rng) % 400);          // pull strength
    }
}

void GravityWells::stepRgb(Rgb* out, const Rgb* lut256, float speed, uint32_t /*t_ms*/) {
    memset(out, 0, (size_t)_n * sizeof(Rgb));
    int32_t range = (int32_t)_n << 16;

    // Drift the wells.
    for (int w = 0; w < NWELL; w++) {
        _wpos[w] += (int32_t)((float)_wvel[w] * speed);
        while (_wpos[w] < 0)      _wpos[w] += range;
        while (_wpos[w] >= range) _wpos[w] -= range;
    }

    // Accelerate each object toward every well (inverse-distance, clamped).
    for (int k = 0; k < NOBJ; k++) {
        GeoObject& o = _o[k];
        for (int w = 0; w < NWELL; w++) {
            int32_t dx   = geoRingDelta(o.pos, _wpos[w], range);
            int32_t dist = (dx < 0 ? -dx : dx) >> 16;           // LED units
            int32_t acc  = (int32_t)(((int64_t)_wstr[w] * 256) / (dist + 4));
            o.vel += (dx >= 0 ? acc : -acc);
        }
        o.vel -= (o.vel >> 7);                                  // mild damping
        if (o.vel >  VMAX) o.vel =  VMAX;
        if (o.vel < -VMAX) o.vel = -VMAX;
        geoIntegrate(o, speed);
        geoWrap(o, _n);
    }

    // Faint glow marking each well so the attractor is visible.
    for (int w = 0; w < NWELL; w++) {
        GeoObject g{ _wpos[w], 0, 1 << 16, 1, 0, 128 };
        geoSplatBlock(out, _n, g, geoSampleColor(lut256, 128), BLEND_ADD, 48, true);
    }
    // Objects.
    for (int k = 0; k < NOBJ; k++) {
        Rgb c = geoSampleColor(lut256, _o[k].hue);
        geoSplatBlock(out, _n, _o[k], c, BLEND_ADD, 255, /*wrap=*/true);
    }
}
