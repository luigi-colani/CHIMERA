#include "Billiards.h"
#include "GeoKit.h"
#include "MathLUT.h"
#include <string.h>

void Billiards::reset(uint16_t n, uint32_t seed) {
    _n = n;
    _rng = seed ? seed : 1;
    for (int k = 0; k < NOBJ; k++) {
        GeoObject& o = _o[k];
        int32_t slot = (int32_t)(((int64_t)(2 * k + 1) * n) / (2 * NOBJ));
        o.pos    = (slot << 16) + (int32_t)(xrng(_rng) % 65536) - 32768;
        o.mass   = 1 + (int32_t)(xrng(_rng) % 6);                 // 1..6
        o.halfw  = (int32_t)(2 + o.mass) << 16;                   // heavier = wider (6..16 LEDs)
        int32_t dir = (xrng(_rng) & 1) ? 1 : -1;
        o.vel    = dir * (int32_t)(15000 + (xrng(_rng) % 35000));
        o.charge = 0;
        o.hue    = (uint8_t)((k * 256) / NOBJ + (xrng(_rng) % 20));
    }
}

void Billiards::stepRgb(Rgb* out, const Rgb* lut256, float speed, uint32_t /*t_ms*/) {
    memset(out, 0, (size_t)_n * sizeof(Rgb));
    for (int k = 0; k < NOBJ; k++) {
        geoIntegrate(_o[k], speed);
        geoWallBounce(_o[k], _n);
    }
    for (int a = 0; a < NOBJ; a++)
        for (int b = a + 1; b < NOBJ; b++)
            geoElasticCollide(_o[a], _o[b]);
    for (int k = 0; k < NOBJ; k++) {
        Rgb c = geoSampleColor(lut256, _o[k].hue);
        geoSplatBlock(out, _n, _o[k], c, BLEND_ADD, 255, /*wrap=*/false);
    }
}
