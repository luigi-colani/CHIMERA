#include "MagneticPoles.h"
#include "GeoKit.h"
#include "MathLUT.h"
#include <string.h>

static constexpr int32_t VMAX = 80000;

void MagneticPoles::reset(uint16_t n, uint32_t seed) {
    _n = n;
    _rng = seed ? seed : 1;
    for (int k = 0; k < NOBJ; k++) {
        GeoObject& o = _o[k];
        o.pos    = (int32_t)(xrng(_rng) % n) << 16;
        o.vel    = 0;
        o.halfw  = (int32_t)(2 + (xrng(_rng) % 3)) << 16;
        o.mass   = 1;
        o.charge = (k & 1) ? 1 : -1;                              // alternate polarity
        // warm band for +, cool band for - (jittered)
        o.hue    = (o.charge > 0) ? (uint8_t)(28 + (xrng(_rng) % 24))
                                  : (uint8_t)(168 + (xrng(_rng) % 24));
    }
}

void MagneticPoles::stepRgb(Rgb* out, const Rgb* lut256, float speed, uint32_t /*t_ms*/) {
    memset(out, 0, (size_t)_n * sizeof(Rgb));
    int32_t range = (int32_t)_n << 16;

    // Pairwise Coulomb-ish force: opposite -> attract, same -> repel.
    for (int i = 0; i < NOBJ; i++) {
        for (int j = i + 1; j < NOBJ; j++) {
            int32_t dx   = geoRingDelta(_o[i].pos, _o[j].pos, range);   // i -> j
            int32_t dist = (dx < 0 ? -dx : dx) >> 16;
            int32_t base = (int32_t)(((int64_t)900) / (dist + 3));
            int32_t sgn  = (dx >= 0 ? 1 : -1);
            // attract (qi*qj<0): i moves toward j (+sgn); repel: away (-sgn)
            int32_t s    = (_o[i].charge * _o[j].charge < 0) ? sgn : -sgn;
            int32_t acc  = s * base;
            _o[i].vel += acc;
            _o[j].vel -= acc;
        }
    }
    for (int k = 0; k < NOBJ; k++) {
        _o[k].vel -= (_o[k].vel >> 6);                            // damping (chains settle)
        if (_o[k].vel >  VMAX) _o[k].vel =  VMAX;
        if (_o[k].vel < -VMAX) _o[k].vel = -VMAX;
        geoIntegrate(_o[k], speed);
        geoWrap(_o[k], _n);
    }
    for (int k = 0; k < NOBJ; k++) {
        Rgb c = geoSampleColor(lut256, _o[k].hue);
        geoSplatBlock(out, _n, _o[k], c, BLEND_ADD, 255, /*wrap=*/true);
    }
}
