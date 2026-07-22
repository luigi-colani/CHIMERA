#include "ChevronMarchers.h"
#include "RgbBlend.h"
#include "MathLUT.h"
#include <string.h>

void ChevronMarchers::reset(uint16_t n, uint32_t seed) {
    _n = n;
    _rng = seed ? seed : 1;
    for (int k = 0; k < NOBJ; k++) {
        GeoObject& o = _o[k];
        o.pos    = (int32_t)(xrng(_rng) % n) << 16;
        int32_t dir = (k & 1) ? 1 : -1;                       // alternate march direction
        o.vel    = dir * (int32_t)(18000 + (xrng(_rng) % 30000));
        o.halfw  = (int32_t)(6 + (xrng(_rng) % 8)) << 16;     // triangle half-base 6..13 LEDs
        o.mass   = 1;
        o.charge = 0;
        o.hue    = (uint8_t)((k * 256) / NOBJ + (xrng(_rng) % 20));
    }
}

void ChevronMarchers::stepRgb(Rgb* out, const Rgb* lut256, float speed, uint32_t /*t_ms*/) {
    memset(out, 0, (size_t)_n * sizeof(Rgb));
    int32_t range = (int32_t)_n << 16;
    for (int k = 0; k < NOBJ; k++) {
        geoIntegrate(_o[k], speed);
        geoWrap(_o[k], _n);
        Rgb c = lut256[_o[k].hue];
        int32_t hw   = _o[k].halfw;
        int32_t cLED = _o[k].pos >> 16;
        int32_t rLED = (hw >> 16) + 1;
        for (int32_t d = -rLED; d <= rLED; d++) {
            int32_t li   = cLED + d;
            int32_t dist = (li << 16) - _o[k].pos; if (dist < 0) dist = -dist;
            if (dist > range / 2) dist = range - dist;        // ring metric
            if (dist >= hw) continue;
            uint8_t inten = (uint8_t)(255 - (uint8_t)(((int64_t)dist * 255) / hw));  // triangle
            int32_t idx = li % (int32_t)_n; if (idx < 0) idx += _n;
            out[idx] = rgbAdd(out[idx], rgbScale(c, inten));
        }
    }
}
