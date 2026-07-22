#include "Colliders.h"
#include "GeoKit.h"
#include "MathLUT.h"
#include <string.h>

void Colliders::reset(uint16_t n, uint32_t seed) {
    _n = n;
    _rng = seed ? seed : 1;
    for (int k = 0; k < NOBJ; k++) {
        GeoObject& o = _o[k];
        // Space evenly across the strip (+jitter) so they don't start stacked.
        int32_t slot = (int32_t)(((int64_t)(2 * k + 1) * n) / (2 * NOBJ));
        o.pos    = (slot << 16) + (int32_t)(xrng(_rng) % 65536) - 32768;
        int32_t dir = (xrng(_rng) & 1) ? 1 : -1;
        o.vel    = dir * (int32_t)(15000 + (xrng(_rng) % 40000));
        o.halfw  = (int32_t)(3 + (xrng(_rng) % 4)) << 16;          // 6..12 LEDs wide
        o.mass   = 1;                                              // equal mass -> clean bounce
        o.charge = 0;
        o.hue    = (uint8_t)((k * 256) / NOBJ + (xrng(_rng) % 20));
    }
}

void Colliders::stepRgb(Rgb* out, const Rgb* lut256, float speed, uint32_t /*t_ms*/) {
    memset(out, 0, (size_t)_n * sizeof(Rgb));
    // Move + bounce off the ends.
    for (int k = 0; k < NOBJ; k++) {
        geoIntegrate(_o[k], speed);
        geoWallBounce(_o[k], _n);
    }
    // Resolve pairwise collisions (NOBJ small, O(n^2) is fine).
    for (int a = 0; a < NOBJ; a++)
        for (int b = a + 1; b < NOBJ; b++)
            geoElasticCollide(_o[a], _o[b]);
    // Draw (additive so contact points brighten/mix).
    for (int k = 0; k < NOBJ; k++) {
        Rgb c = geoSampleColor(lut256, _o[k].hue);
        geoSplatBlock(out, _n, _o[k], c, BLEND_ADD, 255, /*wrap=*/false);
    }
}
