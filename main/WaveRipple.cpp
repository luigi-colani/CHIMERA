#include "WaveRipple.h"
#include "MathLUT.h"

WaveRipple::~WaveRipple() {
    delete[] _u;
    delete[] _up;
    delete[] _un;
}

void WaveRipple::reset(uint16_t n, uint32_t seed) {
    delete[] _u;
    delete[] _up;
    delete[] _un;
    _n = n;
    _u  = new int16_t[n];
    _up = new int16_t[n];
    _un = new int16_t[n];
    for (uint16_t i = 0; i < n; i++) {
        _u[i]  = 0;
        _up[i] = 0;
        _un[i] = 0;
    }
    _rng = seed ? seed : 1;
    _frame = 0;
    _next_pluck = 5 + (xrng(_rng) % 30);
}

void WaveRipple::step(uint8_t* field, float speed, uint32_t /*t_ms*/) {
    const int32_t C2 = 90; // Q8 (=0.35, must stay <=102=0.4)

    for (uint16_t i = 0; i < _n; i++) {
        uint16_t L = (i == 0) ? (uint16_t)(_n - 1) : (uint16_t)(i - 1);
        uint16_t R = (i == _n - 1) ? (uint16_t)0 : (uint16_t)(i + 1);
        int32_t lap = (int32_t)_u[L] + _u[R] - 2 * (int32_t)_u[i];
        int32_t un = 2 * (int32_t)_u[i] - (int32_t)_up[i] + ((C2 * lap) >> 8);
        un -= (un >> 7); // light damping ~1/128
        if (un > 32000) un = 32000;
        if (un < -32000) un = -32000;
        _un[i] = (int16_t)un;
    }

    int16_t* t = _up;
    _up = _u;
    _u = _un;
    _un = t;

    // Pluck (seeded, reproducible)
    _frame++;
    if (_frame >= _next_pluck) {
        uint16_t pos = (uint16_t)(xrng(_rng) % _n);
        _u[pos] += 3000;
        if (_u[pos] > 32000) _u[pos] = 32000;
        float sp = speed <= 0.1f ? 0.1f : speed;
        _next_pluck = _frame + (uint32_t)((20 + (xrng(_rng) % 60)) / sp);
    }

    for (uint16_t i = 0; i < _n; i++) {
        int32_t a = _u[i];
        if (a < 0) a = -a;
        field[i] = clamp8(a >> 4);
    }
}
