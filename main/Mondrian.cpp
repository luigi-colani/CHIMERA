#include "Mondrian.h"
#include "LedStripHal.h"   // Rgb
#include "MathLUT.h"
#include <string.h>

void Mondrian::reset(uint16_t n, uint32_t seed) {
    _n = n;
    _rng = seed ? seed : 1;
    int32_t range = (int32_t)n << 16;
    const int32_t MARGIN = 4 << 16;

    // Recursively split the widest current segment until we have NLEAF leaves.
    _base[0] = 0; _base[1] = range;
    int cnt = 1;                                    // segment count (boundaries = cnt+1)
    while (cnt < NLEAF) {
        // find widest segment
        int wi = 0; int32_t wmax = -1;
        for (int i = 0; i < cnt; i++) {
            int32_t w = _base[i + 1] - _base[i];
            if (w > wmax) { wmax = w; wi = i; }
        }
        if (wmax < 2 * MARGIN + (2 << 16)) break;    // too small to split further
        int32_t lo = _base[wi] + MARGIN;
        int32_t hi = _base[wi + 1] - MARGIN;
        int32_t split = lo + (int32_t)(xrng(_rng) % (uint32_t)(hi - lo));
        // insert split, shifting the tail up
        for (int i = cnt + 1; i > wi + 1; i--) _base[i] = _base[i - 1];
        _base[wi + 1] = split;
        cnt++;
    }
    // Fill any unused boundary slots (if we broke early) by collapsing to range.
    for (int i = cnt + 1; i <= NLEAF; i++) _base[i] = range;

    for (int j = 0; j <= NLEAF; j++) {
        bool endpoint = (j == 0 || j == NLEAF);
        _wamp[j]   = endpoint ? 0 : (int32_t)(1 + (xrng(_rng) % 2)) << 16;   // <=3 LED wobble
        _wphase[j] = (uint16_t)xrng(_rng);
        _wrate[j]  = (uint16_t)(120 + (xrng(_rng) % 300));
    }
    for (int k = 0; k < NLEAF; k++)
        _hue[k] = (uint8_t)(20 + (xrng(_rng) % 216));    // bold, avoid near-black
}

void Mondrian::stepRgb(Rgb* out, const Rgb* lut256, float speed, uint32_t /*t_ms*/) {
    memset(out, 0, (size_t)_n * sizeof(Rgb));
    for (int j = 0; j <= NLEAF; j++)
        _wphase[j] = (uint16_t)(_wphase[j] + (uint16_t)((float)_wrate[j] * speed));

    for (int k = 0; k < NLEAF; k++) {
        int32_t cl = _base[k]     + (((int32_t)sin16i(_wphase[k])     * _wamp[k]) >> 15);
        int32_t cr = _base[k + 1] + (((int32_t)sin16i(_wphase[k + 1]) * _wamp[k + 1]) >> 15);
        int32_t s = (cl >> 16) + 1;             // +1 = black gutter on the left
        int32_t e = (cr >> 16);                 // exclusive -> gutter on the right
        if (s < 0) s = 0;
        if (e > (int32_t)_n) e = _n;
        if (e <= s) continue;
        Rgb c = lut256[_hue[k]];
        for (int32_t i = s; i < e; i++) out[i] = c;
    }
}
