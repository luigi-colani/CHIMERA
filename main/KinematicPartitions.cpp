#include "KinematicPartitions.h"
#include "LedStripHal.h"   // Rgb
#include "MathLUT.h"
#include <string.h>

void KinematicPartitions::reset(uint16_t n, uint32_t seed) {
    _n = n;
    _rng = seed ? seed : 1;
    _frame = 0;
    int32_t range = (int32_t)n << 16;
    _b[0] = 0; _b[NCELL] = range; _bv[0] = 0; _bv[NCELL] = 0;
    for (int j = 1; j < NCELL; j++) {
        _b[j]  = (int32_t)(((int64_t)range * j) / NCELL);
        _bv[j] = (int32_t)(xrng(_rng) % 6000) - 3000;      // slow slide
    }
    for (int k = 0; k < NCELL; k++)
        _hue[k] = (uint8_t)((k * 256) / NCELL + (xrng(_rng) % 24));
}

void KinematicPartitions::stepRgb(Rgb* out, const Rgb* lut256, float speed, uint32_t /*t_ms*/) {
    _frame++;
    const int32_t MINGAP = 3 << 16;
    for (int j = 1; j < NCELL; j++) {
        _b[j] += (int32_t)((float)_bv[j] * speed);
        if (_b[j] < _b[j - 1] + MINGAP) { _b[j] = _b[j - 1] + MINGAP; _bv[j] = -_bv[j]; }
        if (_b[j] > _b[j + 1] - MINGAP) { _b[j] = _b[j + 1] - MINGAP; _bv[j] = -_bv[j]; }
    }
    // Occasionally recolor a random cell for slow palette movement.
    if ((_frame % 90) == 0) _hue[xrng(_rng) % NCELL] = (uint8_t)(xrng(_rng) & 0xFF);

    memset(out, 0, (size_t)_n * sizeof(Rgb));
    for (int k = 0; k < NCELL; k++) {
        int32_t s = _b[k] >> 16;
        int32_t e = _b[k + 1] >> 16;
        if (s < 0) s = 0;
        if (e > (int32_t)_n) e = _n;
        Rgb c = lut256[_hue[k]];
        for (int32_t i = s; i < e; i++) out[i] = c;
    }
}
