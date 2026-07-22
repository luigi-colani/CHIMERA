#include "TetrisGravity.h"
#include "RgbBlend.h"
#include "MathLUT.h"
#include <string.h>

void TetrisGravity::spawn() {
    _len    = 2 + (int32_t)(xrng(_rng) % 5);        // 2..6 LEDs
    _curHue = (uint8_t)(xrng(_rng) & 0xFF);
    _fpos   = (int32_t)(_n - _len) << 16;           // start at the far end
    int32_t landY = _H << 16;
    if (_fpos < landY) _fpos = landY;
}

void TetrisGravity::reset(uint16_t n, uint32_t seed) {
    _n = n;
    _rng = seed ? seed : 1;
    _H = 0;
    _grav = 34000 + (int32_t)(xrng(_rng) % 24000);  // 0.5..0.9 LED/frame
    memset(_pile, 0, (size_t)_n * sizeof(Rgb));
    spawn();
}

void TetrisGravity::stepRgb(Rgb* out, const Rgb* lut256, float speed, uint32_t /*t_ms*/) {
    // Fall.
    _fpos -= (int32_t)((float)_grav * speed);
    int32_t landY = _H << 16;
    if (_fpos <= landY) {
        // Settle the piece onto the pile.
        Rgb c = lut256[_curHue];
        for (int32_t i = 0; i < _len && (_H + i) < (int32_t)_n; i++) _pile[_H + i] = c;
        _H += _len;
        if (_H >= (int32_t)_n - 1) {                 // full -> clear and restart
            memset(_pile, 0, (size_t)_n * sizeof(Rgb));
            _H = 0;
        }
        spawn();
    }

    // Render pile, then the falling piece on top (rgbMax).
    for (int32_t i = 0; i < (int32_t)_n; i++) out[i] = (i < _H) ? _pile[i] : Rgb{0, 0, 0};
    Rgb fc = lut256[_curHue];
    int32_t fb = _fpos >> 16;
    for (int32_t i = 0; i < _len; i++) {
        int32_t idx = fb + i;
        if (idx >= 0 && idx < (int32_t)_n) out[idx] = rgbMax(out[idx], fc);
    }
}
