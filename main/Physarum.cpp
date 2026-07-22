#include "Physarum.h"
#include "MathLUT.h"

static const int SO      = 4;      // sensor offset in LEDs
static const int32_t STEP    = 32768; // 0.5 LED in Q16.16
static const uint8_t DEPOSIT = 60;

Physarum::~Physarum() {
    delete[] _trail;
    delete[] _tmp;
}

void Physarum::reset(uint16_t n, uint32_t seed) {
    delete[] _trail;
    delete[] _tmp;
    _n = n;
    _trail = new uint8_t[n]();
    _tmp   = new uint8_t[n]();

    uint32_t r = seed;
    for (int k = 0; k < NA; k++) {
        _pos[k] = (int32_t)(xrng(r) % n) << 16;
        _dir[k] = (xrng(r) & 1) ? 1 : -1;
    }
}

void Physarum::step(uint8_t* field, float speed, uint32_t /*t_ms*/) {
    int32_t range = (int32_t)_n << 16;
    int32_t st = (int32_t)(STEP * speed);
    if (st < 4096) st = 4096;

    for (int k = 0; k < NA; k++) {
        int ip = _pos[k] >> 16;
        int li = ((ip - SO) % (int)_n + (int)_n) % (int)_n;
        int ri = ((ip + SO) % (int)_n + (int)_n) % (int)_n;
        uint8_t lt = _trail[li], rt = _trail[ri];
        if (rt > lt) _dir[k] = 1;
        else if (lt > rt) _dir[k] = -1;
        // tie keeps dir

        _pos[k] += (int32_t)_dir[k] * st;
        while (_pos[k] < 0) _pos[k] += range;
        while (_pos[k] >= range) _pos[k] -= range;

        int np = _pos[k] >> 16;
        _trail[np] = qadd8(_trail[np], DEPOSIT);
    }

    for (uint16_t i = 0; i < _n; i++) {
        uint16_t L = (i == 0) ? (uint16_t)(_n - 1) : (uint16_t)(i - 1);
        uint16_t R = (i == _n - 1) ? (uint16_t)0 : (uint16_t)(i + 1);
        uint16_t blur = ((uint16_t)_trail[L] + 2 * (uint16_t)_trail[i] + (uint16_t)_trail[R]) >> 2;
        _tmp[i] = scale8((uint8_t)blur, 240);
    }
    for (uint16_t i = 0; i < _n; i++) {
        _trail[i] = _tmp[i];
    }

    for (uint16_t i = 0; i < _n; i++) {
        field[i] = _trail[i];
    }
}
