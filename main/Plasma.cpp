#include "Plasma.h"
#include "MathLUT.h"

void Plasma::reset(uint16_t n, uint32_t seed) {
    _n = n;
    uint32_t r = seed;
    _k1 = 2 + (xrng(r) % 8);
    _k2 = 2 + (xrng(r) % 8);
    _k3 = 2 + (xrng(r) % 8);
    _p1 = (uint16_t)xrng(r);
    _p2 = (uint16_t)xrng(r);
    _p3 = (uint16_t)xrng(r);
}

void Plasma::step(uint8_t* field, float speed, uint32_t /*t_ms*/) {
    _p1 += (uint16_t)(600 * speed);
    _p2 += (uint16_t)(420 * speed);
    _p3 -= (uint16_t)(310 * speed);
    for (uint16_t i = 0; i < _n; i++) {
        uint8_t a = sin8i((uint8_t)(i * _k1 + (_p1 >> 8)));
        uint8_t b = sin8i((uint8_t)(i * _k2 + (_p2 >> 8)));
        uint8_t c = sin8i((uint8_t)(i * _k3 + (_p3 >> 8)));
        field[i] = (uint8_t)(((uint16_t)a + b + c) / 3);
    }
}
