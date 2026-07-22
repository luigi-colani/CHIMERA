#include "MoireCombs.h"
#include "RgbBlend.h"
#include "MathLUT.h"
#include <string.h>

void MoireCombs::reset(uint16_t n, uint32_t seed) {
    _n = n;
    _rng = seed ? seed : 1;
    _p1 = (int32_t)(6 + (xrng(_rng) % 3)) << 16;      // 6..8 LEDs
    _p2 = (int32_t)(9 + (xrng(_rng) % 3)) << 16;      // 9..11 LEDs (mismatch -> beat)
    _d1 = _p1 / 2;                                     // 50% duty blocks
    _d2 = _p2 / 2;
    _ph1 = 0; _ph2 = 0;
    _dph1 = (int32_t)(3000 + (xrng(_rng) % 5000));     // drift right
    _dph2 = -(int32_t)(3000 + (xrng(_rng) % 5000));    // drift left
    _hue1 = (uint8_t)(40 + (xrng(_rng) % 40));
    _hue2 = (uint8_t)(150 + (xrng(_rng) % 60));
}

void MoireCombs::stepRgb(Rgb* out, const Rgb* lut256, float speed, uint32_t /*t_ms*/) {
    _ph1 += (int32_t)((float)_dph1 * speed);
    _ph2 += (int32_t)((float)_dph2 * speed);
    // keep phases bounded within their periods
    _ph1 %= _p1; if (_ph1 < 0) _ph1 += _p1;
    _ph2 %= _p2; if (_ph2 < 0) _ph2 += _p2;

    Rgb cA = lut256[_hue1];
    Rgb cB = lut256[_hue2];
    for (uint16_t i = 0; i < _n; i++) {
        int64_t a = (((int64_t)i << 16) + _ph1) % _p1; if (a < 0) a += _p1;
        int64_t b = (((int64_t)i << 16) + _ph2) % _p2; if (b < 0) b += _p2;
        Rgb c{0, 0, 0};
        if (a < _d1) c = rgbAdd(c, cA);
        if (b < _d2) c = rgbAdd(c, cB);   // overlap of both cells -> mixed color
        out[i] = c;
    }
}
