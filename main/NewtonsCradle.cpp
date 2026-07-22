#include "NewtonsCradle.h"
#include "GeoKit.h"
#include "MathLUT.h"
#include <string.h>

void NewtonsCradle::kick() {
    // Give an outermost ball an inward-ish impulse toward the chain.
    if (xrng(_rng) & 1) _o[0].vel        = +(int32_t)(30000 + (xrng(_rng) % 20000));
    else                _o[NBALL-1].vel  = -(int32_t)(30000 + (xrng(_rng) % 20000));
    _quiet = 0;
}

void NewtonsCradle::reset(uint16_t n, uint32_t seed) {
    _n = n;
    _rng = seed ? seed : 1;
    _quiet = 0;
    int32_t halfw = 2 << 16;                          // 4-LED balls
    int32_t pitch = 2 * halfw;                        // touching
    int32_t chain = NBALL * pitch;
    int32_t start = (((int32_t)n << 16) - chain) / 2; // center the chain
    for (int k = 0; k < NBALL; k++) {
        GeoObject& o = _o[k];
        o.pos    = start + halfw + k * pitch;
        o.vel    = 0;
        o.halfw  = halfw;
        o.mass   = 1;                                 // equal mass -> clean hand-off
        o.charge = 0;
        o.hue    = (uint8_t)((k * 256) / NBALL + 8);
    }
    kick();
}

void NewtonsCradle::stepRgb(Rgb* out, const Rgb* lut256, float speed, uint32_t /*t_ms*/) {
    memset(out, 0, (size_t)_n * sizeof(Rgb));

    for (int k = 0; k < NBALL; k++) {
        geoIntegrate(_o[k], speed);
        geoWallBounce(_o[k], _n);
    }
    // A few passes so momentum propagates through the touching chain in-frame.
    for (int pass = 0; pass < 3; pass++)
        for (int a = 0; a < NBALL - 1; a++)
            geoElasticCollide(_o[a], _o[a + 1]);

    // Stall watchdog: if the whole cradle goes nearly still, kick it again.
    int32_t ke = 0;
    for (int k = 0; k < NBALL; k++) { int32_t v = _o[k].vel; ke += v < 0 ? -v : v; }
    if (ke < 4000) { if (++_quiet > 20) kick(); } else _quiet = 0;

    for (int k = 0; k < NBALL; k++) {
        Rgb c = geoSampleColor(lut256, _o[k].hue);
        geoSplatBlock(out, _n, _o[k], c, BLEND_ADD, 255, /*wrap=*/false);
    }
}
