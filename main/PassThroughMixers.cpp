#include "PassThroughMixers.h"
#include "GeoKit.h"
#include "MathLUT.h"
#include <string.h>

void PassThroughMixers::reset(uint16_t n, uint32_t seed) {
    _n = n;
    _rng = seed ? seed : 1;
    for (int k = 0; k < NOBJ; k++) {
        GeoObject& o = _o[k];
        o.pos    = (int32_t)(xrng(_rng) % n) << 16;
        int32_t dir = (xrng(_rng) & 1) ? 1 : -1;
        o.vel    = dir * (int32_t)(20000 + (xrng(_rng) % 45000));   // ~0.3..1.0 LED/frame
        o.halfw  = (int32_t)(4 + (xrng(_rng) % 6)) << 16;           // 8..18 LEDs wide
        o.mass   = 1;
        o.charge = 0;
        // Spread base colors across the palette so overlaps mix visibly.
        o.hue    = (uint8_t)((k * 256) / NOBJ + (xrng(_rng) % 24));
    }
}

void PassThroughMixers::stepRgb(Rgb* out, const Rgb* lut256, float speed, uint32_t /*t_ms*/) {
    memset(out, 0, (size_t)_n * sizeof(Rgb));
    for (int k = 0; k < NOBJ; k++) {
        geoIntegrate(_o[k], speed);
        geoWrap(_o[k], _n);
        Rgb c = geoSampleColor(lut256, _o[k].hue);
        geoSplatBlock(out, _n, _o[k], c, BLEND_SCREEN, 255, /*wrap=*/true);
    }
}
