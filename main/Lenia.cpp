#include "Lenia.h"
#include "LeniaParams.h"
#include "MathLUT.h"
#include <math.h>

static constexpr float MU  = LENIA_MU;
static constexpr float SIG = LENIA_SIGMA;

Lenia::~Lenia() {
    delete[] _state;
    delete[] _next;
}

void Lenia::reset(uint16_t n, uint32_t seed) {
    static_assert(R == LENIA_R, "Lenia R mismatch");
    delete[] _state;
    delete[] _next;
    _n = n;
    _state = new uint8_t[n];
    _next  = new uint8_t[n];
    for (uint16_t i = 0; i < n; i++) {
        _state[i] = 0;
        _next[i]  = 0;
    }

    // Smooth ring kernel peaked off-center (radius ~0.5) so the pattern can
    // move rather than just diffuse symmetrically.
    _ksum = 0;
    for (int j = 0; j <= 2 * R; j++) {
        float rr = fabsf((float)(j - R)) / (float)R;
        float w = expf(-((rr - 0.5f) * (rr - 0.5f)) / (2.0f * 0.15f * 0.15f));
        _kernel[j] = (uint16_t)(w * 255.0f);
        _ksum += _kernel[j];
    }
    if (_ksum == 0) _ksum = 1;

    // Lenia bell growth function, stored biased by +128 for signed use.
    for (int u = 0; u < 256; u++) {
        float x = ((float)u / 255.0f - MU) / SIG;
        float g = 2.0f * expf(-x * x) - 1.0f;   // range [-1,1]
        _growth[u] = (uint8_t)clamp8((int32_t)(g * 127.0f) + 128);
    }

    // Seed a first glider at a seed-derived position (reproducible from the seed).
    _rng = seed ? seed : 1u;
    _quiet = 0;
    if (_n > 0) spawn((int)(xrng(_rng) % _n));
}

// Inject a fresh glider bump (13 cells) centered at `center` (cyclic).
void Lenia::spawn(int center) {
    if (_n == 0) return;
    for (int d = -6; d <= 6; d++) {
        int idx = ((center + d) % (int)_n + (int)_n) % (int)_n;
        _state[idx] = 200;
    }
}

void Lenia::step(uint8_t* field, float speed, uint32_t t_ms) {
    (void)t_ms;
    int32_t dt = (int32_t)(LENIA_DT_GAIN * speed);
    if (dt < 4) dt = 4;
    if (dt > 16) dt = 16;

    uint32_t change = 0;                       // total per-frame motion, for stall detection
    for (uint16_t i = 0; i < _n; i++) {
        uint32_t acc = 0;
        for (int d = -R; d <= R; d++) {
            int idx = ((int)i + d) % (int)_n;
            if (idx < 0) idx += _n;
            acc += (uint32_t)_kernel[d + R] * _state[idx];
        }
        uint8_t u = (uint8_t)(acc / _ksum);
        int32_t g  = (int32_t)_growth[u] - 128;   // [-127..127]
        int32_t nv = clamp8((int32_t)_state[i] + ((g * dt) >> 8));
        int32_t diff = nv - (int32_t)_state[i];
        change += (uint32_t)(diff < 0 ? -diff : diff);
        _next[i] = (uint8_t)nv;
    }

    uint8_t* tmp = _state;
    _state = _next;
    _next = tmp;

    // Stall detection: 1-D Lenia gliders eventually reach a fixed point (or die).
    // If the field is near-motionless for ~2 s, respawn a fresh glider so the mode
    // never freezes. Respawn position comes from the seeded RNG (stays reproducible).
    if (change < (uint32_t)(_n / 4)) {
        if (++_quiet >= 60) { spawn((int)(xrng(_rng) % _n)); _quiet = 0; }
    } else {
        _quiet = 0;
    }

    for (uint16_t i = 0; i < _n; i++) {
        field[i] = _state[i];
    }
}
