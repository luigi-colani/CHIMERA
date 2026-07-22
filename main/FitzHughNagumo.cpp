#include "FitzHughNagumo.h"
#include "MathLUT.h"

static const int32_t A   = 179; // 0.7  Q8.8
static const int32_t B   = 205; // 0.8  Q8.8
static const int32_t DU  = 128; // 0.5  Q8.8
static const int32_t EPS = 20;  // ~0.08 Q8.8
static const int32_t DT  = 38;  // 0.15 Q8.8

static inline int16_t clampi16(int32_t x) {
    const int32_t LIM = 3 * 256;
    if (x > LIM) x = LIM;
    if (x < -LIM) x = -LIM;
    return (int16_t)x;
}

FitzHughNagumo::~FitzHughNagumo() {
    delete[] _u;
    delete[] _v;
    delete[] _un;
    delete[] _vn;
}

void FitzHughNagumo::reset(uint16_t n, uint32_t seed) {
    delete[] _u;
    delete[] _v;
    delete[] _un;
    delete[] _vn;
    _n = n;
    _u  = new int16_t[n];
    _v  = new int16_t[n];
    _un = new int16_t[n];
    _vn = new int16_t[n];

    uint32_t r = seed;
    for (uint16_t i = 0; i < n; i++) {
        _u[i] = (int16_t)((int)(xrng(r) % 256) - 128);
        _v[i] = 0;
    }
    // stimulus to kick off waves
    _u[n / 2] = 256;
    if (n > 4) {
        _u[n / 4] = 256;
    }
}

void FitzHughNagumo::step(uint8_t* field, float /*speed*/, uint32_t /*t_ms*/) {
    for (int sub = 0; sub < 4; sub++) {
        for (uint16_t i = 0; i < _n; i++) {
            uint16_t L = (i == 0) ? (uint16_t)(_n - 1) : (uint16_t)(i - 1);
            uint16_t R = (i == _n - 1) ? (uint16_t)0 : (uint16_t)(i + 1);
            int32_t lap = (int32_t)_u[L] + _u[R] - 2 * (int32_t)_u[i];
            int32_t u = _u[i], v = _v[i];
            int32_t u3 = (((u * u) >> 8) * u) >> 8;           // u^3 in Q8.8
            int32_t du = u - (u3 / 3) - v + ((DU * lap) >> 8); // Q8.8
            int32_t dv = (EPS * (u + A - ((B * v) >> 8))) >> 8; // Q8.8
            _un[i] = clampi16(u + ((du * DT) >> 8));
            _vn[i] = clampi16(v + ((dv * DT) >> 8));
        }
        int16_t* tmp;
        tmp = _u; _u = _un; _un = tmp;
        tmp = _v; _v = _vn; _vn = tmp;
    }

    for (uint16_t i = 0; i < _n; i++) {
        field[i] = clamp8(((int32_t)_u[i] + 512) >> 2);
    }
}
