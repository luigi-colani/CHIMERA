#include "SquareInterference.h"
#include "RgbBlend.h"
#include "MathLUT.h"
#include <string.h>

void SquareInterference::reset(uint16_t n, uint32_t seed) {
    _n = n;
    _rng = seed ? seed : 1;
    for (int w = 0; w < NW; w++) {
        int period = 4 + (int)(xrng(_rng) % 12);          // 4..15 LED period
        _freq[w]   = (uint16_t)(65536 / period);
        _phase[w]  = (uint16_t)xrng(_rng);
        _dphase[w] = (int16_t)((int)(xrng(_rng) % 800) - 400);
        _hue[w]    = (uint8_t)((w * 256) / NW + (xrng(_rng) % 30));
    }
}

void SquareInterference::stepRgb(Rgb* out, const Rgb* lut256, float speed, uint32_t /*t_ms*/) {
    for (int w = 0; w < NW; w++)
        _phase[w] = (uint16_t)(_phase[w] + (int16_t)((float)_dphase[w] * speed));

    for (uint16_t i = 0; i < _n; i++) {
        Rgb c{0, 0, 0};
        for (int w = 0; w < NW; w++) {
            uint16_t ph = (uint16_t)((uint32_t)_freq[w] * i + _phase[w]);
            if (sin16i(ph) >= 0)                          // square: top half of the cycle
                c = rgbAdd(c, rgbScale(lut256[_hue[w]], 170));
        }
        out[i] = c;
    }
}
