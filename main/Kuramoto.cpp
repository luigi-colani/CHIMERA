#include "Kuramoto.h"
#include "MathLUT.h"

Kuramoto::~Kuramoto() {
    delete[] _phase;
    delete[] _next;
    delete[] _omega;
}

void Kuramoto::reset(uint16_t n, uint32_t seed) {
    delete[] _phase;
    delete[] _next;
    delete[] _omega;
    _n = n;
    _phase = new uint16_t[n];
    _next  = new uint16_t[n];
    _omega = new uint16_t[n];

    uint32_t r = seed;
    _k = 40 + (int32_t)(xrng(r) % 120);
    for (uint16_t i = 0; i < n; i++) {
        _omega[i] = (uint16_t)(200 + (xrng(r) % 400));
        _phase[i] = (uint16_t)xrng(r);
    }
}

void Kuramoto::step(uint8_t* field, float speed, uint32_t /*t_ms*/) {
    int32_t sp = (int32_t)(speed * 256.0f);
    if (sp < 8) sp = 8;

    for (uint16_t i = 0; i < _n; i++) {
        uint16_t L = (i == 0) ? (uint16_t)(_n - 1) : (uint16_t)(i - 1);
        uint16_t R = (i == _n - 1) ? (uint16_t)0 : (uint16_t)(i + 1);
        int32_t cpl = (int32_t)sin16i((uint16_t)(_phase[L] - _phase[i]))
                    + (int32_t)sin16i((uint16_t)(_phase[R] - _phase[i]));
        int32_t dphase = ((int32_t)_omega[i] * sp >> 8) + ((_k * cpl) >> 12);
        _next[i] = (uint16_t)(_phase[i] + (uint16_t)dphase);
    }

    uint16_t* tmp = _phase;
    _phase = _next;
    _next = tmp;

    for (uint16_t i = 0; i < _n; i++) {
        field[i] = sin8i((uint8_t)(_phase[i] >> 8));
    }
}
