#include "JuliaOrbitTrap.h"
#include "MathLUT.h"
#include <math.h>

void JuliaOrbitTrap::reset(uint16_t n, uint32_t seed) {
    _n = n;
    uint32_t r = seed;
    _c_angle = (xrng(r) & 0xFFFF) / 65535.0f * 6.2831853f;
    _fractal_y = 0.0f;
    _scan_vel = (xrng(r) & 1) ? 0.4f : -0.4f;
}

void JuliaOrbitTrap::step(uint8_t* field, float speed, uint32_t /*t_ms*/) {
    _c_angle += 0.030f * speed;
    _fractal_y += _scan_vel * speed * 0.05f;
    if (_fractal_y > 1.2f)  { _fractal_y = 1.2f;  _scan_vel = -fabsf(_scan_vel); }
    if (_fractal_y < -1.2f) { _fractal_y = -1.2f; _scan_vel = fabsf(_scan_vel); }

    float c_r = 0.75f * cosf(_c_angle);
    float c_i = 0.75f * sinf(_c_angle);

    for (uint16_t i = 0; i < _n; i++) {
        float zr = -1.75f + (float)i * (3.5f / (float)(_n - 1));
        float zi = _fractal_y;
        int iter = 0;
        float trap = 1e9f;
        while (iter < MAX_ITER) {
            float d = zr * zr + zi * zi;
            if (d < trap) trap = d;
            float nzr = zr * zr - zi * zi + c_r;
            zi = 2.0f * zr * zi + c_i;
            zr = nzr;
            if (zr * zr + zi * zi > 4.0f) break;
            iter++;
        }

        if (iter == MAX_ITER) {
            field[i] = 0;
        } else {
            float t = (float)iter / (float)MAX_ITER;
            float tr = trap > 1.0f ? 1.0f : trap;
            float v = 0.65f * t + 0.35f * (1.0f - tr);
            field[i] = clamp8((int32_t)(v * 255.0f));
        }
    }
}
