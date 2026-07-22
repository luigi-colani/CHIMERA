#include "MathLUT.h"
#include <math.h>

static int16_t  _sin[256];
static uint8_t  _smoothstep[256];
static uint8_t  _gauss[256];
static uint8_t  _gamma[256];

void mathLutInit() {
    for (int i = 0; i < 256; i++) {
        _sin[i] = (int16_t)lroundf(sinf(2.0f * (float)M_PI * i / 256.0f) * 32767.0f);

        float t = i / 255.f;
        float val = t * t * (3 - 2 * t);
        _smoothstep[i] = (uint8_t)lroundf(val * 255);

        float x = (i - 128) / 40.f;
        _gauss[i] = (uint8_t)lroundf(expf(-x * x) * 255);

        _gamma[i] = (uint8_t)lroundf(powf(i / 255.f, 2.2f) * 255);
    }
}

uint32_t xrng(uint32_t& s) {
    if (!s) s = 0xA5A5A5A5u;
    s ^= s << 13;
    s ^= s >> 17;
    s ^= s << 5;
    return s;
}

int16_t sin16i(uint16_t phase) {
    return _sin[phase >> 8];
}

uint8_t sin8i(uint8_t phase) {
    return (uint8_t)(128 + (_sin[phase] >> 8));
}

uint8_t smoothstep8(uint8_t t) {
    return _smoothstep[t];
}

uint8_t gauss8(uint8_t x) {
    return _gauss[x];
}

uint8_t gamma8(uint8_t v) {
    return _gamma[v];
}
