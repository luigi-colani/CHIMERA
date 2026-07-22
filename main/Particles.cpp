#include "Particles.h"
#include "MathLUT.h"

void Particles::reset(uint16_t n, uint32_t seed) {
    _n = n;
    uint32_t r = seed;
    for (int k = 0; k < NP; k++) {
        _pos[k] = (int32_t)(xrng(r) % n) << 16;
        _vel[k] = ((int32_t)(xrng(r) % 800) - 400) * 64;
    }
    _init = false;
}

void Particles::step(uint8_t* field, float speed, uint32_t /*t_ms*/) {
    if (!_init) {
        for (uint16_t i = 0; i < _n; i++) field[i] = 0;
        _init = true;
    }

    // Fade for trails (integer)
    for (uint16_t i = 0; i < _n; i++) field[i] = scale8(field[i], 236);

    // Move + splat each particle
    for (int k = 0; k < NP; k++) {
        _pos[k] += (int32_t)(_vel[k] * speed);
        int32_t range = (int32_t)_n << 16;
        while (_pos[k] < 0) _pos[k] += range;
        while (_pos[k] >= range) _pos[k] -= range;
        int32_t ip = _pos[k] >> 16;
        for (int d = -4; d <= 4; d++) {
            int idx = ((int)ip + d) % (int)_n;
            if (idx < 0) idx += _n;
            uint8_t g = gauss8((uint8_t)(128 + d * 22));
            field[idx] = qadd8(field[idx], g);
        }
    }
}
